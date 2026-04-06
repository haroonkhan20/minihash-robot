/*
 * ============================================================
 *  Minihash Humanoid Robot — ESP32 Movement Controller
 *  Exactly 7 servos as built (observed from physical robot):
 *
 *  SERVO MAP (based on robot structure in image):
 *  ─────────────────────────────────────────────────────────
 *  S1  → Left  Shoulder  (GPIO 13) — swings arm forward/back
 *  S2  → Right Shoulder  (GPIO 12) — swings arm forward/back
 *  S3  → Left  Hip       (GPIO 14) — swings leg forward/back
 *  S4  → Right Hip       (GPIO 27) — swings leg forward/back
 *  S5  → Left  Knee      (GPIO 26) — bends knee (lifts foot)
 *  S6  → Right Knee      (GPIO 25) — bends knee (lifts foot)
 *  S7  → Head  Pan       (GPIO 33) — rotates head left/right
 *
 *  NEUTRAL POSITIONS (robot standing straight):
 *    Shoulders : 90°  (arms hanging down)
 *    Hips      : 90°  (legs straight below torso)
 *    Knees     : 90°  (legs straight)
 *    Head      : 90°  (facing forward)
 *
 *  ROTATION DIRECTIONS (facing the robot):
 *    Left  Shoulder forward  = increase angle (>90)
 *    Right Shoulder forward  = decrease angle (<90)
 *    Left  Hip forward       = increase angle (>90)
 *    Right Hip forward       = decrease angle (<90)
 *    Left  Knee bend         = increase angle (>90)
 *    Right Knee bend         = decrease angle (<90)
 *    Head left               = decrease angle (<90)
 *    Head right              = increase angle (>90)
 *
 *  POWER:
 *    7× SG90 servos — use separate 5V supply (LM2596 buck)
 *    Share GND with ESP32. Max ~1.4A total at stall.
 *
 *  LIBRARY: ESP32Servo v1.2.1 (Arduino Library Manager)
 *  BOARD   : ESP32 Dev Module
 *  BAUD    : 9600 (matches RPi serial)
 * ============================================================
 */

#include <ESP32Servo.h>

// ── Servo objects ──────────────────────────────────────────
Servo lShoulder, rShoulder;
Servo lHip,      rHip;
Servo lKnee,     rKnee;
Servo headPan;

// ── GPIO pins ──────────────────────────────────────────────
#define PIN_L_SHOULDER  13
#define PIN_R_SHOULDER  12
#define PIN_L_HIP       14
#define PIN_R_HIP       27
#define PIN_L_KNEE      26
#define PIN_R_KNEE      25
#define PIN_HEAD_PAN    33

// ── Neutral angles ─────────────────────────────────────────
#define NEU_L_SHOULDER  90
#define NEU_R_SHOULDER  90
#define NEU_L_HIP       90
#define NEU_R_HIP       90
#define NEU_L_KNEE      90
#define NEU_R_KNEE      90
#define NEU_HEAD        90

// ── Motion smoothness ──────────────────────────────────────
#define STEP_MS    12    // ms per degree (lower = faster)
#define PAUSE_MS  120    // pause between phases

// ══════════════════════════════════════════════════════════
//  SMOOTH MOVER  — steps a single servo to target angle
// ══════════════════════════════════════════════════════════
void moveServo(Servo &s, int target, int stepMs = STEP_MS) {
  int cur = s.read();
  if (cur == target) return;
  int dir = (target > cur) ? 1 : -1;
  while (cur != target) {
    cur += dir;
    s.write(cur);
    delay(stepMs);
  }
}

// ══════════════════════════════════════════════════════════
//  PARALLEL MOVER — moves all 7 servos simultaneously
//  Pass -1 to leave a servo unchanged
// ══════════════════════════════════════════════════════════
void moveAll(int ls, int rs, int lh, int rh,
             int lk, int rk, int hp,
             int stepMs = STEP_MS) {

  int targets[7] = {ls, rs, lh, rh, lk, rk, hp};
  Servo* servos[7] = {&lShoulder, &rShoulder,
                      &lHip,      &rHip,
                      &lKnee,     &rKnee,
                      &headPan};

  // Replace -1 with current position (no movement)
  for (int i = 0; i < 7; i++) {
    if (targets[i] == -1) targets[i] = servos[i]->read();
  }

  bool done = false;
  while (!done) {
    done = true;
    for (int i = 0; i < 7; i++) {
      int cur = servos[i]->read();
      if (cur != targets[i]) {
        done = false;
        servos[i]->write(cur + ((targets[i] > cur) ? 1 : -1));
      }
    }
    delay(stepMs);
  }
}

// ══════════════════════════════════════════════════════════
//  STAND NEUTRAL
// ══════════════════════════════════════════════════════════
void standNeutral() {
  moveAll(NEU_L_SHOULDER, NEU_R_SHOULDER,
          NEU_L_HIP,      NEU_R_HIP,
          NEU_L_KNEE,     NEU_R_KNEE,
          NEU_HEAD);
}

// ══════════════════════════════════════════════════════════
//  WALK FORWARD
//  Pattern: shift weight → lift leg → swing leg → plant
//  With only hip + knee servos (no ankle), we use:
//    - Hip swing  : ±25° from neutral to step forward
//    - Knee bend  : +30° to lift foot clear of ground
// ══════════════════════════════════════════════════════════
void walkStep_RightFoot() {
  // 1. Shift weight to left — tilt torso left by driving both hips
  moveAll(-1,-1, 80,100, -1,-1, -1, STEP_MS);
  delay(PAUSE_MS);
  // 2. Lift right knee
  moveAll(-1,-1, -1,-1, -1,60, -1, STEP_MS);
  delay(80);
  // 3. Swing right hip forward
  moveAll(-1,-1, -1,65, -1,-1, -1, STEP_MS);
  delay(PAUSE_MS);
  // 4. Plant right foot (straighten knee)
  moveAll(-1,-1, -1,-1, -1,90, -1, STEP_MS);
  delay(80);
  // 5. Shift weight back to centre
  moveAll(-1,-1, 90,90, -1,-1, -1, STEP_MS);
  delay(PAUSE_MS);
}

void walkStep_LeftFoot() {
  // 1. Shift weight to right
  moveAll(-1,-1, 100,80, -1,-1, -1, STEP_MS);
  delay(PAUSE_MS);
  // 2. Lift left knee
  moveAll(-1,-1, -1,-1, 60,-1, -1, STEP_MS);
  delay(80);
  // 3. Swing left hip forward
  moveAll(-1,-1, 115,-1, -1,-1, -1, STEP_MS);
  delay(PAUSE_MS);
  // 4. Plant left foot
  moveAll(-1,-1, -1,-1, 90,-1, -1, STEP_MS);
  delay(80);
  // 5. Centre
  moveAll(-1,-1, 90,90, -1,-1, -1, STEP_MS);
  delay(PAUSE_MS);
}

void walkForward(int steps = 4) {
  for (int i = 0; i < steps / 2; i++) {
    walkStep_RightFoot();
    walkStep_LeftFoot();
  }
  standNeutral();
}

// ══════════════════════════════════════════════════════════
//  TURN LEFT / RIGHT  (pivot on one foot)
// ══════════════════════════════════════════════════════════
void turnLeft() {
  // Lift right foot, swing right hip out, plant
  moveAll(-1,-1, -1,-1, -1,70, -1, STEP_MS); delay(80);
  moveAll(-1,-1, 90,110, -1,-1, 70, STEP_MS); delay(200);
  moveAll(-1,-1, -1,-1, -1,90, -1, STEP_MS); delay(80);
  standNeutral();
}

void turnRight() {
  moveAll(-1,-1, -1,-1, 70,-1, -1, STEP_MS); delay(80);
  moveAll(-1,-1, 110,90, -1,-1, 110, STEP_MS); delay(200);
  moveAll(-1,-1, -1,-1, 90,-1, -1, STEP_MS); delay(80);
  standNeutral();
}

// ══════════════════════════════════════════════════════════
//  WAVE  (shoulder swing, no elbow servo)
// ══════════════════════════════════════════════════════════
void waveRight() {
  moveServo(rShoulder, 50, 8);
  for (int i = 0; i < 4; i++) {
    moveServo(rShoulder, 40, 6);
    moveServo(rShoulder, 60, 6);
  }
  moveServo(rShoulder, NEU_R_SHOULDER, 8);
}

void waveLeft() {
  moveServo(lShoulder, 130, 8);
  for (int i = 0; i < 4; i++) {
    moveServo(lShoulder, 120, 6);
    moveServo(lShoulder, 140, 6);
  }
  moveServo(lShoulder, NEU_L_SHOULDER, 8);
}

// ══════════════════════════════════════════════════════════
//  NOD HEAD
// ══════════════════════════════════════════════════════════
void nodHead() {
  // No tilt servo — simulate with brief pan sweep
  moveServo(headPan, 80, 8);
  delay(150);
  moveServo(headPan, 100, 8);
  delay(150);
  moveServo(headPan, NEU_HEAD, 8);
}

// ══════════════════════════════════════════════════════════
//  SHAKE HEAD
// ══════════════════════════════════════════════════════════
void shakeHead() {
  moveServo(headPan, 65, 8);
  delay(150);
  moveServo(headPan, 115, 8);
  delay(150);
  moveServo(headPan, 65, 8);
  delay(150);
  moveServo(headPan, NEU_HEAD, 8);
}

// ══════════════════════════════════════════════════════════
//  BOW GREETING
// ══════════════════════════════════════════════════════════
void bow() {
  // Lean forward: both hips forward, both knees bend slightly
  moveAll(110, 70, 110, 70, 100, 80, NEU_HEAD, STEP_MS);
  delay(600);
  standNeutral();
}

// ══════════════════════════════════════════════════════════
//  DANCE ROUTINE
// ══════════════════════════════════════════════════════════
void dance() {
  for (int rep = 0; rep < 3; rep++) {
    // Sway left + right arm up
    moveAll(130, 90, 100, 80, 90, 90,  70, 15);
    delay(200);
    // Sway right + left arm up
    moveAll(90, 50, 80, 100, 90, 90, 110, 15);
    delay(200);
  }
  // Knees bounce
  for (int rep = 0; rep < 4; rep++) {
    moveAll(90,90, 90,90, 110,70, 90, 10);
    delay(150);
    moveAll(90,90, 90,90, 90,90,  90, 10);
    delay(150);
  }
  standNeutral();
}

// ══════════════════════════════════════════════════════════
//  ATTENTION POSE  (arms slightly out, head forward)
// ══════════════════════════════════════════════════════════
void attentionPose() {
  moveAll(75, 105, 90, 90, 90, 90, 90, STEP_MS);
}

// ══════════════════════════════════════════════════════════
//  SERIAL COMMAND HANDLER
//  Commands sent from RPi brain over Serial (9600 baud):
//  F=walk  L=left  R=right  W=wave  N=nod  S=shake
//  D=dance B=bow   A=attention  0=neutral
// ══════════════════════════════════════════════════════════
void handleCmd(char cmd) {
  switch (cmd) {
    case 'F': case 'f': walkForward(4);   break;
    case 'L': case 'l': turnLeft();       break;
    case 'R': case 'r': turnRight();      break;
    case 'W': case 'w': waveRight();      break;
    case 'V': case 'v': waveLeft();       break;
    case 'N': case 'n': nodHead();        break;
    case 'S': case 's': shakeHead();      break;
    case 'D': case 'd': dance();          break;
    case 'B': case 'b': bow();            break;
    case 'A': case 'a': attentionPose();  break;
    case '0':           standNeutral();   break;
    default: break;
  }
}

// ══════════════════════════════════════════════════════════
//  SETUP
// ══════════════════════════════════════════════════════════
void setup() {
  Serial.begin(9600);

  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);

  auto attachServo = [](Servo &s, int pin) {
    s.setPeriodHertz(50);
    s.attach(pin, 500, 2400);
  };

  attachServo(lShoulder, PIN_L_SHOULDER);
  attachServo(rShoulder, PIN_R_SHOULDER);
  attachServo(lHip,      PIN_L_HIP);
  attachServo(rHip,      PIN_R_HIP);
  attachServo(lKnee,     PIN_L_KNEE);
  attachServo(rKnee,     PIN_R_KNEE);
  attachServo(headPan,   PIN_HEAD_PAN);

  delay(300);
  standNeutral();
  Serial.println("Minihash ESP32 ready. 7-servo mode.");
}

// ══════════════════════════════════════════════════════════
//  LOOP
// ══════════════════════════════════════════════════════════
void loop() {
  if (Serial.available()) {
    char cmd = Serial.read();
    handleCmd(cmd);
  }
}
