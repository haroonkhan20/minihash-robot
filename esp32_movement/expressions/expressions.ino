/*
 * ============================================================
 *  Minihash Humanoid Robot — OLED Expression Controller
 *  Board  : Arduino Uno / Nano / Mega
 *  Display: SSD1306 128×64 OLED (I2C)
 *           SDA → A4 (Uno/Nano) or pin 20 (Mega)
 *           SCL → A5 (Uno/Nano) or pin 21 (Mega)
 *
 *  Libraries (Arduino Library Manager):
 *    • Adafruit SSD1306
 *    • Adafruit GFX Library
 *
 *  ⚠️  All 4 files MUST be in the same folder:
 *    oled_expressions/
 *    ├── expressions.ino   ← open this in Arduino IDE
 *    ├── face_engine.h     ← draws curved-arc eyes (matches real robot)
 *    ├── animations.h      ← boot sequence, blink, speaking
 *    └── serial_handler.h  ← parses commands from RPi
 *
 *  Commands received from RPi over Serial (9600 baud):
 *    H=Happy   S=Sad    A=Angry   T=Thinking
 *    R=Surprised  N=Neutral  L=Listening  K=Speaking
 *    W=Searching  B=Boot     I=Blink once
 * ============================================================
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "face_engine.h"
#include "animations.h"
#include "serial_handler.h"

// ── Display ────────────────────────────────────────────────
#define SCREEN_W   128
#define SCREEN_H    64
#define OLED_ADDR  0x3C   // Try 0x3D if blank
Adafruit_SSD1306 display(SCREEN_W, SCREEN_H, &Wire, -1);

// ── State ──────────────────────────────────────────────────
char currentFace = 'N';
unsigned long lastBlink = 0;
const unsigned long BLINK_EVERY = 3500; // ms

// ══════════════════════════════════════════════════════════
void setup() {
  Serial.begin(9600);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    pinMode(LED_BUILTIN, OUTPUT);
    while (true) {
      digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
      delay(200);
    }
  }

  display.setTextColor(WHITE);
  display.clearDisplay();
  display.display();
  delay(100);

  runBootAnimation(display);     // Boot sequence on startup
  drawFace(display, 'N');        // Default: neutral face
  lastBlink = millis();
}

void loop() {
  // Check for incoming command from RPi
  if (Serial.available()) {
    char cmd = readCommand();    // from serial_handler.h
    if (cmd != 0) {
      currentFace = cmd;
      if (cmd == 'K') {
        runSpeakingAnimation(display);   // animated mouth
      } else if (cmd == 'B') {
        runBootAnimation(display);
      } else if (cmd == 'I') {
        runBlink(display, currentFace);
      } else {
        drawFace(display, cmd);
      }
      lastBlink = millis();
    }
  }

  // Auto-blink during idle neutral/happy states
  if (millis() - lastBlink >= BLINK_EVERY) {
    if (currentFace == 'N' || currentFace == 'H') {
      runBlink(display, currentFace);
    }
    lastBlink = millis();
  }
}
