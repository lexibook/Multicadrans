// Journal : une ligne par jour (pas, nuit, et si on l'active temps passé par
// mode et batterie), dans la partie libre de la mémoire flash.
// Un fichier CSV par mois : /2026-12.csv. Un an prend moins de 100 Ko.
#pragma once
#include "version.h"
#include <LittleFS.h>
#include <Preferences.h>

// Temps éveillé par mode, et compteurs. Ordre = colonnes du fichier.
enum { M_CADRAN, M_MENU, M_CHRONO, M_MINUTEUR, M_NUIT, M_WIFI, M_PORTAIL, M_SONNERIE, NB_MODES };
enum { N_REVEILS, N_APPUIS, N_ECRANS, N_WIFI_OK, N_WIFI_KO, NB_COMPTES };
const char *const NOM_USAGE[NB_MODES] = {T("Cadran", "Face"), T("Menus", "Menus"), T("Chrono", "Stopwatch"), T("Minuteur", "Timer"),
                                         T("Sommeil", "Sleep"), T("Wi-Fi, météo", "Wi-Fi"), T("Page web", "Web page"), T("Sonnerie", "Alarm")};
// Noms de colonnes identiques dans toutes les langues : le fichier peut être relu par un programme
const char ENTETE_CSV[] = "date;partial;steps;sleep_start;sleep_end;sleep_min;wakeups;restless_min;sleep_score;"
                          "face_s;menu_s;stopwatch_s;timer_s;night_s;wifi_s;portal_s;alarm_s;"
                          "wakes;presses;screens;wifi_ok;wifi_fail;"
                          "mv_00;mv_01;mv_02;mv_03;mv_04;mv_05;mv_06;mv_07;mv_08;mv_09;mv_10;mv_11;"
                          "mv_12;mv_13;mv_14;mv_15;mv_16;mv_17;mv_18;mv_19;mv_20;mv_21;mv_22;mv_23;version;model\r\n";

struct Jour {
  int32_t j;                     // jours depuis 1970, 0 = pas commencé
  uint32_t pasAvant, compteur;   // pas comptés avant une remise à zéro du capteur, dernière valeur lue
  int16_t nDebut, nFin, nDormi, nAgite;  // nuit terminée ce jour-là, en minutes ; nDormi 0 = aucune
  uint8_t nReveils, nNote;
  bool suivi;                    // journal d'utilisation activé au moins une partie du jour
  uint32_t ms[NB_MODES];
  uint16_t nb[NB_COMPTES];
  uint16_t mv[24];               // batterie à chaque heure, 0 = pas de mesure
};
RTC_DATA_ATTR Jour jour;
RTC_DATA_ATTR bool journalActif = false;
RTC_DATA_ATTR bool journalPlein = false;
RTC_DATA_ATTR int32_t journalPris = 0;  // dernier jour que l'utilisateur dit avoir enregistré

// ------------------------------------------------------------ Temps par mode
int modeCourant = M_CADRAN;
uint32_t modeDepuis = 0;
int basculer(int m) {
  uint32_t t = millis();
  if (journalActif) jour.ms[modeCourant] += t - modeDepuis;
  modeDepuis = t;
  int avant = modeCourant;
  modeCourant = m;
  return avant;
}
struct Mode {  // le temps de vie de l'objet est compté dans ce mode
  int avant;
  Mode(int m) : avant(basculer(m)) {}
  ~Mode() { basculer(avant); }
};
void compter(int n) { if (journalActif && jour.nb[n] < 65535) jour.nb[n]++; }

// ------------------------------------------------------------ Fichiers
bool disque() {
  static int8_t etat = -1;
  if (etat < 0) etat = LittleFS.begin(true);  // formate à la première utilisation
  return etat;
}
String ligneCsv(const Jour &x, bool enCours) {
  tmElements_t t;
  breakTime((time_t)x.j * 86400, t);
  char c[64];
  String r;
  r.reserve(400);
  snprintf(c, sizeof c, "%04d-%02d-%02d;%d;%lu;", tmYearToCalendar(t.Year), t.Month, t.Day, enCours, (unsigned long)(x.pasAvant + x.compteur));
  r += c;
  if (x.nDormi) {
    snprintf(c, sizeof c, "%02d:%02d;%02d:%02d;%d;%d;%d;%d", x.nDebut / 60, x.nDebut % 60, x.nFin / 60, x.nFin % 60, x.nDormi, x.nReveils, x.nAgite, x.nNote);
    r += c;
  } else {
    r += ";;;;;";
  }
  for (uint32_t v : x.ms) { r += ';'; if (x.suivi) r += (v + 500) / 1000; }
  for (uint16_t v : x.nb) { r += ';'; if (x.suivi) r += v; }
  for (uint16_t v : x.mv) { r += ';'; if (v) r += v; }
  r += ";" VERSION_MC ";" MODELE_MC "\r\n";  // programme en place à la fin de la journée
  return r;
}
void nomMois(int32_t j, char *nom) {  // 16 caractères
  tmElements_t t;
  breakTime((time_t)j * 86400, t);
  snprintf(nom, 16, "/%04d-%02d.csv", tmYearToCalendar(t.Year), t.Month);
}
// Noms des fichiers, du plus ancien au plus récent
int listerMois(String *noms, int maxi) {
  int n = 0;
  File d = LittleFS.open("/");
  while (File f = d.openNextFile()) {
    String s = String("/") + f.name();
    if (!s.endsWith(".csv")) continue;
    int i;
    if (n == maxi) {  // ne garde que les plus récents
      if (s < noms[0]) continue;
      for (i = 1; i < n; i++) noms[i - 1] = noms[i];
      n--;
    }
    for (i = n++; i > 0 && noms[i - 1] > s; i--) noms[i] = noms[i - 1];
    noms[i] = s;
  }
  return n;
}
// Rien n'est effacé tant qu'il y a de la place. Sinon, seulement le plus ancien
// mois, et seulement si l'utilisateur a confirmé l'avoir enregistré.
void faireDeLaPlace() {
  const size_t RESERVE = 100 * 1024;
  journalPlein = false;
  while (LittleFS.totalBytes() - LittleFS.usedBytes() < RESERVE) {
    File d = LittleFS.open("/");
    String vieux;
    while (File f = d.openNextFile()) {
      String s = String("/") + f.name();
      if (s.endsWith(".csv") && (!vieux.length() || s < vieux)) vieux = s;
    }
    d.close();
    char pris[16];
    nomMois(journalPris, pris);
    if (!vieux.length() || !(vieux < String(pris))) { journalPlein = true; return; }
    if (!LittleFS.remove(vieux)) return;
  }
}

// ------------------------------------------------------------ Vie d'une journée
void sauverJour() {  // une copie hors de la mémoire RTC, pour ne pas tout perdre batterie vide
  Preferences p;
  p.begin("journal", false);
  p.putBytes("jour", &jour, sizeof jour);
  p.end();
}
void sauverReglagesJournal() {
  Preferences p;
  p.begin("journal", false);
  p.putBool("actif", journalActif);
  p.putInt("pris", journalPris);
  p.end();
}
void chargerJournal() {
  Preferences p;
  p.begin("journal", false);
  if (p.getBytesLength("jour") != sizeof jour || p.getBytes("jour", &jour, sizeof jour) != sizeof jour) memset(&jour, 0, sizeof jour);
  journalActif = p.getBool("actif", false);
  journalPris = p.getInt("pris", 0);
  p.end();
}
void lirePas(uint32_t compteur) {
  if (!compteur) return;  // remis à zéro, ou lecture ratée : le total ne change pas
  if (compteur < jour.compteur) jour.pasAvant += jour.compteur;  // capteur remis à zéro en cours de journée
  jour.compteur = compteur;
}
// À chaque minute. Vrai au changement de jour : le compteur de pas doit repartir de zéro.
bool suivreJour(int64_t s, uint32_t compteur) {
  int32_t j = s / 86400;
  if (j < 19723) return false;  // avant 2024 : la montre n'est pas à l'heure
  if (j == jour.j || j == jour.j - 1) { lirePas(compteur); return false; }  // -1 : voyage vers l'ouest
  bool nouveau = jour.j != 0;
  if (nouveau) {
    if (j == jour.j + 1) lirePas(compteur);
    if (disque()) {
      char nom[16];
      nomMois(jour.j, nom);
      faireDeLaPlace();
      if (File f = LittleFS.open(nom, "a")) {
        f.print(ligneCsv(jour, false));
        f.close();
      }
    }
  }
  memset(&jour, 0, sizeof jour);
  jour.j = j;
  jour.suivi = journalActif;
  if (!nouveau) jour.compteur = compteur;
  sauverJour();
  return nouveau;
}
void effacerJournal() {
  if (disque()) {
    String noms[12];
    int n;
    while ((n = listerMois(noms, 12)) > 0) {
      bool ok = true;
      for (int i = 0; i < n; i++) ok &= LittleFS.remove(noms[i]);
      if (!ok) break;
    }
  }
  memset(jour.ms, 0, sizeof jour.ms);
  memset(jour.nb, 0, sizeof jour.nb);
  memset(jour.mv, 0, sizeof jour.mv);
  jour.suivi = journalActif;
  journalPlein = false;
  journalPris = 0;
  sauverJour();
  sauverReglagesJournal();
}
