# Historique des versions

Les programmes prêts à installer sont dans les [Releases](https://github.com/lexibook/Multicadrans/releases).

## Léger 1.0 (non vérifiée, 26 décembre 2026)

Une version allégée, compilée du même code avec `LEGER` : les cadrans seuls, avec un mode économie.

- Plus d'outils, de sommeil, de pas, de météo, de Wi-Fi, de journal ni de vibration à chaque heure. Capteur de mouvement éteint.
- Menu : changer de cadran. Menu gardé 3 secondes : réglages (heure, économie, langue, infos, remise à zéro). Les autres boutons : l'heure.
- Mode économie : après un appui, l'heure exacte au moins une minute, puis la pause (réveil par les boutons seulement) ou l'heure arrondie à 5 ou 10 minutes, avec le signe ≈. 288 ou 144 réveils par jour au lieu de 1 440, ou seulement ceux des appuis.
- Heure d'été et d'hiver sans Wi-Fi (règle européenne).
- Guide de mise en route raccourci : langue, heure, économie, cadran.
- Non vérifiée : compilée pour les quatre modèles, jamais essayée sur une vraie montre. Autonomie pas encore mesurée.

*English: Multicadrans Light, the faces only, with a power saving mode (pause screen, or time rounded to 5 or 10 minutes) and automatic EU daylight saving time without Wi-Fi. Untested on a real watch.*

## 2.2 (23 décembre 2026, stable depuis le 26 décembre)

**Nouveautés**
- Guide de première mise en route : langue, boutons, heure (par Wi-Fi, à la main ou telle quelle), top horaire, objectif de pas, rappel pour bouger, choix du cadran. À revoir dans Réglages → Guide démarrage.
- Mode découverte : neuve ou après une remise à zéro, la montre montre une image d'accueil et reste endormie jusqu'au premier appui.
- Langue choisie sur la montre, français ou anglais (Réglages → Langue). Le même programme sert pour les deux langues.
- Top horaire réglable : la vibration à chaque heure pile se coupe dans Réglages → Top horaire.
- Remise à zéro (Réglages, garder Menu appuyé 3 secondes) : efface réglages, Wi-Fi, villes, journal, pas et nuits.
- Notice dans la montre : Réglages → Notice affiche un QR code vers le mode d'emploi de la version installée. Le même lien est en bas de la page du téléphone.

**Améliorations**
- Choix du cadran : le rôle des boutons s'affiche dans les coins en clignotant, pour laisser voir le cadran en entier. Seul Menu valide ; sans validation, l'ancien cadran revient au bout d'une minute.
- Écrans d'explication plus lisibles : une consigne par paragraphe, ponctuation, noms des boutons en blanc sur noir.
- Majuscules accentuées (À, É, È) et cédille sur la montre.
- La recherche de ville sur la page du téléphone répond dans la langue de la montre.

**À savoir**
- Passer de la 2.1 à la 2.2 avec le fichier de mise à jour garde les réglages et ne lance pas le guide (il reste dans Réglages). Les menus restent en français ; l'anglais se choisit dans Réglages → Langue.
- Avec le fichier complet, la montre démarre sur l'image d'accueil : un appui lance le guide.
- Essayée sur une vraie Watchy 1.0 seulement.

*English: first-start guide (language, buttons, time by Wi-Fi or by hand, hourly chime, step goal, move reminder, face), discovery screen on a new or reset watch, language chosen on the watch, hourly chime can be turned off, factory reset, QR code to the user manual of the installed version. Face picker with blinking button labels and manual confirmation, easier-to-read help screens. Tried on a real Watchy 1.0 only.*

## 2.1 (version de test, 17 décembre 2026)

**Nouveautés**
- Suivi du sommeil : durée, réveils et qualité estimés, 7 dernières nuits.
- Météo de 5 villes sur 3 jours, prête chaque jour à l'heure choisie, consultable hors ligne pendant 48 heures.
- Heures du monde et mode voyage.
- Objectif de pas et rappel pour bouger.
- Page sur le téléphone : choix du Wi-Fi, 188 villes à chercher par nom ou par décalage UTC, outils à masquer dans le menu, pas et nuits des 7 derniers jours, mode clair ou sombre.
- Journal d'utilisation, coupé au départ : temps par mode, batterie heure par heure, version du programme. Téléchargement en CSV.
- Écran *À propos* avec QR code.
- `CLAUDE.md`, pour modifier le programme avec l'aide de Claude.

**Améliorations**
- Minuteur réglable par 30 ou 10 secondes, menus clairs ou sombres.
- Le total des pas est gardé si le capteur redémarre en cours de journée.

**À savoir**
- Passer de la 2.0 à la 2.1 avec le fichier de mise à jour garde les réglages.
- Essayée sur une vraie Watchy 1.0 seulement. Une nuit entière et l'effet sur l'autonomie restent à vérifier.

*English: sleep tracking, 5-city weather readable offline, world time and travel mode, step goal, phone page with searchable cities, optional usage log with hourly battery voltage and CSV download. Test version, tried on a real Watchy 1.0 only.*

## 2.0 (14 décembre 2026)

Première version publiée.

- Douze cadrans dans un seul programme, chacun en version claire ou sombre.
- Menu, chronomètre avec tours, minuteur, réveil vibrant avec rappel, tachymètre.
- Raccourcis par appui long d'une seconde, pour éviter les déclenchements par accident.
- Le chronomètre, le minuteur et le réveil continuent montre endormie.
- Compile pour les Watchy 1.0, 1.5, 2.0 et 3. Essayée sur une vraie Watchy 1.0 seulement.

*English: first public release. Twelve faces (light or dark), stopwatch with laps, timer, vibrating alarm with snooze, tachymeter, long-press shortcuts.*

## 1.0 (11 décembre 2026, jamais publiée)

Premier essai sur notre montre : plusieurs cadrans réunis dans un programme, changés avec les boutons du haut et du bas. Les boutons étaient trop faciles à toucher par accident, d'où le menu de la 2.0.
