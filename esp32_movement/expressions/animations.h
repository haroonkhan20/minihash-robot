/*
 * animations.h — Minihash OLED Animations
 * Boot sequence, eye blink, speaking mouth, searching scan
 */

#ifndef ANIMATIONS_H
#define ANIMATIONS_H

#include <Adafruit_SSD1306.h>
#include "face_engine.h"

// ══════════════════════════════════════════════════════════
//  BOOT ANIMATION
// ══════════════════════════════════════════════════════════
void runBootAnimation(Adafruit_SSD1306 &d) {
  // Expanding circle wipe
  for (int r = 2; r <= 35; r += 3) {
    d.clearDisplay();
    d.drawCircle(64, 32, r, WHITE);
    d.display();
    delay(25);
  }

  // Fill and show name
  d.clearDisplay();
  d.fillRoundRect(8, 12, 112, 40, 6, WHITE);
  d.setTextColor(BLACK);
  d.setTextSize(2);
  d.setCursor(18, 18);
  d.print("MINIHASH");
  d.setTextSize(1);
  d.setCursor(30, 36);
  d.print("Booting...");
  d.display();
  delay(1000);

  // Loading bar
  d.clearDisplay();
  d.setTextColor(WHITE);
  d.setTextSize(1);
  d.setCursor(22, 10);
  d.print("MINIHASH v2.0");
  d.drawRect(10, 38, 108, 14, WHITE);
  for (int i = 0; i <= 104; i += 4) {
    d.fillRect(12, 40, i, 10, WHITE);
    d.display();
    delay(25);
  }
  delay(400);

  // Happy face reveal
  drawFace(d, 'H');
  delay(600);
}

// ══════════════════════════════════════════════════════════
//  EYE BLINK  (closes then reopens current face)
// ══════════════════════════════════════════════════════════
void runBlink(Adafruit_SSD1306 &d, char currentFace) {
  // Half-closed
  d.clearDisplay();
  // Draw thin horizontal line where eyes are
  d.drawLine(EL_X - EYE_R, EYE_Y + 2, EL_X + EYE_R, EYE_Y + 2, WHITE);
  d.drawLine(ER_X - EYE_R, EYE_Y + 2, ER_X + EYE_R, EYE_Y + 2, WHITE);
  if (currentFace == 'H') drawSmile(d);
  else drawFlatMouth(d);
  d.display();
  delay(60);

  // Fully closed
  d.clearDisplay();
  d.drawLine(EL_X - EYE_R, EYE_Y, EL_X + EYE_R, EYE_Y, WHITE);
  d.drawLine(ER_X - EYE_R, EYE_Y, ER_X + EYE_R, EYE_Y, WHITE);
  if (currentFace == 'H') drawSmile(d);
  else drawFlatMouth(d);
  d.display();
  delay(90);

  // Reopen
  drawFace(d, currentFace);
}

// ══════════════════════════════════════════════════════════
//  SPEAKING ANIMATION  — animated open/close mouth
//  Call while RPi TTS is speaking
// ══════════════════════════════════════════════════════════
void runSpeakingAnimation(Adafruit_SSD1306 &d, int cycles = 8) {
  int mHeights[] = {3, 7, 11, 14, 10, 7, 4, 9, 13, 8, 4, 2};
  int n = sizeof(mHeights) / sizeof(mHeights[0]);
  for (int c = 0; c < cycles; c++) {
    for (int i = 0; i < n; i++) {
      d.clearDisplay();
      drawHappyEye(d, EL_X, EYE_Y);
      drawHappyEye(d, ER_X, EYE_Y);
      int mh = mHeights[i];
      d.fillRoundRect(50, SMILE_Y - mh/2, 28, mh, 4, WHITE);
      d.display();
      delay(70);
    }
  }
  drawFace(d, 'H');
}

// ══════════════════════════════════════════════════════════
//  LISTENING PULSE  — waves pulse on sides
// ══════════════════════════════════════════════════════════
void runListeningPulse(Adafruit_SSD1306 &d, int pulses = 4) {
  for (int p = 0; p < pulses; p++) {
    drawFace(d, 'L');
    delay(350);
    d.clearDisplay();
    drawNeutralEye(d, EL_X, EYE_Y);
    drawNeutralEye(d, ER_X, EYE_Y);
    drawOpenMouth(d, 4);
    d.display();
    delay(200);
  }
  drawFace(d, 'L');
}

// ══════════════════════════════════════════════════════════
//  EYE SCAN  — pupils scan left-right (searching)
// ══════════════════════════════════════════════════════════
void runEyeScan(Adafruit_SSD1306 &d) {
  int offsets[] = {-7, -4, 0, 4, 7, 4, 0, -4, -7};
  for (int i = 0; i < 9; i++) {
    d.clearDisplay();
    // Eyes with offset pupils
    d.drawCircle(EL_X, EYE_Y, EYE_R, WHITE);
    d.fillCircle(EL_X + offsets[i], EYE_Y, 5, WHITE);
    d.fillCircle(EL_X + offsets[i], EYE_Y, 2, BLACK);
    d.drawCircle(ER_X, EYE_Y, EYE_R, WHITE);
    d.fillCircle(ER_X + offsets[i], EYE_Y, 5, WHITE);
    d.fillCircle(ER_X + offsets[i], EYE_Y, 2, BLACK);
    d.setTextSize(1);
    d.setTextColor(WHITE);
    d.setCursor(22, SMILE_Y - 3);
    d.print("Searching...");
    d.display();
    delay(110);
  }
}

#endif // ANIMATIONS_H
