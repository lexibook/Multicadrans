// Météo de 5 villes au plus, par Open-Meteo (open-meteo.com, données CC BY 4.0).
// Aucune clé : on saisit les villes dans la page de réglage Wi-Fi.
#pragma once
#include <Preferences.h>
#include <HTTPClient.h>
#include <Arduino_JSON.h>

const int NB_VILLES = 5;
const int NB_HEURES = 48;
struct Ville {
  char nom[32];
  float lat, lon;
  bool situee;        // latitude et longitude trouvées
  bool fuseau;        // écart UTC connu
  int32_t ecart;      // s, heure d'été comprise, mis à jour avec la météo
};
struct Releve {
  int64_t quand;      // s, 0 = jamais
  int8_t temp, maxi[3], mini[3];
  uint8_t code, vent, codes[3], pluie[3];
  int8_t hTemp[NB_HEURES];     // prévisions heure par heure, pour l'usage hors ligne
  uint8_t hCode[NB_HEURES];
};
RTC_DATA_ATTR Ville villes[NB_VILLES];
RTC_DATA_ATTR Releve releves[NB_VILLES];
RTC_DATA_ATTR int64_t meteoEssai = 0;   // dernière tentative pour toutes les villes
RTC_DATA_ATTR int64_t cadranEssai = 0;  // dernière tentative du cadran 7 segments
// Heure à laquelle la météo doit être prête, avant de partir (Réglages)
RTC_DATA_ATTR bool meteoAuto = true;
RTC_DATA_ATTR int16_t meteoHeure = 7 * 60;  // minutes

void sauverVilles() {
  Preferences p;
  p.begin("meteo", false);
  p.putBytes("villes", villes, sizeof villes);
  p.end();
}
// Relevés gardés même batterie vide
void sauverReleves() {
  Preferences p;
  p.begin("meteo", false);
  p.putBytes("releves", releves, sizeof releves);
  p.end();
}
void chargerVilles() {
  Preferences p;
  p.begin("meteo", false);
  bool ok = p.getBytesLength("villes") == sizeof villes && p.getBytes("villes", villes, sizeof villes) == sizeof villes;
  if (!ok || p.getBytesLength("releves") != sizeof releves || p.getBytes("releves", releves, sizeof releves) != sizeof releves)
    memset(releves, 0, sizeof releves);
  if (p.isKey("cle")) p.remove("cle");  // clé OpenWeatherMap, devenue inutile
  p.end();
  if (ok) return;
  memset(villes, 0, sizeof villes);
  strcpy(villes[0].nom, VILLE_DEPART);
  villes[0].lat = atof(LAT);
  villes[0].lon = atof(LON);
  villes[0].situee = true;
}

// À appeler avec un « Mode m(M_WIFI) » : la radio est comptée à part dans le journal
bool connecter(uint32_t ms) {  // la version de la bibliothèque peut attendre une minute
  WIFI_CONFIGURED = WiFi.begin() != WL_CONNECT_FAILED && WiFi.waitForConnectResult(ms) == WL_CONNECTED;
  compter(WIFI_CONFIGURED ? N_WIFI_OK : N_WIFI_KO);
  if (!WIFI_CONFIGURED) WiFi.mode(WIFI_OFF);
  return WIFI_CONFIGURED;
}

JSONVar telecharger(const String &url) {
  HTTPClient h;
  h.setConnectTimeout(5000);
  h.setTimeout(8000);
  JSONVar r;
  if (!h.begin(url)) return r;
  if (h.GET() == 200) r = JSON.parse(h.getString());
  h.end();
  return r;
}
bool estObjet(JSONVar &v) { return JSON.typeof(v) == "object"; }

String pourUrl(const char *s) {
  String r;
  char t[4];
  for (; *s; s++) {
    if (isalnum((uint8_t)*s)) r += *s;
    else { snprintf(t, sizeof t, "%%%02X", (uint8_t)*s); r += t; }
  }
  return r;
}
// « Nantes », « 44000 » ou « Nantes, BR » (pays en 2 lettres ; la France d'abord)
bool situer(Ville &v) {  // une ville de la liste (villes.h) est déjà située
  char nom[32], pays[3] = "FR";
  strcpy(nom, v.nom);
  if (char *c = strrchr(nom, ',')) {
    *c++ = 0;
    while (*c == ' ') c++;
    if (strlen(c) >= 2) { pays[0] = toupper(c[0]); pays[1] = toupper(c[1]); }
  }
  // 75000 ou 13000 n'existent pas dans cette base, qui connaît 75001 et 13001
  if (strlen(nom) == 5 && !strcmp(nom + 2, "000") && (!strncmp(nom, "75", 2) || !strncmp(nom, "13", 2))) nom[4] = '1';
  JSONVar j = telecharger(String("http://geocoding-api.open-meteo.com/v1/search?count=10&language=") + T("fr", "en") + "&format=json&name=" + pourUrl(nom));
  if (!estObjet(j) || !j.hasOwnProperty("results")) return false;
  JSONVar liste = j["results"];
  if (liste.length() < 1) return false;
  int k = 0;
  for (int i = 0; i < liste.length(); i++)
    if (liste[i].hasOwnProperty("country_code") && !strcmp((const char *)liste[i]["country_code"], pays)) { k = i; break; }
  v.lat = (double)liste[k]["latitude"];
  v.lon = (double)liste[k]["longitude"];
  strlcpy(v.nom, (const char *)liste[k]["name"], sizeof v.nom);
  v.situee = true;
  return true;
}
// Wi-Fi déjà connecté
bool relever(int i, int64_t maintenantS) {
  Ville &v = villes[i];
  if (!v.nom[0]) return false;
  if (!v.situee) {
    if (!situer(v)) return false;
    sauverVilles();
  }
  JSONVar j = telecharger("http://api.open-meteo.com/v1/forecast?latitude=" + String(v.lat, 3) + "&longitude=" + String(v.lon, 3) +
                          "&current=temperature_2m,weather_code,wind_speed_10m&daily=weather_code,temperature_2m_max,temperature_2m_min,"
                          "precipitation_probability_max&hourly=temperature_2m,weather_code&forecast_hours=48&timezone=auto&forecast_days=3");
  if (!estObjet(j) || !j.hasOwnProperty("current") || !j.hasOwnProperty("daily") || !j.hasOwnProperty("hourly")) return false;
  Releve r;
  JSONVar c = j["current"], d = j["daily"];
  r.temp = lround((double)c["temperature_2m"]);
  r.code = (int)c["weather_code"];
  r.vent = min(255L, lround((double)c["wind_speed_10m"]));
  for (int k = 0; k < 3; k++) {
    r.maxi[k] = lround((double)d["temperature_2m_max"][k]);
    r.mini[k] = lround((double)d["temperature_2m_min"][k]);
    r.codes[k] = (int)d["weather_code"][k];
    r.pluie[k] = JSON.typeof(d["precipitation_probability_max"][k]) == "number" ? (int)d["precipitation_probability_max"][k] : 0;
  }
  JSONVar ht = j["hourly"]["temperature_2m"], hc = j["hourly"]["weather_code"];
  if (ht.length() < NB_HEURES || hc.length() < NB_HEURES) return false;
  for (int k = 0; k < NB_HEURES; k++) {
    r.hTemp[k] = lround((double)ht[k]);
    r.hCode[k] = (int)hc[k];
  }
  r.quand = maintenantS;
  int32_t e = (int)j["utc_offset_seconds"];
  if (!v.fuseau || v.ecart != e) {
    v.fuseau = true;
    v.ecart = e;
    sauverVilles();
  }
  releves[i] = r;
  return true;
}

const char *nomTemps(uint8_t c) {
  if (c == 0) return T("Ciel clair", "Clear");
  if (c <= 2) return T("Peu nuageux", "Partly cloudy");
  if (c == 3) return T("Couvert", "Overcast");
  if (c <= 48) return T("Brouillard", "Fog");
  if (c <= 57) return T("Bruine", "Drizzle");
  if (c <= 67) return T("Pluie", "Rain");
  if (c <= 77) return T("Neige", "Snow");
  if (c <= 82) return T("Averses", "Showers");
  if (c <= 86) return T("Averses de neige", "Snow showers");
  return T("Orage", "Storm");
}
// Code OpenWeatherMap équivalent, pour les cadrans écrits pour ce service
int codeOWM(uint8_t c) {
  if (c == 0) return 800;
  if (c <= 2) return 801;
  if (c == 3) return 804;
  if (c <= 48) return 741;
  if (c <= 57) return 300;
  if (c <= 67 || (c >= 80 && c <= 82)) return 500;
  if (c <= 86) return 600;
  return 200;
}
// Temps à afficher maintenant : le relevé pendant une heure, puis la prévision
// de l'heure qu'il est. Renvoie 0 = relevé, 1 = prévision, -1 = plus rien de valable.
int tempsActuel(const Releve &r, int64_t s, int &temp, uint8_t &code) {
  if (!r.quand || s < r.quand) return -1;
  if (s - r.quand < 3600) { temp = r.temp; code = r.code; return 0; }
  int64_t h = (s - r.quand + r.quand % 3600) / 3600;
  if (h >= NB_HEURES) return -1;
  temp = r.hTemp[h];
  code = r.hCode[h];
  return 1;
}
// Toutes les villes ont-elles un relevé de moins de "age" secondes ?
bool meteoFraiche(int64_t s, int64_t age) {
  for (int i = 0; i < NB_VILLES; i++)
    if (villes[i].nom[0] && (!releves[i].quand || s < releves[i].quand || s - releves[i].quand > age)) return false;
  return true;
}
