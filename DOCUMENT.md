# Access-Control Elevator System

A two-factor, anti-tailgating access control system for a 3-floor elevator. A phone app checks who you are (badge + face), an overhead camera counts who is in the car, and an ESP32 controller moves a model lift only when every check passes. An admin console manages staff and reviews logs.

## 1. What the product does

| Question | Answer |
| --- | --- |
| Problem | Stop unauthorized people reaching restricted floors (proxy badge use, tailgating, wrong floors). |
| Factor 1 | Badge / company-ID barcode scan. |
| Factor 2 | Face match against the badge holder (Company Personnel only). |
| Tailgating guard | Overhead camera must count exactly the verified riders. |
| Floor guard | Ride is locked to one destination; every rider must be cleared for it. |
| Hardware | ESP32 + L298N motor, 2 door servos, OLED, buttons, microswitches, buzzer. |
| Link | Bluetooth Low Energy (BLE) between phone and ESP32. |
| Backend | Supabase (Postgres, Auth, Storage, RPCs). |
| App | Expo / React Native (Android main target, web for admin only). |

### Users and roles

| Role | Type | Access |
| --- | --- | --- |
| Admin | Account (`user_role`) | Signs in with email + password. Manages staff, views logs and dashboard. Only role that exists. |
| CompanyPersonnel | Staff (`staff_role`) | Badge, then face match, then floor. |
| Guest | Staff (`staff_role`) | Badge only. Face photo is stored but not matched. |

Floors: **FirstFloor** = Main Lobby (mandatory, auto-added to everyone). **SecondFloor** = Security Office, Data Center, Server Room. **ThirdFloor** = Cash Room, Executive Offices.

## 2. System architecture

```
FLOW A: STAFF RIDE (door terminal -> elevator -> backend)

 [Door phone]            [Supabase]              [ESP32 elevator]        [In-car phone]
 ScannerFlow
   scan badge ---RPC verify_company_barcode--->
              <---session token (TTL 120s)------
   BLE grant (floors, name) -------------------> open door, boarding
                                                 rider presses floor -> destination locked
   door-close pressed ------------------------> phase VERIFYING
   face check ---RPC verify_staff_face--------->
              <---match / deny------------------
   BLE verify(passed) ------------------------> phase COUNTING
                                                              overhead camera counts
                                                 <---BLE occupancy(count)---
                                                 count == riders x3 ? dispatch : retry/cancel
   poll status (700 ms) <--- arrived ----------- car arrives, door opens
   RPC commit_floor_access ------------------->  (log Granted)
```

```
FLOW B: ADMIN CONSOLE

 [Admin phone/web] --email+password--> [Supabase Auth] -> profiles.is_active check
        |
        +-- Home  -> RPC admin_home_overview, admin_suspicious_entries
        +-- Logs  -> table access_logs (grouped by session_id)
        +-- Staff -> RPC create_staff_with_face / enroll / reset, table staff, bucket staff-photos
        +-- Me    -> profile + logout
```

```
FLOW C: HOW THE FLOWS CONNECT

 Flow B (admin enrolls staff + face templates)
        |  writes staff, staff_face_templates, app_config thresholds
        v
 Flow A (scanner reads those via RPCs, writes access_logs)
        |  logs + mismatch events
        v
 Flow B (dashboard shows granted/denied, proxy, tailgating)
```

```
FLOW D: ESP32 STATE MACHINE (per ride)

 IDLE --grant--> DOOR_OPEN/BOARDING --floor press--> destination locked
   ^                  |  (more grants join, same floor only)
   |                  v door button
   |             VERIFYING --verify=0 or 180s timeout--> cancel, door reopens
   |                  | verify=1
   |                  v
   |             COUNTING --3 matching reports--> TRAVELING --switch hit--> arrival chime, door opens
   |                  | 3 failed attempts (9s each)            |
   +------------------+-- cancel, door reopens                 +-- grant consumed on door close
```

## 3. Repository map

| Path | Purpose |
| --- | --- |
| `firmware/elevator-system/elevator-system.ino` | ESP32 firmware (~2700 lines, one cooperative `loop()`). |
| `firmware/elevator-wiring.pdf` | Wiring guide (build 260925-1; firmware is 260926-3). |
| `src/app/` | Expo Router entry: `_layout.tsx`, `index.tsx`, `auth/SignInScreen.tsx`, `admin-screens/*`. |
| `src/mobile/scanner-screens/` | Scanner flow: barcode, door release, face enrollment, face recognition, human detection. |
| `src/services/face/` | Face detection (ML Kit), MobileFaceNet embedding, quality gates, presence tracking. |
| `src/services/overhead/` | Overhead person detector (YOLO TFLite), tracker, counters. |
| `src/services/elevatorService.ts` | BLE client for the ESP32 (`.web.ts` stub on web). |
| `src/services/rideSession.ts` | Ride lifecycle: polling, settle, commit/cancel. |
| `src/services/verificationService.ts` | Supabase RPCs for barcode and face. |
| `src/services/{staff,logs,dashboard,storage,auth}Service.ts` | Admin data access. |
| `src/hooks/` | Auth, staff, logs, home overview, ride session, narration, scanner presence. |
| `src/components/` | Glass-style design system, charts, layout, scanner UI. |
| `src/lib/` | Supabase client, env validation, errors, secure storage, device id, speech. |
| `src/assets/models/` | `person-detector.tflite`, `mobilefacenet.tflite` and backups. |
| `supabase/` | Migrations 0001-0019 and `SETUP.md`. |
| `training/head-detector/` | Colab notebook and guide to train a custom detector. |
| `scripts/` | `verify-face-model.js`, `verify-person-model.js`, `reset-project.js`. |

## 4. Hardware and firmware

### 4.1 Pins

| Part | GPIO | Notes |
| --- | --- | --- |
| Buttons (active LOW, pull-up, 30 ms debounce) | 32, 33, 25 = floors 1-3; 4 = Door; 16 = Emergency; 13, 5 = hall Up (F1, F2); 17, 15 = hall Down (F2, F3) | Do not hold GPIO 5 / 15 during boot. |
| Floor microswitches | 34, 35, 39 | Input only, need external 10k pull-up. LOW = car at floor. 8 ms debounce. |
| Lift motor (L298N) | IN1 26, IN2 27, ENA 14 | 20 kHz PWM. Kick 255 for 150 ms, cruise 230. Brake = both HIGH. |
| Door servos | Left 18, Right 19 | 50 Hz, external 5 V. Closed 90 deg, 65 deg travel. Released 600 ms after last move. |
| Buzzer (passive) | 23 | Arrival chime, emergency alarm, check-failed tone. |
| OLED SSD1306 128x64 | SDA 21, SCL 22 | I2C 0x3C then 0x3D. Auto-reconnect. Runs without it. |

### 4.2 BLE protocol

Device name `ElevatorTerminal`, MTU 247.

| Characteristic | UUID suffix | Access | Content |
| --- | --- | --- | --- |
| Service | `6e6c0001-...` | - | Primary service. |
| Status | `...0002...` | Read, Notify | Compact JSON: `st, do, cf, sf, sr, rm, df, ds, cl, fw, lp, rx, dr, ak`. |
| Command | `...0003...` | Write | JSON with `key`, `cmd_id`, `action`. |
| Boarding | `...0004...` | Read, Notify | `s` phase, `e` expected, `o` observed, `p` peak, `a` attempt, `m` max, `t` deadline, `d` door, `g` emergency, `f` fault, `q` fault seq, `w` awaiting floor, `l` locked floor. |

| Action | Fields | Effect |
| --- | --- | --- |
| `grant` | `floors[]`, `token`, `staff` | Start a ride, or join an existing boarding. Errors: `busy`, `no_authorized_floors`, `await_floor`, `car_full`, `floor_locked`. |
| `verify` | `passed` 0/1 | Face check result. Only valid in VERIFYING. |
| `occupancy` | `count` 0-16 | Overhead count. Only valid in COUNTING. |
| `presence` | `count` 0/1 | Whether anyone is in the car. Sent every second outside COUNTING. Not acknowledged. |
| `reset` | - | Cancel the session. |

Acks are returned in status field `ak` (`"id"` or `"id!error"`). Commands are queued in a 4-slot ring and drained by `loop()`.

### 4.3 Safety and behaviour

| Feature | Behaviour |
| --- | --- |
| Door authorization | Door opens only if the floor is authorized or a grant is active at that floor (emergency overrides). |
| Emergency button | Locks other buttons, clears calls, cancels ride, loops alarm, opens door, blocks closing. |
| Unscanned rider | Door closed, no valid ride, camera sees a person: door reopens and the in-car phone says "Please step out and do scan first." every 8 s. Buttons stay off until the car is empty for 3 s or a badge is scanned. Emergency always works. |
| Lift fault | No floor switch within 10 s of motion: motor stops, lift locks, cleared by moving car onto any floor switch. |
| Homing at boot | Drives down up to 20 s to find the lobby switch. |
| Dispatch | Collective style: stops for inside calls and same-direction hall calls. |
| Door timing | Boarding hold 8 s, arrival hold 5 s, travel 900 ms, hold cap 120 s. Timed only: no obstruction sensor. |
| Idle | OLED shows an animated mascot after 5 s. |

Key timeouts: face check wait 180 s, occupancy 9 s per attempt, max 3 attempts, 3 confirming reports, rider limit 16.

## 5. Scanner flow (mobile)

Two terminals run the same app, chosen on the sign-in screen:

| Terminal | Screen | Job |
| --- | --- | --- |
| Door terminal | `ScannerFlow` | Barcode, door release, face check. |
| In-car terminal | `HumanDetectionScreen` | Overhead camera, counts people, sends count over BLE. |

### 5.1 Steps

| Step | What happens | Where |
| --- | --- | --- |
| 1. Barcode | Rear camera reads QR/Code128/Code39/EAN/PDF417/UPC-A, or manual ID. Calls `verify_company_barcode`. 1.5 s duplicate cooldown. | `BarcodeScannerScreen.tsx` |
| 2. Floor check | `barcode_session_floors` rejects a badge not cleared for the locked floor. | `verificationService.ts` |
| 3. Door release | BLE `grant`; door opens and holds. Spoken rider count. | `DoorReleaseScreen.tsx`, `rideSession.ts` |
| 4. Boarding | More riders scan. Each must share a floor. First floor press locks the ride. | `ScannerFlow.tsx` |
| 5. Face check | Each rider faces the front camera. `verify_staff_face`. All pass: BLE `verify passed:1`. Any fail: `passed:0`. | `FacialRecognitionScreen.tsx` |
| 6. Count | Overhead camera counts people, sends `occupancy`. | `HumanDetectionScreen.tsx` |
| 7. Settle | Poll every 700 ms. On `arrived`, `commit_floor_access` per rider. Else cancel all sessions. | `rideSession.ts` |

### 5.2 AI models

| Model | File | Input | Output | Runtime |
| --- | --- | --- | --- | --- |
| Person detector (top-view YOLO11n) | `person-detector.tflite` | Square float32 (640 per README, read from model) | `[1, 4+classes, N]`, person = class 0 | `react-native-fast-tflite` |
| MobileFaceNet (`mobilefacenet-112x112-192d-v1`) | `mobilefacenet.tflite` | 112x112x3, `(p-127.5)/128` | 192-d, L2-normalized | `react-native-fast-tflite` |
| Face detector | ML Kit | Photo | Boxes, yaw/pitch/roll, eye-open | `@react-native-ml-kit/face-detection` |

The detector is fine-tuned from the Zenodo 15731095 overhead dataset (CC BY 4.0). Letterbox padding is gray 114, not black.

### 5.3 Overhead counting

| Setting | Value |
| --- | --- |
| Capture | 1280x960 JPEG q0.45, every 90 ms while counting |
| Detection score | at least 0.35 |
| NMS | IoU 0.65, max 100 |
| Tracker | ByteTrack-style IoU; new-track 0.25, match 0.8 / 0.7, lost buffer 30, duplicate IoU 0.85 |
| People count | Median of last 9 frames |
| Stable | 3 identical counts in a row |
| Resend | Every 1200 ms (no ack wait) |

### 5.4 Face enrollment and matching

| Item | Value |
| --- | --- |
| Enrollment samples | 3 per person, each must match running mean at cosine at least 0.62 |
| Enrollment quality gates | Stricter than terminal (yaw/pitch at most 16 deg, sharpness at least 18) |
| Terminal quality gates | Looser (yaw at most 30 deg, sharpness at least 10) |
| Quality score | Geometry 0.5 + lighting 0.25 + sharpness 0.25; server minimum 0.55 |
| Match | Deny if similarity below 0.62, or below best other person + 0.04 margin |
| Attempts | Max 5 per session (server), 3 auto attempts, 5 local misses (client) |
| Bystanders | A second large face gives `MultipleFaces` rejection |
| Guest | No match; 384 px portrait uploaded via `record_guest_face` |

## 6. Security rules

| Rule | Mechanism |
| --- | --- |
| Anti-proxy | Face matched 1:1 to badge holder plus impostor margin. Denials logged `FaceMismatch`, counted as "proxy". |
| Anti-tailgating | Overhead count must equal verified riders on 3 reports. Over-count logged `OccupancyMismatch`, counted as "tailgating". |
| One-ride policy | Verification session consumed atomically once; barcode session TTL 120 s; trip committed only on `arrived`. |
| Destination lock | First floor pressed locks the ride; others get `wrong_floor`. |
| Shared floor | Group riders must share a floor. |
| Rate limits | `TooManyAttempts` (face), `RateLimited` (badge), configurable lockout window in `app_config`. |
| Device binding | UUID in SecureStore (`elevator.device_id`). |
| Consume-once grant | Cleared on door close after arrival, timeout, reset or fault. |
| Admin only | RLS plus `is_admin()`; storage bucket is private with signed URLs (1 h). |

## 7. Backend (Supabase)

| Object | Kind | Notes |
| --- | --- | --- |
| `profiles` | Table | Admin accounts, `is_active`. |
| `staff` | Table | Name, email, company_id, role, floors, status, photo, face enrollment info. |
| `staff_face_templates` | Table | pgvector `vector(192)`. |
| `verification_sessions` | Table | Barcode and face session state. |
| `access_logs` | Table | stage (Barcode/Face), decision, reason, floor, device, match score, session id. |
| `app_config` | Singleton | Thresholds: match 0.62, margin 0.04, duplicate, min quality 0.55, max attempts, TTL, lockouts. |
| `staff-photos` | Storage | Private, 5 MiB, jpeg/png/webp, admin policies. |
| Scanner RPCs (anon) | RPC | `verify_company_barcode`, `verify_staff_face`, `commit_floor_access`, `barcode_session_floors`, `cancel_verification_session`, `report_occupancy_mismatch`, `record_guest_face`. |
| Admin RPCs | RPC | `enroll_staff_face`, `reset_staff_face`, `create_staff_with_face`, `admin_dashboard_stats`, `admin_home_overview`, `admin_suspicious_entries`, `is_admin`. |

There are 13 denial reasons. Setup steps: apply migrations 0001-0019 in order, create the first admin in the Auth dashboard, disable sign-up (`supabase/SETUP.md`).

## 8. Admin console

| Screen | Features |
| --- | --- |
| Sign in | Email + password, validation, rate-limit and unconfirmed errors, shake animation, "Go to Scanning", "Go to Human Detector" (native). |
| Home | System status pill; KPIs (attempts, granted rate, denied, lockouts, suspicious); 7-day / 6-month bars; donut; denial reasons; busiest floors; top 5 active staff; recent activity. Auto-refresh 60 s. |
| Access Logs | Company ID search, date range, sort, Granted/Denied filter, paging (25), barcode + face stages grouped by session, redacted rows. |
| Staff | Search, status chips, cards or table, edit, enroll or re-enroll face, clear face, delete, create FAB. |
| Me | Account details, permissions, logout. |

Auth: Supabase PKCE, in-memory session (`persistSession:false`, so admins sign in at every launch). Inactive profiles are signed out. Create-staff flow: modal, then face enrollment (Company Personnel), then atomic `create_staff_with_face`, then photo upload.

Design: red `#B20A07` and gold `#F5CF28`, Plus Jakarta Sans, glass/frosted panels (`GlassPanel`, `glassTheme`), SVG charts, compact nav under 900 px.

## 9. Tech stack

| Area | Technology |
| --- | --- |
| App | Expo ~57.0.20, React Native 0.86.3, React 19.2.3, expo-router, React Compiler, typed routes |
| Language | TypeScript ~6.0.3 (strict, alias `@/*`) |
| Backend client | `@supabase/supabase-js` ^2.115 |
| ML | `react-native-fast-tflite`, ML Kit face detection, `jpeg-js` |
| BLE | `@sfourdrinier/react-native-ble-plx` |
| Camera / device | expo-camera, expo-speech, expo-secure-store, expo-image-picker |
| UI | Reanimated 4.5, SVG, gesture handler, expo-blur, expo-glass-effect |
| Firmware | Arduino-ESP32, Adafruit GFX + SSD1306, ESP32 BLE |
| Lint | ESLint 9 with `eslint-config-expo` |

## 10. Platform support

| Feature | Android / iOS | Web |
| --- | --- | --- |
| Admin sign-in, Home, Logs, Staff list | Yes | Yes |
| Staff create/edit modal | Yes | No (stub) |
| Face enrollment | Yes | No (stub) |
| Scanner flow, human detection | Yes | No (stub) |
| BLE link | Yes | No (`SCANNER_LINK_SUPPORTED=false`) |

Native modules (tflite, BLE, ML Kit) need a development build, not Expo Go. A committed `android/` folder exists.

## 11. Run and build

| Step | Command or action |
| --- | --- |
| 1 | `npm install` |
| 2 | Create `.env` with `EXPO_PUBLIC_SUPABASE_URL`, `EXPO_PUBLIC_SUPABASE_ANON_KEY`, `EXPO_PUBLIC_ELEVATOR_KEY` (no `.env.example` exists). |
| 3 | Set up Supabase per `supabase/SETUP.md`. |
| 4 | Flash the `.ino` to the ESP32 (set the matching device key in firmware). |
| 5 | `npx expo run:android` for a dev build, then `npm start`. |
| 6 | `npm run web` for the admin-only web build. |
| 7 | `npm run lint`, `npm run verify-face-model`, `npm run verify-person-model`. |

Training a custom overhead detector: record fixed-mount video, extract frames (0.5 s), label heads in Roboflow (70/20/10), train YOLO11n (640, 120 epochs) in the Colab notebook, export to TFLite as `person-detector.tflite`, verify, rebuild release (`training/head-detector/GUIDE.md`).

## 12. Known gaps and risks

| Item | Detail |
| --- | --- |
| Static BLE key | Shared `DEVICE_KEY` is hardcoded in firmware and shipped in the app bundle via `EXPO_PUBLIC_`. No nonce, no replay protection, no BLE pairing or encryption. |
| No liveness check | Face step has no anti-spoof model (photo or screen attacks possible). |
| Guest role | Skips face match entirely. |
| Token unused in firmware | The grant `token` is stored but not enforced. |
| Over-count may be missed | Detected only if the 700 ms poll sees peak above expected. |
| Occupancy not acked | Relies on the 1200 ms resend. |
| BLE scan permissive | Accepts unnamed devices advertising the service UUID. |
| Stale docs | `README.md` is the Expo template. `GUIDE.md` points to `src/services/person/`, which does not exist (live settings are in `src/services/overhead/constants.ts`). Wiring PDF is one build behind the firmware. |
| Verify script mismatch | `verify-face-model.js` falls back to 128-d; live size is 192. |
| Door has no sensor | Timed only, no obstruction detection or position feedback. |
| Logs filter | Decision filter applied at row and attempt level, so totals can differ from visible rows. |
| Session not persisted | Admin must log in at every app launch. |
| Secrets | `.env` and the firmware key are not reproduced in this document. |

## 13. Open items not reviewed

`src/app/reveal-check.tsx`, migrations 0014-0019 in detail, and the wiring diagram images (text only was read).
