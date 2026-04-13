#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE, 22, 21);

// --- Dimensiones de cada ojo ---
const int EYE_W  = 36;
const int EYE_H  = 36;
const int EYE_R  = 8;   // radio de las esquinas redondeadas
const int GAP    = 10;  // espacio entre ojos

// Centros base de cada ojo (sin offset de pupila)
const int L_CX = 128 / 2 - GAP / 2 - EYE_W / 2;  // 33
const int R_CX = 128 / 2 + GAP / 2 + EYE_W / 2;  // 95
const int EYE_CY = 32;

// Estado de la pupila (offset respecto al centro del ojo)
float pupilX = 0, pupilY = 0;
float targetPX = 0, targetPY = 0;

// Parpadeo
enum BlinkState { OPEN, CLOSING, CLOSED, OPENING };
BlinkState blinkState = OPEN;
int  blinkLid   = 0;     // altura del párpado (0 = abierto, EYE_H = cerrado)
unsigned long nextBlink  = 0;
unsigned long blinkTimer = 0;

// Idle: movimiento de pupilas
unsigned long nextIdle = 0;

void drawEye(int cx, int cy, int lidHeight) {
  // Marco del ojo (rectángulo redondeado)
  u8g2.drawRBox(cx - EYE_W / 2, cy - EYE_H / 2, EYE_W, EYE_H, EYE_R);

  // Párpado: rectángulo negro desde arriba hacia abajo
  if (lidHeight > 0) {
    u8g2.setDrawColor(0);
    u8g2.drawBox(cx - EYE_W / 2 - 1,
                 cy - EYE_H / 2 - 1,
                 EYE_W + 2,
                 lidHeight + 1);
    u8g2.setDrawColor(1);
  }

  // Pupila (círculo negro dentro del ojo)
  int px = cx + (int)pupilX;
  int py = cy + (int)pupilY;
  // Clamp para que no salga del ojo
  px = constrain(px, cx - EYE_W / 2 + 8, cx + EYE_W / 2 - 8);
  py = constrain(py, cy - EYE_H / 2 + 8, cy + EYE_H / 2 - 8);

  u8g2.setDrawColor(0);
  u8g2.drawDisc(px, py, 7);
  u8g2.setDrawColor(1);
}

void updateBlink() {
  unsigned long now = millis();

  switch (blinkState) {
    case OPEN:
      if (now >= nextBlink) {
        blinkState = CLOSING;
        blinkTimer = now;
      }
      break;

    case CLOSING:
      blinkLid = map(now - blinkTimer, 0, 60, 0, EYE_H);
      if (blinkLid >= EYE_H) {
        blinkLid   = EYE_H;
        blinkState = CLOSED;
        blinkTimer = now;
      }
      break;

    case CLOSED:
      if (now - blinkTimer >= 80) {
        blinkState = OPENING;
        blinkTimer = now;
      }
      break;

    case OPENING:
      blinkLid = map(now - blinkTimer, 0, 60, EYE_H, 0);
      if (blinkLid <= 0) {
        blinkLid   = 0;
        blinkState = OPEN;
        nextBlink  = now + random(2000, 5000);
      }
      break;
  }
}

void updateIdle() {
  unsigned long now = millis();
  if (now >= nextIdle) {
    // Nueva posición aleatoria de pupila
    targetPX = random(-8, 9);
    targetPY = random(-6, 7);
    nextIdle = now + random(1500, 4000);
  }
  // Interpolación suave hacia el target
  pupilX += (targetPX - pupilX) * 0.15f;
  pupilY += (targetPY - pupilY) * 0.15f;
}

void setup() {
  randomSeed(analogRead(0));
  u8g2.begin();
  u8g2.clear(); // limpia buffer + envía al hardware
  nextBlink = millis() + random(2000, 4000);
  nextIdle  = millis() + random(1000, 3000);
}

void loop() {
  updateIdle();
  updateBlink();

  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  drawEye(L_CX, EYE_CY, blinkLid);
  drawEye(R_CX, EYE_CY, blinkLid);
  u8g2.sendBuffer();

  delay(16); // ~60fps
}
