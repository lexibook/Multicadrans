// Sommeil, pas et rappel de bouger, à partir de l'accéléromètre.
// Estimation par les mouvements du poignet : ce n'est pas un appareil médical.
#pragma once
#include <Preferences.h>

const int NUIT_MAX = 840;                   // minutes (14 h)
RTC_DATA_ATTR bool nuitActive = false;
RTC_DATA_ATTR int64_t nuitDebut = 0;        // s
RTC_DATA_ATTR int nuitNb = 0;               // minutes enregistrées
RTC_DATA_ATTR uint8_t nuitBits[NUIT_MAX / 8];  // 1 = a bougé pendant cette minute
RTC_DATA_ATTR uint32_t nuitPas = 0;
RTC_DATA_ATTR int objectif = 8000;          // pas par jour, 0 = coupé
RTC_DATA_ATTR int32_t objectifJour = 0;     // dernier jour où il a été atteint
RTC_DATA_ATTR bool rappelBouger = true;
RTC_DATA_ATTR int64_t bougeDepuis = 0;      // s
RTC_DATA_ATTR uint32_t bougePas = 0;
RTC_DATA_ATTR uint8_t bougeGestes = 0;      // minutes où le bras a changé de position
RTC_DATA_ATTR int16_t posture[3];

// ------------------------------------------------------------ Capteur
uint16_t capteurLire(uint8_t adr, uint8_t reg, uint8_t *d, uint16_t n) {
  Wire.beginTransmission(adr);
  Wire.write(reg);
  Wire.endTransmission();
  Wire.requestFrom(adr, (uint8_t)n);
  for (uint16_t i = 0; Wire.available(); i++) {
    uint8_t v = Wire.read();
    if (i < n) d[i] = v;
  }
  return 0;
}
uint16_t capteurEcrire(uint8_t adr, uint8_t reg, uint8_t *d, uint16_t n) {
  Wire.beginTransmission(adr);
  Wire.write(reg);
  Wire.write(d, n);
  return Wire.endTransmission() ? 1 : 0;
}
bool capteur(bma4_dev &d) {
  memset(&d, 0, sizeof d);
  d.dev_addr = BMA4_I2C_ADDR_PRIMARY;
  d.interface = BMA4_I2C_INTERFACE;
  d.bus_read = capteurLire;
  d.bus_write = capteurEcrire;
  d.delay = delay;
  d.read_write_len = 8;
  d.resolution = 12;
  d.feature_len = BMA423_FEATURE_SIZE;
  return bma423_init(&d) == BMA4_OK;
}
// Le capteur retient tout seul s'il a bougé (plus de 40 mg) depuis la dernière
// lecture : la montre peut dormir entre deux minutes.
bool surveillerMouvements(bool oui) {
  bma4_dev d;
  if (!capteur(d)) return false;
  bma423_anymotion_config c = {3, 82, 0};
  uint16_t e = 0;
  if (oui) e |= bma423_set_any_motion_config(&c, &d);
  e |= bma423_anymotion_enable_axis(oui ? BMA423_ALL_AXIS_EN : BMA423_ALL_AXIS_DIS, &d);
  e |= bma423_map_interrupt(BMA4_INTR1_MAP, BMA423_ANY_NO_MOTION_INT, oui ? BMA4_ENABLE : BMA4_DISABLE, &d);
  e |= bma4_set_interrupt_mode(oui ? BMA4_LATCH_MODE : BMA4_NON_LATCH_MODE, &d);
  uint8_t v;
  capteurLire(BMA4_I2C_ADDR_PRIMARY, BMA4_INT_STAT_0_ADDR, &v, 1);
  return e == 0;
}
bool aBouge() {
  uint8_t v = 0;
  capteurLire(BMA4_I2C_ADDR_PRIMARY, BMA4_INT_STAT_0_ADDR, &v, 1);
  return v & BMA423_ANY_NO_MOTION_INT;
}

// ------------------------------------------------------------ Bilan d'une nuit
bool nuitBit(int i) { return i >= 0 && i < nuitNb && (nuitBits[i / 8] >> (i % 8)) & 1; }

struct Bilan {
  int debut, fin;  // minutes depuis le début, fin exclue ; debut = -1 : pas de sommeil vu
  int dormi, reveils, agite, note;
  bool portee;
};

// Endormi = 3 minutes agitées au plus sur les 9 qui entourent la minute
bool endormi(int i) {
  int n = 0;
  for (int k = i - 4; k <= i + 4; k++) n += nuitBit(k);
  return n <= 3;
}
Bilan calculerBilan() {
  Bilan b = {-1, 0, 0, 0, 0, 0, true};
  int total = 0, suite = 0;
  for (int i = 0; i < nuitNb; i++) {
    total += nuitBit(i);
    suite = endormi(i) ? suite + 1 : 0;
    if (suite >= 10) {
      if (b.debut < 0) b.debut = i - suite + 1;
      b.fin = i + 1;
    }
  }
  b.portee = !(nuitNb >= 120 && total < 3);
  if (b.debut < 0) return b;
  int eveil = 0;
  for (int i = b.debut; i < b.fin; i++) {
    if (endormi(i)) { b.dormi++; eveil = 0; b.agite += nuitBit(i); }
    else if (++eveil == 5) b.reveils++;
  }
  // Note : part du temps vraiment dormi, moins l'agitation, moins le manque sous 7 h
  int n = 100 * b.dormi / (b.fin - b.debut);
  n -= min(30, 100 * b.agite / max(1, b.dormi));
  if (b.dormi < 420) n -= (420 - b.dormi) / 12;
  b.note = constrain(n, 0, 100);
  return b;
}

// Les 7 dernières nuits, gardées même batterie vide
struct Nuit { uint8_t jour, mois; uint16_t dormi; uint8_t note, reveils; };
int lireNuits(Nuit *n) {
  Preferences p;
  p.begin("sommeil", false);
  int o = p.getBytesLength("nuits") ? p.getBytes("nuits", n, 7 * sizeof(Nuit)) : 0;
  p.end();
  return o / sizeof(Nuit);
}
void ajouterNuit(const Nuit &x) {
  Nuit n[8];
  int nb = lireNuits(n + 1);
  n[0] = x;
  Preferences p;
  p.begin("sommeil", false);
  p.putBytes("nuits", n, min(nb + 1, 7) * sizeof(Nuit));
  p.end();
}
