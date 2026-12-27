// Multicadrans : plusieurs cadrans et des outils pour les montres Watchy (SQFMI).
// Réglages personnels (lieu, langue, fuseau) : settings.h
//
//   MENU   (appui simple) : cadrans, chronomètre, minuteur, réveil, tachymètre, réglages
//   HAUT   (appui long)   : chronomètre
//   BAS    (appui long)   : minuteur
//   RETOUR (appui long)   : réveil
//   Dans « Cadrans » : haut / bas pour défiler, retour pour clair / sombre, menu pour valider.
//
// Sources et licences des cadrans : en-tête de chaque fichier f_*.h.

#include <Watchy.h>
#include <sunset.h>
#include <esp_wifi.h>
#include <Fonts/FreeSansBold9pt7b.h>
#include <Fonts/FreeMonoBold12pt7b.h>
#include "settings.h"
#include "couleurs.h"
#include "temps.h"
#include "journal.h"
#include "meteo.h"
#include "font_sevenseg10.h"
#include "font_dseg7_bold25.h"
#include "font_dseg7_reg39.h"

#include "f_orbital.h"
#include "f_7seg.h"
#include "f_brain.h"
#include "f_mf.h"
#include "f_divers.h"
#include "f_wos.h"
#if __has_include("f_qlock.h")  // sans licence connue : absent de la version publique
#include "f_qlock.h"
#define AVEC_QLOCK
#endif
#if __has_include("f_perso.h")  // cadrans faits d'images personnelles : absents de la version publique
#include "f_perso.h"
#define AVEC_PERSO
#endif

f_orbital::Face cOrbital(settings);
f_7seg::Face c7seg(settings);
f_chrono::Face cChrono(settings);
f_brain::Bahn cBahn(settings);
f_brain::Redub cRedub(settings);
f_bttf::Face cBttf(settings);
f_mf::Analog cAnalog(settings);
f_brain::Hobbit cHobbit(settings);
f_bcd::Face cBcd(settings);
f_line::Face cLine(settings);
f_s2::Face cS2(settings);
f_mf::Train cTrain(settings);
#ifdef AVEC_QLOCK
f_qlock::Face cQlock(settings);
#endif
#ifdef AVEC_PERSO
FACES_PERSO
#endif

struct FicheCadran {
  Watchy *c;
  bool sombreAuDepart;  // aspect d'origine du cadran
  uint8_t x, y;         // coin haut-gauche du symbole de réveil (15 x 16)
  bool mini;            // symbole réduit (9 x 9)
  bool dessineEnviron;  // version Léger : le cadran écrit lui-même que l'heure est arrondie
};

const FicheCadran CADRANS[] = {
  {&cOrbital, false, 3, 20, false},
  {&c7seg, true, 92, 95, false},
  {&cChrono, false, 93, 163, false},
  {&cBahn, false, 17, 42, false},
  {&cRedub, true, 26, 53, false},
  {&cBttf, false, 12, 121, false},
  {&cAnalog, false, 122, 143, false},
  {&cHobbit, false, 178, 6, false},
  {&cBcd, false, 14, 5, false},
  {&cLine, true, 93, 125, false},
  {&cS2, false, 93, 136, false},
  {&cTrain, false, 64, 8, false},
#ifdef AVEC_QLOCK
  {&cQlock, false, 190, 96, true},
#endif
#ifdef AVEC_PERSO
  FICHES_PERSO
#endif
};
const int NB = sizeof(CADRANS) / sizeof(CADRANS[0]);

#include "montre.h"

Montre watchy(settings);

void setup() {
#ifdef ESSAI
  Serial.begin(115200);
#endif
  watchy.demarrer();
}
void loop() {}
