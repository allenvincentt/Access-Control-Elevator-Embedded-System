#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

static const char *BLE_NAME = "ElevatorTerminal";
static const char *SERVICE_UUID = "6e6c0001-b5a3-f393-e0a9-e50e24dcca9e";
static const char *STATUS_CHAR_UUID = "6e6c0002-b5a3-f393-e0a9-e50e24dcca9e";
static const char *COMMAND_CHAR_UUID = "6e6c0003-b5a3-f393-e0a9-e50e24dcca9e";
static const char *BOARDING_CHAR_UUID = "6e6c0004-b5a3-f393-e0a9-e50e24dcca9e";
static const char *DEVICE_KEY = "Elevator123";
static const char *FIRMWARE_BUILD = "261210-4";

static const uint8_t INSIDE_FLOOR_BUTTON_COUNT = 3;
static const uint8_t HALL_CALL_COUNT = 4;
static const uint8_t BUTTON_COUNT = 9;
static const uint8_t BUTTON_DOOR_INDEX = 3;
static const uint8_t BUTTON_EMERGENCY_INDEX = 4;
static const uint8_t BUTTON_HALL_FIRST_INDEX = 5;
static const uint8_t PIN_BUTTON[BUTTON_COUNT] = {32, 33, 25, 4, 16, 13, 5, 17, 15};

static const uint8_t HALL_CALL_FLOOR[HALL_CALL_COUNT] = {0, 1, 1, 2};
static const bool HALL_CALL_IS_UP[HALL_CALL_COUNT] = {true, true, false, false};
static const char *HALL_CALL_LABEL[HALL_CALL_COUNT] = {
  "FirstFloor/Up", "SecondFloor/Up", "SecondFloor/Down", "ThirdFloor/Down"};
  
static const uint8_t PIN_MOTOR_IN1 = 26;
static const uint8_t PIN_MOTOR_IN2 = 27;
static const uint8_t PIN_MOTOR_ENA = 14;
static const uint8_t PIN_SERVO_LEFT = 18;
static const uint8_t PIN_SERVO_RIGHT = 19;
static const uint8_t PIN_BUZZER = 23;
static const uint8_t PIN_OLED_SDA = 21;
static const uint8_t PIN_OLED_SCL = 22;
static const uint8_t PIN_FLOOR_SWITCH[3] = {34, 35, 39};

static const uint8_t OLED_WIDTH = 128;
static const uint8_t OLED_HEIGHT = 64;
static const uint8_t OLED_ADDRESS_PRIMARY = 0x3C;
static const uint8_t OLED_ADDRESS_ALTERNATE = 0x3D;
static const uint32_t OLED_I2C_HZ = 400000;
static const uint32_t OLED_HEALTH_CHECK_MS = 1000;

static const char *FLOOR_KEY[3] = {"FirstFloor", "SecondFloor", "ThirdFloor"};
static const char FLOOR_DIGIT[3] = {'1', '2', '3'};
static const char *FLOOR_LABEL[3] = {"MAIN LOBBY", "SECOND FLOOR", "THIRD FLOOR"};
static const uint8_t LOBBY_FLOOR = 0;

static const uint32_t DOOR_BOARDING_HOLD_MS = 8000;
static const uint32_t DOOR_ARRIVAL_HOLD_MS = 5000;
static const uint32_t DOOR_TRAVEL_MS = 900;
static const bool HOMING_ENABLED = true;
static const uint32_t FLOOR_SWITCH_DEBOUNCE_MS = 8;
static const uint32_t MOTOR_BRAKE_MS = 300;
static const uint32_t MOTOR_KICK_MS = 150;
static const uint32_t ARRIVAL_CHIME_DELAY_MS = 1000;
static const uint32_t ARROW_FRAME_MS = 220;
static const uint32_t DEBOUNCE_MS = 30;

static const uint32_t DOOR_HOLD_CAP_MS = 120000;
static const uint32_t OCCUPANCY_WAIT_MS = 9000;
static const uint32_t FACE_CHECK_WAIT_MS = 180000;
static const uint8_t OCCUPANCY_MAX_ATTEMPTS = 3;
static const uint8_t OCCUPANCY_CONFIRM_REPORTS = 3;
static const uint8_t RIDER_LIMIT = 16;
static const uint32_t CABIN_REPORT_STALE_MS = 5000;
static const uint32_t CABIN_CONFIRM_MS = 2500;
static const uint32_t CABIN_SETTLE_MS = 4000;
static const uint32_t VACATE_CLEAR_MS = 3000;
static const uint32_t HALL_STOP_WAIT_MS = 5000;
static const uint8_t ACK_SLOTS = 4;
static const uint8_t COMMAND_SLOTS = 4;
static const size_t BLE_PACKET_MAX_BYTES = 180;
static const uint32_t STATUS_COUNTER_CAP = 999;

static const uint32_t MOTOR_PWM_FREQ = 20000;
static const uint8_t MOTOR_PWM_BITS = 8;
static const uint8_t MOTOR_PWM_CHANNEL = 0;
static const uint8_t MOTOR_KICK_DUTY = 255;
static const uint8_t MOTOR_CRUISE_DUTY = 230;

static const uint32_t SERVO_PWM_FREQ = 50;
static const uint8_t SERVO_PWM_BITS = 16;
static const uint8_t SERVO_LEFT_CHANNEL = 4;
static const uint8_t SERVO_RIGHT_CHANNEL = 6;
static const uint32_t SERVO_PERIOD_US = 20000;
static const uint16_t SERVO_US_AT_MIN_DEG = 500;
static const uint16_t SERVO_US_AT_MAX_DEG = 2500;
static const uint8_t SERVO_MAX_DEG = 180;

static const uint16_t SERVO_US_MIN_SAFE = 600;
static const uint16_t SERVO_US_MAX_SAFE = 2400;
  
static const uint8_t DOOR_LEFT_CLOSED_DEG = 60;
static const uint8_t DOOR_RIGHT_CLOSED_DEG = 60;

static const uint8_t DOOR_TRAVEL_DEG = 95;
static const bool DOOR_LEFT_OPENS_CW = true;
static const bool DOOR_RIGHT_OPENS_CW = true;

static const bool SERVO_TRIM_MODE = false;

static const uint32_t SERVO_DUTY_MAX = (1UL << SERVO_PWM_BITS) - 1UL;

static const uint32_t SERVO_FRAME_MS = SERVO_PERIOD_US / 1000;

static const uint32_t SERVO_STAGGER_MS = 40;
static const uint32_t SERVO_ARM_SETTLE_MS = 150;

static const uint32_t SERVO_RELEASE_MS = 600;

static const uint32_t BUZZER_PWM_FREQ = 2000;
static const uint8_t BUZZER_PWM_BITS = 10;
static const uint8_t BUZZER_PWM_CHANNEL = 2;

static const uint32_t IDLE_ANIMATION_MS = 5000;
static const uint8_t CREATURE_COLS = 16;
static const uint8_t CREATURE_BODY_ROWS = 11;
static const uint8_t CREATURE_LEG_CELLS = 3;
static const uint8_t CREATURE_ARM_CELLS = 4;
static const uint8_t CREATURE_ARM_ROW = 5;
static const uint8_t CREATURE_PIXEL = 3;
static const uint8_t CREATURE_EYE_ROW = 4;
static const uint8_t CREATURE_LEG_LEFT_COL = 3;
static const uint8_t CREATURE_LEG_RIGHT_COL = 11;
static const uint16_t CREATURE_EYE_MASK = 0x1818;
  
static const uint8_t CREATURE_WALK_FRAMES = 8;
static const uint32_t CREATURE_FRAME_MS = 120;
static const uint32_t CREATURE_WALK_MS = 4800;
static const uint32_t CREATURE_WAVE_MS = 1440;
static const uint32_t CREATURE_BLINK_INTERVAL_MS = 3600;
static const uint32_t CREATURE_BLINK_MS = 150;
static const uint32_t CREATURE_GAZE_MS = 1500;

static const uint8_t ARM_DOWN = 0;
static const uint8_t ARM_BACK = 1;
static const uint8_t ARM_FORWARD = 2;
static const uint8_t ARM_UP = 3;
static const uint8_t ARM_WAVE = 4;
static const uint8_t ARM_POSE_COUNT = 5;
static const uint8_t ARM_POINTS = 4;

static const int8_t ARM_POSE[ARM_POSE_COUNT][ARM_POINTS][2] = {
  {{0, 0}, {1, 1}, {1, 2}, {1, 3}},
  {{0, 0}, {1, 1}, {2, 2}, {2, 3}},
  {{0, 0}, {1, 0}, {2, 0}, {3, 0}},
  {{0, 0}, {1, -1}, {1, -2}, {1, -3}},
  {{0, 0}, {1, -1}, {2, -2}, {3, -3}},
};

static const int8_t WALK_BOB[CREATURE_WALK_FRAMES] = {0, -1, -2, -1, 0, -1, -2, -1};
static const int8_t WALK_LEAN[CREATURE_WALK_FRAMES] = {0, 1, 1, 0, 0, -1, -1, 0};
static const uint8_t WALK_LEFT_LIFT[CREATURE_WALK_FRAMES] = {0, 2, 4, 2, 0, 0, 0, 0};
static const uint8_t WALK_RIGHT_LIFT[CREATURE_WALK_FRAMES] = {0, 0, 0, 0, 0, 2, 4, 2};
static const uint8_t WALK_ARM_RIGHT[CREATURE_WALK_FRAMES] = {
  ARM_DOWN, ARM_BACK, ARM_FORWARD, ARM_BACK, ARM_DOWN, ARM_DOWN, ARM_DOWN, ARM_DOWN};
static const uint8_t WALK_ARM_LEFT[CREATURE_WALK_FRAMES] = {
  ARM_DOWN, ARM_DOWN, ARM_DOWN, ARM_DOWN, ARM_DOWN, ARM_BACK, ARM_FORWARD, ARM_BACK};

static const int8_t CREATURE_GAZE[4] = {0, -1, 0, 1};

static const uint16_t CREATURE_BODY[CREATURE_BODY_ROWS] = {
  0b0001111111111000,
  0b0011111111111100,
  0b0111111111111110,
  0b1111111111111111,
  0b1110011111100111,
  0b1110011111100111,
  0b1111111111111111,
  0b1111111111111111,
  0b1111111111111111,
  0b0111111111111110,
  0b0011111111111100,
};

struct ToneStep {
  uint16_t frequency;
  uint16_t durationMs;
};

static const ToneStep ARRIVAL_CHIME[] = {{1760, 140}, {0, 45}, {1319, 420}};
static const ToneStep EMERGENCY_ALARM[] = {{988, 240}, {659, 240}};
static const ToneStep CHECK_FAILED_TONE[] = {{523, 180}, {0, 70}, {392, 260}};
static const uint8_t ARRIVAL_CHIME_STEPS = 3;
static const uint8_t EMERGENCY_ALARM_STEPS = 2;
static const uint8_t CHECK_FAILED_TONE_STEPS = 3;

enum ElevatorState {
  STATE_IDLE,
  STATE_DOOR_OPEN,
  STATE_TRAVELING
};

enum TravelPhase {
  TRAVEL_NONE,
  TRAVEL_AWAIT_DOOR,
  TRAVEL_MOVING,
  TRAVEL_SETTLING,
  TRAVEL_ARRIVAL_PAUSE,
  TRAVEL_ARRIVAL_CHIME
};

enum DoorState {
  DOOR_CLOSED,
  DOOR_OPENING,
  DOOR_OPEN,
  DOOR_CLOSING
};

enum RidePhase {
  RIDE_NONE,
  RIDE_BOARDING,
  RIDE_COUNTING,
  RIDE_CLEARED,
  RIDE_VERIFYING,
  RIDE_VACATE
};

static void publishStatus();
static void drawScreen();
static void publishBoarding();
static void cancelRide(const char *fault);
static void resetRide();
static void restartCount();
static bool rideActive();
static void clearGrant();
static void beginDoorMotion(bool opening);
static void armDoorHold(uint32_t now);
static void beginMoving();
static void startDispatch();
static void clearAllCalls();
static bool anyCallPending();
static bool callsInDirection(uint8_t floor, int8_t direction);
static int8_t chooseDirection();

static Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, -1);
static bool displayReady = false;
static bool displayDirty = true;
static uint8_t displayAddress = 0;
static uint32_t displayCheckedAt = 0;
static uint8_t arrowFrame = 0;
static uint32_t arrowFrameAt = 0;

static bool creatureVisible = false;
static uint32_t creatureStartedAt = 0;
static uint32_t creatureBlinkAt = 0;
static uint8_t lastDrawnFrame = 0xFF;
static bool lastDrawnBlink = false;
static bool lastDrawnWaving = false;
static int8_t lastDrawnGaze = 0;

static ElevatorState state = STATE_IDLE;
static TravelPhase travelPhase = TRAVEL_NONE;
static DoorState doorState = DOOR_CLOSED;

static uint8_t currentFloor = 0;
static uint8_t selectedFloor = 0;
static uint8_t displayFloor = 0;
static int8_t travelStep = 0;
static int8_t travelDirection = 0;

static bool callInside[3] = {false, false, false};
static bool callUp[3] = {false, false, false};
static bool callDown[3] = {false, false, false};
static bool pendingGrantClear = false;

static bool servosArmed = false;
static uint32_t lastServoWriteAt = 0;

static uint32_t doorMotionStartedAt = 0;
static uint32_t doorOpenSince = 0;
static uint32_t settleStartedAt = 0;
static uint32_t arrivalPhaseStartedAt = 0;
static uint32_t arrivalChimeMs = 0;
static uint32_t motorStartedAt = 0;
static uint32_t grantOpenedAt = 0;
static uint32_t lastInputAt = 0;
static bool motorRunning = false;
static bool emergencyActive = false;
static bool positionLost = false;
static bool resumeAfterSync = false;

static bool floorSwitchStable[3] = {false, false, false};
static bool floorSwitchLastRead[3] = {false, false, false};
static uint32_t floorSwitchChangedAt[3] = {0, 0, 0};

static const ToneStep *tonePattern = nullptr;
static uint8_t tonePatternSteps = 0;
static bool tonePatternLoops = false;
static uint8_t toneIndex = 0;
static uint32_t toneStepStartedAt = 0;

static bool floorAuthorized[3] = {false, false, false};
static bool grantActive = false;
static uint8_t boardingFloor = 0;
static char grantToken[65] = "";
static char grantStaff[64] = "";
static volatile int8_t selectedFloorIndex = -1;
static const char *sessionResult = "none";

static int8_t deniedFloorIndex = -1;
static uint32_t deniedFloorSeq = 0;

static char ackId[24] = "none";
static const char *ackAction = "none";
static bool ackOk = false;
static const char *ackError = "none";

struct AckRecord {
  char id[24];
  bool ok;
  const char *error;
};

static AckRecord ackLog[ACK_SLOTS];
static uint8_t ackCursor = 0;

static RidePhase ridePhase = RIDE_NONE;
static uint8_t expectedRiders = 0;
static uint8_t observedRiders = 0;
static uint8_t peakRiders = 0;
static uint8_t lastReportedRiders = 0xFF;
static uint8_t occupancyStreak = 0;
static uint8_t occupancyAttempt = 0;
static bool boardingHold = false;
static bool riderAwaitingFloor = false;
static uint32_t holdStartedAt = 0;
static uint32_t countRequestedAt = 0;
static uint32_t faceCheckStartedAt = 0;
static bool countReported = false;
static const char *rideFault = "none";
static uint32_t rideFaultSeq = 0;

static bool cabinOccupied = false;
static bool cabinReported = false;
static uint32_t cabinReportedAt = 0;
static bool idleClosed = false;
static uint32_t idleClosedSince = 0;
static bool vacateEmptying = false;
static uint32_t vacateEmptySince = 0;
static bool emergencyRelease = false;
static bool hallStopWaiting = false;
static uint32_t hallStopSince = 0;

static bool buttonStableHigh[BUTTON_COUNT];
static bool buttonLastReadHigh[BUTTON_COUNT];
static uint32_t buttonChangedAt[BUTTON_COUNT];

static BLECharacteristic *statusChar = nullptr;
static BLECharacteristic *boardingChar = nullptr;
static bool clientConnected = false;
static volatile uint8_t bleClientCount = 0;
struct CommandRecord {
  char body[320];
  uint16_t oversize;
};

static CommandRecord commandQueue[COMMAND_SLOTS];
static volatile uint8_t commandHead = 0;
static volatile uint8_t commandTail = 0;
static volatile uint32_t commandDropped = 0;
static uint32_t reportedDrops = 0;
static volatile uint16_t oversizeWriteLen = 0;
static uint32_t loopTicks = 0;
static volatile uint32_t commandWrites = 0;

static void ledcConfigure(uint8_t pin, uint32_t frequency, uint8_t bits, uint8_t channel) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)channel;
  ledcAttach(pin, frequency, bits);
#else
  ledcSetup(channel, frequency, bits);
  ledcAttachPin(pin, channel);
#endif
}

static void ledcApplyDuty(uint8_t pin, uint8_t channel, uint32_t duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)channel;
  ledcWrite(pin, duty);
#else
  (void)pin;
  ledcWrite(channel, duty);
#endif
}

static void ledcApplyTone(uint8_t pin, uint8_t channel, uint32_t frequency) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  (void)channel;
  ledcWriteTone(pin, frequency);
#else
  (void)pin;
  ledcWriteTone(channel, (double)frequency);
#endif
}

static void ledcRelease(uint8_t pin) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcDetach(pin);
#else
  ledcDetachPin(pin);
#endif
  pinMode(pin, OUTPUT);
  digitalWrite(pin, LOW);
}

static uint32_t patternDurationMs(const ToneStep *pattern, uint8_t steps) {
  uint32_t total = 0;
  for (uint8_t i = 0; i < steps; i++) {
    total += pattern[i].durationMs;
  }
  return total;
}

static void applyToneStep() {
  if (tonePattern == nullptr) {
    return;
  }
  ledcApplyTone(PIN_BUZZER, BUZZER_PWM_CHANNEL, tonePattern[toneIndex].frequency);
}

static void stopTone() {
  tonePattern = nullptr;
  tonePatternSteps = 0;
  tonePatternLoops = false;
  toneIndex = 0;
  ledcApplyTone(PIN_BUZZER, BUZZER_PWM_CHANNEL, 0);
}

static void startTone(const ToneStep *pattern, uint8_t steps, bool loops) {
  tonePattern = pattern;
  tonePatternSteps = steps;
  tonePatternLoops = loops;
  toneIndex = 0;
  toneStepStartedAt = millis();
  applyToneStep();
}

static void serviceBuzzer() {
  if (tonePattern == nullptr) {
    return;
  }
  uint32_t now = millis();
  if (now - toneStepStartedAt < tonePattern[toneIndex].durationMs) {
    return;
  }
  toneIndex++;
  if (toneIndex >= tonePatternSteps) {
    if (!tonePatternLoops) {
      stopTone();
      return;
    }
    toneIndex = 0;
  }
  toneStepStartedAt = now;
  applyToneStep();
}

static void playArrivalChime() {
  if (emergencyActive) {
    Serial.println("[buzzer] arrival chime suppressed, emergency alarm active");
    return;
  }
  startTone(ARRIVAL_CHIME, ARRIVAL_CHIME_STEPS, false);
}

static void setEmergency(bool active) {
  if (emergencyActive == active) {
    return;
  }
  emergencyActive = active;
  displayDirty = true;
  if (active) {
    clearAllCalls();
    travelDirection = 0;
    if (rideActive() || (grantActive && !pendingGrantClear)) {
      rideFault = "cancelled";
      rideFaultSeq++;
      sessionResult = "cancelled";
      selectedFloorIndex = -1;
    }
    resetRide();
    clearGrant();
    if (state == STATE_DOOR_OPEN || travelPhase == TRAVEL_AWAIT_DOOR) {
      state = STATE_IDLE;
      travelPhase = TRAVEL_NONE;
    }
    emergencyRelease = state == STATE_TRAVELING;
    publishBoarding();
    startTone(EMERGENCY_ALARM, EMERGENCY_ALARM_STEPS, true);
    Serial.println("[emergency] alarm ON, buttons locked out");
    if (travelPhase == TRAVEL_NONE) {
      beginDoorMotion(true);
    }
  } else {
    stopTone();
    Serial.println("[emergency] alarm cleared, buttons live");
    if (doorState == DOOR_OPEN) {
      armDoorHold(millis());
    }
    publishBoarding();
  }
  publishStatus();
}

static void motorWriteDuty(uint8_t duty) {
  ledcApplyDuty(PIN_MOTOR_ENA, MOTOR_PWM_CHANNEL, duty);
}

static void motorStop() {
  motorWriteDuty(0);
  digitalWrite(PIN_MOTOR_IN1, LOW);
  digitalWrite(PIN_MOTOR_IN2, LOW);
  motorRunning = false;
}

static void motorBrake() {
  digitalWrite(PIN_MOTOR_IN1, HIGH);
  digitalWrite(PIN_MOTOR_IN2, HIGH);
  motorWriteDuty(255);
  motorRunning = false;
}

static void motorStart(int8_t direction) {
  digitalWrite(PIN_MOTOR_IN1, direction > 0 ? HIGH : LOW);
  digitalWrite(PIN_MOTOR_IN2, direction > 0 ? LOW : HIGH);
  motorStartedAt = millis();
  motorWriteDuty(MOTOR_KICK_DUTY);
  motorRunning = true;
}

static void serviceMotor() {
  if (!motorRunning) {
    return;
  }
  if (millis() - motorStartedAt >= MOTOR_KICK_MS) {
    motorWriteDuty(MOTOR_CRUISE_DUTY);
  }
}

static int8_t floorSwitchHit = -1;

static void pollFloorSwitches() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < 3; i++) {
    bool pressed = digitalRead(PIN_FLOOR_SWITCH[i]) == LOW;
    if (pressed != floorSwitchLastRead[i]) {
      floorSwitchLastRead[i] = pressed;
      floorSwitchChangedAt[i] = now;
      continue;
    }
    if (now - floorSwitchChangedAt[i] < FLOOR_SWITCH_DEBOUNCE_MS) {
      continue;
    }
    if (pressed == floorSwitchStable[i]) {
      continue;
    }
    floorSwitchStable[i] = pressed;
    if (pressed) {
      floorSwitchHit = (int8_t)i;
    }
  }
}

static int8_t sensedFloor() {
  for (uint8_t i = 0; i < 3; i++) {
    if (floorSwitchStable[i]) {
      return (int8_t)i;
    }
  }
  return -1;
}

static void initFloorSwitches() {
  for (uint8_t i = 0; i < 3; i++) {
    pinMode(PIN_FLOOR_SWITCH[i], INPUT);
    floorSwitchStable[i] = digitalRead(PIN_FLOOR_SWITCH[i]) == LOW;
    floorSwitchLastRead[i] = floorSwitchStable[i];
    floorSwitchChangedAt[i] = millis();
  }
}

static void showHomingFloor(uint8_t floor) {
  currentFloor = floor;
  displayFloor = floor;
  drawScreen();
}

static void homeToLobby() {
  int8_t sensed = sensedFloor();

  if (!HOMING_ENABLED) {
    currentFloor = sensed >= 0 ? (uint8_t)sensed : LOBBY_FLOOR;
    Serial.print("[home] homing off, starting at ");
    Serial.println(FLOOR_KEY[currentFloor]);
    return;
  }

  if (floorSwitchStable[LOBBY_FLOOR]) {
    currentFloor = LOBBY_FLOOR;
    Serial.println("[home] car already at the lobby");
    return;
  }

  if (sensed >= 0) {
    showHomingFloor((uint8_t)sensed);
  }

  Serial.println("[home] lobby switch not pressed, driving down to the lobby");
  floorSwitchHit = -1;
  motorStart(-1);
  for (;;) {
    serviceMotor();
    pollFloorSwitches();
    int8_t hit = floorSwitchHit;
    floorSwitchHit = -1;
    if (hit == (int8_t)LOBBY_FLOOR) {
      motorBrake();
      delay(MOTOR_BRAKE_MS);
      motorStop();
      showHomingFloor(LOBBY_FLOOR);
      Serial.println("[home] lobby switch hit, car homed");
      return;
    }
    if (hit >= 0) {
      showHomingFloor((uint8_t)hit);
      Serial.print("[home] passing ");
      Serial.println(FLOOR_KEY[hit]);
    }
    delay(2);
  }
}

static uint16_t clampServoUs(uint16_t microseconds) {
  if (microseconds < SERVO_US_MIN_SAFE) {
    return SERVO_US_MIN_SAFE;
  }
  if (microseconds > SERVO_US_MAX_SAFE) {
    return SERVO_US_MAX_SAFE;
  }
  return microseconds;
}

static void servoWriteMicroseconds(uint8_t pin, uint8_t channel, uint16_t microseconds) {
  uint32_t duty = ((uint32_t)clampServoUs(microseconds) * SERVO_DUTY_MAX) / SERVO_PERIOD_US;
  ledcApplyDuty(pin, channel, duty);
}

static uint16_t servoUsForDegrees(uint8_t degrees) {
  uint32_t span = (uint32_t)(SERVO_US_AT_MAX_DEG - SERVO_US_AT_MIN_DEG);
  return (uint16_t)(SERVO_US_AT_MIN_DEG + (span * degrees) / SERVO_MAX_DEG);
}

static uint8_t doorAngleFor(bool leftLeaf, uint16_t permille) {
  int16_t offset = (int16_t)(((uint32_t)DOOR_TRAVEL_DEG * permille) / 1000);
  bool clockwise = leftLeaf ? DOOR_LEFT_OPENS_CW : DOOR_RIGHT_OPENS_CW;
  int16_t rest = (int16_t)(leftLeaf ? DOOR_LEFT_CLOSED_DEG : DOOR_RIGHT_CLOSED_DEG);
  int16_t degrees = rest + (clockwise ? offset : -offset);

  if (degrees < 0) {
    degrees = 0;
  }
  if (degrees > (int16_t)SERVO_MAX_DEG) {
    degrees = (int16_t)SERVO_MAX_DEG;
  }
  return (uint8_t)degrees;
}

static void applyDoorPosition(uint16_t permille) {
  lastServoWriteAt = millis();
  servoWriteMicroseconds(PIN_SERVO_LEFT, SERVO_LEFT_CHANNEL,
                         servoUsForDegrees(doorAngleFor(true, permille)));
  servoWriteMicroseconds(PIN_SERVO_RIGHT, SERVO_RIGHT_CHANNEL,
                         servoUsForDegrees(doorAngleFor(false, permille)));
}

static bool servoFrameElapsed() {
  return millis() - lastServoWriteAt >= SERVO_FRAME_MS;
}

static uint16_t doorPermille() {
  if (doorState == DOOR_OPEN) {
    return 1000;
  }
  if (doorState == DOOR_CLOSED) {
    return 0;
  }
  uint32_t elapsed = millis() - doorMotionStartedAt;
  if (elapsed >= DOOR_TRAVEL_MS) {
    return doorState == DOOR_OPENING ? 1000 : 0;
  }
  uint16_t travelled = (uint16_t)((elapsed * 1000UL) / DOOR_TRAVEL_MS);
  return doorState == DOOR_OPENING ? travelled : (uint16_t)(1000 - travelled);
}

static void armServos() {
  if (servosArmed) {
    return;
  }
  servosArmed = true;

  uint16_t permille = doorPermille();

  ledcConfigure(PIN_SERVO_LEFT, SERVO_PWM_FREQ, SERVO_PWM_BITS, SERVO_LEFT_CHANNEL);
  servoWriteMicroseconds(PIN_SERVO_LEFT, SERVO_LEFT_CHANNEL,
                         servoUsForDegrees(doorAngleFor(true, permille)));
  delay(SERVO_STAGGER_MS);

  ledcConfigure(PIN_SERVO_RIGHT, SERVO_PWM_FREQ, SERVO_PWM_BITS, SERVO_RIGHT_CHANNEL);
  servoWriteMicroseconds(PIN_SERVO_RIGHT, SERVO_RIGHT_CHANNEL,
                         servoUsForDegrees(doorAngleFor(false, permille)));
  delay(SERVO_ARM_SETTLE_MS);

  lastServoWriteAt = millis();
  Serial.println("[servo] armed at the resting door position");
}

static void releaseServos() {
  if (!servosArmed) {
    return;
  }
  servosArmed = false;
  ledcRelease(PIN_SERVO_LEFT);
  ledcRelease(PIN_SERVO_RIGHT);
  Serial.println("[servo] parked and released");
}

static bool doorOpenAuthorized() {
  if (ridePhase == RIDE_VACATE) {
    return true;
  }
  if (floorAuthorized[currentFloor]) {
    return true;
  }
  return grantActive && currentFloor == boardingFloor;
}

static bool floorButtonsArmed() {
  if (!grantActive) {
    return true;
  }
  return doorState != DOOR_OPENING;
}

static void armDoorHold(uint32_t now) {
  doorOpenSince = now;
  if (state == STATE_DOOR_OPEN) {
    grantOpenedAt = now;
  }
}

static void beginDoorMotion(bool opening) {
  if (!opening && emergencyActive) {
    Serial.println("[door] close refused, emergency active");
    return;
  }
  if (opening && !emergencyActive && !emergencyRelease && !doorOpenAuthorized()) {
    Serial.print("[door] open refused, no verified authorization for ");
    Serial.println(FLOOR_KEY[currentFloor]);
    return;
  }
  if (opening && doorState == DOOR_OPEN) {
    armDoorHold(millis());
    return;
  }
  if (opening && doorState == DOOR_OPENING) {
    return;
  }
  if (!opening && (doorState == DOOR_CLOSED || doorState == DOOR_CLOSING)) {
    return;
  }

  armServos();

  uint32_t now = millis();
  uint16_t permille = doorPermille();
  uint32_t travelled = opening ? ((uint32_t)permille * DOOR_TRAVEL_MS) / 1000
                               : ((uint32_t)(1000 - permille) * DOOR_TRAVEL_MS) / 1000;

  doorState = opening ? DOOR_OPENING : DOOR_CLOSING;
  doorMotionStartedAt = now - travelled;
  displayDirty = true;
  Serial.println(opening ? "[door] opening" : "[door] closing");
}

static void clearGrant() {
  for (uint8_t i = 0; i < 3; i++) {
    floorAuthorized[i] = false;
  }
  grantActive = false;
  grantToken[0] = '\0';
  grantStaff[0] = '\0';
  pendingGrantClear = false;
}

static bool rideActive() {
  return ridePhase == RIDE_BOARDING || ridePhase == RIDE_VERIFYING || ridePhase == RIDE_COUNTING;
}

static bool cabinTrusted() {
  return rideActive() || ridePhase == RIDE_CLEARED || (grantActive && !pendingGrantClear);
}

static bool cabinReportFresh() {
  return cabinReported && millis() - cabinReportedAt < CABIN_REPORT_STALE_MS;
}

static bool cabinOccupiedNow() {
  return cabinOccupied && cabinReportFresh();
}

static void resetRide() {
  ridePhase = RIDE_NONE;
  expectedRiders = 0;
  observedRiders = 0;
  peakRiders = 0;
  lastReportedRiders = 0xFF;
  occupancyStreak = 0;
  occupancyAttempt = 0;
  boardingHold = false;
  riderAwaitingFloor = false;
  holdStartedAt = 0;
  countRequestedAt = 0;
  faceCheckStartedAt = 0;
  countReported = false;
}

static void serviceDoor() {
  uint32_t now = millis();

  if (doorState == DOOR_OPENING || doorState == DOOR_CLOSING) {
    bool opening = doorState == DOOR_OPENING;
    uint32_t elapsed = now - doorMotionStartedAt;

    if (elapsed < DOOR_TRAVEL_MS) {
      if (servoFrameElapsed()) {
        uint16_t travelled = (uint16_t)((elapsed * 1000UL) / DOOR_TRAVEL_MS);
        applyDoorPosition(opening ? travelled : (uint16_t)(1000 - travelled));
      }
      return;
    }

    applyDoorPosition(opening ? 1000 : 0);
    doorState = opening ? DOOR_OPEN : DOOR_CLOSED;
    if (opening) {
      armDoorHold(now);
    }
    displayDirty = true;
    Serial.println(opening ? "[door] fully open" : "[door] fully closed");

    if (!opening) {
      if (ridePhase == RIDE_BOARDING) {
        ridePhase = RIDE_VERIFYING;
        faceCheckStartedAt = now;
        rideFault = "none";
        Serial.print("[ride] door closed, waiting for face verification of ");
        Serial.print((unsigned)expectedRiders);
        Serial.println(" rider(s)");
        publishBoarding();
        publishStatus();
        return;
      }
      if (pendingGrantClear) {
        clearGrant();
        Serial.println("[grant] authorization consumed, secured state");
      }
      if (travelPhase == TRAVEL_AWAIT_DOOR) {
        beginMoving();
        return;
      }
    }

    publishStatus();
    return;
  }

  uint32_t holdMs = (state == STATE_DOOR_OPEN) ? DOOR_BOARDING_HOLD_MS
                                               : DOOR_ARRIVAL_HOLD_MS;
  if (doorState == DOOR_OPEN && !emergencyActive && !boardingHold &&
      ridePhase != RIDE_VACATE &&
      now - doorOpenSince >= holdMs) {
    Serial.print("[door] hold elapsed after ");
    Serial.print(holdMs / 1000);
    Serial.println("s, closing");
    beginDoorMotion(false);
    return;
  }

  if (servosArmed && millis() - lastServoWriteAt >= SERVO_RELEASE_MS) {
    releaseServos();
  }
}

static bool i2cDeviceResponds(uint8_t address) {
  Wire.beginTransmission(address);
  return Wire.endTransmission() == 0;
}

static void reportI2cBus() {
  uint8_t found = 0;
  Serial.println("[i2c] scanning bus on SDA=21 SCL=22");
  for (uint8_t address = 1; address < 127; address++) {
    if (!i2cDeviceResponds(address)) {
      continue;
    }
    found++;
    Serial.print("[i2c] device at 0x");
    Serial.println(address, HEX);
  }
  if (found == 0) {
    Serial.println("[i2c] no devices found: check VCC, GND, SDA and SCL wiring");
  }
}

static bool startDisplay() {
  const uint8_t candidates[2] = {OLED_ADDRESS_PRIMARY, OLED_ADDRESS_ALTERNATE};
  for (uint8_t i = 0; i < 2; i++) {
    if (!i2cDeviceResponds(candidates[i])) {
      continue;
    }
    if (display.begin(SSD1306_SWITCHCAPVCC, candidates[i], false, false)) {
      displayAddress = candidates[i];
      Serial.print("[oled] ready at 0x");
      Serial.println(candidates[i], HEX);
      return true;
    }
    Serial.print("[oled] device answered at 0x");
    Serial.print(candidates[i], HEX);
    Serial.println(" but SSD1306 init failed: wrong controller? 1.3\" panels are usually SH1106");
    return false;
  }
  Serial.println("[oled] nothing answered at 0x3C or 0x3D");
  reportI2cBus();
  return false;
}

static void drawCreatureLeg(int16_t originX, uint8_t col, int16_t top, int16_t bottom) {
  const int16_t pixel = CREATURE_PIXEL;
  int16_t x = originX + col * pixel;
  if (bottom > top) {
    display.fillRect(x, top, pixel * 2, bottom - top, SSD1306_WHITE);
  }
  display.fillRect(x - pixel, bottom - pixel, pixel * 4, pixel, SSD1306_WHITE);
}

static void drawCreatureArm(int16_t bodyX, int16_t bodyTop, uint8_t pose, bool mirrored) {
  const int16_t pixel = CREATURE_PIXEL;
  const int16_t anchorX = mirrored ? bodyX : bodyX + (CREATURE_COLS - 1) * pixel;
  const int16_t anchorY = bodyTop + CREATURE_ARM_ROW * pixel;
  const int16_t direction = mirrored ? -1 : 1;

  for (uint8_t i = 0; i + 1 < ARM_POINTS; i++) {
    int16_t x0 = anchorX + ARM_POSE[pose][i][0] * direction * pixel;
    int16_t y0 = anchorY + ARM_POSE[pose][i][1] * pixel;
    int16_t x1 = anchorX + ARM_POSE[pose][i + 1][0] * direction * pixel;
    int16_t y1 = anchorY + ARM_POSE[pose][i + 1][1] * pixel;
    int16_t left = x0 < x1 ? x0 : x1;
    int16_t top = y0 < y1 ? y0 : y1;
    int16_t width = (x0 > x1 ? x0 : x1) - left + pixel;
    int16_t height = (y0 > y1 ? y0 : y1) - top + pixel;
    display.fillRect(left, top, width, height, SSD1306_WHITE);
  }

  int16_t handX = anchorX + ARM_POSE[pose][ARM_POINTS - 1][0] * direction * pixel;
  int16_t handY = anchorY + ARM_POSE[pose][ARM_POINTS - 1][1] * pixel;
  display.fillRect(mirrored ? handX - pixel : handX, handY, pixel * 2, pixel * 2, SSD1306_WHITE);
}

static uint16_t creatureEyeBits(uint16_t bits, bool blinking, int8_t gaze) {
  if (blinking) {
    return bits | CREATURE_EYE_MASK;
  }
  uint16_t sockets = gaze >= 0 ? (uint16_t)(CREATURE_EYE_MASK >> gaze)
                               : (uint16_t)(CREATURE_EYE_MASK << -gaze);
  return (uint16_t)((bits | CREATURE_EYE_MASK) & ~sockets);
}

static void drawCreature(uint8_t frame, bool waving, bool blinking, int8_t gaze) {
  const int16_t pixel = CREATURE_PIXEL;
  const int16_t spriteHeight = (CREATURE_BODY_ROWS + CREATURE_LEG_CELLS) * pixel;
  const int16_t spriteWidth = (CREATURE_COLS + CREATURE_ARM_CELLS * 2) * pixel;
  const int16_t originX = (OLED_WIDTH - spriteWidth) / 2;
  const int16_t originY = (OLED_HEIGHT - spriteHeight) / 2;
  const int16_t baseX = originX + CREATURE_ARM_CELLS * pixel;

  int8_t bob = waving ? (frame % 2 ? -2 : 0) : WALK_BOB[frame];
  int8_t lean = waving ? 0 : WALK_LEAN[frame];
  uint8_t leftLift = waving ? 0 : WALK_LEFT_LIFT[frame];
  uint8_t rightLift = waving ? 0 : WALK_RIGHT_LIFT[frame];
  uint8_t rightArm = waving ? (frame % 2 ? ARM_WAVE : ARM_UP) : WALK_ARM_RIGHT[frame];
  uint8_t leftArm = waving ? ARM_DOWN : WALK_ARM_LEFT[frame];

  const int16_t bodyX = baseX + lean;
  const int16_t bodyTop = originY + bob;
  const int16_t bodyBottom = bodyTop + CREATURE_BODY_ROWS * pixel;
  const int16_t groundY = originY + spriteHeight;

  display.clearDisplay();

  for (uint8_t row = 0; row < CREATURE_BODY_ROWS; row++) {
    uint16_t bits = CREATURE_BODY[row];
    if (row == CREATURE_EYE_ROW || row == CREATURE_EYE_ROW + 1) {
      bits = creatureEyeBits(bits, blinking, gaze);
    }
    for (uint8_t col = 0; col < CREATURE_COLS; col++) {
      if (bits & (0x8000 >> col)) {
        display.fillRect(bodyX + col * pixel, bodyTop + row * pixel, pixel, pixel, SSD1306_WHITE);
      }
    }
  }

  drawCreatureArm(bodyX, bodyTop, leftArm, true);
  drawCreatureArm(bodyX, bodyTop, rightArm, false);
  drawCreatureLeg(baseX, CREATURE_LEG_LEFT_COL, bodyBottom, groundY - leftLift);
  drawCreatureLeg(baseX, CREATURE_LEG_RIGHT_COL, bodyBottom, groundY - rightLift);

  display.display();
}

static void drawChevron(int16_t cx, int16_t top, bool up) {
  const int16_t halfWidth = 14;
  const int16_t depth = 11;
  for (int16_t thickness = 0; thickness < 3; thickness++) {
    int16_t y = top + thickness;
    if (up) {
      display.drawLine(cx - halfWidth, y + depth, cx, y, SSD1306_WHITE);
      display.drawLine(cx, y, cx + halfWidth, y + depth, SSD1306_WHITE);
    } else {
      display.drawLine(cx - halfWidth, y, cx, y + depth, SSD1306_WHITE);
      display.drawLine(cx, y + depth, cx + halfWidth, y, SSD1306_WHITE);
    }
  }
}

static void drawArrow(bool up) {
  const int16_t cx = 96;
  const int16_t slotTop[3] = {6, 22, 38};
  for (uint8_t revealed = 0; revealed <= arrowFrame; revealed++) {
    uint8_t slot = up ? (2 - revealed) : revealed;
    drawChevron(cx, slotTop[slot], up);
  }
}

static const char *captionText() {
  if (emergencyActive) {
    return "EMERGENCY";
  }
  if (ridePhase == RIDE_VACATE) {
    return "PLEASE STEP OUT";
  }
  if (ridePhase == RIDE_VERIFYING) {
    return "FACE CHECK";
  }
  if (ridePhase == RIDE_COUNTING) {
    return "CHECKING CAR";
  }
  if (ridePhase == RIDE_BOARDING && boardingHold && doorState != DOOR_CLOSED) {
    return selectedFloorIndex < 0 ? "HOLD-PICK FLOOR" : "DOOR HOLD";
  }
  if (doorState == DOOR_OPENING) {
    return "DOOR OPENING";
  }
  if (doorState == DOOR_OPEN) {
    return "DOOR OPEN";
  }
  if (doorState == DOOR_CLOSING) {
    return "DOOR CLOSING";
  }
  if (state == STATE_DOOR_OPEN) {
    return "SELECT FLOOR";
  }
  return FLOOR_LABEL[displayFloor];
}

static void drawScreen() {
  if (!displayReady) {
    return;
  }

  bool showArrow = state == STATE_TRAVELING && travelPhase == TRAVEL_MOVING && travelStep != 0;

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(6);
  display.setCursor(showArrow ? 14 : 46, 2);
  display.print(FLOOR_DIGIT[displayFloor]);

  if (showArrow) {
    drawArrow(travelStep > 0);
  }

  const char *caption = captionText();
  display.setTextSize(1);
  display.setCursor((OLED_WIDTH - (int16_t)(strlen(caption) * 6)) / 2, 55);
  display.print(caption);
  display.display();
}

static bool shouldShowCreature() {
  if (state != STATE_IDLE || travelPhase != TRAVEL_NONE) {
    return false;
  }
  if (doorState != DOOR_CLOSED || emergencyActive) {
    return false;
  }
  return millis() - lastInputAt >= IDLE_ANIMATION_MS;
}

static bool reinitDisplay(uint8_t address) {
  if (!display.begin(SSD1306_SWITCHCAPVCC, address, false, false)) {
    return false;
  }
  displayAddress = address;
  displayDirty = true;
  lastDrawnFrame = 0xFF;
  return true;
}

static void serviceDisplayHealth(uint32_t now) {
  if (now - displayCheckedAt < OLED_HEALTH_CHECK_MS) {
    return;
  }
  displayCheckedAt = now;

  if (displayReady) {
    if (!i2cDeviceResponds(displayAddress)) {
      displayReady = false;
      Serial.println("[oled] stopped answering, check the wires, will reconnect on its own");
    }
    return;
  }

  const uint8_t candidates[2] = {OLED_ADDRESS_PRIMARY, OLED_ADDRESS_ALTERNATE};
  for (uint8_t i = 0; i < 2; i++) {
    if (i2cDeviceResponds(candidates[i]) && reinitDisplay(candidates[i])) {
      displayReady = true;
      Serial.print("[oled] reconnected at 0x");
      Serial.println(candidates[i], HEX);
      return;
    }
  }
}

static void serviceDisplay() {
  if (doorState == DOOR_OPENING || doorState == DOOR_CLOSING) {
    return;
  }

  uint32_t now = millis();
  serviceDisplayHealth(now);
  if (!displayReady) {
    return;
  }
  bool wantCreature = shouldShowCreature();

  if (wantCreature != creatureVisible) {
    creatureVisible = wantCreature;
    displayDirty = true;
    lastDrawnFrame = 0xFF;
    if (wantCreature) {
      creatureStartedAt = now;
      creatureBlinkAt = now;
    }
  }

  if (creatureVisible) {
    uint32_t elapsed = now - creatureStartedAt;
    uint32_t cyclePos = elapsed % (CREATURE_WALK_MS + CREATURE_WAVE_MS);
    bool waving = cyclePos >= CREATURE_WALK_MS;
    uint8_t frame = waving
                      ? (uint8_t)(((cyclePos - CREATURE_WALK_MS) / CREATURE_FRAME_MS) % 2)
                      : (uint8_t)((cyclePos / CREATURE_FRAME_MS) % CREATURE_WALK_FRAMES);
    int8_t gaze = CREATURE_GAZE[(elapsed / CREATURE_GAZE_MS) % 4];

    uint32_t sinceBlink = now - creatureBlinkAt;
    if (sinceBlink >= CREATURE_BLINK_INTERVAL_MS) {
      creatureBlinkAt = now;
      sinceBlink = 0;
    }
    bool blinking = sinceBlink < CREATURE_BLINK_MS;

    if (!displayDirty && frame == lastDrawnFrame && waving == lastDrawnWaving &&
        blinking == lastDrawnBlink && gaze == lastDrawnGaze) {
      return;
    }
    displayDirty = false;
    lastDrawnFrame = frame;
    lastDrawnWaving = waving;
    lastDrawnBlink = blinking;
    lastDrawnGaze = gaze;
    drawCreature(frame, waving, blinking, gaze);
    return;
  }

  bool animating = state == STATE_TRAVELING && travelPhase == TRAVEL_MOVING && travelStep != 0;
  if (animating && now - arrowFrameAt >= ARROW_FRAME_MS) {
    arrowFrameAt = now;
    arrowFrame = (arrowFrame + 1) % 3;
    displayDirty = true;
  }

  if (!displayDirty) {
    return;
  }
  displayDirty = false;
  drawScreen();
}

static void enterIdle() {
  state = STATE_IDLE;
  travelPhase = TRAVEL_NONE;
  travelStep = 0;
  lastInputAt = millis();
  motorStop();
  displayFloor = currentFloor;
  displayDirty = true;
  resetRide();
  clearGrant();
  beginDoorMotion(false);
}

static const char *stateName() {
  if (state == STATE_DOOR_OPEN) {
    return "door_open";
  }
  if (state == STATE_TRAVELING) {
    return "traveling";
  }
  return "idle";
}

static uint32_t rideDeadlineMs() {
  if (ridePhase == RIDE_BOARDING && boardingHold) {
    uint32_t elapsed = millis() - holdStartedAt;
    return elapsed >= DOOR_HOLD_CAP_MS ? 0 : DOOR_HOLD_CAP_MS - elapsed;
  }
  if (ridePhase == RIDE_VERIFYING) {
    uint32_t elapsed = millis() - faceCheckStartedAt;
    return elapsed >= FACE_CHECK_WAIT_MS ? 0 : FACE_CHECK_WAIT_MS - elapsed;
  }
  if (ridePhase == RIDE_COUNTING) {
    uint32_t elapsed = millis() - countRequestedAt;
    return elapsed >= OCCUPANCY_WAIT_MS ? 0 : OCCUPANCY_WAIT_MS - elapsed;
  }
  return 0;
}

static uint32_t remainingWindowMs() {
  if (rideActive()) {
    return rideDeadlineMs();
  }
  if (state != STATE_DOOR_OPEN) {
    return 0;
  }
  if (doorState == DOOR_OPENING) {
    return DOOR_BOARDING_HOLD_MS;
  }
  uint32_t elapsed = millis() - grantOpenedAt;
  return elapsed >= DOOR_BOARDING_HOLD_MS ? 0 : DOOR_BOARDING_HOLD_MS - elapsed;
}

static bool grantIncludesFloor(const String &body, const char *key) {
  int floorsAt = body.indexOf("\"floors\"");
  if (floorsAt < 0) {
    return false;
  }
  int open = body.indexOf('[', floorsAt);
  if (open < 0) {
    return false;
  }
  int close = body.indexOf(']', open);
  if (close < 0) {
    return false;
  }
  return body.substring(open, close).indexOf(key) >= 0;
}

static void extractJsonString(const String &body, const char *key, char *out, size_t outSize) {
  out[0] = '\0';
  String needle = String("\"") + key + "\"";
  int keyAt = body.indexOf(needle);
  if (keyAt < 0) {
    return;
  }
  int colon = body.indexOf(':', keyAt + needle.length());
  if (colon < 0) {
    return;
  }
  int start = body.indexOf('"', colon + 1);
  if (start < 0) {
    return;
  }
  int end = body.indexOf('"', start + 1);
  if (end < 0) {
    return;
  }
  String value = body.substring(start + 1, end);
  strncpy(out, value.c_str(), outSize - 1);
  out[outSize - 1] = '\0';
}

static bool commandAuthorized(const String &body) {
  char key[32];
  extractJsonString(body, "key", key, sizeof(key));
  return strcmp(key, DEVICE_KEY) == 0;
}

static String boardingJson();

static int8_t floorIndexOrNone(int8_t index) {
  return (index < 0 || index > 2) ? -1 : index;
}

static unsigned long capped(uint32_t value) {
  return (unsigned long)(value > STATUS_COUNTER_CAP ? STATUS_COUNTER_CAP : value);
}

static String statusCore() {
  String json = "{\"st\":\"";
  json += stateName()[0];
  json += "\",\"do\":";
  json += (doorState != DOOR_CLOSED) ? "1" : "0";
  json += ",\"cf\":";
  json += String((int)currentFloor);
  json += ",\"sf\":";
  json += String((int)floorIndexOrNone(selectedFloorIndex));
  json += ",\"sr\":\"";
  json += sessionResult[0];
  json += "\",\"rm\":";
  json += String(remainingWindowMs());
  json += ",\"df\":";
  json += String((int)floorIndexOrNone(deniedFloorIndex));
  json += ",\"ds\":";
  json += String((unsigned long)(deniedFloorSeq % 1000));
  json += ",\"cl\":";
  json += String((unsigned)bleClientCount);
  json += ",\"fw\":\"";
  json += FIRMWARE_BUILD;
  json += "\",\"lp\":";
  json += String((unsigned long)(loopTicks % 1000));
  json += ",\"rx\":";
  json += String(capped(commandWrites));
  if (commandDropped > 0) {
    json += ",\"dr\":";
    json += String(capped(commandDropped));
  }
  return json;
}

static String statusJson(uint8_t slots) {
  String json = statusCore();
  bool opened = false;

  for (uint8_t i = 0; i < slots; i++) {
    uint8_t index = (uint8_t)((ackCursor + ACK_SLOTS - 1 - i) % ACK_SLOTS);
    if (ackLog[index].id[0] == '\0') {
      continue;
    }
    json += opened ? "," : ",\"ak\":[";
    opened = true;
    json += "\"";
    json += ackLog[index].id;
    if (!ackLog[index].ok) {
      json += "!";
      json += ackLog[index].error;
    }
    json += "\"";
  }

  json += opened ? "]}" : "}";
  return json;
}

static String statusPayload() {
  for (uint8_t slots = ACK_SLOTS; slots > 0; slots--) {
    String json = statusJson(slots);
    if (json.length() <= BLE_PACKET_MAX_BYTES) {
      return json;
    }
  }

  String json = statusJson(0);
  Serial.print("[ble] status payload over the ");
  Serial.print(BLE_PACKET_MAX_BYTES);
  Serial.print(" byte budget even with no acks, publishing ");
  Serial.print(json.length());
  Serial.println(" bytes");
  return json;
}

static const char *ridePhaseName() {
  if (ridePhase == RIDE_BOARDING) {
    return "boarding";
  }
  if (ridePhase == RIDE_VERIFYING) {
    return "verifying";
  }
  if (ridePhase == RIDE_COUNTING) {
    return "counting";
  }
  if (ridePhase == RIDE_CLEARED) {
    return "cleared";
  }
  if (ridePhase == RIDE_VACATE) {
    return "vacate";
  }
  return "idle";
}

static String boardingJson() {
  String json = "{\"s\":\"";
  json += ridePhaseName();
  json += "\",\"e\":";
  json += String((unsigned)expectedRiders);
  json += ",\"o\":";
  json += String((unsigned)observedRiders);
  json += ",\"p\":";
  json += String((unsigned)peakRiders);
  json += ",\"a\":";
  json += String((unsigned)occupancyAttempt);
  json += ",\"m\":";
  json += String((unsigned)OCCUPANCY_MAX_ATTEMPTS);
  json += ",\"t\":";
  json += String(rideDeadlineMs());
  json += ",\"d\":";
  json += (doorState != DOOR_CLOSED) ? "true" : "false";
  json += ",\"g\":";
  json += emergencyActive ? "true" : "false";
  json += ",\"f\":\"";
  json += rideFault;
  json += "\",\"q\":";
  json += String(rideFaultSeq);
  json += ",\"w\":";
  json += riderAwaitingFloor ? "true" : "false";
  json += ",\"l\":";
  json += String((int)floorIndexOrNone(rideActive() ? selectedFloorIndex : -1));
  json += "}";
  return json;
}

static void publishStatus() {
  if (statusChar == nullptr) {
    return;
  }
  String json = statusPayload();
  statusChar->setValue((uint8_t *)json.c_str(), json.length());
  if (clientConnected) {
    statusChar->notify();
  }
}

static void publishBoarding() {
  if (boardingChar == nullptr) {
    return;
  }
  String json = boardingJson();
  boardingChar->setValue((uint8_t *)json.c_str(), json.length());
  if (clientConnected) {
    boardingChar->notify();
  }
}

static void processJoin(const String &body) {
  if (riderAwaitingFloor || selectedFloorIndex < 0) {
    ackOk = false;
    ackError = "await_floor";
    Serial.println("[ride] join rejected: the last rider has not pressed a floor yet");
    return;
  }

  if (expectedRiders >= RIDER_LIMIT) {
    ackOk = false;
    ackError = "car_full";
    Serial.println("[ride] join rejected: rider limit reached");
    return;
  }

  if (selectedFloorIndex != (int8_t)LOBBY_FLOOR &&
      !grantIncludesFloor(body, FLOOR_KEY[selectedFloorIndex])) {
    ackOk = false;
    ackError = "floor_locked";
    Serial.print("[ride] join rejected: badge not cleared for the locked destination ");
    Serial.println(FLOOR_KEY[selectedFloorIndex]);
    return;
  }

  expectedRiders++;
  riderAwaitingFloor = true;
  holdStartedAt = millis();
  lastInputAt = holdStartedAt;
  rideFault = "none";
  extractJsonString(body, "staff", grantStaff, sizeof(grantStaff));
  displayDirty = true;

  ackOk = true;
  ackError = "none";

  Serial.print("[ride] rider ");
  Serial.print((unsigned)expectedRiders);
  Serial.print(" joined, must press ");
  Serial.print(FLOOR_KEY[selectedFloorIndex]);
  Serial.print(": ");
  Serial.println(grantStaff[0] == '\0' ? "unnamed staff" : grantStaff);

  publishBoarding();
}

static void processGrant(const String &body) {
  ackAction = "grant";

  if (emergencyActive) {
    ackOk = false;
    ackError = "busy";
    Serial.println("[grant] rejected: emergency active");
    return;
  }

  if (state == STATE_DOOR_OPEN && ridePhase == RIDE_BOARDING) {
    processJoin(body);
    return;
  }

  if (state != STATE_IDLE) {
    ackOk = false;
    ackError = "busy";
    Serial.println("[grant] rejected: elevator busy");
    return;
  }

  uint8_t authorizedCount = 0;
  for (uint8_t i = 0; i < 3; i++) {
    floorAuthorized[i] = grantIncludesFloor(body, FLOOR_KEY[i]);
    if (floorAuthorized[i]) {
      authorizedCount++;
    }
  }

  if (authorizedCount == 0) {
    clearGrant();
    ackOk = false;
    ackError = "no_authorized_floors";
    Serial.println("[grant] rejected: no authorized floors in payload");
    return;
  }

  floorAuthorized[LOBBY_FLOOR] = true;

  extractJsonString(body, "token", grantToken, sizeof(grantToken));
  extractJsonString(body, "staff", grantStaff, sizeof(grantStaff));

  selectedFloorIndex = -1;
  sessionResult = "none";
  selectedFloor = currentFloor;
  displayFloor = currentFloor;
  state = STATE_DOOR_OPEN;
  grantOpenedAt = millis();
  lastInputAt = grantOpenedAt;
  pendingGrantClear = false;
  grantActive = true;
  boardingFloor = currentFloor;
  ridePhase = RIDE_BOARDING;
  expectedRiders = 1;
  observedRiders = 0;
  peakRiders = 0;
  lastReportedRiders = 0xFF;
  occupancyStreak = 0;
  occupancyAttempt = 0;
  boardingHold = true;
  riderAwaitingFloor = true;
  holdStartedAt = grantOpenedAt;
  countRequestedAt = 0;
  countReported = false;
  rideFault = "none";
  callInside[currentFloor] = false;
  callUp[currentFloor] = false;
  callDown[currentFloor] = false;
  displayDirty = true;
  beginDoorMotion(true);

  ackOk = true;
  ackError = "none";

  Serial.print("[grant] 2FA complete for ");
  Serial.print(grantStaff[0] == '\0' ? "unnamed staff" : grantStaff);
  Serial.print(" | floors:");
  for (uint8_t i = 0; i < 3; i++) {
    if (floorAuthorized[i]) {
      Serial.print(' ');
      Serial.print(FLOOR_KEY[i]);
    }
  }
  Serial.println();

  publishBoarding();
}

static void processReset() {
  ackAction = "reset";
  selectedFloorIndex = -1;
  sessionResult = "cancelled";
  lastInputAt = millis();
  ackOk = true;
  ackError = "none";

  if (state != STATE_TRAVELING && (rideActive() || ridePhase == RIDE_CLEARED)) {
    motorStop();
    cancelRide("cancelled");
    Serial.println("[reset] session cancelled, door opening or held open");
    return;
  }

  if (rideActive()) {
    rideFault = "cancelled";
    rideFaultSeq++;
  }
  resetRide();
  publishBoarding();

  for (uint8_t i = 0; i < 3; i++) {
    callInside[i] = false;
  }

  if (state == STATE_TRAVELING) {
    clearGrant();
    Serial.println("[reset] cancelled mid-trip, car will finish leveling first");
    return;
  }

  enterIdle();
  Serial.println("[reset] session cancelled, door closing, motor stopped");
}

static void commitAck(const char *cmdId) {
  strncpy(ackId, cmdId, sizeof(ackId) - 1);
  ackId[sizeof(ackId) - 1] = '\0';

  AckRecord &slot = ackLog[ackCursor];
  strncpy(slot.id, ackId, sizeof(slot.id) - 1);
  slot.id[sizeof(slot.id) - 1] = '\0';
  slot.ok = ackOk;
  slot.error = ackError;
  ackCursor = (uint8_t)((ackCursor + 1) % ACK_SLOTS);
}

static int32_t extractJsonInt(const String &body, const char *key, int32_t fallback) {
  String needle = String("\"") + key + "\"";
  int keyAt = body.indexOf(needle);
  if (keyAt < 0) {
    return fallback;
  }
  int colon = body.indexOf(':', keyAt + needle.length());
  if (colon < 0) {
    return fallback;
  }
  int cursor = colon + 1;
  while (cursor < (int)body.length() && body[cursor] == ' ') {
    cursor++;
  }
  int start = cursor;
  if (cursor < (int)body.length() && body[cursor] == '-') {
    cursor++;
  }
  int digits = 0;
  while (cursor < (int)body.length() && body[cursor] >= '0' && body[cursor] <= '9') {
    cursor++;
    digits++;
  }
  if (digits == 0) {
    return fallback;
  }
  return (int32_t)body.substring(start, cursor).toInt();
}

static void reopenForBoarding() {
  ridePhase = RIDE_BOARDING;
  boardingHold = true;
  holdStartedAt = millis();
  lastInputAt = holdStartedAt;
  observedRiders = 0;
  peakRiders = 0;
  lastReportedRiders = 0xFF;
  occupancyStreak = 0;
  state = STATE_DOOR_OPEN;
  displayDirty = true;
  beginDoorMotion(true);
  publishBoarding();
  publishStatus();
}

static void cancelRide(const char *fault) {
  rideFault = fault;
  rideFaultSeq++;
  beginDoorMotion(true);
  resetRide();
  state = STATE_IDLE;
  travelPhase = TRAVEL_NONE;
  selectedFloorIndex = -1;
  sessionResult = "cancelled";
  clearAllCalls();
  clearGrant();
  lastInputAt = millis();
  displayDirty = true;
  publishBoarding();
  publishStatus();
}

static void failOccupancy(const char *fault) {
  occupancyAttempt++;
  startTone(CHECK_FAILED_TONE, CHECK_FAILED_TONE_STEPS, false);

  Serial.print("[ride] occupancy check failed (");
  Serial.print(fault);
  Serial.print("), attempt ");
  Serial.print((unsigned)occupancyAttempt);
  Serial.print(" of ");
  Serial.println((unsigned)OCCUPANCY_MAX_ATTEMPTS);

  if (occupancyAttempt >= OCCUPANCY_MAX_ATTEMPTS) {
    cancelRide("cancelled");
    Serial.println("[ride] attempts exhausted, session cancelled, door reopened");
    return;
  }

  rideFault = fault;
  rideFaultSeq++;
  Serial.println("[ride] door stays closed, counting again");
  restartCount();
}

static void releaseRide() {
  ridePhase = RIDE_CLEARED;
  rideFault = "none";
  occupancyAttempt = 0;
  state = STATE_IDLE;
  travelPhase = TRAVEL_NONE;
  lastInputAt = millis();
  displayDirty = true;

  Serial.print("[ride] occupancy matches (");
  Serial.print((unsigned)observedRiders);
  Serial.println("), motion released");

  publishBoarding();
  publishStatus();
  startDispatch();
}

static void restartCount() {
  observedRiders = 0;
  peakRiders = 0;
  lastReportedRiders = 0xFF;
  occupancyStreak = 0;
  countRequestedAt = millis();
  countReported = false;
  displayDirty = true;
  publishBoarding();
  publishStatus();
}

static void beginCounting() {
  ridePhase = RIDE_COUNTING;
  rideFault = "none";
  Serial.print("[ride] faces verified, counting occupants, expecting ");
  Serial.println((unsigned)expectedRiders);
  restartCount();
}

static void failFaceCheck() {
  startTone(CHECK_FAILED_TONE, CHECK_FAILED_TONE_STEPS, false);
  cancelRide("face_failed");
  Serial.println("[ride] face verification failed, session cancelled, door reopened");
}

static void processVerify(const String &body) {
  ackAction = "verify";

  if (ridePhase != RIDE_VERIFYING) {
    ackOk = false;
    ackError = "not_verifying";
    return;
  }

  ackOk = true;
  ackError = "none";

  if (extractJsonInt(body, "passed", 0) == 1) {
    beginCounting();
  } else {
    failFaceCheck();
  }
}

static void processOccupancy(const String &body) {
  if (ridePhase != RIDE_COUNTING) {
    return;
  }

  int32_t count = extractJsonInt(body, "count", -1);
  if (count < 0 || count > (int32_t)RIDER_LIMIT) {
    Serial.println("[ride] count rejected, out of range");
    return;
  }

  observedRiders = (uint8_t)count;
  countReported = true;

  if (observedRiders == lastReportedRiders) {
    if (occupancyStreak < 255) {
      occupancyStreak++;
    }
  } else {
    lastReportedRiders = observedRiders;
    occupancyStreak = 1;
  }

  bool confirmed = occupancyStreak >= OCCUPANCY_CONFIRM_REPORTS;
  if (confirmed && observedRiders > peakRiders) {
    peakRiders = observedRiders;
  }

  Serial.print("[ride] count ");
  Serial.print((unsigned)observedRiders);
  Serial.print(", streak ");
  Serial.print((unsigned)occupancyStreak);
  Serial.print("/");
  Serial.print((unsigned)OCCUPANCY_CONFIRM_REPORTS);
  Serial.print(", peak ");
  Serial.print((unsigned)peakRiders);
  Serial.print(", expecting ");
  Serial.println((unsigned)expectedRiders);

  if (confirmed && observedRiders == expectedRiders && peakRiders == expectedRiders) {
    releaseRide();
  }
}

static void processPresence(const String &body) {
  int32_t count = extractJsonInt(body, "count", -1);
  if (count < 0) {
    return;
  }
  bool occupied = count > 0;
  if (!cabinReported || occupied != cabinOccupied) {
    Serial.println(occupied ? "[cabin] someone is inside" : "[cabin] empty");
  }
  cabinOccupied = occupied;
  cabinReported = true;
  cabinReportedAt = millis();
}

static void processCommand(const String &body) {
  char action[16];
  char cmdId[24];
  extractJsonString(body, "action", action, sizeof(action));
  extractJsonString(body, "cmd_id", cmdId, sizeof(cmdId));

  uint16_t oversize = oversizeWriteLen;
  oversizeWriteLen = 0;

  if (oversize == 0 && strcmp(action, "presence") == 0 && commandAuthorized(body)) {
    processPresence(body);
    return;
  }

  if (oversize == 0 && strcmp(action, "occupancy") == 0 && commandAuthorized(body)) {
    processOccupancy(body);
    return;
  }

  Serial.print("[command] rx ");
  Serial.print(body.length());
  Serial.print(" bytes, cmd_id=");
  Serial.print(strlen(cmdId) == 0 ? "(none)" : cmdId);
  Serial.print(", action=");
  Serial.println(strlen(action) == 0 ? "(none)" : action);

  if (oversize > 0) {
    ackAction = "oversize";
    ackOk = false;
    ackError = "too_long";
    Serial.print("[command] rejected: write was ");
    Serial.print(oversize);
    Serial.print(" bytes, buffer holds ");
    Serial.println((unsigned)(sizeof(commandQueue[0].body) - 1));
    commitAck(cmdId);
    publishStatus();
    return;
  }

  if (!commandAuthorized(body)) {
    ackAction = "denied";
    ackOk = false;
    ackError = "unauthorized";
    Serial.println("[command] rejected: bad device key");
    commitAck(cmdId);
    publishStatus();
    return;
  }

  if (strcmp(action, "grant") == 0) {
    processGrant(body);
  } else if (strcmp(action, "verify") == 0) {
    processVerify(body);
  } else if (strcmp(action, "reset") == 0) {
    processReset();
  } else {
    ackAction = "unknown";
    ackOk = false;
    ackError = "unknown_action";
    Serial.print("[command] unknown action: ");
    Serial.println(action);
  }

  commitAck(cmdId);
  publishStatus();
}

static bool anyCallAt(uint8_t floor) {
  return callInside[floor] || callUp[floor] || callDown[floor];
}

static bool anyCallPending() {
  for (uint8_t i = 0; i < 3; i++) {
    if (anyCallAt(i)) {
      return true;
    }
  }
  return false;
}

static bool callsAbove(uint8_t floor) {
  for (uint8_t i = (uint8_t)(floor + 1); i < 3; i++) {
    if (anyCallAt(i)) {
      return true;
    }
  }
  return false;
}

static bool callsBelow(uint8_t floor) {
  for (int8_t i = (int8_t)floor - 1; i >= 0; i--) {
    if (anyCallAt((uint8_t)i)) {
      return true;
    }
  }
  return false;
}

static bool callsInDirection(uint8_t floor, int8_t direction) {
  if (direction > 0) {
    return callsAbove(floor);
  }
  if (direction < 0) {
    return callsBelow(floor);
  }
  return false;
}

static bool shouldStopAt(uint8_t floor, int8_t direction) {
  if (callInside[floor]) {
    return true;
  }
  if (direction > 0) {
    return callUp[floor] || (callDown[floor] && !callsAbove(floor));
  }
  if (direction < 0) {
    return callDown[floor] || (callUp[floor] && !callsBelow(floor));
  }
  return anyCallAt(floor);
}

static void clearCallsAt(uint8_t floor, int8_t direction) {
  callInside[floor] = false;
  if (direction > 0) {
    callUp[floor] = false;
    if (!callsAbove(floor)) {
      callDown[floor] = false;
    }
    return;
  }
  if (direction < 0) {
    callDown[floor] = false;
    if (!callsBelow(floor)) {
      callUp[floor] = false;
    }
    return;
  }
  callUp[floor] = false;
  callDown[floor] = false;
}

static void clearAllCalls() {
  for (uint8_t i = 0; i < 3; i++) {
    callInside[i] = false;
    callUp[i] = false;
    callDown[i] = false;
  }
}

static int8_t chooseDirection() {
  if (callsInDirection(currentFloor, travelDirection)) {
    return travelDirection;
  }

  int8_t nearest = -1;
  uint8_t bestDistance = 0xFF;
  for (int8_t i = 0; i < 3; i++) {
    if (!anyCallAt((uint8_t)i)) {
      continue;
    }
    int8_t delta = i - (int8_t)currentFloor;
    uint8_t distance = (uint8_t)(delta < 0 ? -delta : delta);
    if (distance < bestDistance) {
      bestDistance = distance;
      nearest = i;
    }
  }

  if (nearest < 0 || (uint8_t)nearest == currentFloor) {
    return 0;
  }
  return (uint8_t)nearest > currentFloor ? 1 : -1;
}

static uint8_t nextStopInDirection(uint8_t from, int8_t direction) {
  if (direction > 0) {
    for (uint8_t i = (uint8_t)(from + 1); i < 3; i++) {
      if (shouldStopAt(i, direction)) {
        return i;
      }
    }
  } else if (direction < 0) {
    for (int8_t i = (int8_t)from - 1; i >= 0; i--) {
      if (shouldStopAt((uint8_t)i, direction)) {
        return (uint8_t)i;
      }
    }
  }
  return from;
}

static void beginMoving() {
  travelStep = travelDirection;
  displayFloor = currentFloor;
  arrowFrame = 0;
  arrowFrameAt = millis();
  travelPhase = TRAVEL_MOVING;
  displayDirty = true;
  floorSwitchHit = -1;
  positionLost = sensedFloor() < 0;

  publishStatus();
  motorStart(travelStep);

  Serial.print("[travel] door closed, moving ");
  Serial.print(travelStep > 0 ? "up to " : "down to ");
  Serial.println(FLOOR_KEY[selectedFloor]);
  if (positionLost) {
    Serial.println("[travel] no floor switch pressed, position syncs at the next switch");
  }
}

static void beginTrip(int8_t direction) {
  travelDirection = direction;
  selectedFloor = nextStopInDirection(currentFloor, direction);
  state = STATE_TRAVELING;
  travelPhase = TRAVEL_AWAIT_DOOR;
  displayFloor = currentFloor;
  displayDirty = true;

  if (doorState == DOOR_CLOSED) {
    beginMoving();
    return;
  }

  Serial.println("[travel] request accepted, closing door before moving");
  beginDoorMotion(false);
  publishStatus();
}

static void beginHallStopWait() {
  hallStopWaiting = true;
  hallStopSince = millis();
  Serial.print("[hall] waiting ");
  Serial.print(HALL_STOP_WAIT_MS / 1000);
  Serial.print("s for 2FA at ");
  Serial.println(FLOOR_KEY[currentFloor]);
}

static bool hallStopWaitActive() {
  if (hallStopWaiting && millis() - hallStopSince >= HALL_STOP_WAIT_MS) {
    hallStopWaiting = false;
  }
  return hallStopWaiting;
}

static void serveCurrentFloor() {
  clearCallsAt(currentFloor, travelDirection);
  lastInputAt = millis();
  if (!callsInDirection(currentFloor, travelDirection)) {
    travelDirection = 0;
  }

  if (doorOpenAuthorized() || emergencyActive) {
    Serial.print("[queue] serving ");
    Serial.print(FLOOR_KEY[currentFloor]);
    Serial.println(" without moving, car is already here");
    beginDoorMotion(true);
  } else {
    Serial.print("[queue] call at ");
    Serial.print(FLOOR_KEY[currentFloor]);
    Serial.println(" reached, door needs a verified authorization");
    beginHallStopWait();
  }
  publishStatus();
}

static void startDispatch() {
  if (rideActive()) {
    return;
  }
  if (emergencyActive || state != STATE_IDLE || travelPhase != TRAVEL_NONE) {
    return;
  }
  if (doorState != DOOR_CLOSED || !anyCallPending()) {
    return;
  }
  if (!cabinTrusted() &&
      (!idleClosed || millis() - idleClosedSince < CABIN_SETTLE_MS || cabinOccupiedNow())) {
    return;
  }

  if (hallStopWaitActive() && !cabinTrusted()) {
    return;
  }

  int8_t sensed = sensedFloor();
  bool lost = sensed < 0;
  if (!lost && (uint8_t)sensed != currentFloor) {
    currentFloor = (uint8_t)sensed;
    displayFloor = currentFloor;
    displayDirty = true;
  }

  if (!lost && shouldStopAt(currentFloor, travelDirection)) {
    serveCurrentFloor();
    return;
  }

  int8_t direction = chooseDirection();
  if (direction == 0) {
    if (!lost) {
      clearCallsAt(currentFloor, 0);
      return;
    }
    direction = -1;
  }

  Serial.print("[queue] dispatching ");
  Serial.print(direction > 0 ? "up" : "down");
  Serial.print(" from ");
  Serial.println(FLOOR_KEY[currentFloor]);
  beginTrip(direction);
}

static void beginArrivalSequence() {
  motorStop();
  selectedFloor = currentFloor;
  displayFloor = currentFloor;
  travelStep = 0;
  travelPhase = TRAVEL_ARRIVAL_PAUSE;
  arrivalPhaseStartedAt = millis();
  displayDirty = true;

  Serial.print("[arrived] ");
  Serial.print(FLOOR_KEY[currentFloor]);
  Serial.println(", holding 1s before arrival chime");
  publishStatus();
}

static void finishArrival() {
  bool hallStop = callUp[currentFloor] || callDown[currentFloor];
  clearCallsAt(currentFloor, travelDirection);
  if (!callsInDirection(currentFloor, travelDirection)) {
    travelDirection = 0;
  }

  if (selectedFloorIndex >= 0 && currentFloor == (uint8_t)selectedFloorIndex) {
    sessionResult = "arrived";
  }

  travelPhase = TRAVEL_NONE;
  state = STATE_IDLE;
  lastInputAt = millis();
  displayDirty = true;

  if (doorOpenAuthorized()) {
    pendingGrantClear = true;
    beginDoorMotion(true);
  } else if (emergencyActive || emergencyRelease) {
    Serial.println("[door] emergency stop, opening without 2FA");
    beginDoorMotion(true);
  } else {
    Serial.println("[door] staying closed, 2FA not completed for this floor");
    if (hallStop) {
      beginHallStopWait();
    }
  }
  emergencyRelease = false;

  resetRide();
  publishBoarding();
  publishStatus();
}

static void denyFloor(uint8_t index) {
  deniedFloorIndex = (int8_t)index;
  deniedFloorSeq++;
  publishStatus();
}

static void rejectPendingRider() {
  riderAwaitingFloor = false;
  if (expectedRiders > 1) {
    expectedRiders--;
  }
  rideFault = "wrong_floor";
  rideFaultSeq++;
  displayDirty = true;
  startTone(CHECK_FAILED_TONE, CHECK_FAILED_TONE_STEPS, false);
  Serial.print("[ride] rider rejected, did not press the locked destination, riders now ");
  Serial.println((unsigned)expectedRiders);
  publishBoarding();
}

static void lockDestination(uint8_t index) {
  selectedFloorIndex = (int8_t)index;
  callInside[index] = true;
  for (uint8_t i = 0; i < 3; i++) {
    floorAuthorized[i] = i == index;
  }
  Serial.print("[ride] destination locked: ");
  Serial.println(FLOOR_KEY[index]);
}

static void acceptPendingRider() {
  riderAwaitingFloor = false;
  if (strcmp(rideFault, "no_floor") == 0) {
    rideFault = "none";
  }
  displayDirty = true;
  Serial.print("[ride] rider ");
  Serial.print((unsigned)expectedRiders);
  Serial.println(" confirmed the destination, scanner unlocked");
  publishBoarding();
  publishStatus();
}

static void onRideFloorButton(uint8_t index) {
  if (!floorButtonsArmed()) {
    Serial.print("[inside] held, door still opening: ");
    Serial.println(FLOOR_KEY[index]);
    return;
  }

  if (selectedFloorIndex < 0) {
    if (!floorAuthorized[index]) {
      Serial.print("[inside] ignored, floor not assigned to ");
      Serial.print(grantStaff[0] == '\0' ? "this badge" : grantStaff);
      Serial.print(": ");
      Serial.println(FLOOR_KEY[index]);
      denyFloor(index);
      return;
    }
    if (index == currentFloor) {
      Serial.print("[inside] already at ");
      Serial.println(FLOOR_KEY[index]);
      return;
    }
    lockDestination(index);
    acceptPendingRider();
    return;
  }

  if (index == (uint8_t)selectedFloorIndex) {
    if (riderAwaitingFloor) {
      acceptPendingRider();
    }
    return;
  }

  Serial.print("[inside] refused, destination is locked to ");
  Serial.print(FLOOR_KEY[selectedFloorIndex]);
  Serial.print(": ");
  Serial.println(FLOOR_KEY[index]);
  if (riderAwaitingFloor) {
    rejectPendingRider();
  }
  denyFloor(index);
}

static void onInsideFloorButton(uint8_t index) {
  if (rideActive()) {
    onRideFloorButton(index);
    return;
  }
  if (!floorAuthorized[index]) {
    Serial.print("[inside] ignored, floor not assigned to ");
    Serial.print(grantStaff[0] == '\0' ? "this badge" : grantStaff);
    Serial.print(": ");
    Serial.println(FLOOR_KEY[index]);
    denyFloor(index);
    return;
  }
  if (!floorButtonsArmed()) {
    Serial.print("[inside] held, door still opening: ");
    Serial.println(FLOOR_KEY[index]);
    return;
  }
  if (index == currentFloor && state != STATE_TRAVELING) {
    Serial.print("[inside] already at ");
    Serial.println(FLOOR_KEY[index]);
    if (state == STATE_IDLE && doorState == DOOR_CLOSED) {
      beginDoorMotion(true);
    } else if (doorState != DOOR_CLOSED) {
      armDoorHold(millis());
    }
    return;
  }

  callInside[index] = true;
  selectedFloorIndex = (int8_t)index;
  Serial.print("[inside] queued: ");
  Serial.println(FLOOR_KEY[index]);

  if (state == STATE_DOOR_OPEN) {
    int8_t direction = chooseDirection();
    if (direction != 0) {
      beginTrip(direction);
      return;
    }
  }
  publishStatus();
}

static void onHallCallButton(uint8_t slot) {
  uint8_t floor = HALL_CALL_FLOOR[slot];
  bool up = HALL_CALL_IS_UP[slot];

  if (!cabinTrusted() && cabinOccupiedNow()) {
    Serial.print("[hall] ignored, someone inside has not scanned: ");
    Serial.println(HALL_CALL_LABEL[slot]);
    return;
  }

  if (floor == currentFloor && state == STATE_IDLE && doorState == DOOR_CLOSED &&
      hallStopWaitActive()) {
    Serial.print("[hall] already here, waiting for 2FA: ");
    Serial.println(HALL_CALL_LABEL[slot]);
    return;
  }

  if (up) {
    callUp[floor] = true;
  } else {
    callDown[floor] = true;
  }
  Serial.print("[hall] queued: ");
  Serial.println(HALL_CALL_LABEL[slot]);

  if (floor == currentFloor && state != STATE_TRAVELING && doorState != DOOR_CLOSED) {
    if (up) {
      callUp[floor] = false;
    } else {
      callDown[floor] = false;
    }
    armDoorHold(millis());
    Serial.print("[hall] served immediately, door already open at ");
    Serial.println(FLOOR_KEY[floor]);
  }

  publishStatus();
}

static void onDoorButton() {
  if (state == STATE_TRAVELING) {
    Serial.println("[door] button ignored, trip in progress");
    return;
  }

  if (ridePhase == RIDE_VERIFYING || ridePhase == RIDE_COUNTING) {
    Serial.println("[ride] check interrupted at the door button, reopening");
    rideFault = "none";
    reopenForBoarding();
    return;
  }

  if (ridePhase == RIDE_BOARDING && doorState != DOOR_CLOSED && doorState != DOOR_CLOSING) {
    if (selectedFloorIndex < 0 || riderAwaitingFloor) {
      Serial.println("[ride] close refused, the last rider has not pressed a floor yet");
      rideFault = "no_floor";
      rideFaultSeq++;
      publishBoarding();
      return;
    }
    boardingHold = false;
    rideFault = "none";
    Serial.println("[ride] boarding closed by hand, door closing before the count");
    beginDoorMotion(false);
    publishBoarding();
    return;
  }

  beginDoorMotion(doorState == DOOR_CLOSED || doorState == DOOR_CLOSING);
}

static void onEmergencyButton() {
  setEmergency(!emergencyActive);
}

static const char *buttonName(uint8_t index) {
  if (index < INSIDE_FLOOR_BUTTON_COUNT) {
    return FLOOR_KEY[index];
  }
  if (index == BUTTON_DOOR_INDEX) {
    return "door";
  }
  if (index == BUTTON_EMERGENCY_INDEX) {
    return "emergency";
  }
  return HALL_CALL_LABEL[index - BUTTON_HALL_FIRST_INDEX];
}

static void onButtonPressed(uint8_t index) {
  lastInputAt = millis();

  if (emergencyActive && index != BUTTON_EMERGENCY_INDEX) {
    Serial.print("[button] locked out, emergency active: ");
    Serial.println(buttonName(index));
    return;
  }

  if (ridePhase == RIDE_VACATE && index != BUTTON_EMERGENCY_INDEX) {
    Serial.print("[button] ignored, waiting for the car to empty: ");
    Serial.println(buttonName(index));
    return;
  }

  if (index < INSIDE_FLOOR_BUTTON_COUNT) {
    onInsideFloorButton(index);
    return;
  }
  if (index == BUTTON_DOOR_INDEX) {
    onDoorButton();
    return;
  }
  if (index == BUTTON_EMERGENCY_INDEX) {
    onEmergencyButton();
    return;
  }
  onHallCallButton((uint8_t)(index - BUTTON_HALL_FIRST_INDEX));
}

static void pollButtons() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    bool levelHigh = digitalRead(PIN_BUTTON[i]) == HIGH;
    if (levelHigh != buttonLastReadHigh[i]) {
      buttonLastReadHigh[i] = levelHigh;
      buttonChangedAt[i] = now;
      continue;
    }
    if (now - buttonChangedAt[i] < DEBOUNCE_MS) {
      continue;
    }
    if (levelHigh == buttonStableHigh[i]) {
      continue;
    }
    buttonStableHigh[i] = levelHigh;
    if (!levelHigh) {
      onButtonPressed(i);
    }
  }
}

static void serviceTravel(uint32_t now) {
  if (travelPhase == TRAVEL_SETTLING) {
    if (now - settleStartedAt < MOTOR_BRAKE_MS) {
      return;
    }
    if (resumeAfterSync) {
      resumeAfterSync = false;
      int8_t direction = chooseDirection();
      if (direction != 0) {
        travelDirection = direction;
        selectedFloor = nextStopInDirection(currentFloor, direction);
        beginMoving();
        return;
      }
    }
    beginArrivalSequence();
    return;
  }

  if (travelPhase == TRAVEL_ARRIVAL_PAUSE) {
    if (now - arrivalPhaseStartedAt >= ARRIVAL_CHIME_DELAY_MS) {
      playArrivalChime();
      travelPhase = TRAVEL_ARRIVAL_CHIME;
      arrivalPhaseStartedAt = now;
    }
    return;
  }

  if (travelPhase == TRAVEL_ARRIVAL_CHIME) {
    if (now - arrivalPhaseStartedAt >= arrivalChimeMs) {
      finishArrival();
    }
    return;
  }

  if (travelPhase != TRAVEL_MOVING) {
    return;
  }

  int8_t hit = floorSwitchHit;
  floorSwitchHit = -1;

  if (hit < 0 || (!positionLost && (uint8_t)hit == currentFloor)) {
    return;
  }

  bool synced = positionLost;
  positionLost = false;

  if (synced) {
    Serial.print("[travel] position synced at ");
    Serial.println(FLOOR_KEY[hit]);
  } else if ((int8_t)hit != (int8_t)currentFloor + travelStep) {
    Serial.print("[travel] skipped a floor, the ");
    Serial.print(FLOOR_KEY[hit]);
    Serial.println(" switch closed, trusting the switch");
  }

  displayFloor = (uint8_t)hit;
  currentFloor = displayFloor;
  arrowFrame = 0;
  arrowFrameAt = now;
  displayDirty = true;

  if (synced && !emergencyActive && !emergencyRelease && anyCallPending() && !shouldStopAt(currentFloor, travelDirection) &&
      !callsInDirection(currentFloor, travelDirection)) {
    motorBrake();
    travelPhase = TRAVEL_SETTLING;
    settleStartedAt = now;
    resumeAfterSync = true;
    Serial.println("[travel] request is the other way, reversing");
    publishStatus();
    return;
  }

  bool atEnd = (travelStep > 0 && currentFloor == 2) || (travelStep < 0 && currentFloor == 0);
  if (atEnd || shouldStopAt(currentFloor, travelDirection) ||
      !callsInDirection(currentFloor, travelDirection)) {
    motorBrake();
    travelPhase = TRAVEL_SETTLING;
    settleStartedAt = now;
    selectedFloor = currentFloor;
    Serial.print("[travel] reached ");
    Serial.print(FLOOR_KEY[displayFloor]);
    Serial.println(", switch closed, braking");
  } else {
    selectedFloor = nextStopInDirection(currentFloor, travelDirection);
    Serial.print("[travel] passing ");
    Serial.println(FLOOR_KEY[displayFloor]);
  }

  publishStatus();
}

static void serviceRide(uint32_t now) {
  if (ridePhase == RIDE_BOARDING) {
    if (!boardingHold || now - holdStartedAt < DOOR_HOLD_CAP_MS) {
      return;
    }
    if (selectedFloorIndex < 0) {
      Serial.println("[ride] hold cap reached with no floor selected, cancelling");
      cancelRide("cancelled");
      return;
    }
    if (riderAwaitingFloor) {
      rejectPendingRider();
    }
    Serial.println("[ride] hold cap reached, closing the door and counting");
    boardingHold = false;
    rideFault = "hold_expired";
    rideFaultSeq++;
    beginDoorMotion(false);
    publishBoarding();
    return;
  }

  if (ridePhase == RIDE_VERIFYING && now - faceCheckStartedAt >= FACE_CHECK_WAIT_MS) {
    Serial.println("[ride] face verification timed out");
    failFaceCheck();
    return;
  }

  if (ridePhase == RIDE_COUNTING && now - countRequestedAt >= OCCUPANCY_WAIT_MS) {
    failOccupancy(countReported ? "mismatch" : "offline");
  }
}

static void trackIdleClosed(uint32_t now) {
  bool secured = state == STATE_IDLE && travelPhase == TRAVEL_NONE &&
                 doorState == DOOR_CLOSED && !emergencyActive &&
                 ridePhase != RIDE_VACATE && !cabinTrusted();
  if (secured && !idleClosed) {
    idleClosedSince = now;
  }
  idleClosed = secured;
}

static bool unscannedRiderConfirmed() {
  return idleClosed && cabinOccupiedNow() &&
         (int32_t)(cabinReportedAt - idleClosedSince) >= (int32_t)CABIN_CONFIRM_MS;
}

static void beginVacate() {
  resetRide();
  clearGrant();
  clearAllCalls();
  travelDirection = 0;
  selectedFloorIndex = -1;
  ridePhase = RIDE_VACATE;
  vacateEmptying = false;
  idleClosed = false;
  lastInputAt = millis();
  displayDirty = true;
  Serial.println("[vacate] someone inside has not scanned, opening the door");
  beginDoorMotion(true);
  publishBoarding();
  publishStatus();
}

static void serviceVacate(uint32_t now) {
  if (!cabinReportFresh() || cabinOccupied) {
    vacateEmptying = false;
    return;
  }
  if (!vacateEmptying) {
    vacateEmptying = true;
    vacateEmptySince = now;
    return;
  }
  if (now - vacateEmptySince < VACATE_CLEAR_MS) {
    return;
  }
  Serial.println("[vacate] car is empty, closing the door");
  resetRide();
  lastInputAt = now;
  displayDirty = true;
  beginDoorMotion(false);
  publishBoarding();
  publishStatus();
}

static void serviceStateMachine() {
  uint32_t now = millis();

  trackIdleClosed(now);

  if (ridePhase == RIDE_VACATE) {
    serviceVacate(now);
    return;
  }

  if (unscannedRiderConfirmed()) {
    beginVacate();
    return;
  }

  if (rideActive()) {
    serviceRide(now);
    return;
  }

  if (state == STATE_DOOR_OPEN && now - grantOpenedAt >= DOOR_BOARDING_HOLD_MS) {
    sessionResult = "timeout";
    enterIdle();
    Serial.print("[timeout] no floor selected in ");
    Serial.print(DOOR_BOARDING_HOLD_MS / 1000);
    Serial.println("s, authorization cleared");
    publishStatus();
    return;
  }

  if (state == STATE_TRAVELING) {
    serviceTravel(now);
    return;
  }

  startDispatch();
}

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *server) override {
    if (bleClientCount < 0xFF) {
      bleClientCount++;
    }
    clientConnected = true;
    Serial.print("[ble] scanner connected, clients now ");
    Serial.println((unsigned)bleClientCount);
    BLEDevice::startAdvertising();
  }

  void onDisconnect(BLEServer *server) override {
    if (bleClientCount > 0) {
      bleClientCount--;
    }
    clientConnected = bleClientCount > 0;
    Serial.print("[ble] scanner disconnected, clients now ");
    Serial.println((unsigned)bleClientCount);
    BLEDevice::startAdvertising();
  }
};

class StatusCallbacks : public BLECharacteristicCallbacks {
  void onRead(BLECharacteristic *characteristic) override {
    String json = statusPayload();
    characteristic->setValue((uint8_t *)json.c_str(), json.length());
  }
};

class BoardingCallbacks : public BLECharacteristicCallbacks {
  void onRead(BLECharacteristic *characteristic) override {
    String json = boardingJson();
    characteristic->setValue((uint8_t *)json.c_str(), json.length());
  }
};

class CommandCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *characteristic) override {
    String value = characteristic->getValue().c_str();
    if (value.length() == 0) {
      return;
    }

    uint8_t head = commandHead;
    uint8_t next = (uint8_t)((head + 1) % COMMAND_SLOTS);
    if (next == commandTail) {
      commandDropped = commandDropped + 1;
      return;
    }

    CommandRecord &slot = commandQueue[head];
    slot.oversize = value.length() >= sizeof(slot.body) ? (uint16_t)value.length() : 0;
    strncpy(slot.body, value.c_str(), sizeof(slot.body) - 1);
    slot.body[sizeof(slot.body) - 1] = '\0';
    commandWrites = commandWrites + 1;

    __sync_synchronize();
    commandHead = next;
  }
};

void setup() {
  pinMode(PIN_SERVO_LEFT, OUTPUT);
  digitalWrite(PIN_SERVO_LEFT, LOW);
  pinMode(PIN_SERVO_RIGHT, OUTPUT);
  digitalWrite(PIN_SERVO_RIGHT, LOW);

  Serial.begin(115200);
  delay(200);

  for (uint8_t i = 0; i < ACK_SLOTS; i++) {
    ackLog[i].id[0] = '\0';
    ackLog[i].ok = false;
    ackLog[i].error = "none";
  }

  for (uint8_t i = 0; i < BUTTON_COUNT; i++) {
    pinMode(PIN_BUTTON[i], INPUT_PULLUP);
    buttonStableHigh[i] = digitalRead(PIN_BUTTON[i]) == HIGH;
    buttonLastReadHigh[i] = buttonStableHigh[i];
    buttonChangedAt[i] = millis();
  }

  pinMode(PIN_MOTOR_IN1, OUTPUT);
  pinMode(PIN_MOTOR_IN2, OUTPUT);
  digitalWrite(PIN_MOTOR_IN1, LOW);
  digitalWrite(PIN_MOTOR_IN2, LOW);

  ledcConfigure(PIN_MOTOR_ENA, MOTOR_PWM_FREQ, MOTOR_PWM_BITS, MOTOR_PWM_CHANNEL);
  motorStop();

  ledcConfigure(PIN_BUZZER, BUZZER_PWM_FREQ, BUZZER_PWM_BITS, BUZZER_PWM_CHANNEL);
  stopTone();
  arrivalChimeMs = patternDurationMs(ARRIVAL_CHIME, ARRIVAL_CHIME_STEPS);

  doorState = DOOR_CLOSED;

  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL, OLED_I2C_HZ);
  displayReady = startDisplay();
  if (!displayReady) {
    Serial.println("[oled] continuing without display");
  }

  currentFloor = LOBBY_FLOOR;
  initFloorSwitches();
  if (!SERVO_TRIM_MODE) {
    homeToLobby();
  }
  selectedFloor = currentFloor;
  enterIdle();

  lastInputAt = millis() - IDLE_ANIMATION_MS;
  Serial.print("[boot] idle at ");
  Serial.print(FLOOR_KEY[currentFloor]);
  Serial.println(", door closed, idle animation showing");

  if (SERVO_TRIM_MODE) {
    armServos();
    Serial.println("[servo] TRIM MODE: holding the closed angle, lift disabled.");
    Serial.println("[servo] Pull each horn off its spline and re-seat it pointing");
    Serial.println("[servo] the way you want the doors to look when shut, then set");
    Serial.println("[servo] SERVO_TRIM_MODE back to false and reflash.");
    for (;;) {
      delay(1000);
    }
  }

  BLEDevice::init(BLE_NAME);
  BLEDevice::setMTU(247);

  BLEServer *server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  BLEService *service = server->createService(SERVICE_UUID);

  statusChar = service->createCharacteristic(
    STATUS_CHAR_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  statusChar->addDescriptor(new BLE2902());
  statusChar->setCallbacks(new StatusCallbacks());

  BLECharacteristic *commandChar = service->createCharacteristic(
    COMMAND_CHAR_UUID,
    BLECharacteristic::PROPERTY_WRITE);
  commandChar->setCallbacks(new CommandCallbacks());

  boardingChar = service->createCharacteristic(
    BOARDING_CHAR_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY);
  boardingChar->addDescriptor(new BLE2902());
  boardingChar->setCallbacks(new BoardingCallbacks());

  service->start();

  BLEAdvertising *advertising = BLEDevice::getAdvertising();
  advertising->addServiceUUID(SERVICE_UUID);
  advertising->setScanResponse(true);
  BLEDevice::startAdvertising();

  publishStatus();
  publishBoarding();
  Serial.print("[ble] advertising as \"");
  Serial.print(BLE_NAME);
  Serial.print("\", firmware build ");
  Serial.print(FIRMWARE_BUILD);
  Serial.println(", terminal can now pair");
}

void loop() {
  loopTicks++;
  while (commandTail != commandHead) {
    __sync_synchronize();
    uint8_t tail = commandTail;
    CommandRecord &slot = commandQueue[tail];
    oversizeWriteLen = slot.oversize;
    processCommand(String(slot.body));
    commandTail = (uint8_t)((tail + 1) % COMMAND_SLOTS);
  }

  if (commandDropped != reportedDrops) {
    reportedDrops = commandDropped;
    Serial.print("[command] queue full, dropped ");
    Serial.print((unsigned long)reportedDrops);
    Serial.println(" write(s) total, sender will time out and retry");
  }
  pollButtons();
  pollFloorSwitches();
  serviceDoor();
  serviceStateMachine();
  serviceMotor();
  serviceBuzzer();
  serviceDisplay();
  delay(5);
}
