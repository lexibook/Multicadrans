// La montre : cadrans, menu et outils.
#pragma once
#include <nvs_flash.h>
#ifdef ARDUINO_ESP32S3_DEV
#include <driver/rtc_io.h>
#endif
#include "outils.h"
#include "page.h"
#include "a_accueil.h"

class Montre : public Watchy {
  using Watchy::Watchy;

 public:
  // ---------------------------------------------------------- Cadrans
  void drawWatchFace() override {
    compter(N_ECRANS);
    if (cadran < 0 || cadran >= NB) cadran = 0;
    const FicheCadran &f = CADRANS[cadran];
    inverse = (sombres >> cadran) & 1;
    f.c->currentTime = currentTime;
    int64_t avant = secondes();
    uint32_t t0 = millis();
    f.c->drawWatchFace();  // le 7 segments peut remettre l'heure par Internet
    int64_t saut = secondes() - avant - (millis() - t0) / 1000;
    if (saut > 2 || saut < -2) decalerTout(saut);
    if (revMode || revRepet) {
      uint16_t encre = NOIR, fond = BLANC;
      if (f.mini) {
        display.fillRect(f.x - 1, f.y - 1, 11, 11, fond);
        display.drawBitmap(f.x, f.y, ICONE_REVEIL_MINI, 9, 9, encre);
      } else {
        display.fillRoundRect(f.x - 2, f.y - 2, 19, 20, 3, fond);
        display.drawBitmap(f.x, f.y, ICONE_REVEIL, 15, 16, encre);
      }
    }
#ifdef LEGER
    if (approx && !f.dessineEnviron) marqueEnviron(f);
#endif
    inverse = false;  // les menus restent normaux
  }

  void afficherCadran(bool partiel) {
    RTC.read(currentTime);
    showWatchFace(partiel);
  }

  // ---------------------------------------------------------- Sortie de sommeil
  void demarrer() {
#ifdef LEGER
    leger();  // ne revient pas
#endif
    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    uint64_t touches = esp_sleep_get_ext1_wakeup_status();
    if (cause != ESP_SLEEP_WAKEUP_EXT0 && cause != ESP_SLEEP_WAKEUP_EXT1 && cause != ESP_SLEEP_WAKEUP_TIMER) {
      uint32_t d = 0;
      for (int i = 0; i < NB; i++)
        if (CADRANS[i].sombreAuDepart) d |= 1u << i;
      charger(d);
      if (montreNeuve) decouverte();  // image d'accueil, puis sommeil jusqu'au premier appui (ne revient pas)
      init();  // démarrage complet, puis sommeil (ne revient pas)
    }
#ifdef ARDUINO_ESP32S3_DEV
    Wire.begin(WATCHY_V3_SDA, WATCHY_V3_SCL);
#else
    Wire.begin(SDA, SCL);
#endif
    RTC.init();
    compter(N_REVEILS);
    display.epd2.initWatchy();
    display.epd2.setBusyCallback(0);  // pas de mini-sommeil : il ferait rater des appuis
    for (uint32_t b = MENU; b <= BAS; b++) {
      pinMode(BROCHE[b], MODE_BOUTON);
      dernierFront[b] = millis();
      attachInterruptArg(BROCHE[b], surBouton, (void *)b, CHANGE);
    }
    if (guideEtape) guide();  // guide de démarrage en cours (ne revient pas)
    if (cause == ESP_SLEEP_WAKEUP_EXT1) {
      if (!echeances()) appui(touches);
      dormir();
    }
#ifdef ARDUINO_ESP32S3_DEV
    // V3 : le minuteur interne donne les minutes, EXT0 signale l'USB
    if (cause == ESP_SLEEP_WAKEUP_EXT0) {
      pinMode(USB_DET_PIN, INPUT);
      USB_PLUGGED_IN = digitalRead(USB_DET_PIN) == 1;
      if (!echeances()) afficherCadran(true);
    } else {
      tic();
    }
#else
    // V1 / V1.5 / V2 : l'horloge donne les minutes, le minuteur interne la fin du minuteur
    if (cause == ESP_SLEEP_WAKEUP_EXT0) {
      tic();
    } else {
      finirMinuteur(2000);
    }
#endif
    dormir();
  }

  void tic() {
    Mode m(nuitActive ? M_NUIT : M_CADRAN);
    RTC.read(currentTime);
    chaqueMinute();
    if (echeances()) return;
    afficherCadran(true);
    if (vibreHeure && !nuitActive && currentTime.Minute == 0) vibMotor(75, 4);  // top horaire
    meteoDuMatin();
  }

  // La météo doit être prête à l'heure choisie : premier essai 30 minutes
  // avant, puis toutes les 8 minutes tant que toutes les villes n'ont pas répondu.
  void meteoDuMatin() {
    if (!meteoAuto || (!auMenu(5) && CADRANS[cadran].c != &c7seg)) return;  // météo affichée nulle part
    int reste = (meteoHeure - currentTime.Hour * 60 - currentTime.Minute + 1440) % 1440;
    if (reste > 30 || (minFin && minFin - maintenant() < 120000)) return;
    int64_t s = secondes();
    if (meteoFraiche(s, (31 - reste) * 60)) return;
    if (meteoEssai && s >= meteoEssai && s - meteoEssai < 470) return;
    meteoEssai = s;
    vider();
    int avantWifi = basculer(M_WIFI);
    if (connecter(20000)) {
      for (int i = 0; i < NB_VILLES; i++) relever(i, secondes());
      sauverReleves();
      echeances();  // un réveil tombé pendant la connexion
      RTC.read(currentTime);
      int64_t avant = secondes();
      uint32_t t0 = millis();
      if (syncNTP(ecartUTC(currentTime))) {
        int64_t saut = secondes() - avant - (millis() - t0) / 1000;
        if (saut > 2 || saut < -2) decalerTout(saut);
      }
    }
    WiFi.mode(WIFI_OFF);
    basculer(avantWifi);
    if (prendre().b == MENU) { menu(); vider(); }
    else afficherCadran(true);
  }

  // ---------------------------------------------------------- Santé
  void chaqueMinute() {
    int64_t s = secondes();
    uint32_t pas = sensor.getCounter();
    if (suivreJour(s, pas)) {  // nouveau jour
      sensor.resetStepCounter();
      pas = 0;
    }
    if (journalActif && (currentTime.Minute == 0 || !jour.mv[currentTime.Hour])) {
      jour.suivi = true;
      jour.mv[currentTime.Hour] = getBatteryVoltage() * 1000;
    }
    if (currentTime.Minute == 0) sauverJour();
    if (nuitActive) {
      bool m = aBouge();
      int i = (s - nuitDebut) / 60 - 1;
      if (i >= 0 && i < NUIT_MAX) {
        if (m) nuitBits[i / 8] |= 1 << (i % 8);
        nuitNb = i + 1;
      }
      // arrêt oublié : 250 pas en 10 minutes, ou 14 h
      if (i % 10 == 0) {
        if (i >= NUIT_MAX || (i > 180 && pas > nuitPas && pas - nuitPas >= 250)) finirNuit();
        nuitPas = pas;
      }
      bougeDepuis = 0;
      return;
    }
    int32_t jour = s / 86400;
    if (objectif && objectifJour != jour && pas >= (uint32_t)objectif) {
      objectifJour = jour;
      char t[20];
      snprintf(t, sizeof t, T("%d pas", "%d steps"), objectif);
      annoncer(T("Objectif atteint", "Goal reached"), t);
    }
    if (journalPlein && currentTime.Hour == 10 && currentTime.Minute == 0)
      annoncer(T("Synchroniser", "Please sync"), T("journal plein", "log is full"));
    if (!rappelBouger || currentTime.Hour < 9 || currentTime.Hour >= 21) { bougeDepuis = 0; return; }
    Accel a;
    if (sensor.getAccel(a)) {
      if (abs(a.x - posture[0]) + abs(a.y - posture[1]) + abs(a.z - posture[2]) > 150 && bougeGestes < 250) bougeGestes++;
      posture[0] = a.x; posture[1] = a.y; posture[2] = a.z;
    }
    if (!bougeDepuis || s < bougeDepuis || pas < bougePas || pas - bougePas >= 50) {
      bougeDepuis = s; bougePas = pas; bougeGestes = 0;
    } else if (s - bougeDepuis >= 3600) {
      bool portee = bougeGestes >= 4;  // posée sur une table, elle ne dit rien
      bougeDepuis = s; bougePas = pas; bougeGestes = 0;
      if (portee) annoncer(T("Bouger un peu !", "Time to move!"), T("1 h sans marcher", "1 h sitting"));
    }
  }
  void annoncer(const char *a, const char *b) {
    ecran(nullptr);
    centre(a, 90);
    centre(b, 120);
    display.display(true);
    vibMotor(150, 4);
    attendreAppui(8000);
    afficherCadran(false);
  }
  void attendreAppui(uint32_t ms) {
    vider();
    uint32_t t0 = millis();
    while (millis() - t0 < ms && prendre().b == RIEN) delay(10);
    vider();
  }

  void commencerNuit() {
    memset(nuitBits, 0, sizeof nuitBits);
    nuitNb = 0;
    nuitDebut = secondes();
    nuitPas = sensor.getCounter();
    nuitActive = true;
    surveillerMouvements(true);
  }
  void finirNuit() {
    nuitActive = false;
    surveillerMouvements(false);
    Bilan b = calculerBilan();
    if (b.portee && b.dormi >= 60) {
      tmElements_t t;
      breakTime((time_t)(nuitDebut + b.fin * 60), t);
      ajouterNuit({t.Day, t.Month, (uint16_t)b.dormi, (uint8_t)b.note, (uint8_t)b.reveils});
      if (suivreJour(secondes(), sensor.getCounter())) sensor.resetStepCounter();
      if (b.dormi > jour.nDormi) {  // la plus longue du jour, si on fait aussi la sieste
        jour.nFin = t.Hour * 60 + t.Minute;
        breakTime((time_t)(nuitDebut + b.debut * 60), t);
        jour.nDebut = t.Hour * 60 + t.Minute;
        jour.nDormi = b.dormi;
        jour.nAgite = b.agite;
        jour.nReveils = min(b.reveils, 255);
        jour.nNote = b.note;
        sauverJour();
      }
    }
  }
  void dessinerBilan() {
    char t[32];
    Bilan b = calculerBilan();
    ecran(T("Sommeil", "Sleep"));
    if (!b.portee || b.debut < 0) {
      centre(!nuitNb ? T("Pas de nuit", "No night yet") : b.portee ? T("Nuit trop courte", "Too short") : T("Aucun mouvement", "No movement"), 95);
      if (!b.portee) centre(T("montre portée ?", "watch worn?"), 120);
      return;
    }
    tmElements_t d, f;
    breakTime((time_t)(nuitDebut + b.debut * 60), d);
    breakTime((time_t)(nuitDebut + b.fin * 60), f);
    snprintf(t, sizeof t, "%02d:%02d - %02d:%02d", d.Hour, d.Minute, f.Hour, f.Minute);
    centre(t, 62);
    snprintf(t, sizeof t, "%d:%02d", b.dormi / 60, b.dormi % 60);
    chiffres(t, 98, &DSEG7_Classic_Bold_25);
    snprintf(t, sizeof t, T("Qualité %d/100", "Quality %d/100"), b.note);
    centre(t, 120);
    snprintf(t, sizeof t, b.reveils > 1 ? T("%d réveils", "%d wake-ups") : T("%d réveil", "%d wake-up"), b.reveils);
    centre(t, 139);
    // agitation au fil de la nuit
    const int L = 190, H = 24, Y = 174;
    display.drawFastHLine(5, Y, L, ENCRE);
    for (int x = 0; x < L; x++) {
      int i0 = x * nuitNb / L, n = 0;
      for (int i = i0 - 3; i <= i0 + 3; i++) n += nuitBit(i);
      if (n) display.drawFastVLine(5 + x, Y - n * H / 7, n * H / 7, ENCRE);
    }
  }
  void dessinerNuits() {
    Nuit n[7];
    int nb = lireNuits(n);
    ecran(T("7 nuits", "7 nights"));
    if (!nb) centre(T("Pas de nuit", "No night yet"), 100);
    for (int i = 0; i < nb; i++) {
      char t[32];
      snprintf(t, sizeof t, "%02d/%02d %2dh%02d %3d", n[i].jour, n[i].mois, n[i].dormi / 60, n[i].dormi % 60, n[i].note);
      centre(t, 64 + i * 18);
    }
  }
  bool sommeil() {
    int vue = 0;  // 0 accueil, 1 bilan, 2 les 7 nuits
    while (true) {
      if (vue == 1) dessinerBilan();
      else if (vue == 2) dessinerNuits();
      else {
        ecran(T("Sommeil", "Sleep"));
        if (nuitActive) {
          tmElements_t t;
          breakTime((time_t)nuitDebut, t);
          char h[24];
          snprintf(h, sizeof h, T("depuis %02d:%02d", "since %02d:%02d"), t.Hour, t.Minute);
          centre(T("Nuit en cours", "Night running"), 90);
          centre(h, 115);
        } else {
          centre(T("Au coucher :", "At bedtime:"), 90);
          ligneB(T("[Menu] : départ.", "[Menu]: start."), 115);
        }
      }
      if (vue) etiquettes(T("retour", "back"), "menu", "", "");
      else etiquettes(T("retour", "back"), nuitActive ? T("arrêt", "stop") : T("départ", "start"), nuitActive ? "" : T("bilan", "report"), T("7 nuits", "7 nights"));
      display.display(false);
      Evt e = lire(30000);
      if (e.b == SORTIE || e.b == RIEN) return false;
      if (vue) {
        if (e.b == MENU) return true;
        if (e.b == RETOUR) vue = 0;
        continue;
      }
      if (e.b == RETOUR) return true;
      if (e.b == HAUT && !nuitActive) vue = 1;
      if (e.b == BAS) vue = 2;
      if (e.b == MENU) {
        if (!nuitActive) { commencerNuit(); return false; }
        finirNuit();
        vue = 1;
      }
    }
  }

  // Si le minuteur se termine d'ici "marge" ms, attend éveillé la seconde exacte
  void finirMinuteur(int64_t marge) {
    while (minFin) {
      int64_t reste = minFin - maintenant();
      if (reste > marge) return;
      if (reste <= 0) { echeances(); return; }
      Evt e = prendre();
      if (e.b == MENU) { menu(); vider(); }
      delay(10);
    }
  }

  // Menu : appui simple. Les trois autres : appui long (1 s), pour que rien
  // ne se lance tout seul au poignet.
  void appui(uint64_t touches) {
    if (touches & MENU_BTN_MASK) { vider(); menu(); return; }
    uint8_t b = (touches & UP_BTN_MASK) ? HAUT : (touches & DOWN_BTN_MASK) ? BAS : (touches & BACK_BTN_MASK) ? RETOUR : RIEN;
    if (b == RIEN) return;
    while (enfonce(b)) {
      if (millis() > 1000) { raccourci(b); return; }
      delay(10);
    }
  }
  void raccourci(uint8_t b) {
    if (!auMenu(b == HAUT ? 1 : b == BAS ? 2 : 3)) return;  // outil masqué
    vibMotor(60, 2);
    vider();
    if (b == HAUT) chrono();
    else if (b == BAS) minuteur();
    else reglerReveil();
    afficherCadran(false);
  }

  void dormir() {
#ifdef ESSAI
    boucleEssai();
#endif
    uint32_t t0 = millis();
    while (millis() - t0 < 5000 && (enfonce(1) || enfonce(2) || enfonce(3) || enfonce(4))) delay(10);
#ifdef ARDUINO_ESP32S3_DEV
    finirMinuteur(60000);  // deepSleep() réserve le minuteur interne : on reste éveillé la dernière minute
#else
    if (minFin) {
      int64_t reste = minFin - maintenant();
      if (reste < 50) reste = 50;
      esp_sleep_enable_timer_wakeup((uint64_t)reste * 1000);
    }
#endif
    basculer(M_CADRAN);
    deepSleep();
  }

  // ---------------------------------------------------------- Échéances
  // Vrai si quelque chose a sonné (le cadran est alors réaffiché)
  bool echeances() {
    if (minFin && maintenant() >= minFin) {
      minFin = 0;
      minReste = 0;
      sonner(T("Minuteur", "Timer"), false);
      afficherCadran(false);
      return true;
    }
    int64_t s = secondes();
    bool ok = false;
    if (revRepet && s >= revRepet) { revRepet = 0; ok = true; }
    if (revMode) {
      tmElements_t t;
      breakTime((time_t)s, t);
      int64_t heure = s - t.Hour * 3600 - t.Minute * 60 - t.Second + revH * 3600 + revM * 60;
      int64_t depuis = (derniereVerif == 0 || s < derniereVerif || s - derniereVerif > 3600) ? s - t.Second - 1 : derniereVerif;
      bool jour = revMode != 3 || (t.Wday >= 2 && t.Wday <= 6);
      if (jour && heure > depuis && heure <= s) {
        ok = true;
        revNb = 0;
        if (revMode == 1) { revMode = 0; sauver(); }
      }
    }
    derniereVerif = s;
    if (!ok) return false;
    if (sonner(T("Réveil", "Alarm"), true) && revNb < 4) {
      revNb++;
      revRepet = secondes() + 300;
    } else {
      revNb = 0;
      if (nuitActive && s - nuitDebut > 3 * 3600) {  // réveil arrêté : bilan de la nuit
        finirNuit();
        dessinerBilan();
        display.display(false);
        attendreAppui(30000);
      }
    }
    afficherCadran(false);
    return true;
  }

  // Vibre jusqu'à un appui (1 min au plus). Vrai = à répéter dans 5 min.
  bool sonner(const char *titre, bool reveil) {
    Mode m(M_SONNERIE);
    RTC.read(currentTime);
    ecran(titre);
    grand(currentTime.Hour, currentTime.Minute, 120);
    if (reveil) {
      etiquettes(T("arrêt", "stop"), T("arrêt", "stop"), "+5 min", "+5 min");
    } else {
      centre(T("Terminé !", "Done!"), 155);
      etiquettes("ok", "ok", "ok", "ok");
    }
    pinMode(VIB_MOTOR_PIN, OUTPUT);
    digitalWrite(VIB_MOTOR_PIN, HIGH);
    display.display(true);
    vider();
    uint32_t t0 = millis();
    uint8_t b = RIEN;
    while (b == RIEN && millis() - t0 < 60000) {
      uint32_t p = (millis() - t0) % 1600;  // deux coups, une pause
      digitalWrite(VIB_MOTOR_PIN, (p > 300 && p < 650) || (p > 800 && p < 1150));
      b = prendre().b;
      delay(5);
    }
    digitalWrite(VIB_MOTOR_PIN, LOW);
    vider();
    return reveil && (b == RIEN || b == HAUT || b == BAS);
  }

  // ---------------------------------------------------------- Lecture des boutons
  uint8_t dernier = RIEN;
  uint32_t dernierT = 0, derniereEch = 0;

  void vider() { fLec = fEcr; dernier = RIEN; }

  Evt prendre() {
#ifdef ESSAI
    if (Serial.available()) {
      char c = Serial.read();
      if (c == 'p') capture();
      uint8_t b = c == 'm' ? MENU : c == 'r' ? RETOUR : c == 'h' ? HAUT : c == 'b' ? BAS : RIEN;
      if (b) return {b, (uint32_t)millis(), false};
    }
#endif
    if (fLec == fEcr) return {RIEN, 0, false};
    Evt e = {fB[fLec], fT[fLec], false};
    fLec = (fLec + 1) & 7;
    compter(N_APPUIS);
    dernier = e.b;
    dernierT = e.t;
#ifdef ESSAI
    Serial.printf("\nDOIGT %d\n", e.b);
#endif
    return e;
  }
  // maintien : un bouton haut/bas gardé enfoncé se répète
  Evt lire(uint32_t maxi, bool maintien = false) {
    uint32_t t0 = millis();
    do {
      if (millis() - derniereEch > 300) {
        derniereEch = millis();
        if (echeances()) { vider(); return {SORTIE, 0, false}; }
      }
      Evt e = prendre();
      if (e.b != RIEN) return e;
      if (maintien && (dernier == HAUT || dernier == BAS) && millis() - dernierT > 600) {
        if (enfonce(dernier)) return {dernier, (uint32_t)millis(), true};
        dernier = RIEN;
      }
      delay(5);
    } while (millis() - t0 < maxi);
    return {RIEN, 0, false};
  }

  // ---------------------------------------------------------- Dessin
  // Les polices n'ont pas d'accents : on les trace au-dessus de la lettre
  static String sansAccent(const char *s) {
    String r;
    for (; *s; s++) {
      if ((uint8_t)*s == 0xC3) {
        uint8_t k = *++s;
        if (!k) break;
        bool maj = k < 0xA0;
        char l = "aaaaaaaceeeeiiiidnooooo/ouuuuyby"[k & 31];
        r += maj ? (char)toupper(l) : l;
      } else if ((uint8_t)*s >= 0x80) {  // autre caractère : un seul « ? »
        while (((uint8_t)s[1] & 0xC0) == 0x80) s++;
        r += '?';
      } else {
        r += *s;
      }
    }
    return r;
  }
  void texte(const char *s, int x, int y, uint16_t coul = ENCRE) {
    display.setFont(&FreeMonoBold9pt7b);
    display.setTextColor(coul);
    display.setTextWrap(false);
    display.setCursor(x, y);
    display.print(sansAccent(s));
    display.setTextWrap(true);
    for (int col = 0; *s; s++, col++) {
      if ((uint8_t)*s != 0xC3) {
        if ((uint8_t)*s >= 0x80) while (((uint8_t)s[1] & 0xC0) == 0x80) s++;
        continue;
      }
      uint8_t k = *++s;
      if (!k) break;
      int cx = x + col * 11 + 5, cy = y - 12;
      if (k == 0xA7 || k == 0x87) {  // ç Ç : la cédille sous la ligne
        display.drawPixel(cx, y + 1, coul);
        display.drawPixel(cx + 1, y + 2, coul);
        display.drawLine(cx - 1, y + 3, cx, y + 3, coul);
        continue;
      }
      if (k == 0x80 || k == 0x88 || k == 0x89) { k += 0x20; cy = y - 15; }  // À È É : accent plus haut
      if (k != 0xA9 && k != 0xA8 && k != 0xA0 && k != 0xB9 && k != 0xA2 && k != 0xAA && k != 0xAE && k != 0xB4 && k != 0xBB) continue;
      for (int i = 0; i < 2; i++) {
        if (k == 0xA9) display.drawLine(cx - 1 + i, cy + 2, cx + 1 + i, cy, coul);                          // é
        else if (k == 0xA8 || k == 0xA0 || k == 0xB9) display.drawLine(cx - 1 + i, cy, cx + 1 + i, cy + 2, coul);        // è à
        else {                                                                                              // ê û
          display.drawLine(cx - 2, cy + 2 - i, cx, cy - i, coul);
          display.drawLine(cx, cy - i, cx + 2, cy + 2 - i, coul);
        }
      }
    }
  }
  int largeur(const char *s) { return sansAccent(s).length() * 11; }
  void centre(const char *s, int y, uint16_t coul = ENCRE) { texte(s, 100 - largeur(s) / 2, y, coul); }
  void droite(const char *s, int y, uint16_t coul = ENCRE, int bord = 197) { texte(s, bord - largeur(s), y, coul); }
  // Une ligne d'explication : ce qui est entre crochets ([Menu]) est un nom de bouton,
  // écrit en négatif dans un pavé. x < 0 : ligne centrée.
  void ligneB(const char *s, int y, int x = -1) {
    char seg[40];
    if (x < 0) {
      int n = 0;
      for (const char *p = s; *p && n < (int)sizeof seg - 1; p++)
        if (*p != '[' && *p != ']') seg[n++] = *p;
      seg[n] = 0;
      x = 100 - largeur(seg) / 2;
    }
    while (*s) {
      bool pave = *s == '[';
      if (pave) s++;
      int n = 0;
      while (*s && *s != (pave ? ']' : '[') && n < (int)sizeof seg - 1) seg[n++] = *s++;
      seg[n] = 0;
      if (pave && *s == ']') s++;
      int w = largeur(seg);
      if (pave) {
        display.fillRect(x - 3, y - 12, w + 5, 16, ENCRE);
        texte(seg, x, y, FOND);
      } else {
        texte(seg, x, y, ENCRE);
      }
      x += w;
    }
  }

  void ecran(const char *titre) {
    compter(N_ECRANS);
    display.setFullWindow();
    display.fillScreen(FOND);
    if (titre) centre(titre, 42);
  }
  // Ce que fait chaque bouton, écrit à côté de lui
  void etiquettes(const char *hautG, const char *basG, const char *hautD, const char *basD) {
    texte(hautG, 3, 14);
    texte(basG, 3, 194);
    droite(hautD, 14);
    droite(basD, 194);
  }
  void chiffres(const char *t, int y, const GFXfont *police) {
    display.setFont(police);
    display.setTextColor(ENCRE);
    int16_t x1, y1;
    uint16_t w, h;
    display.getTextBounds(t, 0, y, &x1, &y1, &w, &h);
    display.setCursor(100 - w / 2 - x1, y);
    display.print(t);
  }
  void grand(int a, int b, int y) {
    char t[16];
    snprintf(t, sizeof t, "%02d:%02d", a, b);
    chiffres(t, y, &DSEG7_Classic_Bold_53);
  }
  void duree(int64_t ms, int y) {  // mm:ss, ou h:mm:ss au-delà d'une heure
    int s = ms / 1000;
    if (s < 3600) { grand(s / 60, s % 60, y); return; }
    char t[24];
    snprintf(t, sizeof t, "%d:%02d:%02d", s / 3600, (s / 60) % 60, s % 60);
    chiffres(t, y - 12, &DSEG7_Classic_Bold_25);
  }

  // ---------------------------------------------------------- Menus
  // Renvoie le choix, -1 pour retour, -2 pour revenir à l'heure
  int liste(const char *const *noms, const char *const *infos, int n, int choix, bool complet) {
    while (true) {
      ecran(nullptr);
      int premier = n > 7 ? constrain(choix - 3, 0, n - 7) : 0;  // 7 lignes visibles
      if (n > 7) display.fillRect(198, premier * 200 / n, 2, 7 * 200 / n, ENCRE);
      for (int i = premier; i < n && i < premier + 7; i++) {
        int y = 20 + (i - premier) * 27;
        bool c = i == choix;
        if (c) display.fillRect(0, y - 18, n > 7 ? 196 : 200, 26, ENCRE);
        texte(noms[i], 5, y, c ? FOND : ENCRE);
        if (infos && infos[i]) droite(infos[i], y, c ? FOND : ENCRE, n > 7 ? 193 : 197);
      }
      display.display(!complet);
      complet = false;
      Evt e = lire(20000);
      if (e.b == SORTIE || e.b == RIEN) return -2;
      while (e.b == HAUT || e.b == BAS) {  // plusieurs appuis rapides : on ne redessine qu'une fois
        choix = (choix + (e.b == HAUT ? n - 1 : 1)) % n;
        e = prendre();
      }
      if (e.b == MENU) return choix;
      if (e.b == RETOUR) return -1;
    }
  }

  void menu() {
    Mode m(M_MENU);
    int choix = 0;  // rang dans NOM_MENU
    bool suite = true;
    while (suite) {
      char rev[8];
      snprintf(rev, sizeof rev, "%02d:%02d", revH, revM);
      const char *marche = T("marche", "on");
      const char *infos[NB_MENU] = {nullptr, chrDebut ? marche : nullptr, minFin ? marche : minReste ? "pause" : nullptr,
                              revMode ? rev : nullptr, nuitActive ? marche : nullptr, nullptr, voyage ? T("voy.", "trip") : nullptr, nullptr, nullptr};
      const char *noms[NB_MENU], *vus[NB_MENU];
      int rang[NB_MENU], n = 0, place = 0;
      for (int i = 0; i < NB_MENU; i++) {
        if (!auMenu(i)) continue;
        if (i == choix) place = n;
        noms[n] = NOM_MENU[i];
        vus[n] = infos[i];
        rang[n++] = i;
      }
      int r = liste(noms, vus, n, place, true);
      if (r < 0) break;
      choix = rang[r];
      switch (choix) {
        case 0: suite = choisirCadran(); break;
        case 1: suite = chrono(); break;
        case 2: suite = minuteur(); break;
        case 3: suite = reglerReveil(); break;
        case 4: suite = sommeil(); break;
        case 5: suite = meteo(); break;
        case 6: suite = heuresMonde(); break;
        case 7: suite = tachymetre(); break;
        case 8: suite = reglages(); break;
      }
    }
    afficherCadran(false);
  }

  // Les écrans renvoient vrai pour revenir au menu, faux pour revenir à l'heure.

  // Choix du cadran : haut / bas changent de cadran, retour passe en clair ou sombre,
  // menu valide. Les boutons sont notés dans les coins, en clignotant (1,5 s affichés,
  // 1,5 s cachés) pour laisser voir le cadran en entier. Seul menu valide : sans appui,
  // le menu Cadrans rend l'ancien cadran au bout d'une minute ; le guide attend.
  bool choisirCadran(bool dansGuide = false) {
    const int avantC = cadran;
    const uint32_t avantS = sombres;
    bool marques = true, complet = true;
    uint32_t dernier = millis();
    while (true) {
      RTC.read(currentTime);
      display.setFullWindow();
      drawWatchFace();
      if (marques) marquesChoix();
      display.display(!complet);
      complet = false;
      Evt e = lire(1500);
      if (e.b == SORTIE && !dansGuide) break;  // une sonnerie : retour à l'heure, sans changement
      if (e.b == SORTIE) { complet = marques = true; dernier = millis(); continue; }
      if (e.b == RIEN) {
        if (millis() - dernier < (dansGuide ? 180000u : 60000u)) { marques = !marques; continue; }
        cadran = avantC;
        sombres = avantS;
        if (dansGuide) abandonGuide();  // ne revient pas
        break;
      }
      dernier = millis();
      bool change = false;
      while (e.b == HAUT || e.b == BAS || e.b == RETOUR) {
        if (e.b == HAUT) cadran = (cadran + NB - 1) % NB;
        if (e.b == BAS) cadran = (cadran + 1) % NB;
        if (e.b == RETOUR) sombres ^= 1u << cadran;
        change = true;
        e = prendre();
      }
      if (e.b == MENU) { sauver(); return true; }
      if (change) complet = marques = true;  // nouveau cadran : écran rafraîchi en entier, boutons affichés
    }
    cadran = avantC;
    sombres = avantS;
    return false;
  }
  // Les boutons du choix du cadran, blanc sur noir bordé de blanc : lisibles sur tous les cadrans
  void marque(const char *t, int x, int y, bool aDroite = false) {
    int w = largeur(t);
    if (aDroite) x -= w;
    display.fillRect(x - 4, y - 14, w + 8, 20, GxEPD_WHITE);
    display.fillRect(x - 3, y - 13, w + 6, 18, GxEPD_BLACK);
    texte(t, x, y, GxEPD_WHITE);
  }
  void marquesChoix() {
    char n[8];
    snprintf(n, sizeof n, "%d/%d", cadran + 1, NB);
    marque((sombres >> cadran) & 1 ? T("clair", "light") : T("sombre", "dark"), 4, 15);
    marque("^", 196, 15, true);
    marque("ok", 4, 194);
    marque("v", 196, 194, true);
    marque(n, 100 - largeur(n) / 2, 194);
  }

  bool chrono() {
    Mode m(M_CHRONO);
    bool complet = true;
    uint32_t actif = millis();
    while (true) {
      int64_t v = chrCumul + (chrDebut ? maintenant() - chrDebut : 0);
      ecran(T("Chronomètre", "Stopwatch"));
      duree(v, 110);
      char t[40];
      if (!chrDebut && v) {
        snprintf(t, sizeof t, ".%02d", (int)(v / 10 % 100));
        centre(t, 130);
      }
      for (int i = 0; i < 2 && i < chrNbTours; i++) {
        int n = chrNbTours - i;
        int64_t tv = chrTours[(n - 1) % 4];
        snprintf(t, sizeof t, "%d) %d:%02d.%02d", n, (int)(tv / 60000), (int)(tv / 1000 % 60), (int)(tv / 10 % 100));
        centre(t, 150 + i * 19);
      }
      etiquettes(T("retour", "back"), "menu", chrDebut ? "stop" : T("départ", "start"), chrDebut ? T("tour", "lap") : T("zéro", "reset"));
      display.display(!complet);
      complet = false;
      synchroniser();
      uint32_t attente = chrDebut ? 1000 - (uint32_t)((maintenant() - chrDebut + chrCumul) % 1000) : 60000;
      Evt e = lire(attente);
      if (e.b == SORTIE) return false;
      if (e.b != RIEN) actif = millis();
      if (e.b == MENU) return true;
      if (e.b == RETOUR) return false;
      int64_t te = enMs(e.t);
      if (e.b == HAUT) {
        if (chrDebut) { chrCumul += te - chrDebut; chrDebut = 0; }
        else chrDebut = te;
      }
      if (e.b == BAS) {
        if (chrDebut) { chrTours[chrNbTours % 4] = chrCumul + te - chrDebut; chrNbTours++; }
        else { chrCumul = 0; chrNbTours = 0; }
      }
      if (millis() - actif > (chrDebut ? 180000u : 59000u)) return false;  // il continue en arrière-plan
    }
  }

  bool minuteur() {
    Mode m(M_MINUTEUR);
    bool complet = true;
    int repetitions = 0;
    uint32_t actif = millis();
    while (true) {
      bool regle = !minFin && !minReste;
      ecran(T("Minuteur", "Timer"));
      int64_t r = minFin ? minFin - maintenant() : minReste;
      if (r < 0) r = 0;
      duree(regle ? minDuree * 1000LL : r + 999, 120);
      if (!minFin && minReste) centre(T("en pause", "paused"), 155);
      if (regle) etiquettes(T("retour", "back"), T("départ", "start"), "+", "-");
      else etiquettes(T("retour", "back"), minFin ? "pause" : T("reprise", "resume"), "", T("annuler", "cancel"));
      display.display(!complet);
      complet = false;
      synchroniser();
      uint32_t attente = 30000;
      if (minFin) {
        int64_t q = minFin - maintenant();
        attente = q > 0 ? (uint32_t)(q % 1000) + 1 : 1;
      }
      Evt e = lire(attente, regle);
      if (e.b == SORTIE) return false;
      if (e.b != RIEN) actif = millis();
      if (e.b == RETOUR) return false;
      if (regle) {
        while (e.b == HAUT || e.b == BAS) {
          // bouton gardé enfoncé : de minute en minute, puis de 5 en 5
          repetitions = e.repete ? repetitions + 1 : 0;
          int pas = !e.repete ? minPas : repetitions < 6 ? 60 : 300;
          minDuree = e.b == HAUT ? (minDuree / pas + 1) * pas : (minDuree - 1) / pas * pas;
          minDuree = constrain(minDuree, (int)minPas, 36000);
          e = prendre();
        }
        if (e.b == MENU) { minFin = enMs(e.t) + minDuree * 1000LL; sauver(); }
      } else if (e.b == MENU) {
        if (minFin) { minReste = max<int64_t>(1, minFin - enMs(e.t)); minFin = 0; }
        else { minFin = enMs(e.t) + minReste; minReste = 0; }
      } else if (e.b == BAS) {
        minFin = minReste = 0;
      }
      if (millis() - actif > 29000) return false;  // il continue en arrière-plan
    }
  }

  // Réglage de valeurs : haut/bas change, menu = suivant, retour = précédent
  void champ(const char *t, int x, int y, bool actif) {
    if (actif) display.fillRect(x - 4, y - 16, largeur(t) + 8, 23, ENCRE);
    texte(t, x, y, actif ? FOND : ENCRE);
  }
  void souligner(int c) { display.fillRect(c == 0 ? 8 : 112, 122, 82, 5, ENCRE); }

  bool reglerReveil() {
    int m = revMode, h = revH, mn = revM, c = 0;
    bool complet = true;
    while (true) {
      ecran(T("Réveil", "Alarm"));
      grand(h, mn, 113);
      if (c > 0) souligner(c - 1);
      champ(NOM_MODE[m], 100 - largeur(NOM_MODE[m]) / 2, 154, c == 0);
      etiquettes(T("retour", "back"), c == 2 || m == 0 ? T("valider", "ok") : T("suite", "next"), "+", "-");
      display.display(!complet);
      complet = false;
      Evt e = lire(30000, true);
      if (e.b == RIEN || e.b == SORTIE) return false;
      while (e.b == HAUT || e.b == BAS) {
        int s = e.b == HAUT ? 1 : -1;
        if (c == 0) m = (m + s + 4) % 4;
        if (c == 1) h = (h + s + 24) % 24;
        if (c == 2) mn = (mn + s * (e.repete ? 5 : 1) + 60) % 60;
        e = prendre();
      }
      if (e.b == RETOUR && c-- == 0) return true;
      if (e.b == MENU) {
        if (c == 2 || m == 0) {
          revMode = m; revH = h; revM = mn;
          revRepet = 0;
          revNb = 0;
          derniereVerif = secondes();
          sauver();
          return true;
        }
        c++;
      }
    }
  }

  // Heure à laquelle la météo doit être prête
  bool reglerMeteo() {
    int m = meteoAuto, h = meteoHeure / 60, mn = meteoHeure % 60, c = 0;
    bool complet = true;
    while (true) {
      ecran(T("Météo prête à", "Weather ready by"));
      grand(h, mn, 113);
      if (c > 0) souligner(c - 1);
      const char *mode = NOM_MODE[m ? 2 : 0];
      champ(mode, 100 - largeur(mode) / 2, 154, c == 0);
      etiquettes(T("retour", "back"), c == 2 || !m ? T("valider", "ok") : T("suite", "next"), "+", "-");
      display.display(!complet);
      complet = false;
      Evt e = lire(30000, true);
      if (e.b == RIEN || e.b == SORTIE) return false;
      while (e.b == HAUT || e.b == BAS) {
        int s = e.b == HAUT ? 1 : -1;
        if (c == 0) m = !m;
        if (c == 1) h = (h + s + 24) % 24;
        if (c == 2) mn = (mn + s * 5 + 60) % 60;
        e = prendre();
      }
      if (e.b == RETOUR && c-- == 0) return true;
      if (e.b == MENU) {
        if (c == 2 || !m) {
          meteoAuto = m;
          meteoHeure = h * 60 + mn;
          sauver();
          return true;
        }
        c++;
      }
    }
  }

  bool reglerHeure() {
    RTC.read(currentTime);
    int v[5] = {currentTime.Hour, currentTime.Minute, currentTime.Day, currentTime.Month, tmYearToCalendar(currentTime.Year)};
    const int mini[5] = {0, 0, 1, 1, 2024}, maxi[5] = {23, 59, 31, 12, 2099};
    int c = 0;
    bool complet = true;
    while (true) {
      ecran(T("Heure et date", "Time & date"));
      grand(v[0], v[1], 113);
      if (c < 2) souligner(c);
      char t[12];
      snprintf(t, sizeof t, "%02d", v[2]); champ(t, 40, 154, c == 2);
      snprintf(t, sizeof t, "%02d", v[3]); champ(t, 78, 154, c == 3);
      snprintf(t, sizeof t, "%04d", v[4]); champ(t, 116, 154, c == 4);
      etiquettes(T("retour", "back"), c == 4 ? T("valider", "ok") : T("suite", "next"), "+", "-");
      display.display(!complet);
      complet = false;
      Evt e = lire(60000, true);
      if (e.b == RIEN || e.b == SORTIE) return false;
      while (e.b == HAUT || e.b == BAS) {
        v[c] += (e.b == HAUT ? 1 : -1) * (e.repete && c == 1 ? 5 : 1);
        if (v[c] > maxi[c]) v[c] = mini[c];
        if (v[c] < mini[c]) v[c] = maxi[c];
        e = prendre();
      }
      if (e.b == RETOUR && c-- == 0) return true;
      if (e.b == MENU && c++ == 4) {
        tmElements_t n = {};
        n.Hour = v[0]; n.Minute = v[1];
        n.Day = v[2]; n.Month = v[3]; n.Year = CalendarYrToTm(v[4]);
        int64_t avant = secondes();
        breakTime(makeTime(n), n);  // 31/02 -> 03/03, et jour de la semaine
        RTC.set(n);
        decalerTout(secondes() - avant);
        return true;
      }
    }
  }

  bool tachymetre() {
    bool complet = true, marche = false;
    uint32_t debut = 0, actif = millis();
    float v = 0;
    while (true) {
      char t[24];
      ecran(T("Tachymètre", "Tachymeter"));
      int d = DISTANCES[tachDist];
      snprintf(t, sizeof t, d < 1000 ? T("sur %d m", "over %d m") : T("sur %d km", "over %d km"), d < 1000 ? d : d / 1000);
      centre(t, 64);
      if (marche) {
        duree(millis() - debut, 130);
      } else {
        if (v > 0) snprintf(t, sizeof t, v < 100 ? "%.1f" : "%.0f", v);
        else strcpy(t, "--.-");
        chiffres(t, 115, &DSEG7_Classic_Bold_25);
        centre("km/h", 145);
      }
      if (marche) etiquettes(T("retour", "back"), T("arrivée", "finish"), "", "");
      else etiquettes(T("retour", "back"), T("départ", "start"), "dist.+", "dist.-");
      display.display(!complet);
      complet = false;
      Evt e = lire(marche ? 1000 - (millis() - debut) % 1000 : 60000);
      if (e.b == SORTIE) return false;
      if (e.b != RIEN) actif = millis();
      if (e.b == RETOUR) return true;
      if (e.b == MENU) {
        if (!marche) { debut = e.t; marche = true; }
        else { marche = false; v = d * 3600.0f / max<uint32_t>(1, e.t - debut); }
      }
      if (!marche && (e.b == HAUT || e.b == BAS)) {
        tachDist = (tachDist + (e.b == HAUT ? 1 : 3)) % 4;
        v = 0;
      }
      if (millis() - actif > (marche ? 1800000u : 59000u)) return false;
    }
  }

  bool reglages() {
    static const char *const NOMS[] = {T("Heure et date", "Time & date"), T("Heure Internet", "Internet time"), "Wi-Fi",
                                       T("Menus", "Menus"), T("Minuteur", "Timer"),
                                       T("Objectif", "Goal"), T("Rappel bouger", "Move alert"), T("Top horaire", "Hourly buzz"),
                                       T("Météo prête", "Weather by"), T("Journal", "Usage log"), T("Langue", "Language"),
                                       T("Accéléromètre", "Accelerometer"), T("Vibreur", "Vibration"), T("Infos", "About"),
                                       T("Notice", "Manual"), T("Guide démarrage", "Setup guide"), T("Remise à zéro", "Factory reset")};
    const int NBR = sizeof NOMS / sizeof NOMS[0];
    int choix = 0;
    bool complet = true;
    while (true) {
      char obj[16], met[8];
      snprintf(met, sizeof met, "%02d:%02d", meteoHeure / 60, meteoHeure % 60);
      snprintf(obj, sizeof obj, T("%d pas", "%d"), objectif);
      const char *oui = T("oui", "on"), *non = T("non", "off");
      const char *infosR[NBR] = {nullptr, nullptr, nullptr, menuClair ? T("clair", "light") : T("sombre", "dark"),
                                 minPas == 10 ? T("pas 10 s", "10 s step") : T("pas 30 s", "30 s step"),
                                 objectif ? obj : T("coupé", "off"), rappelBouger ? oui : non, vibreHeure ? oui : non,
                                 meteoAuto ? met : T("coupé", "off"), journalActif ? oui : non, T("français", "English"),
                                 nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
      int r = liste(NOMS, infosR, NBR, choix, complet);
      complet = true;
      if (r == -1) return true;
      if (r < 0) return false;
      choix = r;
      if (r == 0 && !reglerHeure()) return false;
      if (r == 1) heureInternet();
      if (r == 2 && !wifi()) return false;
      if (r == 3) { menuClair = !menuClair; sauver(); }
      if (r == 4) { minPas = minPas == 10 ? 30 : 10; sauver(); complet = false; }
      if (r == 5) { objectif = objectif >= 12000 ? 0 : objectif ? objectif + 2000 : 4000; sauver(); complet = false; }
      if (r == 6) { rappelBouger = !rappelBouger; bougeDepuis = 0; sauver(); complet = false; }
      if (r == 7) { vibreHeure = !vibreHeure; sauver(); complet = false; }
      if (r == 8 && !reglerMeteo()) return false;
      if (r == 9 && !ecranJournal()) return false;
      // Langue : retour à l'heure ; les menus sont dans la nouvelle langue au prochain appui
      // (leurs listes sont remplies au réveil de la montre)
      if (r == 10) { anglais = !anglais; sauver(); return false; }
      if (r == 11) showAccelerometer();
      if (r == 12) vibMotor(100, 10);
      if (r == 14) {
        notice();
        if (lire(60000).b == SORTIE) return false;
      }
      if (r == 15) { guideNeuf = false; guideEtape = 1; guide(); }  // ne revient pas
      if (r == 16 && !remiseAZero()) return false;
      if (r == 13) {
        infos();
        Evt e = lire(30000);
        if (e.b == SORTIE) return false;
        if (e.b == HAUT) {
          aPropos();
          if (lire(60000).b == SORTIE) return false;
        }
      }
      vider();
    }
  }

  // Journal d'utilisation : temps éveillé par mode depuis minuit. Le détail est sur la page web.
  bool ecranJournal() {
    bool complet = true;
    while (true) {
      basculer(modeCourant);  // met les temps à jour
      ecran(nullptr);
      if (!journalActif) {
        const char *l[] = {T("Journal coupé.", "Log is off."), "", T("Temps par mode", "Time per mode"), T("et batterie.", "and battery.")};
        paragraphes(l, 4, 80);
      } else {
        int y = 42;
        for (int i = 0; i < NB_MODES; i++) {
          uint32_t s = jour.ms[i] / 1000;
          if (!s) continue;
          char t[16];
          if (s < 60) snprintf(t, sizeof t, "%lu s", (unsigned long)s);
          else if (s < 3600) snprintf(t, sizeof t, "%lu min", (unsigned long)s / 60);
          else snprintf(t, sizeof t, "%luh%02lu", (unsigned long)s / 3600, (unsigned long)s / 60 % 60);
          texte(NOM_USAGE[i], 3, y);
          droite(t, y);
          y += 18;
        }
      }
      etiquettes(T("retour", "back"), journalActif ? T("couper", "turn off") : T("activer", "turn on"), journalActif ? T("depuis 0 h", "today") : "", "");
      display.display(!complet);
      complet = false;
      Evt e = lire(30000);
      if (e.b == SORTIE || e.b == RIEN) return false;
      if (e.b == RETOUR) return true;
      if (e.b == MENU) {
        basculer(modeCourant);
        journalActif = !journalActif;
        jour.suivi |= journalActif;
        sauverReglagesJournal();
      }
    }
  }

  // Wi-Fi : montre le réseau enregistré, le teste, ou en enregistre un autre
  // depuis un téléphone. L'ancien n'est remplacé que si un nouveau est envoyé.
  bool wifi() {
    String reseau = reseauEnregistre();
    const char *etat = "";
    while (true) {
      ecran("Wi-Fi");
      if (reseau.length()) {
        centre(T("Enregistré :", "Saved network:"), 80);
        centre(reseau.substring(0, 18).c_str(), 105);
      } else {
        centre(T("Aucun réseau", "No network"), 90);
      }
      centre(etat, 145);
      etiquettes(T("retour", "back"), T("changer", "change"), reseau.length() ? T("tester", "test") : "", "");
      display.display(false);
      Evt e = lire(30000);
      if (e.b == SORTIE || e.b == RIEN) return false;
      if (e.b == RETOUR) return true;
      if (e.b == HAUT && reseau.length()) {
        ecran("Wi-Fi");
        centre(T("Connexion...", "Connecting..."), 105);
        display.display(true);
        Mode m(M_WIFI);
        etat = connecter(20000) ? T("Connecté", "Connected") : T("Pas de réponse", "No answer");
        WiFi.mode(WIFI_OFF);
        vider();
      }
      if (e.b == MENU) {
        int r = portail();
        if (r < 0) return false;
        reseau = reseauEnregistre();
        bool perdue = false;
        if (r > 0) {  // vérifie tout de suite les villes
          majMeteo();
          if (WIFI_CONFIGURED)
            for (const Ville &v : villes) perdue |= v.nom[0] && !v.situee;
        }
        etat = perdue ? T("Ville inconnue", "Unknown city") : r == 1 ? T("Connecté", "Connected") : r ? T("Choix notés", "Choices saved") : T("Rien de changé", "No change");
      }
    }
  }
  String reseauEnregistre() {
    WiFiManager wm;
    wm.setDebugOutput(false);
    WiFi.mode(WIFI_STA);
    String s = wm.getWiFiSSID(true);
    WiFi.mode(WIFI_OFF);
    return s;
  }
  static void cocher(char *attributs, int i) {
    snprintf(attributs, 48, "type='checkbox' style='width:auto'%s", (menuCaches >> i) & 1 ? "" : " checked");
  }
  bool surReseau = false;  // essais seulement
  // 1 = nouveau réseau connecté, 0 = annulé ou temps écoulé, -1 = une alarme a sonné
  int portail() {
    Mode m(M_PORTAIL);
    ecran("Wi-Fi");
    texte(T("Sur le téléphone :", "On your phone:"), 1, 64);
    ligneB(T("[1] Wi-Fi :", "[1] Join Wi-Fi:"), 90, 4);
    texte(WIFI_AP_SSID, 26, 107);
    ligneB(T("[2] Aller sur", "[2] Open"), 131, 4);
    texte("192.168.4.1", 26, 148);
    ligneB(T("[3] Choisir box,", "[3] Choose Wi-Fi,"), 172, 4);
    texte(T("villes et menu.", "cities, menu."), 26, 189);
    texte(T("annuler", "cancel"), 3, 14);
    display.display(false);
    WiFiManager wm;
    wm.setDebugOutput(false);
    wm.setConfigPortalBlocking(false);
    wm.setSaveConnectTimeout(15);
    wm.setTitle("Multicadrans");
    String tete = pageTete();  // doit durer autant que la page
    wm.setCustomHeadElement(tete.c_str());
    // Page « Setup » : les villes de la météo
    static const char *const ID[NB_VILLES] = {"v1", "v2", "v3", "v4", "v5"};
    static const char *const TITRE[NB_VILLES] = {T("Ville 1 (aussi sur le cadran)", "City 1 (also on the watch face)"),
                                                 T("Ville 2", "City 2"), T("Ville 3", "City 3"), T("Ville 4", "City 4"), T("Ville 5", "City 5")};
    WiFiManagerParameter *champs[NB_VILLES];
    for (int i = 0; i < NB_VILLES; i++) {
      champs[i] = new WiFiManagerParameter(ID[i], TITRE[i], villes[i].nom, 31);
      wm.addParameter(champs[i]);
    }
    // ... et les outils à montrer dans le menu. Une case décochée revient vide.
    WiFiManagerParameter titreMenu(T("<h2>Outils affichés dans le menu</h2>", "<h2>Tools shown in the menu</h2>"));
    wm.addParameter(&titreMenu);
    static const char *const IDM[NB_MENU] = {"", "o1", "o2", "o3", "o4", "o5", "o6", "o7", ""};
    char attributs[NB_MENU][48];
    WiFiManagerParameter *cases[NB_MENU] = {};
    for (int i = 1; i < NB_MENU - 1; i++) {
      cocher(attributs[i], i);
      cases[i] = new WiFiManagerParameter(IDM[i], NOM_MENU[i], "1", 1, attributs[i], WFM_LABEL_AFTER);
      wm.addParameter(cases[i]);
    }
    const char *pages[] = {"wifi", "param", "custom", "exit"};
    wm.setMenu(pages, 4);
    wm.setCustomMenuHTML(T("<form action='/journal' method='get'><button>Pas, nuits et journal</button></form><br/>\n",
                           "<form action='/journal' method='get'><button>Steps, sleep and log</button></form><br/>\n"));
    if (suivreJour(secondes(), sensor.getCounter())) sensor.resetStepCounter();
    sauverJour();
    wm.setWebServerCallback([&]() { routesJournal(wm, tete); });
    bool envoi = false;
    wm.setSaveParamsCallback([&envoi]() { envoi = true; });
#ifdef ESSAI
    if (surReseau) {  // page servie sur le réseau de la maison, pour l'essayer depuis un PC
      connecter(20000);
      wm.startWebPortal();
      Serial.printf("ETAT ip=%s libre=%u\n", WiFi.localIP().toString().c_str(), (unsigned)ESP.getFreeHeap());
    } else
#endif
    wm.startConfigPortal(WIFI_AP_SSID);
    vider();
    int r = 0;  // 2 = villes notées
    uint32_t t0 = millis();
    while (millis() - t0 < 300000) {
      if (wm.process()) { r = 1; break; }
      if (envoi) {
        envoi = false;
        r = 2;
        noterVilles(champs);
        menuCaches = 0;
        for (int i = 1; i < NB_MENU - 1; i++)
          if (cases[i]->getValue()[0] != '1') menuCaches |= 1 << i;
        sauver();
        for (int i = 1; i < NB_MENU - 1; i++) {  // la page peut être rouverte
          cases[i]->setValue("1", 1);
          cocher(attributs[i], i);
        }
      }
      if (!wm.getConfigPortalActive() && !surReseau) break;  // « Exit »
      if (prendre().b == RETOUR) break;
      if (millis() - derniereEch > 300) {
        derniereEch = millis();
        if (echeances()) { r = -1; break; }
      }
      delay(5);
    }
    if (wm.getConfigPortalActive()) wm.stopConfigPortal();
    if (surReseau) wm.stopWebPortal();
    WiFi.mode(WIFI_OFF);
    for (int i = 0; i < NB_VILLES; i++) delete champs[i];
    for (int i = 1; i < NB_MENU - 1; i++) delete cases[i];
    vider();
    return r;
  }
  // Page « Pas, nuits et journal » : le téléphone lit /journal.csv et dessine tout lui-même
  static void routesJournal(WiFiManager &wm, const String &tete) {
    WebServer *srv = wm.server.get();
    srv->on("/journal", HTTP_GET, [srv, &tete]() {
      srv->setContentLength(CONTENT_LENGTH_UNKNOWN);
      srv->send(200, "text/html; charset=utf-8", "");
      srv->sendContent("<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Multicadrans</title>");
      srv->sendContent(tete);
      String s = "</head><body><div class='wrap'><div id='j'></div></div><script>var NUITS=[";
      Nuit n[7];
      int nb = lireNuits(n);
      char t[48];
      for (int i = 0; i < nb; i++) {
        snprintf(t, sizeof t, "[%d,%d,%d,%d,%d],", n[i].jour, n[i].mois, n[i].dormi, n[i].note, n[i].reveils);
        s += t;
      }
      s += "],ACTIF=";
      s += journalActif;
      s += ",PLEIN=";
      s += journalPlein;
      s += ",PRIS=";
      s += journalPris;
      s += ";";
      srv->sendContent(s);
      srv->sendContent(FPSTR(PAGE_JOURNAL));
      srv->sendContent("");
    });
    srv->on("/journal.csv", HTTP_GET, [srv]() {  // ?mois=2 : seulement les plus récents
      basculer(modeCourant);
      int maxi = srv->hasArg("mois") ? constrain(srv->arg("mois").toInt(), 1, 120) : 120;
      if (!srv->hasArg("mois")) srv->sendHeader("Content-Disposition", "attachment; filename=\"multicadrans.csv\"");
      srv->sendHeader("Cache-Control", "no-store");
      srv->setContentLength(CONTENT_LENGTH_UNKNOWN);
      srv->send(200, "text/csv; charset=utf-8", "");
      srv->sendContent(ENTETE_CSV);
      if (disque()) {
        String *noms = new String[maxi];
        int nb = listerMois(noms, maxi);
        static char tampon[1024];
        for (int i = 0; i < nb; i++) {
          File f = LittleFS.open(noms[i]);
          int l;
          while (f && (l = f.read((uint8_t *)tampon, sizeof tampon)) > 0) srv->sendContent(tampon, l);
        }
        delete[] noms;
      }
      if (jour.j) srv->sendContent(ligneCsv(jour, true));
      srv->sendContent("");
    });
    srv->on("/journal/ok", HTTP_POST, [srv]() {
      journalPris = jour.j - 1;  // le jour en cours n'est pas complet
      if (disque()) faireDeLaPlace();
      sauverReglagesJournal();
      srv->sendHeader("Location", "/journal");
      srv->send(303, "text/plain", "");
    });
    srv->on("/journal/effacer", HTTP_POST, [srv]() {
      effacerJournal();
      srv->sendHeader("Location", "/journal");
      srv->send(303, "text/plain", "");
    });
  }
  void noterVilles(WiFiManagerParameter **champs) {
    Ville avant[NB_VILLES];
    Releve rAvant[NB_VILLES];
    memcpy(avant, villes, sizeof villes);
    memcpy(rAvant, releves, sizeof releves);
    memset(villes, 0, sizeof villes);
    memset(releves, 0, sizeof releves);
    int n = 0;
    for (int i = 0; i < NB_VILLES; i++) {
      String s = champs[i]->getValue();
      s.trim();
      if (!s.length()) continue;
      int k = 0;
      while (k < NB_VILLES && s != avant[k].nom) k++;
      if (k < NB_VILLES) { villes[n] = avant[k]; releves[n] = rAvant[k]; }  // inchangée
      else {
        strlcpy(villes[n].nom, s.c_str(), sizeof villes[n].nom);
        for (const GrandeVille &g : GRANDES_VILLES)
          if (s.equalsIgnoreCase(g.nom)) {
            strlcpy(villes[n].nom, g.nom, sizeof villes[n].nom);
            villes[n].lat = g.lat;
            villes[n].lon = g.lon;
            villes[n].situee = true;
            break;
          }
      }
      n++;
    }
    meteoEssai = cadranEssai = 0;
    sauverVilles();
    sauverReleves();
  }

  // Toutes les villes en une seule connexion. Renvoie un message d'erreur, ou "".
  const char *majMeteo() {
    Mode mode(M_WIFI);
    ecran(T("Météo", "Weather"));
    centre(T("Connexion...", "Connecting..."), 105);
    display.display(true);
    const char *m = T("Wi-Fi absent", "No Wi-Fi");
    int64_t s = secondes();
    meteoEssai = s;
    if (connecter(12000)) {
      m = "";
      for (int i = 0; i < NB_VILLES; i++)
        if (villes[i].nom[0] && !relever(i, s)) m = villes[i].situee ? T("Pas de réponse", "No answer") : T("Ville inconnue", "Unknown city");
      sauverReleves();
    }
    WiFi.mode(WIFI_OFF);
    vider();
    return m;
  }
  static const uint8_t *iconeMeteo(uint8_t c) {
    int k = codeOWM(c);
    return k == 800 ? f_7seg::sunny : k == 801 ? f_7seg::cloudsun : k > 801 ? f_7seg::cloudy : k >= 700 ? f_7seg::atmosphere
         : k >= 600 ? f_7seg::snow : k >= 500 ? f_7seg::rain : k >= 300 ? f_7seg::drizzle : f_7seg::thunderstorm;
  }
  String couper(const char *s, int maxi) {  // sans casser un accent
    String nom = s;
    while (largeur(nom.c_str()) > maxi) {
      int l = nom.length() - 1;
      while (l > 0 && ((uint8_t)nom[l] & 0xC0) == 0x80) l--;
      nom = nom.substring(0, l);
    }
    return nom;
  }

  // Heures du monde : la maison et les villes de la météo. MENU met la montre
  // à l'heure de la ligne choisie (mode voyage), ou la ramène à la maison.
  int64_t utc() {
    RTC.read(currentTime);
    return (int64_t)makeTime(currentTime) - ecartUTC(currentTime);
  }
  int ecartMaisonA(int64_t u) {
    tmElements_t t;
    breakTime((time_t)(u + GMT_OFFSET_SEC), t);
    return ecartMaison(t);
  }
  bool heuresMonde() {
    int nb = 0, choix = 0;
    bool inconnu = false;
    while (nb < NB_VILLES && villes[nb].nom[0]) inconnu |= !villes[nb++].fuseau;
    if (inconnu) majMeteo();
    if (voyage)
      for (int i = 0; i < nb; i++) if (!strcmp(villes[i].nom, voyageNom)) choix = i + 1;
    bool complet = true;
    uint32_t actif = millis();
    while (true) {
      int64_t u = utc();
      int32_t jourIci = secondes() / 86400;
      ecran(nullptr);
      for (int i = 0; i <= nb; i++) {
        int y = 43 + i * 26;
        uint16_t c = i == choix ? FOND : ENCRE;
        if (i == choix) display.fillRect(0, y - 18, 200, 25, ENCRE);
        bool connu = !i || villes[i - 1].fuseau;
        texte(couper(i ? villes[i - 1].nom : T("Maison", "Home"), 110).c_str(), 4, y, c);
        char t[16] = "--:--";
        if (connu) {
          int64_t l = u + (i ? villes[i - 1].ecart : ecartMaisonA(u));
          tmElements_t h;
          breakTime((time_t)l, h);
          int dj = (int32_t)(l / 86400) - jourIci;
          snprintf(t, sizeof t, "%s%02d:%02d", dj > 0 ? "+1 " : dj < 0 ? "-1 " : "", h.Hour, h.Minute);
        }
        droite(t, y, c);
      }
      etiquettes(T("retour", "back"), T("mettre à l'heure", "set watch"), voyage ? T("voyage", "travel") : "", "");
      display.display(!complet);
      complet = false;
      RTC.read(currentTime);
      Evt e = lire((60 - currentTime.Second) * 1000 + 50);
      if (e.b == SORTIE) return false;
      if (e.b != RIEN) actif = millis();
      while (e.b == HAUT || e.b == BAS) {
        choix = (choix + (e.b == HAUT ? nb : 1)) % (nb + 1);
        e = prendre();
      }
      if (e.b == RETOUR) return true;
      if (e.b == MENU && (!choix || villes[choix - 1].fuseau)) {
        mettreHeure(choix ? villes[choix - 1].ecart : ecartMaisonA(utc()), choix ? villes[choix - 1].nom : nullptr);
        return false;
      }
      if (millis() - actif > 119000) return false;
    }
  }
  void mettreHeure(int32_t ecart, const char *ville) {
    int64_t s = secondes();
    tmElements_t t;
    breakTime((time_t)s, t);
    int32_t ds = ecart - ecartUTC(t);
    voyage = ville != nullptr;
    voyageEcart = voyage ? ecart : 0;
    strlcpy(voyageNom, voyage ? ville : "", sizeof voyageNom);
    if (ds) {
      breakTime((time_t)(secondes() + ds), t);
      RTC.set(t);
      decalerTout(ds);
      derniereVerif = secondes();  // un réveil « sauté » par le changement ne sonne pas
    }
    sauver();
    vibMotor(60, 2);
  }

  bool meteo() {
    static const char *const JOURS[] = {T("dim", "Sun"), T("lun", "Mon"), T("mar", "Tue"), T("mer", "Wed"), T("jeu", "Thu"), T("ven", "Fri"), T("sam", "Sat")};
    int nb = 0;
    while (nb < NB_VILLES && villes[nb].nom[0]) nb++;
    if (!nb) {
      ecran(T("Météo", "Weather"));
      const char *l[] = {T("Aucune ville.", "No city."), "", T("À choisir dans", "Choose them in"), T("Réglages > Wi-Fi.", "Settings > Wi-Fi.")};
      paragraphes(l, 4, 86);
      display.display(false);
      return lire(15000).b == RETOUR;
    }
    const char *err = "";
    // Le dernier relevé s'affiche tout de suite ; connexion seulement s'il en manque un
    int64_t s = secondes();
    if (!meteoFraiche(s, NB_HEURES * 3600LL) && (!meteoEssai || s < meteoEssai || s - meteoEssai > 3600)) err = majMeteo();
    int v = 0;
    while (true) {
      const Releve &r = releves[v];
      ecran(nullptr);
      centre(couper(villes[v].nom, 198).c_str(), 36);
      char t[40];
      int temp;
      uint8_t code;
      s = secondes();
      int etat = tempsActuel(r, s, temp, code);
      if (etat < 0) {
        centre(!villes[v].situee && WIFI_CONFIGURED ? T("Ville inconnue", "Unknown city") : *err ? err : r.quand && s > r.quand ? T("Relevé trop ancien", "Data too old") : T("Pas de données", "No data"), 105);
      } else {
        display.drawBitmap(20, 46, iconeMeteo(code), 48, 32, ENCRE);
        display.setFont(&DSEG7_Classic_Bold_25);
        display.setTextColor(ENCRE);
        snprintf(t, sizeof t, "%d", temp);
        int16_t x1, y1;
        uint16_t w, h1;
        display.getTextBounds(t, 0, 75, &x1, &y1, &w, &h1);
        display.setCursor(152 - w - x1, 75);
        display.print(t);
        display.drawBitmap(160, 52, f_7seg::celsius, 26, 20, ENCRE);
        centre(nomTemps(code), 98);
        snprintf(t, sizeof t, T("vent %d km/h", "wind %d km/h"), r.vent);
        centre(*err ? err : etat ? T("(prévision)", "(forecast)") : t, 116);
        int passes = s / 86400 - r.quand / 86400;  // jours déjà passés
        for (int i = passes; i < 3; i++) {
          tmElements_t d;
          breakTime((time_t)(r.quand + i * 86400LL), d);
          snprintf(t, sizeof t, "%s %d/%d %d%%", JOURS[d.Wday - 1], r.mini[i], r.maxi[i], r.pluie[i]);
          centre(t, 138 + (i - passes) * 18);
        }
        tmElements_t h;
        breakTime((time_t)r.quand, h);
        if (passes) snprintf(t, sizeof t, "%02d/%02d", h.Day, h.Month);
        else snprintf(t, sizeof t, "%02d:%02d", h.Hour, h.Minute);
      }
      etiquettes(T("retour", "back"), T("relire", "update"), nb > 1 ? T("ville", "city") : "", etat < 0 ? "" : t);
      display.display(false);
      Evt e = lire(60000);
      if (e.b == SORTIE || e.b == RIEN) return false;
      while (e.b == HAUT || e.b == BAS) {
        v = (v + (e.b == HAUT ? nb - 1 : 1)) % nb;
        e = prendre();
      }
      if (e.b == RETOUR) return true;
      if (e.b == MENU) err = majMeteo();
    }
  }

  bool heureInternet() {  // vrai si l'heure a été mise à jour
    const char *titre = T("Heure Internet", "Internet time");
    bool ok = false;
    ecran(titre);
    centre(T("Connexion...", "Connecting..."), 100);
    display.display(false);
    RTC.read(currentTime);
    int64_t avant = secondes();
    uint32_t t0 = millis();
    const char *m = T("Wi-Fi absent", "No Wi-Fi");
    Mode mode(M_WIFI);
    if (connecter(20000)) {
      m = T("Erreur", "Failed");
      int d = ecartUTC(currentTime);
      if (syncNTP(d)) {
        RTC.read(currentTime);  // l'heure d'été est revérifiée avec la bonne date
        int d2 = ecartUTC(currentTime);
        if (d2 != d) syncNTP(d2);
        decalerTout(secondes() - avant - (millis() - t0) / 1000);
        m = T("Heure à jour", "Time updated");
        ok = true;
      }
      WiFi.mode(WIFI_OFF);
    }
    ecran(titre);
    centre(m, 100);
    RTC.read(currentTime);
    char t[12];
    snprintf(t, sizeof t, "%02d:%02d", currentTime.Hour, currentTime.Minute);
    centre(t, 130);
    display.display(true);
    vider();
    lire(5000);
    return ok;
  }

  // Version, auteurs, et QR code de la page GitHub
  void aPropos() {
    ecran(nullptr);
    texte(T("retour", "back"), 3, 14);
    centre("Multicadrans " VERSION_MC, 36);
    const int P = 4, M = 8, C = QR_COTE * P + 2 * M, X = 100 - C / 2, Y = 44;
    display.fillRect(X, Y, C, C, GxEPD_WHITE);  // toujours noir sur blanc, pour être lu
    for (int y = 0; y < QR_COTE; y++)
      for (int x = 0; x < QR_COTE; x++)
        if ((QR_PROJET[y] >> x) & 1) display.fillRect(X + M + x * P, Y + M + y * P, P, P, GxEPD_BLACK);
    centre("lexibook + Claude", 194);
    display.display(false);
  }

  // QR code de la notice de cette version (faire_qr.py) : chaque montre ouvre sa propre notice
  void notice() {
    ecran(nullptr);
    texte(T("retour", "back"), 3, 14);
    String titre = String(T("Notice ", "Manual ")) + VERSION_MC;
    centre(titre.c_str(), 36);
    const int P = 4, M = 8, C = QR_NOTICE_COTE * P + 2 * M, X = 100 - C / 2, Y = 44;
    display.fillRect(X, Y, C, C, GxEPD_WHITE);  // toujours noir sur blanc, pour être lu
    for (int y = 0; y < QR_NOTICE_COTE; y++)
      for (int x = 0; x < QR_NOTICE_COTE; x++)
        if ((QR_NOTICE[y] >> x) & 1) display.fillRect(X + M + x * P, Y + M + y * P, P, P, GxEPD_BLACK);
    display.display(false);
  }

  void infos() {
    char t[32];
    ecran(T("Infos", "About"));
    snprintf(t, sizeof t, T("Batterie %.2f V", "Battery %.2f V"), getBatteryVoltage());
    centre(t, 80);
#ifdef LEGER
    centre("Multicadrans", 115);
    centre(T("Léger " VERSION_LEGER, "Light " VERSION_LEGER), 140);
#else
    snprintf(t, sizeof t, T("%lu pas", "%lu steps"), (unsigned long)sensor.getCounter());
    centre(t, 105);
    tmElements_t h;
    breakTime((time_t)releves[0].quand, h);
    snprintf(t, sizeof t, T("Météo %02d/%02d %02d:%02d", "Weather %02d/%02d %02d:%02d"), h.Day, h.Month, h.Hour, h.Minute);
    centre(releves[0].quand ? t : T("Météo : jamais", "Weather: never"), 130);
    centre("Version " VERSION_MC, 160);
#endif
    etiquettes(T("retour", "back"), "", T("à propos", "credits"), "");
    display.display(false);
  }

  // ---------------------------------------------------------- Mode découverte, guide, remise à zéro
  // Sommeil profond réveillé par les seuls boutons : l'horloge ne réveille plus
  // la montre chaque minute. L'écran garde son image sans courant.
  void dormirBoutons(uint64_t us = 0) {
#ifdef ESSAI
    boucleEssai();
#endif
    for (uint32_t b = MENU; b <= BAS; b++) pinMode(BROCHE[b], MODE_BOUTON);
    uint32_t t0 = millis();
    while (millis() - t0 < 5000 && (enfonce(MENU) || enfonce(RETOUR) || enfonce(HAUT) || enfonce(BAS))) delay(10);
    display.hibernate();
#ifdef ARDUINO_ESP32S3_DEV
    esp_sleep_enable_ext1_wakeup(BTN_PIN_MASK, ESP_EXT1_WAKEUP_ANY_LOW);
    rtc_gpio_set_direction((gpio_num_t)UP_BTN_PIN, RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pullup_en((gpio_num_t)UP_BTN_PIN);
#else
    const uint64_t ignore = 0b11110001000000110000100111000010;  // comme Watchy::deepSleep()
    for (int i = 0; i < GPIO_NUM_MAX; i++)
      if (!((ignore >> i) & 1)) pinMode(i, INPUT);
    esp_sleep_enable_ext1_wakeup(BTN_PIN_MASK, ESP_EXT1_WAKEUP_ANY_HIGH);
#endif
    if (us) esp_sleep_enable_timer_wakeup(us);
    esp_deep_sleep_start();
  }

  // Mémoire vide (remise à zéro, ou première installation) : la vitrine de l'horloger,
  // puis la montre dort jusqu'au premier appui, qui lance le guide.
  void decouverte() {
#ifdef ARDUINO_ESP32S3_DEV
    Wire.begin(WATCHY_V3_SDA, WATCHY_V3_SCL);
#else
    Wire.begin(SDA, SCL);
#endif
    RTC.init();
    // Comme au sortir de l'usine : l'alarme de chaque minute est coupée, le capteur
    // de pas repart à zéro, en veille. Le démarrage complet, à la fin du guide,
    // remet les deux en route.
    couperAlarmeMinute();
    eteindreCapteur();
    display.epd2.initWatchy();
    display.setFullWindow();
    display.fillScreen(GxEPD_BLACK);
    display.drawBitmap(0, 0, IMAGE_ACCUEIL, 200, 200, GxEPD_WHITE);
    display.display(false);
    guideEtape = 1;
    guideNeuf = true;
    dormirBoutons();
  }

  // L'horloge ne réveille plus la montre chaque minute (sinon la ligne de son alarme
  // reste tirée et consomme). La Watchy 3 compte les minutes avec le minuteur interne : rien à couper.
  void couperAlarmeMinute() {
#ifndef ARDUINO_ESP32S3_DEV
    if (RTC.rtcType == DS3231) {
      RTC.rtc_ds.alarmInterrupt(DS3232RTC::ALARM_2, false);
      RTC.rtc_ds.alarm(DS3232RTC::ALARM_2);
    } else {
      RTC.rtc_pcf.clearAlarm();
    }
#endif
  }
  // Capteur de mouvement remis à zéro : il reste en veille, sans compter les pas
  void eteindreCapteur() {
    Wire.beginTransmission(BMA4_I2C_ADDR_PRIMARY);
    Wire.write(BMA4_CMD_ADDR);
    Wire.write(0xB6);
    Wire.endTransmission();
  }

  // Redémarrage éclair (50 ms de sommeil) : les listes de textes se remplissent
  // dans la nouvelle langue ; ce qui est gardé pendant le sommeil (l'étape du guide) reste.
  void redemarrerVite() {
    display.hibernate();
    esp_sleep_enable_timer_wakeup(50000);
    esp_deep_sleep_start();
  }

  // Écrans d'explication : une consigne par paragraphe, "" les sépare (8 points d'espace).
  // [Menu] : un nom de bouton, écrit en négatif pour sauter aux yeux. Rend la hauteur suivante.
  int paragraphes(const char *const *l, int n, int y) {
    for (int i = 0; i < n; i++) {
      if (!*l[i]) { y += 8; continue; }
      ligneB(l[i], y);
      y += 18;
    }
    return y;
  }
  // Abandon du guide (3 minutes sans appui) : une montre neuve s'endort et reprendra à
  // cette étape ; un guide lancé depuis Réglages revient à l'heure (le réveil doit pouvoir sonner).
  void abandonGuide() {
    if (guideNeuf) dormirBoutons();
    guideEtape = 0;
    afficherCadran(false);
    dormir();
  }
  Evt attendreGuide() {
    Evt e = lire(180000);
    if (e.b == RIEN) abandonGuide();
    return e;
  }
  // Écran d'explication : vrai = suite (menu), faux = passer (retour)
  bool pageGuide(const char *titre, const char *const *l, int n, const char *suite = nullptr) {
    bool complet = true;
    while (true) {
      ecran(titre);
      paragraphes(l, n, 66);
      etiquettes(T("passer", "skip"), suite ? suite : T("suite", "next"), "", "");
      display.display(!complet);
      complet = false;
      Evt e = attendreGuide();
      if (e.b == SORTIE) complet = true;  // une sonnerie a effacé l'écran
      if (e.b == MENU) return true;
      if (e.b == RETOUR) return false;
    }
  }
  // Choix dans une courte liste (haut / bas) : rend le rang choisi, ou -1 pour passer
  int choixGuide(const char *titre, const char *const *l, int n, const char *const *opts, int no, int choix,
                 const char *passer = nullptr) {
    bool complet = true;
    while (true) {
      ecran(titre);
      int y = paragraphes(l, n, 66) + 12;
      for (int i = 0; i < no; i++, y += 26) {
        bool c = i == choix;
        if (c) display.fillRect(10, y - 18, 180, 26, ENCRE);
        centre(opts[i], y, c ? FOND : ENCRE);
      }
      etiquettes(passer ? passer : T("passer", "skip"), "ok", "^", "v");
      display.display(!complet);
      complet = false;
      Evt e = attendreGuide();
      if (e.b == SORTIE) complet = true;
      while (e.b == HAUT || e.b == BAS) {
        choix = (choix + (e.b == HAUT ? no - 1 : 1)) % no;
        e = prendre();
      }
      if (e.b == MENU) return choix;
      if (e.b == RETOUR) return -1;
    }
  }

  // Guide de démarrage. Retour passe une étape. Ne revient pas : à la fin, une montre
  // neuve redémarre pour tout mettre en route (horloge, capteur de pas, cadran).
  void guide() {
    Mode m(M_MENU);
    vider();
    while (true) {
#ifdef LEGER
      switch (guideEtape) {
        case 1: etapeLangue(); break;
        case 2: {
          const char *l[] = {"Multicadrans", T("Léger " VERSION_LEGER, "Light " VERSION_LEGER), "",
                             T("Ce guide règle", "This guide sets"), T("la montre en", "up the watch in"),
                             T("quelques étapes.", "a few steps.")};
          pageGuide(T("Bienvenue !", "Welcome!"), l, 6);
          break;
        }
        case 3: {
          const char *l[] = {T("[Menu] : changer", "[Menu]: change"), T("de cadran.", "the face."), "",
                             T("Garder [Menu]", "Hold [Menu]"), T("3 s : réglages.", "3 s: settings."), "",
                             T("Autres boutons :", "Other buttons:"), T("l'heure.", "the time.")};
          pageGuide(T("Les boutons", "The buttons"), l, 8);
          break;
        }
        case 4: etapeHeureLeger(); break;
        case 5: etapeEco(); break;
        case 6: etapeCadran(); break;
        default: finirGuide();
      }
#else
      switch (guideEtape) {
        case 1: etapeLangue(); break;
        case 2: {
          const char *l[] = {"Multicadrans " VERSION_MC, "", T("Ce guide règle", "This guide sets"),
                             T("la montre en", "up the watch in"), T("quelques étapes.", "a few steps.")};
          pageGuide(T("Bienvenue !", "Welcome!"), l, 5);
          break;
        }
        case 3: etapeBoutons(); break;
        case 4: {
          const char *l[] = {T("Sur l'heure :", "On the time:"), "", T("[Haut] : chrono.", "[Up]: stopwatch."),
                             T("[Bas] : minuteur.", "[Down]: timer."), T("[Retour] : réveil.", "[Back]: alarm."), "",
                             T("Appui court :", "Short press:"), T("[Menu] : le menu.", "[Menu]: the menu.")};
          pageGuide(T("Appui long 1 s", "Hold 1 second"), l, 8);
          break;
        }
        case 5: etapeHeure(); break;
        case 6: {
          const char *l[] = {T("Vibrer à chaque", "Buzz at every"), T("heure pile ?", "full hour?")};
          const char *o[] = {T("Oui", "Yes"), T("Non", "No")};
          int r = choixGuide(T("Top horaire", "Hourly buzz"), l, 2, o, 2, vibreHeure ? 0 : 1);
          if (r >= 0) { vibreHeure = r == 0; sauver(); }
          break;
        }
        case 7: etapeObjectif(); break;
        case 8: {
          const char *l[] = {T("Vibrer après 1 h", "Buzz after 1 h"), T("sans marcher,", "sitting still,"),
                             T("de 9 h à 21 h.", "9 am to 9 pm.")};
          const char *o[] = {T("Oui", "Yes"), T("Non", "No")};
          int r = choixGuide(T("Rappel bouger", "Move alert"), l, 3, o, 2, rappelBouger ? 0 : 1);
          if (r >= 0) { rappelBouger = r == 0; bougeDepuis = 0; sauver(); }
          break;
        }
        case 9: etapeCadran(); break;
        default: finirGuide();
      }
#endif
      guideEtape++;
    }
  }

  void etapeCadran() {
    const char *l[] = {T("Choisissez votre", "Choose your"), T("cadran.", "watch face."), "",
                       T("Les boutons sont", "The buttons are"), T("notés dans les", "shown in the"),
                       T("coins de l'écran.", "corners.")};
    if (pageGuide(T("Le cadran", "Watch face"), l, 6, T("voir", "see"))) choisirCadran(true);
  }

  void etapeLangue() {
    const char *o[] = {"Français", "English"};
    int r = choixGuide("Langue/Language", nullptr, 0, o, 2, anglais ? 1 : 0, " ");
    if (r < 0 || (r == 1) == anglais) return;
    anglais = r == 1;
    sauver();
    guideEtape = 2;
    redemarrerVite();  // les listes de textes suivent la nouvelle langue
  }

  // Le nom de chaque bouton est écrit à côté de lui
  void etapeBoutons() {
    bool complet = true;
    while (true) {
      ecran(T("Les boutons", "The buttons"));
      const char *l[] = {T("[Menu] : ouvrir,", "[Menu]: open,"), T("valider.", "confirm."), "",
                         T("[Retour] :", "[Back]:"), T("revenir.", "go back."), "",
                         T("[Haut, bas] :", "[Up, down]:"), T("se déplacer.", "move, change.")};
      paragraphes(l, 8, 66);
      etiquettes(T("retour", "back"), "menu", T("haut", "up"), T("bas", "down"));
      display.display(!complet);
      complet = false;
      Evt e = attendreGuide();
      if (e.b == SORTIE) complet = true;
      if (e.b == MENU) return;
      if (e.b == RETOUR) { guideEtape++; return; }  // passe aussi les appuis longs
    }
  }

  void etapeHeure() {
    while (true) {
      RTC.read(currentTime);
      char t[24];
      snprintf(t, sizeof t, "%02d:%02d  %02d/%02d/%04d", currentTime.Hour, currentTime.Minute, currentTime.Day,
               currentTime.Month, tmYearToCalendar(currentTime.Year));
      const char *l[] = {t};
      const char *o[] = {T("Par Wi-Fi", "By Wi-Fi"), T("À la main", "By hand"), T("Elle est juste", "It is right")};
      int r = choixGuide(T("L'heure", "Time"), l, 1, o, 3, 0);
      if (r == 0) {
        if (heureParWifi()) return;
        continue;
      }
      if (r == 1) reglerHeure();
      sansWifi();
      return;
    }
  }

  // La montre ouvre son propre Wi-Fi ; le téléphone s'y connecte pour donner la box et les villes
  bool heureParWifi() {
    const char *l[] = {T("La montre crée", "The watch makes"), T("son propre Wi-Fi.", "its own Wi-Fi."), "",
                       T("Le téléphone s'y", "Join it with your"), T("connecte pour", "phone to set"),
                       T("tout régler :", "everything up:"), T("box, villes...", "Wi-Fi, cities...")};
    if (!pageGuide("Wi-Fi", l, 7)) return false;
    int r = portail();
    if (r >= 0 && reseauEnregistre().length() && heureInternet()) {
      if (villes[0].nom[0]) majMeteo();
      return true;
    }
    const char *e[] = {T("Pas de connexion.", "No connection."), "", T("Réessayez, ou", "Try again, or"),
                       T("réglez l'heure", "set the time"), T("à la main.", "by hand.")};
    pageGuide("Wi-Fi", e, 5);
    return false;
  }

  // Sans Wi-Fi enregistré, la météo du matin essaierait de se connecter pour rien
  void sansWifi() {
    if (reseauEnregistre().length()) return;
    meteoAuto = false;
    sauver();
    const char *l[] = {T("Pas de météo.", "No weather."), "", T("L'heure se règle", "Set the time"), T("à la main.", "by hand."),
                       "", T("Wi-Fi plus tard :", "Wi-Fi later:"), T("Réglages > Wi-Fi.", "Settings > Wi-Fi.")};
    pageGuide(T("Sans Wi-Fi", "No Wi-Fi"), l, 7);
  }

  void etapeObjectif() {
    int v = objectif;
    bool complet = true;
    while (true) {
      ecran(T("Objectif de pas", "Step goal"));
      const char *l[] = {T("Une vibration", "A buzz when"), T("quand il est", "the goal is"), T("atteint.", "reached.")};
      paragraphes(l, 3, 66);
      char t[16];
      snprintf(t, sizeof t, "%d", v);
      if (v) chiffres(t, 160, &DSEG7_Classic_Bold_25);
      else centre(T("coupé", "off"), 155);
      etiquettes(T("passer", "skip"), "ok", "+", "-");
      display.display(!complet);
      complet = false;
      Evt e = attendreGuide();
      if (e.b == SORTIE) complet = true;
      while (e.b == HAUT || e.b == BAS) {
        if (e.b == HAUT) v = v >= 12000 ? 0 : v ? v + 2000 : 4000;
        else v = !v ? 12000 : v <= 4000 ? 0 : v - 2000;
        e = prendre();
      }
      if (e.b == MENU) { objectif = v; sauver(); return; }
      if (e.b == RETOUR) return;
    }
  }

  void finirGuide() {
#ifdef LEGER
    const char *l[] = {T("Réglages :", "Settings:"), T("garder [Menu] 3 s.", "hold [Menu] 3 s."), "",
                       T("Changer de cadran :", "Change the face:"), T("[Menu].", "[Menu].")};
    const int nl = 5;
#else
    const char *l[] = {T("Revoir ce guide :", "See this guide:"), T("Réglages >", "Settings >"),
                       T("Guide démarrage.", "Setup guide."), "", T("Mode d'emploi :", "User manual:"),
                       T("Réglages > Notice.", "Settings > Manual.")};
    const int nl = 6;
#endif
    ecran(T("C'est prêt !", "All set!"));
    paragraphes(l, nl, 72);
    etiquettes("", "ok", "", "");
    display.display(false);
    vider();
    lire(60000);
    guideEtape = 0;
    Preferences p;
    p.begin("cadrans", false);
    p.putBool("pret", true);
    p.end();
    sauver();
    if (guideNeuf) {
      guideNeuf = false;
      esp_restart();  // démarrage complet : horloge, capteur de pas, cadran
    }
    afficherCadran(false);
    dormir();
  }

  // Tout effacer : la montre redémarre en mode découverte. Menu gardé appuyé 3 s.
  bool remiseAZero() {
    bool complet = true;
    while (true) {
      ecran(T("Remise à zéro", "Factory reset"));
      const char *l[] = {T("Tout effacer :", "Erase everything:"), T("réglages, Wi-Fi,", "settings, Wi-Fi,"),
                         T("villes, journal,", "cities, log,"), T("pas et nuits.", "steps, nights."), "",
                         T("Garder [Menu]", "Hold [Menu]"), T("appuyé 3 s.", "for 3 seconds.")};
      paragraphes(l, 7, 64);
      etiquettes(T("annuler", "cancel"), T("maintenir", "hold"), "", "");
      display.display(!complet);
      complet = false;
      Evt e = lire(30000);
      if (e.b == SORTIE || e.b == RIEN) return false;
      if (e.b == RETOUR) return true;
      if (e.b != MENU) continue;
#ifndef ESSAI  // en essai, l'appui vient du port série : pas de bouton à tenir
      uint32_t t0 = millis();
      while (enfonce(MENU) && millis() - t0 < 3000) delay(10);
      if (millis() - t0 < 3000) continue;  // relâché trop tôt
#endif
      vibMotor(100, 4);
      ecran(T("Remise à zéro", "Factory reset"));
      centre(T("Effacement...", "Erasing..."), 105);
      display.display(true);
      effacerTout();
      esp_restart();
    }
  }
  void effacerTout() {
    WiFi.mode(WIFI_OFF);
    if (disque()) LittleFS.format();  // journal
    nvs_flash_erase();                // réglages, villes, nuits, réseau Wi-Fi
    nvs_flash_init();
  }

#ifdef LEGER
  // ---------------------------------------------------------- Version Léger
  // Les cadrans seuls : ni outils, ni capteur de mouvement, ni Wi-Fi, ni vibration à l'heure.
  // Menu : choix du cadran. Menu gardé 3 s : réglages. Les autres boutons : l'heure.
  // Économie (eco > 0) : après un appui, l'heure exacte reste au moins une minute, puis
  // vient l'écran de pause (réveil par les boutons seulement) ou l'heure arrondie à 5 ou
  // 10 minutes (réveil par le minuteur interne). L'horloge ne réveille plus la montre
  // chaque minute : c'est là que se fait l'économie.
  void leger() {
    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    uint64_t touches = esp_sleep_get_ext1_wakeup_status();
    bool froid = cause != ESP_SLEEP_WAKEUP_EXT0 && cause != ESP_SLEEP_WAKEUP_EXT1 && cause != ESP_SLEEP_WAKEUP_TIMER;
    if (froid) {
      uint32_t d = 0;
      for (int i = 0; i < NB; i++)
        if (CADRANS[i].sombreAuDepart) d |= 1u << i;
      charger(d);
      if (montreNeuve) decouverte();  // image d'accueil, puis guide au premier appui (ne revient pas)
      // réglages laissés par la version complète : rien ne doit sonner ni compter
      revMode = 0; revRepet = 0; minFin = minReste = 0; chrDebut = 0; nuitActive = false;
    }
#ifdef ARDUINO_ESP32S3_DEV
    Wire.begin(WATCHY_V3_SDA, WATCHY_V3_SCL);
#else
    Wire.begin(SDA, SCL);
#endif
    RTC.init();
    display.epd2.initWatchy();
    display.epd2.setBusyCallback(0);
    for (uint32_t b = MENU; b <= BAS; b++) {
      pinMode(BROCHE[b], MODE_BOUTON);
      dernierFront[b] = millis();
      attachInterruptArg(BROCHE[b], surBouton, (void *)b, CHANGE);
    }
    if (guideEtape) guide();  // ne revient pas
    suivreHeureEte();
    if (froid) {
      eteindreCapteur();
      alarmeMinute(eco == 0);
      exacte(false);
    }
    if (cause == ESP_SLEEP_WAKEUP_EXT1) {
      bool complet = enPause;  // appui sur la pause ou l'heure arrondie : l'heure exacte, rien d'autre
      if (!enPause) complet = appuiLeger(touches);
      exacte(!complet);
    }
    if (eco == 0) {  // la minute suivante (horloge, minuteur interne de la Watchy 3, ou USB)
      afficherCadran(true);
      dormirLeger();
    }
    if (cause == ESP_SLEEP_WAKEUP_EXT0) exacte(!enPause);  // USB branché (Watchy 3)
    if (!enPause && secondes() < exacteFin) {  // la minute d'heure exacte n'est pas finie
      afficherCadran(true);
      dormirLeger();
    }
    pause();
  }

  // L'heure exacte, pour au moins une minute
  void exacte(bool partiel) {
    enPause = false;
    approx = false;
    exacteFin = secondes() + 60;
    afficherCadran(partiel);
    dormirLeger();
  }

  // Fin de la minute d'heure exacte, ou heure arrondie suivante
  void pause() {
    if (eco == 1) {
      if (!enPause) ecranPause();
      enPause = true;
      dormirLeger();
    }
    RTC.read(currentTime);
    int64_t p = eco == 2 ? 300 : 600;
    int64_t a = ((int64_t)makeTime(currentTime) + p / 2) / p * p;  // au plus près
    if (!enPause || a != arrondiVu) {  // réveil un peu en avance : rien n'a changé
      breakTime((time_t)a, currentTime);
      approx = true;
      showWatchFace(true);
      arrondiVu = a;
    }
    enPause = true;
    dormirLeger();
  }

  void dormirLeger() {
    if (eco == 0) dormir();  // l'horloge réveille la montre chaque minute
    int64_t s = 0;           // 0 : les boutons seulement (écran de pause)
    if (!enPause) {
      RTC.read(currentTime);
      s = 61 - currentTime.Second;  // la minute suivante
    } else if (eco > 1) {
      int64_t n = secondes(), p = eco == 2 ? 300 : 600;
      s = (n + p / 2) / p * p + p / 2 - n + 1;  // l'arrondi change à mi-chemin
    }
    dormirBoutons(s * 1000000ULL);
  }

  void ecranPause() {
    display.setFullWindow();
#ifdef AVEC_PERSO
    display.fillScreen(GxEPD_WHITE);
    display.drawBitmap(0, 0, IMAGE_PAUSE_PERSO, 200, 200, GxEPD_BLACK);
    centre(T("Appuyez pour", "Press a button"), 22, GxEPD_BLACK);
    centre(T("voir l'heure.", "to see the time."), 42, GxEPD_BLACK);
#else
    display.fillScreen(GxEPD_BLACK);
    display.drawBitmap(0, 0, IMAGE_ACCUEIL, 200, 200, GxEPD_WHITE);  // « Appuyez sur un bouton »
#endif
    display.display(false);
  }

  // Heure arrondie : « ≈ » à la place du symbole de réveil (absent du Léger)
  void marqueEnviron(const FicheCadran &f) {
    int l = f.mini ? 9 : 15, a = f.mini ? 1 : 2, e = f.mini ? 2 : 3;
    int y1 = f.y + (f.mini ? 2 : 4), y2 = f.y + (f.mini ? 6 : 11);
    display.fillRoundRect(f.x - 2, f.y - 2, l + 4, (f.mini ? 9 : 16) + 4, 3, BLANC);
    for (int i = 0; i < l; i++) {
      int d = lround(-a * sin(i * 2 * PI / (l - 1)));
      display.fillRect(f.x + i, y1 + d - e / 2, 1, e, NOIR);
      display.fillRect(f.x + i, y2 + d - e / 2, 1, e, NOIR);
    }
  }

  // Menu : choix du cadran ; gardé 3 s : réglages. Vrai si un écran a été ouvert.
  bool appuiLeger(uint64_t touches) {
    if (!(touches & MENU_BTN_MASK)) return false;
    while (enfonce(MENU)) {
      if (millis() > 3000) {
        vibMotor(60, 2);
        vider();
        reglagesLeger();
        return true;
      }
      delay(10);
    }
    vider();
    choisirCadran();
    return true;
  }

  bool reglagesLeger() {
    const char *const NOMS[] = {T("Heure et date", "Time & date"), T("Économie", "Power saving"), T("Langue", "Language"),
                                T("Infos", "About"), T("Remise à zéro", "Factory reset")};
    const char *const ECO[] = {T("non", "off"), "pause", "5 min", "10 min"};
    int choix = 0;
    bool complet = true;
    while (true) {
      const char *infosR[] = {nullptr, ECO[eco], T("français", "English"), nullptr, nullptr};
      int r = liste(NOMS, infosR, 5, choix, complet);
      complet = true;
      if (r < 0) return false;
      choix = r;
      if (r == 0) {
        if (!reglerHeure()) return false;
        heureJuste();
      }
      if (r == 1) { eco = (eco + 1) % 4; sauver(); alarmeMinute(eco == 0); complet = false; }
      if (r == 2) { anglais = !anglais; sauver(); return false; }  // nouvelle langue au prochain réveil
      if (r == 3) {
        infos();
        Evt e = lire(30000);
        if (e.b == SORTIE) return false;
        if (e.b == HAUT) {
          aPropos();
          if (lire(60000).b == SORTIE) return false;
        }
      }
      if (r == 4 && !remiseAZero()) return false;
      vider();
    }
  }

  // L'alarme de chaque minute de l'horloge : seulement sans économie
  void alarmeMinute(bool marche) {
#ifndef ARDUINO_ESP32S3_DEV
    if (marche) RTC.config("");
    else couperAlarmeMinute();
#endif
  }

  // L'heure vient d'être réglée (ou déclarée juste) : elle sert de départ pour l'heure d'été
  void heureJuste() {
    RTC.read(currentTime);
    ecartVu = ecartMaison(currentTime);
    sauver();
  }
  // Passage à l'heure d'été ou d'hiver, sans Wi-Fi : l'horloge avance ou recule d'une heure
  void suivreHeureEte() {
#ifdef HEURE_ETE_EUROPE
    if (voyage) return;
    if (ecartVu == ECART_INCONNU) { heureJuste(); return; }
    RTC.read(currentTime);
    time_t l = makeTime(currentTime);
    int32_t voulu = GMT_OFFSET_SEC + (eteEurope(l - ecartVu) ? 3600 : 0);
    if (voulu == ecartVu) return;
    breakTime(l + voulu - ecartVu, currentTime);
    RTC.set(currentTime);
    ecartVu = voulu;
    sauver();
#endif
  }

  void etapeHeureLeger() {
    RTC.read(currentTime);
    char t[24];
    snprintf(t, sizeof t, "%02d:%02d  %02d/%02d/%04d", currentTime.Hour, currentTime.Minute, currentTime.Day,
             currentTime.Month, tmYearToCalendar(currentTime.Year));
    const char *l[] = {t};
    const char *o[] = {T("Elle est juste", "It is right"), T("À la main", "By hand")};
    if (choixGuide(T("L'heure", "Time"), l, 1, o, 2, 0) == 1) reglerHeure();
    heureJuste();
  }

  void etapeEco() {
    const char *l[] = {T("La montre peut se", "The watch rests"), T("reposer 1 minute", "1 minute after"),
                       T("après un appui.", "a press."), "", T("La batterie dure", "The battery lasts"),
                       T("plus longtemps.", "much longer.")};
    if (!pageGuide(T("Économie", "Power saving"), l, 6)) return;
    const char *m[] = {T("Après 1 minute :", "After 1 minute:")};
    const char *o[] = {T("Heure normale", "Normal time"), T("Pause", "Pause"), T("Heure à 5 min", "Time to 5 min"),
                       T("Heure à 10 min", "Time to 10 min")};
    int r = choixGuide(T("Économie", "Power saving"), m, 1, o, 4, eco);
    if (r >= 0) { eco = r; sauver(); }
  }
#endif

#ifdef ESSAI
  void boucleEssai() {
    Serial.println("PRET");
    while (true) {
      if (millis() - derniereEch > 300) {
        derniereEch = millis();
        if (echeances()) Serial.println("SONNE-FINI");
      }
      if (!Serial.available()) { delay(5); continue; }
      char c = Serial.read();
      if (c <= 32) continue;
      if (c == 'p') capture();
      if (c == 'm') menu();
      if (c == 'H') raccourci(HAUT);
      if (c == 'B') raccourci(BAS);
      if (c == 'R') raccourci(RETOUR);
      if (c == 't') tic();
      if (c == 'c') { cadran = Serial.parseInt(); afficherCadran(false); }
      if (c == 'i') { sombres ^= 1u << cadran; afficherCadran(false); }
      if (c == 'V') {  // villes fictives, pour les essais sans Wi-Fi
        memset(villes, 0, sizeof villes);
        memset(releves, 0, sizeof releves);
        const char *nv[] = {"Paris", "Lyon", "New York", "Tokyo", "Saint-Jean-d'Angély"};
        const int32_t ev[] = {3600, 3600, -18000, 32400, 3600};
        for (int i = 0; i < 5; i++) {
          strlcpy(villes[i].nom, nv[i], sizeof villes[i].nom);
          villes[i].situee = villes[i].fuseau = true;
          villes[i].ecart = ev[i];
          releves[i] = {secondes(), (int8_t)(i * 9 - 12), {7, 12, -3}, {-1, 5, -12}, (uint8_t)(i * 20), 23, {3, 61, 71}, {0, 35, 100}};
          for (int k = 0; k < NB_HEURES; k++) { releves[i].hTemp[k] = k; releves[i].hCode[k] = k % 4; }
        }
      }
      if (c == 'O') { int h = Serial.parseInt(); for (Releve &r : releves) if (r.quand) r.quand -= h * 3600LL; meteoEssai = cadranEssai = secondes(); }  // vieillit les relevés
      if (c == 'M') { RTC.read(currentTime); meteoHeure = currentTime.Hour * 60 + currentTime.Minute; meteoAuto = true; meteoEssai = 0; memset(releves, 0, sizeof releves); meteoDuMatin(); Serial.printf("ETAT wifi=%d releve=%d temp=%d\n", WIFI_CONFIGURED, releves[0].quand != 0, releves[0].temp); }
      if (c == 'K') menuCaches = Serial.parseInt() & 0xFE;  // masque des outils (bit 1 = chronomètre...)
      if (c == 'X') { chargerVilles(); memset(releves, 0, sizeof releves); }
      if (c == 'S') {  // diagnostic Wi-Fi, sans afficher de nom
        WiFi.mode(WIFI_STA);
        WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t i) { Serial.printf("COUPE raison=%d\n", i.wifi_sta_disconnected.reason); },
                     ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
        wifi_config_t k = {};
        esp_wifi_get_config(WIFI_IF_STA, &k);
        Serial.printf("cle=%d caracteres\n", (int)strnlen((char *)k.sta.password, 64));
        int n = WiFi.scanNetworks();
        for (int i = 0; i < n; i++) Serial.printf("%s %d dBm canal %d secu %d\n", WiFi.SSID(i) == (const char *)k.sta.ssid ? "** LE RESEAU" : "   autre", (int)WiFi.RSSI(i), (int)WiFi.channel(i), (int)WiFi.encryptionType(i));
        uint32_t t0 = millis();
        bool ok = connectWiFi();
        Serial.printf("ETAT wifi=%d en %d ms, rssi=%d\n", ok, (int)(millis() - t0), (int)WiFi.RSSI());
        for (int e = 0; e < 3 && !ok; e++) {
          WiFi.mode(WIFI_OFF);
          delay(300);
          WiFi.mode(WIFI_STA);
          int d = esp_wifi_disable_pmf_config(WIFI_IF_STA);
          t0 = millis();
          ok = connectWiFi();
          Serial.printf("sans PMF (%d) : wifi=%d en %d ms, rssi=%d\n", d, ok, (int)(millis() - t0), (int)WiFi.RSSI());
        }
        WiFi.mode(WIFI_OFF);
      }
      if (c == 'W') { Serial.printf("ETAT reseau=%d\n", reseauEnregistre().length()); }
      if (c == 'g') menuClair = !menuClair;
      if (c == 'J') {  // faux journal : les n derniers jours
        int n = Serial.parseInt();
        int32_t auj = secondes() / 86400;
        Jour vrai = jour;
        for (int i = n; i > 0; i--) {
          memset(&jour, 0, sizeof jour);
          jour.j = auj - i;
          jour.compteur = 3000 + i * 1717 % 9000;
          jour.suivi = true;
          for (int k = 0; k < NB_MODES; k++) jour.ms[k] = 1000 * (k == 0 ? 1200 : i * 13 % 90 * k);
          for (int k = 0; k < 24; k++) jour.mv[k] = 3900 + i * 24 - k;
          suivreJour((jour.j + 1) * 86400LL, jour.compteur + 5);
        }
        jour = vrai;
        Serial.printf("ETAT libre=%u sur %u\n", (unsigned)(LittleFS.totalBytes() - LittleFS.usedBytes()), (unsigned)LittleFS.totalBytes());
      }
      if (c == 'N') {  // termine la fausse nuit de « n », puis remet la liste des vraies nuits
        Nuit v[7];
        int nb = lireNuits(v);
        finirNuit();
        Serial.printf("ETAT nuits %d -> %d\n", nb, lireNuits(v));
        Preferences p;
        p.begin("sommeil", false);
        if (nb) p.putBytes("nuits", v + 1, nb * sizeof(Nuit));
        else p.remove("nuits");
        p.end();
      }
      if (c == 'E') { effacerJournal(); memset(&jour, 0, sizeof jour); suivreJour(secondes(), sensor.getCounter()); }
      if (c == 'L') {  // le journal tel que la page le reçoit
        uint32_t t0 = millis();
        bool ok = disque();
        Serial.printf("DISQUE %d en %lu ms\n", ok, (unsigned long)(millis() - t0));
        String noms[6];
        int n = listerMois(noms, 6);
        for (int i = 0; i < n; i++) {
          File f = LittleFS.open(noms[i]);
          Serial.printf("%s %u octets\n", noms[i].c_str(), (unsigned)f.size());
          while (f.available()) Serial.write(f.read());
        }
        basculer(modeCourant);
        Serial.print(ligneCsv(jour, true));
        Serial.printf("ETAT actif=%d pris=%d plein=%d\n", journalActif, (int)journalPris, journalPlein);
      }
      if (c == 'A') { journalActif = Serial.parseInt(); jour.suivi |= journalActif; sauverReglagesJournal(); }
      if (c == 'D') decouverte();  // l'écran du mode découverte, sans rien effacer
      if (c == 'Q') notice();
      if (c == 'U') choisirCadran();
#ifdef LEGER
      if (c == 'L') { reglagesLeger(); afficherCadran(false); }
      if (c == 'K') { eco = (eco + 1) % 4; Serial.printf("eco %d\n", eco); }
      if (c == 'A') pause();  // comme le réveil par le minuteur interne
      if (c == 'X') exacte(false);
#endif
      if (c == 'G') { if (!guideEtape) guideEtape = 1; guide(); }
      if (c == 'P') portail();
      if (c == 'Y') { surReseau = true; Serial.printf("ETAT r=%d\n", portail()); surReseau = false; }
      if (c == 'v') {  // le capteur retient-il les mouvements ?
        Serial.printf("ETAT init=%d\n", surveillerMouvements(true));
        for (int i = 0; i < 10; i++) { delay(1000); Accel a; sensor.getAccel(a); Serial.printf("%d (%d %d %d) ", aBouge(), a.x, a.y, a.z); }
        surveillerMouvements(nuitActive);
        Serial.println();
      }
      if (c == 'n') {  // fausse nuit de 7 h 50, commencée à 23:05
        memset(nuitBits, 0, sizeof nuitBits);
        nuitNb = 470;
        nuitDebut = secondes() / 86400 * 86400 - 55 * 60;
        for (int i = 0; i < nuitNb; i++)
          if (i < 18 || i > 455 || (i > 200 && i < 212) || i % 37 == 0 || (i > 330 && i < 337)) nuitBits[i / 8] |= 1 << (i % 8);
        Bilan b = calculerBilan();
        Serial.printf("ETAT debut=%d fin=%d dormi=%d reveils=%d agite=%d note=%d portee=%d\n", b.debut, b.fin, b.dormi, b.reveils, b.agite, b.note, b.portee);
      }
      if (c == 'a') { revMode = Serial.parseInt(); revH = Serial.parseInt(); revM = Serial.parseInt(); derniereVerif = secondes(); }
      if (c == 'T') {
        time_t s = strtoul(Serial.readStringUntil('\n').c_str(), 0, 10);
        tmElements_t n;
        breakTime(s, n);
        RTC.set(n);
        derniereVerif = 0;
        synchro = false;
      }
      if (c == 'f') minFin = maintenant() + Serial.parseInt() * 1000LL;
      if (c == 'z') { Serial.println("DODO"); Serial.flush(); return; }
      if (c == 'q') {
        RTC.read(currentTime);
        Serial.printf("ETAT s=%lld cadran=%d sombres=%lx rev=%d %02d:%02d utc=%d minFin=%lld batt=%.2f\n", (long long)secondes(),
                      cadran, (unsigned long)sombres, revMode, revH, revM, ecartUTC(currentTime), (long long)minFin, getBatteryVoltage());
      }
      Serial.println("OK");
    }
  }
#endif
};
