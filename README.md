# Multicadrans

*[English below](#english)*

Douze cadrans et des outils dans un seul programme pour les montres e-paper **Watchy** (SQFMI), dans l'esprit de [Multi_face_Watchy](https://github.com/uCBill/Multi_face_Watchy).

## Télécharger

| Version | Contenu | Téléchargement |
|---|---|---|
| **Léger 1.0, non vérifiée** (décembre 2026) | les cadrans seuls, sans outils ni capteur de mouvement, avec un mode économie pour la batterie ([voir plus bas](#multicadrans-léger)) | programmes dans la [release Léger 1.0](https://github.com/lexibook/Multicadrans/releases/tag/leger-1.0) |
| **2.2, stable** (décembre 2026) | guide de mise en route, langue au choix sur la montre, notice dans la montre, top horaire réglable, remise à zéro | [Multicadrans 2.2 (ZIP)](https://github.com/lexibook/Multicadrans/archive/refs/tags/v2.2.zip) · [voir](https://github.com/lexibook/Multicadrans/tree/v2.2) |
| **2.1, version de test** (décembre 2026) | 12 cadrans, outils, sommeil, météo, heures du monde, objectif de pas, journal | [Multicadrans 2.1 (ZIP)](https://github.com/lexibook/Multicadrans/archive/refs/tags/v2.1.zip) · [voir](https://github.com/lexibook/Multicadrans/tree/v2.1) |
| **2.0, stable** (décembre 2026) | 12 cadrans, chronomètre, minuteur, réveil, tachymètre | [Multicadrans 2.0 (ZIP)](https://github.com/lexibook/Multicadrans/archive/refs/tags/v2.0.zip) · [voir](https://github.com/lexibook/Multicadrans/tree/v2.0) |

Chaque version est complète et indépendante, avec son mode d'emploi. Cette page décrit la 2.2. L'historique est dans [CHANGELOG.md](CHANGELOG.md), et les programmes prêts à installer sont dans les [Releases](https://github.com/lexibook/Multicadrans/releases).

![Les cadrans](images/cadrans.png)
![Les outils](images/outils.png)
![Nouveautés de la version 2.2](images/nouveautes-2.2.png)
![La page de réglage sur le téléphone, avec des données d'exemple](images/page-telephone.png)

- **Cadrans** : Orbital, 7 segments, Chronometer, Bahn, Re-Dub, BTTF, Analog, Hobbit Time, BCD, Line, S2 Analog, Train. Chacun en version claire ou sombre.
- **Outils** : chronomètre avec tours, minuteur (par pas de 30 ou 10 secondes), réveil vibrant (avec symbole sur tous les cadrans et rappel), tachymètre.
- **Sommeil** : durée, réveils et qualité estimés d'après les mouvements du poignet, avec les 7 dernières nuits. Ce n'est pas un appareil médical.
- **Météo** : 5 villes, 3 jours de prévisions, sans clé, par [Open-Meteo](https://open-meteo.com/). Prête à l'heure choisie, avant de partir, puis consultable hors ligne pendant 48 heures.
- **Heures du monde** et mode voyage, objectif de pas, rappel pour bouger après une heure sans marcher.
- Le chronomètre, le minuteur et le réveil continuent montre endormie.
- Appui long d'une seconde pour les raccourcis : rien ne se lance par accident.
- **Première mise en route** guidée, en français ou en anglais : la langue se choisit sur la montre.

Le mode d'emploi illustré est dans [Mode-emploi.pdf](Mode-emploi.pdf). Sur la montre, Réglages → Notice affiche un QR code vers celui de la version installée.

## Multicadrans Léger

Les mêmes cadrans, et rien d'autre : pour qui veut seulement une montre qui donne l'heure. C'est le même code, compilé avec `LEGER`.

- **Ce qui part** : chronomètre, minuteur, réveil, tachymètre, sommeil, pas, météo, heures du monde, Wi-Fi, journal, vibration à chaque heure. Le capteur de mouvement est éteint ; sur les cadrans qui montraient les pas ou la météo, ces cases restent vides.
- **Les boutons** : Menu change de cadran. Menu gardé 3 secondes ouvre les réglages (heure, économie, langue, infos, remise à zéro). Les autres boutons affichent l'heure.
- **L'heure d'été et d'hiver** change toute seule, sans Wi-Fi (règle européenne).
- **Le mode économie** (Réglages → Économie) : après un appui, l'heure exacte reste au moins une minute, puis la montre passe en **pause** (écran d'accueil « Appuyez sur un bouton », réveil par les boutons seulement) ou montre l'heure **arrondie à 5 ou 10 minutes**, avec le signe ≈.

**Pourquoi la batterie dure plus longtemps :** la version complète réveille la montre chaque minute pour redessiner l'heure, soit 1 440 réveils par jour, chacun avec un rafraîchissement de l'écran. Avec l'économie, ce n'est plus que 288 réveils par jour (5 min), 144 (10 min), ou seulement ceux des appuis (pause). L'écran à encre garde son image sans courant. Le capteur de mouvement, allumé en permanence dans la version complète pour compter les pas, est éteint. L'autonomie réelle n'est pas encore mesurée.

**Non vérifiée :** elle compile pour les quatre modèles mais n'a jamais tourné sur une vraie montre. Sauvegardez d'abord la vôtre ; pour revenir en arrière, installez le fichier de mise à jour de la 2.2. Vos retours sont les bienvenus dans les [Issues](https://github.com/lexibook/Multicadrans/issues).

Pour compiler le Léger : ajouter `-DLEGER` aux options du compilateur (avec arduino-cli : `--build-property "compiler.cpp.extra_flags=-DLEGER"`).

## Nouveautés de la version 2.2

- Guide de première mise en route : langue, boutons, heure (par Wi-Fi, à la main ou telle quelle), top horaire, objectif de pas, rappel pour bouger, choix du cadran. À revoir dans Réglages → Guide démarrage.
- Mode découverte : neuve ou après une remise à zéro, la montre montre une image d'accueil et reste endormie jusqu'au premier appui.
- Langue choisie sur la montre, français ou anglais (Réglages → Langue).
- Top horaire réglable : la vibration à chaque heure pile se coupe dans Réglages → Top horaire.
- Remise à zéro (Réglages, garder Menu appuyé 3 secondes) : tout est effacé, pour donner ou revendre la montre.
- Notice dans la montre (Réglages → Notice) et lien sur la page du téléphone.
- Choix du cadran plus clair : le rôle des boutons clignote dans les coins, le cadran se voit en entier, seul Menu valide.
- Écrans d'explication plus lisibles : une consigne par paragraphe, ponctuation, noms des boutons en blanc sur noir.

Essayée sur une Watchy 1.0. La mise à jour depuis la 2.1 garde les réglages et ne relance pas le guide.

## Nouveautés de la version 2.1

- Suivi du sommeil, météo de 5 villes, heures du monde et mode voyage.
- Météo préparée chaque jour avant l'heure de votre choix, commune au menu et au cadran 7 segments.
- Menu à la carte : les outils inutiles se masquent depuis le téléphone.
- Objectif de pas quotidien et rappel pour bouger.
- Minuteur réglable par 30 ou 10 secondes, menus clairs ou sombres.
- Page de réglage refaite pour le téléphone, en français ou en anglais : choix du Wi-Fi, 188 grandes villes à chercher par nom ou par décalage UTC (ou toute autre ville), outils du menu.
- Pas des 7 derniers jours et 7 dernières nuits sur cette même page, avec un mode clair ou sombre.
- Journal d'utilisation, coupé au départ : temps passé dans chaque mode et tension de la batterie, à télécharger en CSV.
- Écran *À propos* avec un QR code vers cette page (Réglages → Infos).

**Version de test :** ces nouveautés ont été essayées rapidement sur une Watchy 1.0. Le suivi d'une nuit entière et l'effet sur l'autonomie restent à vérifier. Pour un programme plus simple, prenez la 2.0. Vos retours sont les bienvenus dans les [Issues](https://github.com/lexibook/Multicadrans/issues).

## Compatibilité

| Montre | Compile | Essayé sur une vraie montre |
|---|---|---|
| Watchy 1.0 | oui | **oui** |
| Watchy 1.5 | oui | non |
| Watchy 2.0 | oui | non |
| Watchy 3 | oui | non |

Vos retours sur les versions 1.5, 2.0 et 3 sont les bienvenus. **Sauvegardez d'abord le programme actuel de la montre** :

```
python -m esptool --port COM5 read-flash 0 ALL sauvegarde.bin
```

## Installation sans compiler

Dans les [Releases](https://github.com/lexibook/Multicadrans/releases), prenez le fichier de votre modèle. Il faut [esptool](https://docs.espressif.com/projects/esptool/) et le bon port à la place de `COM5`.

- **Première installation** (efface les réglages de la montre, puis démarre sur l'image d'accueil et le guide) : `python -m esptool --port COM5 write-flash 0x0 multicadrans-2.2-watchy-1.0-complet.bin`
- **Mise à jour, ou retour à une ancienne version** (garde le Wi-Fi et le journal) : `python -m esptool --port COM5 write-flash 0x10000 multicadrans-2.2-watchy-1.0-mise-a-jour.bin`

La langue, français ou anglais, se choisit sur la montre au premier démarrage, ou plus tard dans Réglages → Langue. Paris est la ville de départ ; pour un autre lieu, compilez comme ci-dessous.

## Installation (Arduino IDE)

1. Installer les cartes **esp32** d'Espressif (testé avec la 3.3.0).
2. Installer par le gestionnaire de bibliothèques : **Watchy** (testé avec la 1.4.15, accepter ses dépendances) et **sunset**.
3. Ouvrir `Multicadrans/Multicadrans.ino` et adapter `settings.h` : latitude, longitude, ville de départ, fuseau horaire, langue de départ. Les villes de la météo se choisissent ensuite sur la montre : Réglages → Wi-Fi → changer, puis *Villes et menu* sur la page du téléphone.
4. Choisir la carte :
   - Watchy 1.0, 1.5, 2.0 : carte **Watchy**, la bonne *Board Revision*, partition **Huge APP**.
   - Watchy 3 : carte **ESP32S3 Dev Module**, *Flash Size* 8MB, partition **8M with spiffs**.
5. Téléverser. Si la batterie affiche une valeur absurde (0,28 V par exemple), c'est que la révision choisie n'est pas la bonne.

Le fichier `build_opt.h` corrige l'erreur `GPIO_SEL_xx was not declared` de la bibliothèque Watchy avec les cartes esp32 3.x.

## Le journal et son fichier

Sur la montre : Réglages → Wi-Fi → changer, puis *Pas, nuits et journal* sur le téléphone. Tout reste entre la montre et le téléphone, sans Internet ni compte.

`multicadrans.csv` contient une ligne par jour, séparée par des points-virgules, avec les mêmes noms de colonnes dans toutes les langues :

| Colonnes | Contenu |
|---|---|
| `date`, `partial` | jour ; `1` si la journée n'est pas finie |
| `steps` | pas |
| `sleep_start` … `sleep_score` | nuit terminée ce jour-là : début, fin, minutes dormies, réveils, minutes agitées, note sur 100 |
| `face_s` … `alarm_s` | secondes d'éveil de la montre dans chaque mode |
| `wakes`, `presses`, `screens`, `wifi_ok`, `wifi_fail` | sorties de veille, appuis, affichages, connexions |
| `mv_00` … `mv_23` | tension de la batterie à chaque heure, en millivolts |
| `version`, `model` | version du programme en fin de journée et modèle de Watchy, pour comparer les versions |

Vide veut dire « non mesuré ». La montre ne mesure pas le courant : la part de batterie affichée par mode est une estimation. **Ce fichier contient des données personnelles** (pas, sommeil) : ne le joignez pas à une Issue publique sans y penser.

## Modifier le programme avec Claude

[CLAUDE.md](CLAUDE.md) décrit l'organisation du code, les pièges et les vérifications à faire. Ouvrez le dossier avec Claude Code, ou donnez ce fichier à l'assistant de votre choix, et expliquez ce que vous voulez. Les propositions sont les bienvenues en *Pull request*.

## Ajouter un cadran

Écrire une classe qui hérite de `Watchy` dans un fichier `f_xxx.h`, dans son propre `namespace`, en dessinant avec `NOIR` et `BLANC` au lieu de `GxEPD_BLACK` et `GxEPD_WHITE` : la version sombre est alors automatique. Puis ajouter une ligne au tableau `CADRANS` de `Multicadrans.ino`, avec la place du symbole de réveil.

## Licence

MIT, sauf le cadran Line (CC BY-SA 4.0). Merci aux auteurs d'origine : voir [CREDITS.md](CREDITS.md). Une grande partie du code de liaison et des outils a été écrite avec l'aide de Claude (Anthropic).

---

## English

Twelve watch faces and a set of tools in a single firmware for **Watchy** e-paper watches. Every face has a light and a dark version. Tools: stopwatch with laps, countdown timer, vibrating alarm (icon on every face, snooze) and tachymeter. Stopwatch, timer and alarm keep running during deep sleep.

**Download:** [Multicadrans 2.2 (ZIP)](https://github.com/lexibook/Multicadrans/archive/refs/tags/v2.2.zip) (stable), [Multicadrans 2.1 (ZIP)](https://github.com/lexibook/Multicadrans/archive/refs/tags/v2.1.zip) (test version) or [Multicadrans 2.0 (ZIP)](https://github.com/lexibook/Multicadrans/archive/refs/tags/v2.0.zip) (stable: faces, stopwatch, timer, alarm and tachymeter only). Each version is complete and independent.

**Multicadrans Light (untested):** the same faces and nothing else: no tools, no step counter (motion sensor off), no Wi-Fi, no hourly buzz. Menu changes the face, Menu held 3 s opens the settings. Daylight saving time switches by itself without Wi-Fi (EU rule). Power saving: after a press the exact time stays at least one minute, then either a pause screen (the watch only wakes on a button) or the time rounded to 5 or 10 minutes (shown with ≈). The full firmware wakes the watch 1,440 times a day to redraw the time; with power saving it is 288, 144, or only around button presses. It compiles for all four models but has **never run on a real watch**; battery life is not measured yet. Programs in the [Light 1.0 release](https://github.com/lexibook/Multicadrans/releases/tag/leger-1.0); to build it, add `-DLEGER` to the compiler flags.

**New in 2.2:** first-start guide (language, buttons, time by Wi-Fi or by hand, hourly buzz, step goal, move reminder, face), discovery screen on a new or reset watch, language chosen on the watch (Settings → Language), hourly buzz can be turned off, factory reset (Settings → Factory reset, hold Menu 3 s), QR code to the user manual of the installed version (Settings → Manual; the manual is in French), face picker with blinking button labels and manual confirmation, easier-to-read help screens. Tried on a Watchy 1.0.

**New in 2.1:** sleep tracking (estimated from wrist movement, not a medical device), weather for 5 cities with a 3-day forecast (Open-Meteo, no key needed; fetched every day before the time you choose, then readable offline for 48 hours), world time with travel mode, tools you can hide from the menu (from your phone), daily step goal, move reminder, 30 or 10 s timer steps, light or dark menus, redesigned phone settings page with 188 major cities you can search by name or UTC offset, steps and sleep of the last 7 days on that page, optional usage log (time per mode, hourly battery voltage) downloadable as CSV, about screen with a QR code to this page. Only briefly tried on a Watchy 1.0: a full night and battery life are still to be checked, and 2.0 remains available if you prefer something simpler. Feedback is welcome in the [Issues](https://github.com/lexibook/Multicadrans/issues).

**Buttons:** Menu (short press) opens the menu. Long press (1 s): Up = stopwatch, Down = timer, Back = alarm. In *Faces*: Up/Down to browse, Back for light/dark, Menu to confirm.

**Compatibility:** compiles for Watchy 1.0, 1.5, 2.0 and 3, but has only been tested on a real **Watchy 1.0**. Feedback is welcome. Back up your current firmware first: `python -m esptool --port COM5 read-flash 0 ALL backup.bin`

**Install without compiling** (French or English, chosen on the watch): pick your model in the [Releases](https://github.com/lexibook/Multicadrans/releases). First install, erases settings: `write-flash 0x0 …-complet.bin`. Update or rollback, keeps settings and log: `write-flash 0x10000 …-mise-a-jour.bin`.

**Install from source:** Espressif **esp32** boards (3.3.0), libraries **Watchy** (1.4.15) and **sunset**. Open `Multicadrans/Multicadrans.ino`, edit `settings.h` (location, first city, time zone; uncomment `MENUS_EN_ANGLAIS` to start in English; the language can then be changed on the watch). Weather cities are then set from your phone: Settings → Wi-Fi → change, then *Cities and menu* on the phone page. Board: **Watchy** with the right revision and the **Huge APP** partition, or for Watchy 3 **ESP32S3 Dev Module**, 8MB flash, **8M with spiffs**. `build_opt.h` fixes the `GPIO_SEL_xx was not declared` error with esp32 core 3.x.

**Usage log:** off by default (Settings → Usage log). On the phone page, *Steps, sleep and log* shows the charts and lets you download `multicadrans.csv`, one row per day. Everything stays between the watch and the phone. Times are measured; the battery share per mode is only an estimate, since the watch cannot measure current. The file holds personal data (steps, sleep), so think before posting it publicly.

**Modify it with Claude:** [CLAUDE.md](CLAUDE.md) explains the code, its pitfalls and the checks to run. Pull requests are welcome.

**License:** MIT, except the Line face (CC BY-SA 4.0). See [CREDITS.md](CREDITS.md).
