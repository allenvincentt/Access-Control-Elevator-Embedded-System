import { getDeviceId } from '@/lib/deviceId';
import { errorMessage } from '@/lib/errors';
import { announceAccessDenied, announceAccessGranted } from '@/lib/speech';
import {
  cancelElevatorSession,
  diagnoseLink,
  openDoorForStaff,
  readBoardingStatus,
  readElevatorStatus,
  reportFaceCheck,
  type BoardingStatus,
} from '@/services/elevatorService';
import {
  cancelVerificationSession,
  commitFloorAccess,
  reportOccupancyMismatch,
} from '@/services/verificationService';
import type { FloorKey, StaffRoleKey } from '@/types/database';

export type Rider = {
  token: string;
  name: string;
  companyId: string;
  role: StaffRoleKey;
  expiresAt: string;
  floors: FloorKey[];
  faceVerified: boolean;
};

export type RideResult = 'arrived' | 'timeout' | 'cancelled';

export type RideOutcome = {
  result: RideResult;
  floor: FloorKey | null;
  riders: number;
};

export type RideState = {
  riders: Rider[];
  boarding: BoardingStatus | null;
  boardingError: string | null;
  boardingCheck: string | null;
  outcome: RideOutcome | null;
  error: string | null;
};

const STATUS_POLL_MS = 700;
const BOARDING_POLL_MS = 700;
const POLL_FAILURE_GRACE = 8;
const BOARDING_FAILURE_GRACE = 4;

const EMPTY: RideState = {
  riders: [],
  boarding: null,
  boardingError: null,
  boardingCheck: null,
  outcome: null,
  error: null,
};

let state: RideState = EMPTY;
const listeners = new Set<(next: RideState) => void>();

let statusTimer: ReturnType<typeof setInterval> | null = null;
let boardingTimer: ReturnType<typeof setInterval> | null = null;
let statusInFlight = false;
let boardingInFlight = false;
let pollFailures = 0;
let boardingFailures = 0;
let boardingObservers = 0;
let settling = false;
let overCounted = false;
let lastDeniedSeq: number | null = null;
let lastSelectedFloor: FloorKey | null | undefined;

function emit(patch: Partial<RideState>) {
  state = { ...state, ...patch };
  for (const listener of listeners) {
    listener(state);
  }
}

export function getRideState(): RideState {
  return state;
}

export function subscribeRide(listener: (next: RideState) => void): () => void {
  listeners.add(listener);
  return () => {
    listeners.delete(listener);
  };
}

function stopWatchers() {
  if (statusTimer) {
    clearInterval(statusTimer);
    statusTimer = null;
  }
  if (boardingTimer && boardingObservers === 0) {
    clearInterval(boardingTimer);
    boardingTimer = null;
  }
}

async function commitTrips(riders: Rider[], floor: FloorKey) {
  const deviceId = await getDeviceId();
  for (const rider of riders) {
    try {
      await commitFloorAccess(rider.token, floor, deviceId);
    } catch {
      continue;
    }
  }
}

async function releaseTokens(riders: Rider[]) {
  for (const rider of riders) {
    try {
      await cancelVerificationSession(rider.token);
    } catch {
      continue;
    }
  }
}

async function flagOverCount(riders: Rider[], floor: FloorKey | null) {
  if (!overCounted) return;
  overCounted = false;
  const lead = riders[0];
  if (!lead) return;
  try {
    await reportOccupancyMismatch(lead.token, floor, await getDeviceId());
  } catch {
    return;
  }
}

async function settle(result: RideResult, floor: FloorKey | null) {
  if (settling) return;
  settling = true;
  stopWatchers();

  const riders = state.riders;
  const lockedFloor = state.boarding?.lockedFloor ?? null;
  emit({ riders: [], outcome: { result, floor, riders: riders.length } });

  try {
    await flagOverCount(riders, floor ?? lockedFloor);
    if (result === 'arrived' && floor) {
      await commitTrips(riders, floor);
    } else {
      await releaseTokens(riders);
    }
  } finally {
    settling = false;
  }
}

async function pollStatus() {
  if (state.riders.length === 0) {
    lastDeniedSeq = null;
    lastSelectedFloor = undefined;
  }
  if (statusInFlight || state.riders.length === 0) return;
  statusInFlight = true;
  try {
    const status = await readElevatorStatus();
    pollFailures = 0;

    if (lastDeniedSeq !== null && status.deniedSeq !== lastDeniedSeq) {
      announceAccessDenied();
    } else if (
      lastSelectedFloor === null &&
      status.selectedFloor !== null &&
      status.sessionResult === 'none'
    ) {
      announceAccessGranted();
    }
    lastDeniedSeq = status.deniedSeq;
    lastSelectedFloor = status.selectedFloor;

    if (status.sessionResult === 'arrived') {
      await settle('arrived', status.selectedFloor);
      return;
    }
    if (status.sessionResult === 'timeout') {
      await settle('timeout', null);
      return;
    }
    if (status.sessionResult === 'cancelled') {
      await settle('cancelled', null);
    }
  } catch (error) {
    pollFailures += 1;
    if (pollFailures >= POLL_FAILURE_GRACE) {
      emit({ error: errorMessage(error, 'The elevator controller stopped responding.') });
      await settle('cancelled', null);
    }
  } finally {
    statusInFlight = false;
  }
}

function dropRejectedRiders(boarding: BoardingStatus, ridersAtRead: number) {
  const active =
    boarding.phase === 'boarding' ||
    boarding.phase === 'verifying' ||
    boarding.phase === 'counting';
  if (!active || ridersAtRead !== state.riders.length || boarding.expected >= ridersAtRead) {
    return;
  }
  const kept = state.riders.slice(0, boarding.expected);
  const rejected = state.riders.slice(boarding.expected);
  emit({ riders: kept });
  void releaseTokens(rejected);
}

async function pollBoarding() {
  if (boardingInFlight) return;
  boardingInFlight = true;
  try {
    const ridersAtRead = state.riders.length;
    const boarding = await readBoardingStatus();
    boardingFailures = 0;
    dropRejectedRiders(boarding, ridersAtRead);
    if (
      boarding.phase === 'counting' &&
      state.riders.length > 0 &&
      boarding.peak > boarding.expected
    ) {
      overCounted = true;
    }
    emit({ boarding, boardingError: null, boardingCheck: null });
  } catch (error) {
    boardingFailures += 1;
    if (boardingFailures === BOARDING_FAILURE_GRACE) {
      const diagnosis = await diagnoseLink();
      emit({
        boardingError:
          diagnosis?.why ??
          errorMessage(error, 'The controller is not reporting boarding status over Bluetooth.'),
        boardingCheck: diagnosis?.check ?? null,
      });
    }
  } finally {
    boardingInFlight = false;
  }
}

function ensureWatchers() {
  if (!statusTimer) {
    statusTimer = setInterval(() => void pollStatus(), STATUS_POLL_MS);
  }
  if (!boardingTimer) {
    boardingTimer = setInterval(() => void pollBoarding(), BOARDING_POLL_MS);
  }
}

export async function joinRide(rider: Rider): Promise<void> {
  if (state.riders.length === 0) overCounted = false;
  emit({ error: null, outcome: null });
  try {
    await openDoorForStaff(rider.token, rider.floors, rider.name);
  } catch (error) {
    emit({ error: errorMessage(error, 'The elevator controller refused this rider.') });
    throw error;
  }

  pollFailures = 0;
  emit({ riders: [...state.riders, rider] });
  ensureWatchers();
  void pollBoarding();
}

export function markFaceVerified(token: string) {
  emit({
    riders: state.riders.map((rider) =>
      rider.token === token ? { ...rider, faceVerified: true } : rider,
    ),
  });
}

export async function confirmFaces(): Promise<void> {
  await reportFaceCheck(true);
  void pollBoarding();
}

export async function failFaces(): Promise<void> {
  try {
    await reportFaceCheck(false);
  } catch {
    return;
  } finally {
    void pollStatus();
    void pollBoarding();
  }
}

export async function abandonRide(): Promise<void> {
  const riders = state.riders;
  const lockedFloor = state.boarding?.lockedFloor ?? null;
  stopWatchers();
  emit({ riders: [], boarding: null, boardingError: null, boardingCheck: null, error: null });
  await cancelElevatorSession();
  await flagOverCount(riders, lockedFloor);
  await releaseTokens(riders);
}

export function clearRideOutcome() {
  emit({ outcome: null, error: null });
}

export async function refreshBoarding(): Promise<void> {
  boardingFailures = 0;
  emit({ boardingError: null, boardingCheck: null });
  await pollBoarding();
}

export function watchBoardingOnly(): () => void {
  boardingObservers += 1;
  if (!boardingTimer) {
    boardingTimer = setInterval(() => void pollBoarding(), BOARDING_POLL_MS);
  }
  void pollBoarding();
  return () => {
    boardingObservers = Math.max(0, boardingObservers - 1);
    if (state.riders.length > 0) return;
    stopWatchers();
  };
}
