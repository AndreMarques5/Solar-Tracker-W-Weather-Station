#include <ESP32Servo.h>   // ESP32: era <Servo.h>

Servo horizontal;          // Horizontal Servo Motor
int servohori          = 90;
int servohoriLimitHigh = 175;
int servohoriLimitLow  = 5;

Servo vertical;            // Vertical Servo Motor
int servovert          = 90;
int servovertLimitHigh = 175;
int servovertLimitLow  = 5;

// LDR module connections
int ldrTopLeft     = 2;    // Top Left LDR      (ESP32: GPIO2, era A0)
int ldrTopRight    = 3;    // Top Right LDR     (ESP32: GPIO3, era A1)
int ldrBottomRight = 5;    // Bottom Right LDR  (ESP32: GPIO5, era A2)
int ldrBottomLeft  = 4;    // Bottom Left LDR   (ESP32: GPIO4, era A3)

void setup() {
  horizontal.attach(22);   // Horizontal servo on pin 22 (ESP32: era 3)
  vertical.attach(23);     // Vertical servo on pin 23   (ESP32: era 13)
  horizontal.write(servohori);
  vertical.write(servovert);
  delay(2500);
}

void loop() {
  int tl = analogRead(ldrTopLeft);     // Top Left
  int tr = analogRead(ldrTopRight);    // Top Right
  int br = analogRead(ldrBottomRight); // Bottom Right
  int bl = analogRead(ldrBottomLeft);  // Bottom Left

  int dtime = 10;
  int tol   = 360;  // Tolerance — increase to reduce jitter (ESP32: ADC 0-4095, era 90)

  // Axis averages
  int avt = (tl + tr) / 2;   // Top average
  int avd = (bl + br) / 2;   // Bottom average
  int avl = (tl + bl) / 2;   // Left average
  int avr = (tr + br) / 2;   // Right average

  int dvert  = avt - avd;    // Top-bottom difference
  int dhoriz = avl - avr;    // Left-right difference

  // ── Vertical axis (REVERSED for this mechanism) ─────
  if (abs(dvert) > tol) {
    if (avt > avd) {
      servovert = --servovert;
      if (servovert < servovertLimitLow) servovert = servovertLimitLow;
    } else {
      servovert = ++servovert;
      if (servovert > servovertLimitHigh) servovert = servovertLimitHigh;
    }
    vertical.write(servovert);
  }

  // ── Horizontal axis (REVERSED for this mechanism) ───
  if (abs(dhoriz) > tol) {
    if (avl > avr) {
      servohori = ++servohori;
      if (servohori > servohoriLimitHigh) servohori = servohoriLimitHigh;
    } else {
      servohori = --servohori;
      if (servohori < servohoriLimitLow) servohori = servohoriLimitLow;
    }
    horizontal.write(servohori);
  }

  delay(dtime);
}
