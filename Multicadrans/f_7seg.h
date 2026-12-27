// 7 segments (SQFMI, exemple officiel 7_SEG). Dessiné en version claire ;
// la version sombre d'origine s'obtient par inversion.
#pragma once
namespace f_7seg {
#include "a_7seg_icons.h"

const uint8_t BATTERY_SEGMENT_WIDTH = 7;
const uint8_t BATTERY_SEGMENT_HEIGHT = 11;
const uint8_t BATTERY_SEGMENT_SPACING = 9;
const uint8_t WEATHER_ICON_WIDTH = 48;
const uint8_t WEATHER_ICON_HEIGHT = 32;

class Face : public Watchy {
  using Watchy::Watchy;
 public:
  void drawWatchFace() override {
    display.fillScreen(BLANC);
    display.setTextColor(NOIR);
    drawTime();
    drawDate();
#ifndef LEGER  // version Léger : capteur de mouvement éteint, pas de Wi-Fi
    drawSteps();
    drawWeather();
#endif
    drawBattery();
    display.drawBitmap(116, 75, WIFI_CONFIGURED ? wifi : wifioff, 26, 18, NOIR);
    if (BLE_CONFIGURED) display.drawBitmap(100, 73, bluetooth, 13, 21, NOIR);
  }

  void drawTime() {
    display.setFont(&DSEG7_Classic_Bold_53);
    display.setCursor(5, 53 + 5);
    int h = currentTime.Hour;
    if (h < 10) display.print("0");
    display.print(h);
    display.print(":");
    if (currentTime.Minute < 10) display.print("0");
    display.println(currentTime.Minute);
  }

  void drawDate() {
    display.setFont(&Seven_Segment10pt7b);
    int16_t x1, y1;
    uint16_t w, h;
    String dayOfWeek = dayStr(currentTime.Wday);
    display.getTextBounds(dayOfWeek, 5, 85, &x1, &y1, &w, &h);
    if (currentTime.Wday == 4) w = w - 5;
    display.setCursor(85 - w, 85);
    display.println(dayOfWeek);
    String month = monthShortStr(currentTime.Month);
    display.getTextBounds(month, 60, 110, &x1, &y1, &w, &h);
    display.setCursor(85 - w, 110);
    display.println(month);
    display.setFont(&DSEG7_Classic_Bold_25);
    display.setCursor(5, 120);
    if (currentTime.Day < 10) display.print("0");
    display.println(currentTime.Day);
    display.setCursor(5, 150);
    display.println(tmYearToCalendar(currentTime.Year));
  }

  void drawSteps() {
    uint32_t stepCount = sensor.getCounter();
    display.drawBitmap(10, 165, steps, 19, 23, NOIR);
    display.setCursor(35, 190);
    display.println(stepCount);
  }

  void drawBattery() {
    display.drawBitmap(158, 73, battery, 37, 21, NOIR);
    display.fillRect(163, 78, 27, BATTERY_SEGMENT_HEIGHT, BLANC);
    int8_t batteryLevel = 0;
    float VBAT = getBatteryVoltage();
    if (VBAT > 4.0) batteryLevel = 3;
    else if (VBAT > 3.6) batteryLevel = 2;
    else if (VBAT > 3.20) batteryLevel = 1;
    for (int8_t s = 0; s < batteryLevel; s++)
      display.fillRect(163 + (s * BATTERY_SEGMENT_SPACING), 78, BATTERY_SEGMENT_WIDTH, BATTERY_SEGMENT_HEIGHT, NOIR);
  }

  void drawWeather() {
    // Même relevé que le menu Météo (première ville), rafraîchi au plus une fois par heure
    int64_t s = makeTime(currentTime);
    const Releve &r = releves[0];
    bool vieux = !r.quand || s < r.quand || s - r.quand >= 3600;
    if (villes[0].nom[0] && vieux && (!cadranEssai || s - cadranEssai >= 3600 || s < cadranEssai)) {
      cadranEssai = s;
      Mode m(M_WIFI);
      if (connecter(12000)) {
        if (relever(0, s)) sauverReleves();
        syncNTP(ecartUTC(currentTime));
      }
      WiFi.mode(WIFI_OFF);
    }
    int temperature;
    uint8_t temps;
    if (tempsActuel(r, s, temperature, temps) < 0) {
      display.drawBitmap(145, 158, chip, WEATHER_ICON_WIDTH, WEATHER_ICON_HEIGHT, NOIR);
      return;
    }
    int16_t code = codeOWM(temps);
    display.setFont(&DSEG7_Classic_Regular_39);
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds(String(temperature), 0, 0, &x1, &y1, &w, &h);
    if (159 - w - x1 > 87) {
      display.setCursor(159 - w - x1, 150);
    } else {
      display.setFont(&DSEG7_Classic_Bold_25);
      display.getTextBounds(String(temperature), 0, 0, &x1, &y1, &w, &h);
      display.setCursor(159 - w - x1, 136);
    }
    display.println(temperature);
    display.drawBitmap(165, 110, celsius, 26, 20, NOIR);
    const unsigned char *icon;
    {
      if (code > 801) icon = cloudy;
      else if (code == 801) icon = cloudsun;
      else if (code == 800) icon = sunny;
      else if (code >= 700) icon = atmosphere;
      else if (code >= 600) icon = snow;
      else if (code >= 500) icon = rain;
      else if (code >= 300) icon = drizzle;
      else if (code >= 200) icon = thunderstorm;
      else return;
    }
    display.drawBitmap(145, 158, icon, WEATHER_ICON_WIDTH, WEATHER_ICON_HEIGHT, NOIR);
  }
};
}  // namespace f_7seg
