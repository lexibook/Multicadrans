// Heure d'été.
#pragma once

int dernierDimanche(int annee, int mois) {  // mars et octobre : 31 jours
  tmElements_t t = {};
  t.Day = 31;
  t.Month = mois;
  t.Year = CalendarYrToTm(annee);
  breakTime(makeTime(t), t);
  return 31 - (t.Wday - 1);
}
// Écart entre l'heure locale et l'heure UTC, en secondes
int ecartUTC(const tmElements_t &t) {
#ifdef HEURE_ETE_EUROPE
  bool ete = t.Month > 3 && t.Month < 10;
  if (t.Month == 3) {
    int d = dernierDimanche(tmYearToCalendar(t.Year), 3);
    ete = t.Day > d || (t.Day == d && t.Hour >= 2);
  } else if (t.Month == 10) {
    int d = dernierDimanche(tmYearToCalendar(t.Year), 10);
    ete = t.Day < d || (t.Day == d && t.Hour < 3);
  }
  if (ete) return GMT_OFFSET_SEC + 3600;
#endif
  return GMT_OFFSET_SEC;
}
