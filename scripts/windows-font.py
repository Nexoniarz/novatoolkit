#!/usr/bin/env python3
"""Makes NTK's fonts for Windows out of IBM Plex Sans (third_party/fonts/ibm-plex-sans).

IBM Plex Sans is one file with all weights in it, and without hints. Windows' GDI,
which NTK draws with there, shows such a file in its lightest weight and with
ragged letters. So it gets two plain files, Regular and Bold (600, ReliefUI's semibold), with hints.

The font's licence (OFL) keeps the name "Plex" for the original: changed files
need another one. They are called "NTK Sans".

Needs ttfautohint and Python's fonttools (both are in nixpkgs).
"""
import subprocess
import tempfile
from pathlib import Path

from fontTools.ttLib import TTFont
from fontTools.varLib import instancer

FONTS = Path(__file__).resolve().parent.parent / "third_party" / "fonts"
OUT = FONTS / "ntk-sans"
FAMILY = "NTK Sans"

OUT.mkdir(exist_ok=True)
for style, weight in (("Regular", 400), ("Bold", 600)):
    font = instancer.instantiateVariableFont(TTFont(FONTS / "ibm-plex-sans" / "IBMPlexSans.ttf"), {"wght": weight, "wdth": 100})       # the letters the other systems show
    names = font["name"]
    copyright_, licence, url = (names.getDebugName(i) for i in (0, 13, 14))
    names.names = []
    for number, text in {0: copyright_, 1: FAMILY, 2: style, 3: f"{FAMILY} {style}; made from IBM Plex Sans by IBM",
                         4: FAMILY if style == "Regular" else f"{FAMILY} {style}", 5: "Version 1.0",
                         6: f"NTKSans-{style}", 13: licence, 14: url}.items():
        if text:
            names.setName(text, number, 3, 1, 0x409)
    font["OS/2"].usWeightClass = 400 if weight == 400 else 700            # GDI knows only bold and not bold
    font["OS/2"].fsSelection = font["OS/2"].fsSelection & ~0x61 | (0x20 if weight != 400 else 0x40)
    font["head"].macStyle = 1 if weight != 400 else 0
    if "STAT" in font:
        del font["STAT"]
    with tempfile.NamedTemporaryFile(suffix=".ttf") as plain:
        font.save(plain.name)
        subprocess.run(["ttfautohint", "--windows-compatibility", "--no-info", plain.name, str(OUT / f"NTKSans-{style}.ttf")], check=True)
(OUT / "OFL-NTKSans.txt").write_bytes((FONTS / "ibm-plex-sans" / "OFL-IBMPlexSans.txt").read_bytes())
(OUT / "README.md").write_text("""# NTK Sans

IBM Plex Sans by IBM as two plain, hinted files for Windows, made by
scripts/windows-font.py. Don't edit them. SIL Open Font License 1.1
(OFL-NTKSans.txt); it reserves the name "Plex" for the original.
""")
print("written:", ", ".join(p.name for p in sorted(OUT.iterdir())))
