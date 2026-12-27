// Bahn, Re-Dub, Hobbit Time (BraininaBowl, Brainwork-for-Watchy, MIT).
#pragma once
namespace f_brain {
#include "a_brain_vis.h"

class Bahn : public Watchy {
  using Watchy::Watchy;
 public:
  void drawWatchFace() override {
    float batt = (getBatteryVoltage() - 3.3); if (batt > 1) batt = 1; else if (batt < 0) batt = 0; (void)batt;
    int variant = 0;  // version claire



    // ** SETUP **

  int16_t  x1, y1, lasty;
  uint16_t w, h;
  String textstring;
  
  // ** DRAW **

  //drawbg
  display.fillScreen((variant == 0) ? BLANC : NOIR);
  display.fillRoundRect(2, 2, 196, 196, 8, NOIR);
  display.fillRoundRect(6, 6, 188, 188, 5, (variant == 0) ? BLANC : NOIR);

  display.setFont(&DIN_1451_Engschrift_Regular64pt7b);
  display.setTextColor((variant == 0) ? NOIR : BLANC);
  display.setTextWrap(false);

  //draw hours
  textstring = currentTime.Hour;
  display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(183 - w, 100 - 5);
  display.print(textstring);

  //draw minutes
  if (currentTime.Minute < 10) {
    textstring = "0";
  } else {
    textstring = "";
  }
  textstring += currentTime.Minute;
  display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(183 - w, 100 + 3 + h);
  display.print(textstring);

  // draw battery
  display.fillRoundRect(16, 16, 34, 12, 4, (variant == 0) ? NOIR : BLANC);
  display.fillRoundRect(49, 20, 3, 4, 2, (variant == 0) ? NOIR : BLANC);
  display.fillRoundRect(18, 18, 30, 8, 3, (variant == 0) ? BLANC : NOIR);
  if (batt > 0) {
    display.fillRoundRect(20, 20, 26 * batt, 4, 2, (variant == 0) ? NOIR : BLANC);
  }
  
   
  lasty = 200 - 16;

  //draw steps
#ifndef LEGER  // version Léger : capteur de mouvement éteint
  textstring = sensor.getCounter();
  textstring += " steps";
  display.setFont(&DIN_1451_Engschrift_Regular12pt7b);
  display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
  display.fillRoundRect(16, lasty - h - 2, w + 7, h + 4, 2, (variant == 0) ? NOIR : BLANC);
  display.setCursor(19, lasty - 3);
  display.setTextColor((variant == 0) ? BLANC : NOIR);
  display.print(textstring);
  display.setTextColor((variant == 0) ? NOIR : BLANC);
  lasty += -8 - h;
#endif

  // draw year
  textstring = currentTime.Year + 1970;
  display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(16, lasty);
  display.print(textstring);
  lasty += -20;

  // draw date
  textstring = monthShortStr(currentTime.Month);
  textstring += " ";
  textstring += currentTime.Day;
  display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(16, lasty);
  display.print(textstring);
  lasty += -20;

  // draw day
  textstring = dayStr(currentTime.Wday);
  display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
  display.setCursor(16, lasty);
  display.print(textstring);
  lasty += -40;


  }
};

class Redub : public Watchy {
  using Watchy::Watchy;
 public:
  void drawWatchFace() override {
    float batt = (getBatteryVoltage() - 3.3); if (batt > 1) batt = 1; else if (batt < 0) batt = 0; (void)batt;
    int variant = 1;  // version claire (fond blanc)



    // ** SETUP **

      int16_t  x1, y1;
      uint16_t w, h;
      String textstring, texthold;
      
      //drawbg
      display.fillScreen((variant == 0) ? NOIR : BLANC);
      display.drawBitmap(0, 0, redub_background, 200, 200, (variant == 0) ? BLANC : NOIR);
      
      display.setTextColor((variant == 0) ? NOIR : BLANC);
      display.setTextWrap(false);

      //draw date
      display.setFont(&Technology18pt7b);
      textstring = dayShortStr(currentTime.Wday);
      textstring.toUpperCase();
      textstring += " ";
      textstring += currentTime.Day;
      display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(175-w, 90);
      display.print(textstring);

      //draw time
      display.setFont(&Technology40pt7b);

      texthold = currentTime.Hour;
      if (currentTime.Hour < 10) {
        textstring = "0";
      } else {
        textstring = texthold.charAt(0);
      }
      display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(58-w, 152);
      display.print(textstring);

      if (currentTime.Hour < 10) {
        textstring = texthold.charAt(0);
      } else {
        textstring = texthold.charAt(1);
      }
      display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(91-w, 152);
      display.print(textstring);

      textstring = ":";
      display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(100-w/2, 152);
      display.print(textstring);

      texthold = currentTime.Minute; 
      if (currentTime.Minute < 10) {
        textstring = "0";
      } else {
        textstring = texthold.charAt(0);
      }
      display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(142-w, 152);
      display.print(textstring);

      if (currentTime.Minute < 10) {
        textstring = texthold.charAt(0);
      } else {
        textstring = texthold.charAt(1);
      }
      display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(175-w, 152);
      display.print(textstring);


      // draw battery
      if (batt > 0) {
       display.fillRect(160,53,15*batt,6,(variant == 0) ? NOIR : BLANC);
      }   


  }
};

class Hobbit : public Watchy {
  using Watchy::Watchy;
 public:
  void drawCentered(String text, int y2) {

    int16_t  x1, y1;
    uint16_t w1, h1;
    
    display.getTextBounds(text, 0, 0, &x1, &y1, &w1, &h1);
    display.setCursor(100-w1/2,y2+h1/2);
    display.print(text);
  
  }
  void drawWatchFace() override {



  
  String textstring = "";
  const char *lines [25][3] = {
    {"Midnight","snack"},
    {"Sleep"},
    {"Sleep"},
    {"Sleep"},
    {"Sleep"},
    {"Sleep"},
    {"Almost","breakfast"},
    {"Breakfast"},
    {"Almost","second","breakfast"},
    {"Second","breakfast"},
    {"Almost","elevenses"},
    {"Elevenses"},
    {"Luncheon"},
    {"After","lunch","nap"},
    {"Afternoon","tea"},
    {"Three-ish"},
    {"Almost","dinner"},
    {"Dinner"},
    {"Almost","supper"},
    {"Supper"},
    {"Eight-ish"},
    {"Nine-ish"},
    {"Sleep"},
    {"Sleep"},
    {"Midnight","snack"}
  };
  
  const char linecount[25]= {
    2,
    1,
    1,
    1,
    1,
    1,
    2,
    1,
    3,
    2,
    2,
    1,
    1,
    3,
    2,
    1,
    2,
    1,
    2,
    1,
    1,
    1,
    1,
    1,
    2
  };

  //drawbg
  if (currentTime.Hour < 7 || currentTime.Hour > 20 || currentTime.Hour == 13) {
    display.fillScreen(NOIR);
    display.setTextColor(BLANC);
  } else {
    display.fillScreen(BLANC);
    display.setTextColor(NOIR);
  }

  //drawtime
  display.setFont(&NunitoSans_Black12pt7b);
  textstring = currentTime.Hour;
  textstring += ":";
  if (currentTime.Minute<10){
    textstring += "0";
  }
  textstring += currentTime.Minute;
  drawCentered(textstring,15);

  //drawlabel
  display.setFont(&NunitoSans_Black18pt7b);
  if (linecount[currentTime.Hour] == 1) {
    drawCentered(lines[currentTime.Hour][0],100);
  } else if (linecount[currentTime.Hour] == 2){
    drawCentered(lines[currentTime.Hour][0],82);
    drawCentered(lines[currentTime.Hour][1],118);
  } else if (linecount[currentTime.Hour] == 3) {
    drawCentered(lines[currentTime.Hour][0],64);
    drawCentered(lines[currentTime.Hour][1],100);
    drawCentered(lines[currentTime.Hour][2],136);
  }

  }
};
}  // namespace f_brain
