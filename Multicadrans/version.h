// À changer à chaque version publiée, même petite : elle est notée chaque jour dans le journal.
#pragma once
#define VERSION_MC "2.2"
#define VERSION_LEGER "1.0"  // version Léger (cadrans seuls, mode économie)
#if defined(ARDUINO_WATCHY_V10)
#define MODELE_MC "1.0"
#elif defined(ARDUINO_WATCHY_V15)
#define MODELE_MC "1.5"
#elif defined(ARDUINO_WATCHY_V20)
#define MODELE_MC "2.0"
#else
#define MODELE_MC "3"
#endif
