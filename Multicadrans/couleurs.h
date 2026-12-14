// Couleurs communes à tous les cadrans.
// Chaque cadran dessine avec NOIR / BLANC ; quand "inverse" est vrai,
// les deux s'échangent : c'est ce qui donne la version claire ou sombre.
#pragma once
#include <GxEPD2.h>

bool inverse = false;

#define NOIR  (inverse ? GxEPD_WHITE : GxEPD_BLACK)
#define BLANC (inverse ? GxEPD_BLACK : GxEPD_WHITE)
