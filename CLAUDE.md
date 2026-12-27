# Multicadrans: guide for Claude and other contributors

Firmware for the **Watchy** e-paper watches (SQFMI, ESP32, 200 x 200 black and white screen, four buttons): twelve watch faces plus tools, in one Arduino sketch. This file describes version **2.2**. Update it with every release.

*En français : ce fichier explique le projet à Claude (ou à une autre personne) pour pouvoir le modifier. Posez vos questions dans votre langue.*

## Before you change anything

- Answer in the user's language. Assume they may have never programmed: explain each step, one at a time.
- Ask which Watchy they own (1.0, 1.5, 2.0 or 3). Only the **1.0** has been tested on a real watch.
- Back up the watch before the first flash: `python -m esptool --port COM5 read-flash 0 ALL backup.bin`. That file contains their Wi-Fi password: it must never be published.
- Say what was really tested. "It compiles" and "it works on the watch" are two different things.

## Build and flash

Tested with: esp32 core 3.3.0, Watchy 1.4.15, WiFiManager 2.0.17, sunset.

```
# Watchy 1.0 (v10), 1.5 (v15), 2.0 (v20)
arduino-cli compile -b esp32:esp32:watchy:Revision=v10,PartitionScheme=huge_app Multicadrans
# Watchy 3
arduino-cli compile -b esp32:esp32:esp32s3:FlashSize=8M,PartitionScheme=default_8MB Multicadrans
# Starting language: MENUS_EN_ANGLAIS in settings.h (then chosen on the watch)
arduino-cli upload -p COM5 -b <same board> Multicadrans
```

A full build takes several minutes. `build_opt.h` fixes `GPIO_SEL_xx was not declared`. A silly battery voltage (0.28 V) means the wrong revision was chosen.

## Files (`Multicadrans/`)

| File | Role |
|---|---|
| `Multicadrans.ino` | includes, the `CADRANS` table of faces |
| `settings.h` | the only file users must edit: place, time zone, starting language |
| `montre.h` | class `Montre`: wake-up, buttons, menu, every tool screen, first-start guide, factory reset, Wi-Fi portal and its routes |
| `outils.h` | `T("français", "English")`, button events, drawing helpers, saved state |
| `temps.h` | clock, daylight saving, travel mode, the `anglais` flag behind `T()` |
| `version.h` | version number and Watchy model, written in every row of the log |
| `journal.h` | daily log: steps, night, time per mode, battery; CSV files |
| `meteo.h`, `villes.h` | Open-Meteo weather, list of 188 cities |
| `sante.h` | sleep tracking, step goal, move reminder |
| `page.h` | HTML, CSS and JavaScript of the phone page |
| `couleurs.h` | `NOIR` / `BLANC`, swapped for dark mode |
| `a_accueil.h` | discovery image shown on a new or reset watch (generated) |
| `faire_qr.py`, `a_qr_notice.h` | QR code of the manual link, made from `version.h` (run `python faire_qr.py` after changing the version) |
| `f_*.h` | the faces; `a_*.h`, `font_*.h`: their images and fonts |

Code and comments are in French. Keep the style: short functions, few comments, no dead code.

## How it works

- The watch is in **deep sleep** almost all the time. It wakes every minute or on a button press, draws, and sleeps again. `loop()` is empty and normal variables are lost at each sleep.
- State that must survive sleep is `RTC_DATA_ATTR`. State that must survive an empty battery is also saved with `Preferences` (NVS). Do not write flash every minute: it wears out.
- Every awake second costs battery. Screen refreshes and Wi-Fi cost the most.
- Any long screen must keep calling the existing event reader with a timeout, so the timer, the alarm and the minute work keep running and the watch goes back to the time by itself.
- Every text goes through `T("français", "English")`. On the phone page, use `t("français","English")`.
- The language is chosen on the watch: `anglais` is `RTC_DATA_ATTR`, saved in NVS (key `anglais`). Some text tables are filled once at wake-up, so after a language change the guide restarts the watch and Settings goes back to the face.
- Help screens use `paragraphes()` (an empty string leaves a gap) and `ligneB()`, where a `[Button]` name is drawn white on black. One instruction per paragraph, with punctuation.
- The large fonts are limited to what each font file contains: check accents on a real screen.

### First start and factory reset

- A watch without the NVS keys `pret` and `cadran` is new: it shows the discovery image (`a_accueil.h`), turns off the minute alarm and the step counter, and sleeps until a button is pressed. Then the guide runs (`guideEtape`, kept in RTC memory between screens). A watch updated from an older version gets `pret` silently and skips the guide.
- Settings → Factory reset (hold Menu 3 s) formats LittleFS, erases NVS and restarts into the discovery image.
- Settings → Manual shows a QR code to `github.com/lexibook/Multicadrans/raw/vX.Y/Mode-emploi.pdf`: each version opens its own manual, so `Mode-emploi.pdf` must stay at the repository root and every release needs its tag. The phone page footer has the same link.

### Phone page

The watch opens the Wi-Fi network "Watchy AP" and serves the page at 192.168.4.1 through WiFiManager. **The phone has no Internet then**: no external script, font or image. Own routes are added in `setWebServerCallback`: `/journal`, `/journal.csv` (`?mois=2` for the two latest months), and POST `/journal/ok` and `/journal/effacer`. The captive window of some phones blocks downloads, hence the advice to open the address in Chrome or Safari.

### Log

- One row per day in `/YYYY-MM.csv` on LittleFS (the partition named "spiffs"), written at the day change. The current day lives in RTC memory, with a copy in NVS every hour.
- Column names are English and fixed, so files from all versions stay readable. Add new columns **at the end** only.
- `version` is the version running at the end of that day. It lets users compare battery life between versions, so **bump `version.h` for every published change**, even a small one. Never reuse a number.
- Changing `struct Jour` resets the current day (its size is checked): acceptable, but say so.
- To add a mode: extend the enum, `NOM_USAGE`, `ENTETE_CSV` and `MODES` in `page.h`, then create a `Mode m(M_XXX);` object in the tool. This is the one case where the column order must be handled with care.
- Nothing is erased unless space runs out **and** the user confirmed having saved that month.
- Times are measured. The battery share uses typical currents (`MODES`, `VEILLE` in `page.h`), not measurements. Never present it as measured.

### Light version (`LEGER`)

Building with `-DLEGER` gives *Multicadrans Léger*: the same faces, without the tools, the motion sensor, Wi-Fi, the log or the hourly buzz. `leger()` in `montre.h` replaces the normal wake-up; the faces skip their step and weather boxes with `#ifndef LEGER` (the step counter is never started, so `sensor` must not be called).

- Buttons: Menu changes the face, Menu held 3 s opens `reglagesLeger()`; any other button shows the time.
- Power saving (`eco`, NVS key `eco`): 0 = time every minute (clock alarm, as usual). 1, 2, 3: the clock alarm is turned off (`couperAlarmeMinute()`); after a press the exact time stays until `exacteFin`, then the pause screen (buttons only) or the time rounded to the nearest 5 or 10 minutes (`approx`, drawn with "≈" in the alarm icon spot). The internal timer wakes the watch when the rounded value changes. The ESP32 timer is not precise (a few %): an early wake that changes nothing does not redraw.
- Daylight saving time without Wi-Fi: `suivreHeureEte()` compares `ecartVu` (NVS) with the EU rule computed from UTC (`eteEurope()`), and moves the clock by one hour. Setting the time by hand resets `ecartVu`.
- Private faces: `f_perso.h` (with `FACES_PERSO` and `FICHES_PERSO`) is included when it exists. It is for pictures that cannot be published; `publier.py` leaves out every file named `perso`.

## Common changes

- **Add a face:** a class inheriting `Watchy` in `f_xxx.h`, in its own namespace, drawn with `NOIR` and `BLANC`. Declare it and add a line to `CADRANS` with a free spot for the alarm icon (15 x 16 pixels). Check its licence and add it to `CREDITS.md`.
- **Add a setting:** in the settings menu of `montre.h`, the list, its values, its **count** and the `if (r == n)` numbers must all change together.
- **Add a city:** `villes.h`, kept in its existing order.

## Testing

Building with `-DESSAI` adds commands on the USB serial port (115200 baud), all in the test block of `montre.h`: simulate buttons, set the time, print the screen, create a fake log (`J12`) and erase it (`E`), serve the phone page on the home network (`Y`). Example: `arduino-cli compile ... --build-property "compiler.cpp.extra_flags=-DESSAI" Multicadrans`.

**Never leave a test build on a watch that is worn, and never publish one.** `E` erases the real log.

Before a release:

1. Compile for v10, v15, v20 and v3. Try both languages (Settings → Language) and the guide (Settings → Setup guide).
2. Try it on a real watch: time, every menu entry, the phone page, a day change, a night.
3. Check that no personal data is included: Wi-Fi name or password, home town, coordinates, e-mail, API key, CSV log, flash backup.
4. Update `version.h` (then run `faire_qr.py`), `CHANGELOG.md`, `README.md`, `Mode-emploi.pdf`, `CREDITS.md` and this file.
5. Create a GitHub Release with the tag `vX.Y`, the changelog entry, and for each model the full image (`…-complet.bin`, flashed at `0x0`, erases settings) and the application (`…-mise-a-jour.bin`, flashed at `0x10000`, keeps settings and log). Mark it as a pre-release until it has been worn for a few days.

## Still to be confirmed

Light 1.0: everything, on a real watch (it has only been compiled), and its battery life with each power saving setting.

2.2:

A whole night worn, battery life with and without the log or the hourly buzz, the discovery screen and the guide on Watchy 1.5, 2.0 and 3 (on the Watchy 3 the minute alarm is not turned off in the discovery screen), and anything else on those models.

## Proposing a change

Fork, one branch per idea, then a Pull request saying what changes, on which watch it was tested, and what was not tested. Use invented data in screenshots. Code is MIT, except the Line face (CC BY-SA 4.0): see `CREDITS.md`.
