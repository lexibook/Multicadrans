// BTTF et BCD (peerdavid, projet « wos »), Chronometer (t26y, MIT).
// Extraits de leurs systèmes d'origine et ramenés à un simple cadran.
#pragma once

// pourcentage de batterie (formule de wos)
inline uint8_t wosBatterie(float v) {
  float p = 2808.3808 * pow(v, 4) - 43560.9157 * pow(v, 3) + 252848.5888 * pow(v, 2) - 650767.4615 * v + 626532.5703;
  if (p > 100) p = 100;
  if (p < 0) p = 0;
  return (uint8_t)p;
}

// ---------------------------------------------------------------- BTTF
namespace f_bttf {
#include "a_wos_sevenseg24.h"
#include "a_wos_sevenseg18.h"
#include "a_wos_bttf.h"
class Face : public Watchy {
  using Watchy::Watchy;
 public:
  void drawWatchFace() override {
    display.fillScreen(BLANC);
    display.drawBitmap(0, 0, bttf, 200, 200, NOIR);
    // heure
    display.setFont(&Seven_Seg24pt7b);
    display.setTextColor(BLANC);
    printCentered(101, 42, deuxChiffres(currentTime.Hour));
    printCentered(165, 42, deuxChiffres(currentTime.Minute));
    // date
    display.setFont(&Seven_Seg18pt7b);
    printCentered(35, 103, String(monthShortStr(currentTime.Month)));
    printCentered(94, 103, deuxChiffres(currentTime.Day));
    printCentered(157, 103, String(tmYearToCalendar(currentTime.Year)));
    // pas (version Léger : capteur de mouvement éteint, case vide)
#ifndef LEGER
    uint32_t steps = sensor.getCounter();
    String s = String(steps);
    while (s.length() < 5) s = "0" + s;
    printCentered(62, 169, s);
#endif
    // batterie
    String b = String(wosBatterie(getBatteryVoltage()));
    while (b.length() < 3) b = "0" + b;
    printCentered(151, 169, b);
  }

 private:
  String deuxChiffres(int v) { return v < 10 ? "0" + String(v) : String(v); }
  void printCentered(uint16_t x, uint16_t y, String text) {
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds(text, 40, 100, &x1, &y1, &w, &h);
    display.setCursor(x - w / 2, y + h / 2);
    display.println(text);
  }
};
}  // namespace f_bttf

// ---------------------------------------------------------------- BCD
namespace f_bcd {
#include "a_wos_pcb.h"
class Face : public Watchy {
  using Watchy::Watchy;
 public:
  void drawWatchFace() override {
    display.fillScreen(BLANC);
    display.drawBitmap(0, 0, pcb, 200, 200, NOIR);
    display.setFont(&FreeMonoBold12pt7b);
    display.setTextColor(NOIR);
    display.fillRect(43, 5, 50, 21, BLANC);
    display.setCursor(48, 20);
    display.println("10b");
    display.fillRect(123, 5, 50, 21, BLANC);
    display.setCursor(128, 20);
    display.println("01b");

#ifdef LEGER  // capteur de mouvement éteint
    uint32_t steps = 0;
#else
    uint32_t steps = sensor.getCounter();
#endif
    uint8_t bat = wosBatterie(getBatteryVoltage());
    if (bat > 99) bat = 99;
    printBCD("h", 30, currentTime.Hour);
    printBCD("m", 50, currentTime.Minute);
    printBCD("M", 80, currentTime.Month);
    printBCD("D", 100, currentTime.Day);
    printBCD("B", 130, bat);
    uint32_t k = steps / 1000;
    uint32_t c = (steps - 1000 * k) / 10;
    printBCD("S", 160, k % 100);
    printBCD("", 180, c);
  }

 private:
  void printBCD(String s, uint16_t y, uint16_t value) {
    if (s != "") {
      display.fillRect(8, y - 5, 22, 22, BLANC);
      display.setCursor(13, y + 13);
      display.println(s);
    }
    printBinary(38, y, (uint8_t)value / 10, 4);
    printBinary(118, y, (uint8_t)value % 10, 4);
  }
  void printBinary(uint16_t x, uint16_t y, uint8_t value, uint8_t n) {
    if (n <= 0) return;
    uint8_t gap = 2, size = 15;
    uint8_t xp = x + (n - 1) * (size + gap);
    display.fillRoundRect(xp - gap, y - gap - 1, size + 2 * gap, size + 2 * gap + 2, 3, BLANC);
    if (value % 2 == 0) {
      display.drawRoundRect(xp, y, size, size, 3, NOIR);
      display.drawRoundRect(xp + 1, y + 1, size - 2, size - 2, 3, NOIR);
      display.fillRoundRect(xp + 2, y + 2, size - 4, size - 4, 3, BLANC);
    } else {
      display.fillRoundRect(xp, y, size, size, 3, NOIR);
    }
    printBinary(x, y, value / 2, n - 1);
  }
};
}  // namespace f_bcd

// ---------------------------------------------------------------- Chronometer
namespace f_chrono {
typedef struct {
  const uint8_t w, h;
  const uint8_t *bitmap;
} rle;
#include "a_chrono_font.h"
#include "a_chrono_bitmaps.h"

void drawRLEBitmap(int16_t x, int16_t y, const rle *r, uint16_t color) {
  bool transparent = true;
  const uint8_t *run = &(r->bitmap[0]);
  uint8_t runCount = *run;
  run++;
  for (uint8_t y0 = 0; y0 < r->h; y0++) {
    for (uint8_t x0 = 0; x0 < r->w; x0++) {
      while (runCount == 0) {
        runCount = *run;
        run++;
        transparent = !transparent;
      }
      if (!transparent) Watchy::display.drawPixel(x + x0, y + y0, color);
      runCount--;
    }
  }
}

int getPixel(int16_t x, int16_t y, const uint8_t *bitmap) {
  int16_t imageWidth = pgm_read_byte(bitmap);
  int16_t byteWidth = (imageWidth + 7) / 8;
  return (pgm_read_byte(bitmap + 2 + y * byteWidth + x / 8) & (128 >> (x & 7)));
}

void drawBitmapRotate(int xx, int yy, int yOffset, const uint8_t *bitmap, const uint8_t *border,
                      unsigned int fAngle, uint16_t color, uint16_t borderColor) {
  int iWidth = pgm_read_byte(bitmap);
  int iHeight = pgm_read_byte(bitmap + 1);
  int hX = iWidth / 2;
  int hY = iHeight - yOffset;
  float angle = fAngle * PI / 180.0;
  int startX = -hX, endX = startX + iWidth;
  int startY = -hY, endY = startY + iHeight;
  int sAX = xx - hY, sAY = yy - hY;
  int eAX = 200 - sAX, eAY = 200 - sAY;
  for (int x = sAX; x < eAX; x++) {
    yield();
    for (int y = sAY; y < eAY; y++) {
      int ux = (x - xx) * cos(-angle) - (y - yy) * sin(-angle);
      int uy = (x - xx) * sin(-angle) + (y - yy) * cos(-angle);
      if (ux >= startX && ux < endX && uy >= startY && uy < endY) {
        if (!getPixel(ux + hX, uy + hY, bitmap)) Watchy::display.drawPixel(x, y, color);
        else if (!getPixel(ux + hX, uy + hY, border)) Watchy::display.drawPixel(x, y, borderColor);
      }
    }
  }
}

class Face : public Watchy {
  using Watchy::Watchy;
 public:
  void drawWatchFace() override {
    uint16_t fg = NOIR, bg = BLANC;
    float battery = (getBatteryVoltage() - 3.3) / 0.9;
    if (battery < 0) battery = 0;
    if (battery > 1) battery = 1;
    display.fillScreen(bg);
    drawRLEBitmap(0, 0, &rle_background, fg);
    display.drawFastHLine(63, 54, (int)(battery * 74.0), fg);
    int hourAngle = ((currentTime.Hour % 12) * 60 + currentTime.Minute) * 360 / 720;
    int minuteAngle = currentTime.Minute * 6;
    drawDate(dayStr(currentTime.Wday), String(currentTime.Day) + ". " + String(monthStr(currentTime.Month)),
             hourAngle, minuteAngle, fg, bg);
    drawBitmapRotate(100, 100, 6, fat_bitmap_hour_hand, fat_bitmap_hour_hand_border, hourAngle, fg, bg);
    drawBitmapRotate(100, 100, 8, fat_bitmap_minute_hand, fat_bitmap_minute_hand_border, minuteAngle, fg, bg);
  }

 private:
  void drawDate(String dayOfWeek, String date, int hourAngle, int minuteAngle, uint16_t fg, uint16_t bg) {
    int xAnchor = 100, yAnchor = 140;
    bool topShade = false;
    if ((hourAngle < 151 || hourAngle > 213) && (minuteAngle < 146 || minuteAngle > 217)) {
      xAnchor = 100; yAnchor = 140;
    } else if ((hourAngle < 52 || hourAngle > 144) && (minuteAngle < 57 || minuteAngle > 134)) {
      xAnchor = 147; yAnchor = 91; topShade = true;
    } else if ((hourAngle < 216 || hourAngle > 300) && (minuteAngle < 224 || minuteAngle > 294)) {
      xAnchor = 52; yAnchor = 91; topShade = true;
    }
    const GFXfont *font = northrup_serif8pt7b;
    int16_t _x, _y;
    uint16_t w, h;
    display.setTextColor(fg);
    display.setTextSize(0);
    display.setFont(font);
    display.getTextBounds(dayOfWeek, 0, 0, &_x, &_y, &w, &h);
    int ys = yAnchor + h - 3;
    if (topShade) {
      display.setCursor(xAnchor - w / 2, ys + 1);
      display.setTextColor(bg);
      display.println(dayOfWeek);
      display.setTextColor(fg);
    }
    display.setCursor(xAnchor - w / 2, ys);
    display.println(dayOfWeek);
    display.getTextBounds(date, 0, 0, &_x, &_y, &w, &h);
    display.setCursor(xAnchor - w / 2, ys + font->yAdvance - 3);
    display.println(date);
  }
};
}  // namespace f_chrono
