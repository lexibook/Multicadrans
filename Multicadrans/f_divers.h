// Line (mistablinky, CC BY-SA 4.0), S2 Analog (StuAngel, MIT).
// Dessinés en version claire ; l'autre version s'obtient par inversion.
#pragma once


// ---------------------------------------------------------------- Line
namespace f_line {
class Face : public Watchy {
  using Watchy::Watchy;
 public:
  void drawWatchFace() override {
    const bool light = true;
    uint8_t myHour, myMinute, radius;
    float angle_hourScale, angle_minuteScale, angle_minuteHand;
    float pi = 3.1415926535897932384626433832795;

    display.fillScreen(light ? BLANC : NOIR);
    display.setTextColor(light ? NOIR : BLANC);
    display.setFont(&DSEG7_Classic_Regular_39);

    myHour = currentTime.Hour > 12 ? currentTime.Hour - 12 : currentTime.Hour;
    myMinute = currentTime.Minute;
    angle_hourScale = 2 * pi / 12;
    angle_minuteScale = 2 * pi / 60;
    angle_minuteHand = angle_minuteScale * (myMinute - 15);
    (void)myHour;

    radius = 98;
    for (uint8_t i = 0; i < 60; i++)
      display.drawLine(100, 100, 100 + radius * cos(angle_minuteScale * i), 100 + radius * sin(angle_minuteScale * i), light ? NOIR : BLANC);
    display.fillCircle(100, 100, 93, light ? BLANC : NOIR);

    radius = 98;
    for (uint8_t i = 0; i < 12; i++) drawHand(radius, angle_hourScale * i, light);
    display.fillCircle(100, 100, 88, light ? BLANC : NOIR);

    radius = 98;
    drawHand(radius, angle_minuteHand, light);
    display.fillCircle(100, 100, 45, light ? BLANC : NOIR);

    if (currentTime.Hour > 9 && currentTime.Hour < 20) display.setCursor(58, 120);
    else display.setCursor(68, 120);
    if (currentTime.Hour < 10) display.print("0");
    display.print(currentTime.Hour);
  }

  void drawHand(uint8_t r, float a, bool light) {
    float x = r * cos(a);
    float y = r * sin(a);
    uint16_t c = light ? NOIR : BLANC;
    for (int dx = -1; dx <= 1; dx++)
      for (int dy = -1; dy <= 1; dy++)
        display.drawLine(100 + dx, 100 + dy, 100 + dx + x, 100 + dy + y, c);
  }
};
}  // namespace f_line

// ---------------------------------------------------------------- S2 Analog
namespace f_s2 {
#include "a_s2_numbers.h"
class Face : public Watchy {
  using Watchy::Watchy;
 public:
  short colour_1, colour_2;

  void drawWatchFace() override {
    display.setTextColor(colour_1 = NOIR);
    display.fillScreen(colour_2 = BLANC);
    drawDate();
    drawTime();
  }

  void getCosSin(double xy[], double deg, unsigned int len) {
    deg *= DEG_TO_RAD;
    xy[0] = cos(deg) * len;
    xy[1] = sin(deg) * len;
  }

  void getHand(double r[], unsigned int x, unsigned int y, double deg, unsigned int w1, unsigned int w2, unsigned int len, unsigned int tip) {
    double p[2];
    w1 /= 2; w2 /= 2;
    getCosSin(p, deg, len - tip); double midX = p[0], midY = p[1];
    getCosSin(p, deg, len);       double tipX = p[0], tipY = p[1];
    getCosSin(p, deg - 90, w1);   double blX = p[0], blY = p[1];
    getCosSin(p, deg + 90, w1);   double brX = p[0], brY = p[1];
    getCosSin(p, deg - 90, w2);   double tlX = p[0], tlY = p[1];
    getCosSin(p, deg + 90, w2);   double trX = p[0], trY = p[1];
    r[0] = x + blX;          r[1] = y + blY;
    r[2] = x + (midX + tlX); r[3] = y + (midY + tlY);
    r[4] = x + tipX;         r[5] = y + tipY;
    r[6] = x + (midX + trX); r[7] = y + (midY + trY);
    r[8] = x + brX;          r[9] = y + brY;
  }

  void drawTicks() {
    double deg = 0, a[2], b[2], c[2];
    for (int i = 0; i < 60; i++) {
      if (i % 5) {
        getCosSin(a, deg, 87); getCosSin(b, deg, 94);
        display.drawLine(100 + a[0], 100 + a[1], 100 + b[0], 100 + b[1], colour_1);
      } else if (i % 15) {
        getCosSin(a, deg, 91);
        display.drawCircle(100 + a[0], 100 + a[1], 3, colour_1);
      } else {
        getCosSin(a, deg, 87); getCosSin(b, deg - 2, 96); getCosSin(c, deg + 2, 96);
        display.drawTriangle(100 + a[0], 100 + a[1], 100 + b[0], 100 + b[1], 100 + c[0], 100 + c[1], colour_1);
      }
      deg += 6;
    }
  }

  void drawOverlay(const unsigned int data[], unsigned int osx, unsigned int osy, unsigned int colour) {
    unsigned int rle = 0, len = 0, dy = 0, y = 0;
    for (unsigned int i = 1; i < data[0]; i++) {
      dy = data[i];
      y = rle / 200;
      while (dy > 0) {
        dy -= (len = (dy < 200 ? dy : 200));
        if ((i & 1) == 0) display.drawFastHLine(osx + (rle - (y * 200)), osy + y, len, colour);
        rle += len;
      }
    }
  }

  void drawPointer(double deg, unsigned int w1, unsigned int w2, unsigned int len, unsigned int tip) {
    double h[10];
    getHand(h, 100, 100, deg - 90, w1, w2, len, tip);
    display.fillTriangle(h[0], h[1], h[2], h[3], h[8], h[9], colour_2);
    display.fillTriangle(h[8], h[9], h[6], h[7], h[2], h[3], colour_2);
    display.fillTriangle(h[2], h[3], h[4], h[5], h[6], h[7], colour_2);
    display.drawLine(h[0], h[1], h[2], h[3], colour_1);
    display.drawLine(h[2], h[3], h[4], h[5], colour_1);
    display.drawLine(h[4], h[5], h[6], h[7], colour_1);
    display.drawLine(h[6], h[7], h[8], h[9], colour_1);
  }

  void drawTime() {
    display.drawCircle(100, 100, 99, colour_1);
    display.drawCircle(100, 100, 84, colour_1);
    display.drawCircle(100, 100, 58, colour_1);
    drawTicks();
    drawOverlay(s2_numbers, 0, 0, colour_1);
    double degMin = 6.0 * currentTime.Minute;
    double degHour = 30.0 * (currentTime.Hour % 12) + 30.0 * currentTime.Minute / 60.0;
    drawPointer(degMin, 8, 10, 82, 15);
    drawPointer(degHour, 12, 15, 70, 10);
    display.fillCircle(100, 100, 8, colour_2);
    display.drawCircle(100, 100, 8, colour_1);
  }

  void drawDate() {
    int16_t x1, y1;
    uint16_t w, h;
    char buf[16], dow[4], moy[4];
    strncpy(dow, dayStr(currentTime.Wday), 3); dow[3] = 0;
    strncpy(moy, monthStr(currentTime.Month), 3); moy[3] = 0;
    sprintf(buf, "%s %s%d %s", dow, (currentTime.Day < 10 ? "0" : ""), currentTime.Day, moy);
    display.setFont(&Seven_Segment10pt7b);
    display.getTextBounds(buf, 100, 128, &x1, &y1, &w, &h);
    display.setCursor(100 - (w / 2), 129);
    display.println(buf);
  }
};
}  // namespace f_s2

