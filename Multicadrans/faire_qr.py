# faire_qr.py : écrit a_qr_notice.h, le QR code de la notice de CETTE version.
# Il mène au Mode-emploi.pdf du dépôt tel qu'il était à l'étiquette vX.Y : chaque version
# de la montre ouvre sa propre notice, même quand une version plus récente est sortie.
# À relancer après chaque changement de VERSION_MC (compiler.ps1 le fait tout seul).
# Besoin : pip install segno
import os, re
import segno

ICI = os.path.dirname(os.path.abspath(__file__))
version = re.search(r'#define VERSION_MC "([^"]+)"', open(os.path.join(ICI, "version.h"), encoding="utf-8").read())[1]
adresse = f"github.com/lexibook/Multicadrans/raw/v{version}/Mode-emploi.pdf"
qr = segno.make("https://" + adresse, micro=False, error="L", boost_error=True)
lignes = [l for l in qr.matrix]
cote = len(lignes)
assert cote <= 64
nombres = []
for l in lignes:
    v = 0
    for x, m in enumerate(l):
        if m:
            v |= 1 << x
    nombres.append(f"0x{v:x}ULL")
texte = f"""// QR code de la notice de la version {version}, fait par faire_qr.py d'après version.h.
// Un bit par carré (bit 0 = colonne de gauche), une ligne par nombre.
#pragma once
#define NOTICE_MC "{adresse}"
const int QR_NOTICE_COTE = {cote};
const uint64_t QR_NOTICE[QR_NOTICE_COTE] = {{
  {", ".join(nombres)}}};
"""
chemin = os.path.join(ICI, "a_qr_notice.h")
ancien = open(chemin, encoding="utf-8").read() if os.path.exists(chemin) else ""
if ancien != texte:
    open(chemin, "w", encoding="utf-8", newline="\n").write(texte)
print("QR notice", version, f"{cote}x{cote}")
