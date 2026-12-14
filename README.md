# Multicadrans

*[English below](#english)*

Douze cadrans et des outils dans un seul programme pour les montres e-paper **Watchy** (SQFMI), dans l'esprit de [Multi_face_Watchy](https://github.com/uCBill/Multi_face_Watchy).

![Les cadrans](images/cadrans.png)
![Les outils](images/outils.png)

- **Cadrans** : Orbital, 7 segments, Chronometer, Bahn, Re-Dub, BTTF, Analog, Hobbit Time, BCD, Line, S2 Analog, Train. Chacun en version claire ou sombre.
- **Outils** : chronomètre avec tours, minuteur, réveil vibrant (avec symbole sur tous les cadrans et rappel), tachymètre.
- Le chronomètre, le minuteur et le réveil continuent montre endormie.
- Appui long d'une seconde pour les raccourcis : rien ne se lance par accident.

Le mode d'emploi illustré est dans [Mode-emploi.pdf](Mode-emploi.pdf).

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

## Installation (Arduino IDE)

1. Installer les cartes **esp32** d'Espressif (testé avec la 3.3.0).
2. Installer par le gestionnaire de bibliothèques : **Watchy** (testé avec la 1.4.15, accepter ses dépendances) et **sunset**.
3. Ouvrir `Multicadrans/Multicadrans.ino` et adapter `settings.h` : latitude, longitude, fuseau horaire, langue des menus. Pour la météo du cadran 7 segments, y mettre aussi une clé gratuite [OpenWeatherMap](https://openweathermap.org/api). Ne publiez pas votre clé.
4. Choisir la carte :
   - Watchy 1.0, 1.5, 2.0 : carte **Watchy**, la bonne *Board Revision*, partition **Huge APP**.
   - Watchy 3 : carte **ESP32S3 Dev Module**, *Flash Size* 8MB, partition **8M with spiffs**.
5. Téléverser. Si la batterie affiche une valeur absurde (0,28 V par exemple), c'est que la révision choisie n'est pas la bonne.

Le fichier `build_opt.h` corrige l'erreur `GPIO_SEL_xx was not declared` de la bibliothèque Watchy avec les cartes esp32 3.x.

## Ajouter un cadran

Écrire une classe qui hérite de `Watchy` dans un fichier `f_xxx.h`, dans son propre `namespace`, en dessinant avec `NOIR` et `BLANC` au lieu de `GxEPD_BLACK` et `GxEPD_WHITE` : la version sombre est alors automatique. Puis ajouter une ligne au tableau `CADRANS` de `Multicadrans.ino`, avec la place du symbole de réveil.

## Licence

MIT, sauf le cadran Line (CC BY-SA 4.0). Merci aux auteurs d'origine : voir [CREDITS.md](CREDITS.md). Une grande partie du code de liaison et des outils a été écrite avec l'aide de Claude (Anthropic).

---

## English

Twelve watch faces and a set of tools in a single firmware for **Watchy** e-paper watches. Every face has a light and a dark version. Tools: stopwatch with laps, countdown timer, vibrating alarm (icon on every face, snooze) and tachymeter. Stopwatch, timer and alarm keep running during deep sleep.

**Buttons:** Menu (short press) opens the menu. Long press (1 s): Up = stopwatch, Down = timer, Back = alarm. In *Faces*: Up/Down to browse, Back for light/dark, Menu to confirm.

**Compatibility:** compiles for Watchy 1.0, 1.5, 2.0 and 3, but has only been tested on a real **Watchy 1.0**. Feedback is welcome. Back up your current firmware first: `python -m esptool --port COM5 read-flash 0 ALL backup.bin`

**Install:** Espressif **esp32** boards (3.3.0), libraries **Watchy** (1.4.15) and **sunset**. Open `Multicadrans/Multicadrans.ino`, edit `settings.h` (location, time zone; uncomment `MENUS_EN_ANGLAIS` for English menus). The weather on the 7-segment face needs your own free [OpenWeatherMap](https://openweathermap.org/api) key. Board: **Watchy** with the right revision and the **Huge APP** partition, or for Watchy 3 **ESP32S3 Dev Module**, 8MB flash, **8M with spiffs**. `build_opt.h` fixes the `GPIO_SEL_xx was not declared` error with esp32 core 3.x.

**License:** MIT, except the Line face (CC BY-SA 4.0). See [CREDITS.md](CREDITS.md).
