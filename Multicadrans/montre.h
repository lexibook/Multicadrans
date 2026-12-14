// La montre : cadrans, menu et outils.
#pragma once
#include "outils.h"

class Montre : public Watchy {
  using Watchy::Watchy;

 public:
  // ---------------------------------------------------------- Cadrans
  void drawWatchFace() override {
    if (currentTime.Hour == 0 && currentTime.Minute == 0) sensor.resetStepCounter();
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
    inverse = false;  // les menus restent normaux
  }

  void afficherCadran(bool partiel) {
    RTC.read(currentTime);
    showWatchFace(partiel);
  }

  // ---------------------------------------------------------- Sortie de sommeil
  void demarrer() {
    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    uint64_t touches = esp_sleep_get_ext1_wakeup_status();
    if (cause != ESP_SLEEP_WAKEUP_EXT0 && cause != ESP_SLEEP_WAKEUP_EXT1 && cause != ESP_SLEEP_WAKEUP_TIMER) {
      uint32_t d = 0;
      for (int i = 0; i < NB; i++)
        if (CADRANS[i].sombreAuDepart) d |= 1u << i;
      charger(d);
      init();  // démarrage complet, puis sommeil (ne revient pas)
    }
#ifdef ARDUINO_ESP32S3_DEV
    Wire.begin(WATCHY_V3_SDA, WATCHY_V3_SCL);
#else
    Wire.begin(SDA, SCL);
#endif
    RTC.init();
    display.epd2.initWatchy();
    display.epd2.setBusyCallback(0);  // pas de mini-sommeil : il ferait rater des appuis
    for (uint32_t b = MENU; b <= BAS; b++) {
      pinMode(BROCHE[b], MODE_BOUTON);
      dernierFront[b] = millis();
      attachInterruptArg(BROCHE[b], surBouton, (void *)b, CHANGE);
    }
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
    if (echeances()) return;
    afficherCadran(true);
    if (settings.vibrateOClock && currentTime.Minute == 0) vibMotor(75, 4);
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
    }
    afficherCadran(false);
    return true;
  }

  // Vibre jusqu'à un appui (1 min au plus). Vrai = à répéter dans 5 min.
  bool sonner(const char *titre, bool reveil) {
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
        s++;
        r += (uint8_t)*s == 0xA0 ? 'a' : (uint8_t)*s == 0xBB ? 'u' : 'e';
      } else {
        r += *s;
      }
    }
    return r;
  }
  void texte(const char *s, int x, int y, uint16_t coul = GxEPD_WHITE) {
    display.setFont(&FreeMonoBold9pt7b);
    display.setTextColor(coul);
    display.setTextWrap(false);
    display.setCursor(x, y);
    display.print(sansAccent(s));
    display.setTextWrap(true);
    for (int col = 0; *s; s++, col++) {
      if ((uint8_t)*s != 0xC3) continue;
      uint8_t k = *++s;
      int cx = x + col * 11 + 5, cy = y - 12;
      for (int i = 0; i < 2; i++) {
        if (k == 0xA9) display.drawLine(cx - 1 + i, cy + 2, cx + 1 + i, cy, coul);                          // é
        else if (k == 0xA8 || k == 0xA0) display.drawLine(cx - 1 + i, cy, cx + 1 + i, cy + 2, coul);        // è à
        else {                                                                                              // ê û
          display.drawLine(cx - 2, cy + 2 - i, cx, cy - i, coul);
          display.drawLine(cx, cy - i, cx + 2, cy + 2 - i, coul);
        }
      }
    }
  }
  int largeur(const char *s) { return sansAccent(s).length() * 11; }
  void centre(const char *s, int y, uint16_t coul = GxEPD_WHITE) { texte(s, 100 - largeur(s) / 2, y, coul); }
  void droite(const char *s, int y, uint16_t coul = GxEPD_WHITE) { texte(s, 197 - largeur(s), y, coul); }

  void ecran(const char *titre) {
    display.setFullWindow();
    display.fillScreen(GxEPD_BLACK);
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
    display.setTextColor(GxEPD_WHITE);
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
      for (int i = 0; i < n; i++) {
        int y = 20 + i * 27;
        bool c = i == choix;
        if (c) display.fillRect(0, y - 18, 200, 26, GxEPD_WHITE);
        texte(noms[i], 5, y, c ? GxEPD_BLACK : GxEPD_WHITE);
        if (infos && infos[i]) droite(infos[i], y, c ? GxEPD_BLACK : GxEPD_WHITE);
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
    static const char *const NOMS[] = {T("Cadrans", "Faces"), T("Chronomètre", "Stopwatch"), T("Minuteur", "Timer"),
                                       T("Réveil", "Alarm"), T("Tachymètre", "Tachymeter"),
                                       T("Réglages", "Settings")};
    int choix = 0;
    bool suite = true;
    while (suite) {
      char rev[8];
      snprintf(rev, sizeof rev, "%02d:%02d", revH, revM);
      const char *marche = T("marche", "on");
      const char *infos[6] = {nullptr, chrDebut ? marche : nullptr, minFin ? marche : minReste ? "pause" : nullptr,
                              revMode ? rev : nullptr, nullptr, nullptr};
      int r = liste(NOMS, infos, 6, choix, true);
      if (r < 0) break;
      choix = r;
      switch (r) {
        case 0: suite = choisirCadran(); break;
        case 1: suite = chrono(); break;
        case 2: suite = minuteur(); break;
        case 3: suite = reglerReveil(); break;
        case 4: suite = tachymetre(); break;
        case 5: suite = reglages(); break;
      }
    }
    afficherCadran(false);
  }

  // Les écrans renvoient vrai pour revenir au menu, faux pour revenir à l'heure.

  bool choisirCadran() {
    bool r = false;
    while (true) {
      afficherCadran(false);
      Evt e = lire(60000);
      if (e.b == RIEN || e.b == SORTIE) break;
      while (e.b == HAUT || e.b == BAS || e.b == RETOUR) {
        if (e.b == HAUT) cadran = (cadran + NB - 1) % NB;
        if (e.b == BAS) cadran = (cadran + 1) % NB;
        if (e.b == RETOUR) sombres ^= 1u << cadran;
        e = prendre();
      }
      if (e.b == MENU) { r = true; break; }
    }
    sauver();
    return r;
  }

  bool chrono() {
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
    bool complet = true;
    uint32_t actif = millis();
    while (true) {
      bool regle = !minFin && !minReste;
      ecran(T("Minuteur", "Timer"));
      int64_t r = minFin ? minFin - maintenant() : minReste;
      if (r < 0) r = 0;
      duree(regle ? minDuree * 60000LL : r + 999, 120);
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
          int pas = e.repete ? 5 : 1;
          minDuree = constrain(minDuree + (e.b == HAUT ? pas : -pas), 1, 600);
          e = prendre();
        }
        if (e.b == MENU) { minFin = enMs(e.t) + minDuree * 60000LL; sauver(); }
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
    if (actif) display.fillRect(x - 4, y - 16, largeur(t) + 8, 23, GxEPD_WHITE);
    texte(t, x, y, actif ? GxEPD_BLACK : GxEPD_WHITE);
  }
  void souligner(int c) { display.fillRect(c == 0 ? 8 : 112, 122, 82, 5, GxEPD_WHITE); }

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
                                       T("Accéléromètre", "Accelerometer"), T("Vibreur", "Vibration"), T("Infos", "About")};
    int choix = 0;
    while (true) {
      int r = liste(NOMS, nullptr, 6, choix, true);
      if (r == -1) return true;
      if (r < 0) return false;
      choix = r;
      if (r == 0 && !reglerHeure()) return false;
      if (r == 1) heureInternet();
      if (r == 2) {
        setupWifi();
        display.epd2.setBusyCallback(0);
        vider();
        if (lire(30000).b == SORTIE) return false;
      }
      if (r == 3) showAccelerometer();
      if (r == 4) vibMotor(100, 10);
      if (r == 5) {
        infos();
        if (lire(30000).b == SORTIE) return false;
      }
      vider();
    }
  }

  void heureInternet() {
    const char *titre = T("Heure Internet", "Internet time");
    ecran(titre);
    centre(T("Connexion...", "Connecting..."), 100);
    display.display(false);
    RTC.read(currentTime);
    int64_t avant = secondes();
    uint32_t t0 = millis();
    const char *m = T("Wi-Fi absent", "No Wi-Fi");
    if (connectWiFi()) {
      m = T("Erreur", "Failed");
      int d = ecartUTC(currentTime);
      if (syncNTP(d)) {
        RTC.read(currentTime);  // l'heure d'été est revérifiée avec la bonne date
        int d2 = ecartUTC(currentTime);
        if (d2 != d) syncNTP(d2);
        decalerTout(secondes() - avant - (millis() - t0) / 1000);
        m = T("Heure à jour", "Time updated");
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
  }

  void infos() {
    char t[32];
    ecran(T("Infos", "About"));
    snprintf(t, sizeof t, T("Batterie %.2f V", "Battery %.2f V"), getBatteryVoltage());
    centre(t, 80);
    snprintf(t, sizeof t, T("%lu pas", "%lu steps"), (unsigned long)sensor.getCounter());
    centre(t, 105);
    centre("Version 2.0", 140);
    display.display(false);
  }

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
