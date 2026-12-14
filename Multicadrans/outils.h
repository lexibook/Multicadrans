// Boutons, mémoire, temps : la base commune des outils de montre.h.
// Chronomètre, minuteur et réveil continuent pendant le sommeil de la puce.
#pragma once
#include <Preferences.h>
#include "temps.h"

// ------------------------------------------------------------ Langue
#ifdef MENUS_EN_ANGLAIS
#define T(fr, en) en
#else
#define T(fr, en) fr
#endif

// ------------------------------------------------------------ Boutons
enum { RIEN = 0, MENU, RETOUR, HAUT, BAS, SORTIE };
struct Evt { uint8_t b; uint32_t t; bool repete; };
const uint8_t BROCHE[5] = {0, MENU_BTN_PIN, BACK_BTN_PIN, UP_BTN_PIN, DOWN_BTN_PIN};

#ifdef ARDUINO_ESP32S3_DEV  // Watchy V3 : boutons actifs à l'état bas
#define APPUYE LOW
#define MODE_BOUTON INPUT_PULLUP
#else
#define APPUYE HIGH
#define MODE_BOUTON INPUT
#endif
inline bool enfonce(uint8_t b) { return digitalRead(BROCHE[b]) == APPUYE; }

// L'appui est daté dans l'interruption : le chrono reste juste même si
// l'écran est en train de se rafraîchir.
volatile uint8_t fB[8];
volatile uint32_t fT[8];
volatile uint8_t fEcr = 0, fLec = 0;
volatile uint32_t dernierFront[5];

void ARDUINO_ISR_ATTR surBouton(void *arg) {
  uint32_t b = (uint32_t)arg, t = millis();
  uint32_t ecart = t - dernierFront[b];
  dernierFront[b] = t;
  if (ecart < 30 || digitalRead(BROCHE[b]) != APPUYE) return;  // rebond ou relâchement
  uint8_t s = (fEcr + 1) & 7;
  if (s == fLec) return;
  fB[fEcr] = b;
  fT[fEcr] = t;
  fEcr = s;
}

// ------------------------------------------------------------ Mémoire
// Conservé pendant le sommeil
RTC_DATA_ATTR int cadran = 0;
RTC_DATA_ATTR uint32_t sombres = 0;       // un bit par cadran
RTC_DATA_ATTR uint8_t revMode = 0;        // 0 coupé, 1 une fois, 2 tous les jours, 3 lun-ven
RTC_DATA_ATTR uint8_t revH = 7, revM = 0;
RTC_DATA_ATTR int64_t revRepet = 0;       // rappel (s), 0 = aucun
RTC_DATA_ATTR uint8_t revNb = 0;
RTC_DATA_ATTR int64_t derniereVerif = 0;  // s
RTC_DATA_ATTR int64_t minFin = 0;         // ms, 0 = pas en marche
RTC_DATA_ATTR int64_t minReste = 0;       // ms, en pause
RTC_DATA_ATTR int minDuree = 5;           // minutes
RTC_DATA_ATTR int64_t chrDebut = 0;       // ms, 0 = arrêté
RTC_DATA_ATTR int64_t chrCumul = 0;
RTC_DATA_ATTR int64_t chrTours[4];
RTC_DATA_ATTR int chrNbTours = 0;
RTC_DATA_ATTR int tachDist = 2;

const char *const NOM_MODE[] = {T("Coupé", "Off"), T("Une fois", "Once"), T("Tous les jours", "Every day"),
                                T("Lundi-vendredi", "Monday-Friday")};
const int DISTANCES[] = {100, 500, 1000, 5000};

// Conservé même batterie vide
void sauver() {
  Preferences p;
  p.begin("cadrans", false);
  p.putInt("cadran", cadran);
  p.putUInt("sombres", sombres);
  p.putUChar("revMode", revMode);
  p.putUChar("revH", revH);
  p.putUChar("revM", revM);
  p.putInt("minDuree", minDuree);
  p.end();
}
void charger(uint32_t sombresDefaut) {
  Preferences p;
  p.begin("cadrans", false);
  cadran = p.getInt("cadran", 0);
  sombres = p.getUInt("sombres", sombresDefaut);
  revMode = p.getUChar("revMode", 0);
  revH = p.getUChar("revH", 7);
  revM = p.getUChar("revM", 0);
  minDuree = p.getInt("minDuree", 5);
  p.end();
}

// ------------------------------------------------------------ Temps
bool synchro = false;
int64_t decalage = 0;

int64_t secondes() {
  tmElements_t t;
  Watchy::RTC.read(t);
  return (int64_t)makeTime(t);
}
// Cale millis() sur le changement de seconde de l'horloge (1 s au plus)
void synchroniser() {
  if (synchro) return;
  int64_t s = secondes(), n = s;
  uint32_t t0 = millis();
  while ((n = secondes()) == s && millis() - t0 < 1100) delay(2);
  decalage = n * 1000 - millis();
  synchro = true;
}
int64_t enMs(uint32_t t) { return decalage + t; }
int64_t maintenant() { return synchro ? enMs(millis()) : secondes() * 1000; }

// L'heure a été changée : chrono et minuteur ne doivent pas sauter avec elle
void decalerTout(int64_t ds) {
  if (minFin) minFin += ds * 1000;
  if (chrDebut) chrDebut += ds * 1000;
  if (revRepet) revRepet += ds;
  derniereVerif = 0;
  synchro = false;
}

// ------------------------------------------------------------ Capture (essais)
// Compilé avec -DESSAI : la montre obéit au port série et envoie son écran.
#ifdef ESSAI
template <typename U, typename U::type M> struct Acces { friend typename U::type lien(U) { return M; } };
struct Tampon {
  typedef uint8_t (GxEPD2_BW<WatchyDisplay, WatchyDisplay::HEIGHT>::*type)[5000];
  friend type lien(Tampon);
};
template struct Acces<Tampon, &GxEPD2_BW<WatchyDisplay, WatchyDisplay::HEIGHT>::_buffer>;
void capture() {
  const uint8_t *b = Watchy::display.*lien(Tampon());
  Serial.print("\nIMG:");
  for (int i = 0; i < 5000; i++) Serial.printf("%02x", b[i]);
  Serial.println(":FIN");
}
#endif

// Petit réveil 15 x 16
const uint8_t ICONE_REVEIL[] PROGMEM = {
  0x30, 0x18, 0x78, 0x3c, 0xe7, 0xce, 0xd8, 0x36, 0x30, 0x18, 0x21, 0x08, 0x61, 0x0c, 0x41, 0x04,
  0x41, 0x04, 0x41, 0xc4, 0x60, 0x0c, 0x20, 0x08, 0x30, 0x18, 0x18, 0x30, 0x3f, 0xf8, 0x60, 0x0c};
// Version 9 x 9 pour les cadrans sans place libre
const uint8_t ICONE_REVEIL_MINI[] PROGMEM = {0xC1, 0x80, 0xBE, 0x80, 0x49, 0x00, 0x88, 0x80, 0x8C,
                                             0x80, 0x80, 0x80, 0x41, 0x00, 0x3E, 0x00, 0x41, 0x00};
