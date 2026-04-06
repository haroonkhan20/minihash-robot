/*
 * face_engine.h — Minihash OLED Face Drawing Engine
 *
 * Eyes are drawn as curved arcs (matching the actual robot display in photo):
 *   Happy/Neutral: upward-curved arc eye (like a "^" shape) — NOT filled rect
 *   Sad          : downward-curved arc
 *   Angry        : flat line + angled eyebrow
 *   Surprised    : full circle
 *   Thinking     : one arc squinted, one normal
 *
 * The robot's OLED shows arc-style eyes with a curved smile — this engine
 * reproduces that exact aesthetic using drawArc via Adafruit GFX polyline.
 */

#ifndef FACE_ENGINE_H
#define FACE_ENGINE_H

#include <Adafruit_SSD1306.h>
#include <math.h>

// ── Layout constants ───────────────────────────────────────
#define EL_X   38      // Left eye centre X
#define ER_X   90      // Right eye centre X
#define EYE_Y  26      // Eye centre Y
#define EYE_R  13      // Eye arc radius
#define SMILE_Y 50     // Smile Y base

// ══════════════════════════════════════════════════════════
//  ARC HELPER  — draws a circular arc from startDeg to endDeg
//  cx,cy = centre | r = radius | thickness = line weight
// ══════════════════════════════════════════════════════════
void drawArcLine(Adafruit_SSD1306 &d, int cx, int cy, int r,
                 float startDeg, float endDeg, int thickness = 2) {
  float step = 4.0;   // degrees per point
  for (float a = startDeg; a <= endDeg; a += step) {
    float rad = a * PI / 180.0;
    int x = cx + (int)(r * cos(rad));
    int y = cy + (int)(r * sin(rad));
    for (int t = 0; t < thickness; t++) {
      d.drawPixel(x, y + t, WHITE);
    }
  }
}

// ── Draw a single "happy arc" eye (upward curve like robot's display)
void drawHappyEye(Adafruit_SSD1306 &d, int cx, int cy) {
  // Arc from 200° to 340° = bottom-up curved arc (^ shape)
  drawArcLine(d, cx, cy, EYE_R, 200, 340, 2);
}

// ── Draw a "sad arc" eye (downward curve)
void drawSadEye(Adafruit_SSD1306 &d, int cx, int cy) {
  drawArcLine(d, cx, cy - 5, EYE_R, 20, 160, 2);
}

// ── Draw a "neutral" eye (full circle, filled)
void drawNeutralEye(Adafruit_SSD1306 &d, int cx, int cy) {
  d.drawCircle(cx, cy, EYE_R, WHITE);
  d.fillCircle(cx, cy, 5, WHITE);    // pupil
}

// ── Draw angry eye (filled rect with angled line above)
void drawAngryEye(Adafruit_SSD1306 &d, int cx, int cy, bool isLeft) {
  d.fillRoundRect(cx - 12, cy - 7, 24, 14, 3, WHITE);
  d.fillCircle(cx, cy, 4, BLACK);   // pupil cutout
  // Eyebrow
  if (isLeft) {
    d.drawLine(cx - 12, cy - 12, cx + 10, cy - 9, WHITE);
  } else {
    d.drawLine(cx - 10, cy - 9, cx + 12, cy - 12, WHITE);
  }
}

// ── Draw surprised eye (large open circle)
void drawSurprisedEye(Adafruit_SSD1306 &d, int cx, int cy) {
  d.drawCircle(cx, cy, EYE_R + 2, WHITE);
  d.fillCircle(cx, cy, 6, WHITE);
  d.fillCircle(cx, cy, 3, BLACK);  // pupil
  // Raised brow
  d.drawLine(cx - 10, cy - 20, cx + 10, cy - 20, WHITE);
}

// ── Smile arc (matches robot's curved smile on display)
void drawSmile(Adafruit_SSD1306 &d) {
  // Arc from 10° to 170° (upward smile)
  drawArcLine(d, 64, SMILE_Y - 8, 18, 10, 170, 2);
}

// ── Frown arc
void drawFrown(Adafruit_SSD1306 &d) {
  drawArcLine(d, 64, SMILE_Y + 4, 18, 190, 350, 2);
}

// ── Neutral flat mouth
void drawFlatMouth(Adafruit_SSD1306 &d) {
  d.drawLine(50, SMILE_Y, 78, SMILE_Y, WHITE);
  d.drawLine(50, SMILE_Y + 1, 78, SMILE_Y + 1, WHITE);
}

// ── Open mouth (speaking/surprised)
void drawOpenMouth(Adafruit_SSD1306 &d, int h = 8) {
  d.drawRoundRect(50, SMILE_Y - h/2, 28, h, 4, WHITE);
}

// ══════════════════════════════════════════════════════════
//  MASTER FACE DRAW FUNCTION
// ══════════════════════════════════════════════════════════
void drawFace(Adafruit_SSD1306 &d, char expression) {
  d.clearDisplay();

  switch (expression) {

    // ── HAPPY  (matches actual robot display: arc eyes + smile)
    case 'H': case 'h':
      drawHappyEye(d, EL_X, EYE_Y);
      drawHappyEye(d, ER_X, EYE_Y);
      drawSmile(d);
      break;

    // ── NEUTRAL
    case 'N': case 'n':
      drawNeutralEye(d, EL_X, EYE_Y);
      drawNeutralEye(d, ER_X, EYE_Y);
      drawFlatMouth(d);
      break;

    // ── SAD
    case 'S': case 's':
      drawSadEye(d, EL_X, EYE_Y);
      drawSadEye(d, ER_X, EYE_Y);
      // Inner brows
      d.drawLine(EL_X - 8, EYE_Y - 14, EL_X + 6, EYE_Y - 9, WHITE);
      d.drawLine(ER_X - 6, EYE_Y - 9,  ER_X + 8, EYE_Y - 14, WHITE);
      drawFrown(d);
      break;

    // ── ANGRY
    case 'A': case 'a':
      drawAngryEye(d, EL_X, EYE_Y, true);
      drawAngryEye(d, ER_X, EYE_Y, false);
      // Tight angry mouth
      d.drawLine(50, SMILE_Y, 78, SMILE_Y, WHITE);
      d.drawLine(44, SMILE_Y+4, 50, SMILE_Y, WHITE);
      d.drawLine(78, SMILE_Y, 84, SMILE_Y+4, WHITE);
      break;

    // ── SURPRISED
    case 'R': case 'r':
      drawSurprisedEye(d, EL_X, EYE_Y);
      drawSurprisedEye(d, ER_X, EYE_Y);
      drawOpenMouth(d, 12);
      break;

    // ── THINKING  (one eye squinted)
    case 'T': case 't':
      // Left eye squinted (small arc)
      drawArcLine(d, EL_X, EYE_Y, 8, 200, 340, 2);
      drawNeutralEye(d, ER_X, EYE_Y);
      drawFlatMouth(d);
      // Thinking dots
      d.fillCircle(100, 12, 2, WHITE);
      d.fillCircle(107, 8,  2, WHITE);
      d.fillCircle(114, 5,  2, WHITE);
      break;

    // ── LISTENING
    case 'L': case 'l':
      drawNeutralEye(d, EL_X, EYE_Y);
      drawNeutralEye(d, ER_X, EYE_Y);
      drawOpenMouth(d, 6);
      // Sound wave arcs on sides
      drawArcLine(d, 15, 35, 7,  270, 90, 1);
      drawArcLine(d, 15, 35, 12, 270, 90, 1);
      drawArcLine(d, 113, 35, 7,  90, 270, 1);
      drawArcLine(d, 113, 35, 12, 90, 270, 1);
      break;

    // ── SPEAKING  (open mouth — animated version in animations.h)
    case 'K': case 'k':
      drawHappyEye(d, EL_X, EYE_Y);
      drawHappyEye(d, ER_X, EYE_Y);
      drawOpenMouth(d, 10);
      break;

    // ── SEARCHING
    case 'W': case 'w':
      drawNeutralEye(d, EL_X, EYE_Y);
      drawNeutralEye(d, ER_X, EYE_Y);
      d.setTextSize(1);
      d.setCursor(22, SMILE_Y - 3);
      d.print("Searching...");
      break;

    default:
      drawFace(d, 'N');
      return;
  }

  d.display();
}

#endif // FACE_ENGINE_H
