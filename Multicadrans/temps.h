// Heure d'été.
#pragma once

// Langue des menus : choisie sur la montre (guide de démarrage, ou Réglages > Langue)
// et gardée en mémoire. MENUS_EN_ANGLAIS ne choisit plus que la langue de départ.
// Les tableaux de textes sont remplis au réveil : après un changement de langue,
// la montre redémarre aussitôt pour qu'ils suivent (voir redemarrerVite()).
#ifdef MENUS_EN_ANGLAIS
RTC_DATA_ATTR bool anglais = true;
#else
RTC_DATA_ATTR bool anglais = false;
#endif
#define T(fr, en) (anglais ? (en) : (fr))

int dernierDimanche(int annee, int mois) {  // mars et octobre : 31 jours
  tmElements_t t = {};
  t.Day = 31;
  t.Month = mois;
  t.Year = CalendarYrToTm(annee);
  breakTime(makeTime(t), t);
  return 31 - (t.Wday - 1);
}
// Mode voyage : la montre suit l'heure d'une autre ville
RTC_DATA_ATTR bool voyage = false;
RTC_DATA_ATTR int32_t voyageEcart = 0;
RTC_DATA_ATTR char voyageNom[32] = "";

// Écart entre l'heure de la maison et l'heure UTC, en secondes
int ecartMaison(const tmElements_t &t) {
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
// Écart entre l'heure affichée et l'heure UTC, en secondes
int ecartUTC(const tmElements_t &t) { return voyage ? voyageEcart : ecartMaison(t); }

// Version Léger, mode économie : vrai quand le cadran montre l'heure arrondie (5 ou 10 min)
RTC_DATA_ATTR bool approx = false;
// Version Léger, sans Wi-Fi : la montre passe elle-même à l'heure d'été ou d'hiver.
// Décidé d'après l'heure UTC (en Europe, changement à 1 h UTC), pour ne pas hésiter
// pendant l'heure qui se répète en octobre.
const int32_t ECART_INCONNU = INT32_MIN;
RTC_DATA_ATTR int32_t ecartVu = ECART_INCONNU;  // écart de l'heure de la montre avec l'UTC
bool eteEurope(time_t utc) {
  tmElements_t t;
  breakTime(utc, t);
  tmElements_t d = {};
  d.Year = t.Year;
  d.Hour = 1;
  d.Month = 3;
  d.Day = dernierDimanche(tmYearToCalendar(t.Year), 3);
  time_t debut = makeTime(d);
  d.Month = 10;
  d.Day = dernierDimanche(tmYearToCalendar(t.Year), 10);
  return utc >= debut && utc < makeTime(d);
}
