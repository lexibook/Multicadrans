// Analog (Gabel, version Multi_face_Watchy) et Train (uCBill / c2c2), MIT.
#pragma once
namespace f_mf {
#include "a_analog_vis.h"
#include "a_teko_vis.h"
#include "a_train_vis.h"

class Analog : public Watchy {
  using Watchy::Watchy;
 public:
  void drawWatchFace() override {
    bool light = true;


         //background
          display.fillScreen(light ? BLANC : NOIR);  
          display.drawBitmap(0, 0, clockFace_square2, 200, 200, light ? NOIR : BLANC);
          display.fillCircle(100,100,3,light ? NOIR : BLANC);
   
          //Logo
          display.setCursor(80, 40);
          display.setFont(&FreeSerifBoldItalic9pt7b);
          display.setTextColor(light ? NOIR : BLANC);
          display.print("Gabel ");
          display.setCursor(54, 60);
          display.setFont(&FreeSerifItalic9pt7b);
          display.print("Chronometrie");

          //date
          String dateDay = "";
          if(currentTime.Day < 10){
            dateDay += "0";
          }
          dateDay += currentTime.Day;
          display.fillRect(140, 88, 27, 24, light ? NOIR : BLANC);
          display.setFont(&FreeSerifBold12pt7b);
          display.setTextColor(light ? BLANC : NOIR);
          display.setCursor(141, 107);
          display.print(dateDay);

          //weekday
          String wDay = dayShortStr(currentTime.Wday);
          wDay = wDay.substring(0,wDay.length() - 1);
          display.fillRect(82, 140, 33, 22, light ? NOIR : BLANC);
          display.setFont(&FreeSerifBold12pt7b);
          display.setTextColor(light ? BLANC : NOIR);
          display.setCursor(81, 158);
          display.print(wDay);

          // draw battery
          display.drawCircleHelper(45, 100, 20, 2, light ? NOIR : BLANC);
          display.drawCircleHelper(45, 100, 20, 4, light ? NOIR : BLANC);
          display.drawPixel(65, 100, light ? NOIR : BLANC);
          display.drawFastVLine(45, 79, 4, light ? NOIR : BLANC);
          display.drawFastHLine(63, 100, 4, light ? NOIR : BLANC);
          display.drawFastVLine(45, 118, 4, light ? NOIR : BLANC);
          display.setFont(&FreeSerifBoldItalic4pt7b);
          display.setTextColor(light ? NOIR : BLANC);
          display.setCursor(44, 76);
          display.print("1");
          display.setCursor(70, 97);
          display.print("1");
          display.setCursor(69, 101);
          display.print("--");
          display.drawPixel(71, 100, light ? NOIR : BLANC);
          display.setCursor(69, 107);
          display.print("2");
          display.setCursor(43, 127);
          display.print("0");
          display.fillCircle(45, 100, 2, light ? NOIR : BLANC);
          double batteryCurrent = (getBatteryVoltage() - 3.3) / 0.9;
          double batteryAngle = batteryCurrent * 180;
          double radBattery = ((batteryAngle) * 71) / 4068.0;
          double bx1 = 45 + (sin(radBattery) * 16);
          double by1 = 100 + (cos(radBattery) * 16);
          display.drawLine(45, 100, (int)bx1, (int)by1, light ? NOIR : BLANC);

          //minute pointer
          int currentMinute = currentTime.Minute;
          int minuteAngle = currentMinute * 6;
          double radMinute = ((minuteAngle + 180) * 71) / 4068.0;
          double mx1 = 100 - (sin(radMinute) * 85);
          double my1 = 100 + (cos(radMinute) * 85);
          display.drawLine(97, 103, (int)mx1, (int)my1, light ? NOIR : BLANC);
          display.drawLine(98, 102, (int)mx1, (int)my1, light ? NOIR : BLANC);
          display.drawLine(99, 101, (int)mx1, (int)my1, light ? NOIR : BLANC);
          display.drawLine(97, 97, (int)mx1, (int)my1, light ? NOIR : BLANC);
          display.drawLine(98, 98, (int)mx1, (int)my1, light ? NOIR : BLANC);
          display.drawLine(99, 99, (int)mx1, (int)my1, light ? NOIR : BLANC);
          display.drawLine(100, 100, (int)mx1, (int)my1, light ? NOIR : BLANC);
          display.drawLine(101, 101, (int)mx1, (int)my1, light ? NOIR : BLANC);
          display.drawLine(102, 102, (int)mx1, (int)my1, light ? NOIR : BLANC);
          display.drawLine(103, 103, (int)mx1, (int)my1, light ? NOIR : BLANC);
          display.drawLine(101, 99, (int)mx1, (int)my1, light ? NOIR : BLANC);
          display.drawLine(102, 98, (int)mx1, (int)my1, light ? NOIR : BLANC);
          display.drawLine(103, 97, (int)mx1, (int)my1, light ? NOIR : BLANC);


          //hour pointer
          //To change Daylight Savings Time, see the settings.h section
          int currentHour= currentTime.Hour;
          double hourAngle = (currentHour * 30) + currentMinute * 0.5;
          double radHour = ((hourAngle + 180) * 71) / 4068.0;
          double hx1 = 100 - (sin(radHour) * 55);
          double hy1 = 100 + (cos(radHour) * 55);
          display.drawLine(96, 104, (int)hx1, (int)hy1, light ? BLANC : NOIR);
          display.drawLine(96, 96, (int)hx1, (int)hy1, light ? BLANC : NOIR);
          display.drawLine(104, 104, (int)hx1, (int)hy1, light ? BLANC : NOIR);
          display.drawLine(104, 96, (int)hx1, (int)hy1, light ? BLANC : NOIR);
          display.drawLine(97, 103, (int)hx1, (int)hy1, light ? NOIR : BLANC);
          display.drawLine(98, 102, (int)hx1, (int)hy1, light ? NOIR : BLANC);
          display.drawLine(99, 101, (int)hx1, (int)hy1, light ? NOIR : BLANC);
          display.drawLine(97, 97, (int)hx1, (int)hy1, light ? NOIR : BLANC);
          display.drawLine(98, 98, (int)hx1, (int)hy1, light ? NOIR : BLANC);
          display.drawLine(99, 99, (int)hx1, (int)hy1, light ? NOIR : BLANC);
          display.drawLine(101, 101, (int)hx1, (int)hy1, light ? NOIR : BLANC);
          display.drawLine(102, 102, (int)hx1, (int)hy1, light ? NOIR : BLANC);
          display.drawLine(103, 103, (int)hx1, (int)hy1, light ? NOIR : BLANC);
          display.drawLine(101, 99, (int)hx1, (int)hy1, light ? NOIR : BLANC);
          display.drawLine(102, 98, (int)hx1, (int)hy1, light ? NOIR : BLANC);
          display.drawLine(103, 97, (int)hx1, (int)hy1, light ? NOIR : BLANC);


        
  }
};

class Train : public Watchy {
  using Watchy::Watchy;
 public:
  void drawWatchFace() override {
    bool light = true;


      int16_t  x1, y1;
      uint16_t w, h;
      String textstring;
      int frame;
      int mn;

      //resets step counter at midnight everyday
#ifndef LEGER  // version Léger : capteur de mouvement éteint
      if(currentTime.Hour == 00 && currentTime.Minute == 00) {
        sensor.resetStepCounter();
      }
#endif
      
      // ** DRAW **

      //drawbg
      display.fillScreen(light ? BLANC : NOIR);  
      display.setFont(&Teko_Regular40pt7b);
      display.setTextColor(light ? NOIR : BLANC);
      display.setTextWrap(false);

      //draw animated image
      mn = currentTime.Minute-59;
      frame = mn*12;
      display.drawBitmap(frame, 159, epd_bitmap_train_an, 908, 41, light ? NOIR : BLANC);
      
      //draw time
      // heure en 24 h (l'original affichait AM/PM)
      textstring = currentTime.Hour;
      textstring += ":";
      if (currentTime.Minute < 10) {
        textstring += "0";
      }
      textstring += currentTime.Minute;
      display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(100-w/2, 90);
      display.print(textstring);
      
      // draw battery
      display.setFont(&Poky20pt7b);
     float VBAT = getBatteryVoltage();
     if(VBAT > 4.2){
        textstring = "T";
     }
     else if(VBAT > 4.05 && VBAT <= 4.2){
        textstring = "5";
     }
     else if(VBAT > 3.9 && VBAT <= 4.05){
        textstring = "4";
     }
     else if(VBAT > 3.75 && VBAT <= 3.9){
        textstring = "3";
     }    
     else if(VBAT > 3.6 && VBAT <= 3.75){
        textstring = "2";
     }    
     else if(VBAT > 3.45 && VBAT <= 3.6){
        textstring = "1";
     }    
     else if(VBAT <= 3.45){
        textstring = "Q";
     }
      display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(15, 35);
      display.print(textstring);

      display.setFont(&Teko_Regular12pt7b);

      //draw steps
#ifndef LEGER  // version Léger : capteur de mouvement éteint
      textstring = sensor.getCounter();
      textstring += " steps";
      display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(155-w/2, 145);
      display.setTextColor(light ? NOIR: BLANC);
      display.print(textstring);
#endif

      // draw day of week
      textstring = dayStr(currentTime.Wday);
      display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(50-w/2, 120);
      display.print(textstring);


      // draw date
      textstring = monthShortStr(currentTime.Month);
      textstring += " ";
      textstring += currentTime.Day;
      textstring += ", ";
      textstring += currentTime.Year + 1970;
      display.getTextBounds(textstring, 0, 0, &x1, &y1, &w, &h);
      display.setCursor(50-w/2, 145);
      display.print(textstring);

    
  }
};
}  // namespace f_mf
