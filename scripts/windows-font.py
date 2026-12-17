#!/usr/bin/env python3
"""Makes NTK's fonts for Windows out of Mona Sans (third_party/fonts/mona-sans).

Mona Sans is one file with all weights in it, and without hints. Windows' GDI,
which NTK draws with there, shows such a file in its lightest weight and with
ragged letters. So it gets two plain files, Regular and Bold, with hints.

The font's licence (OFL) keeps the name "Mona" for the original: changed files
need another one. They are called "NTK Sans".

    nix shell --inputs-from . nixpkgs#ttfautohint -c \\
      nix shell --inputs-from . --impure --expr \\
      '(import <nixpkgs> {}).python3.withPackages (p: [ p.fonttools ])' \\
      -c python3 scripts/windows-font.py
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
for style, weight in (("Regular", 400), ("Bold", 700)):
    font = instancer.instantiateVariableFont(TTFont(FONTS / "mona-sans" / "MonaSans.ttf"), {"wght": weight, "opsz": 20})
    names = font["name"]
    copyright_, licence, url = (names.getDebugName(i) for i in (0, 13, 14))
    names.names = []
    for number, text in {0: copyright_, 1: FAMILY, 2: style, 3: f"{FAMILY} {style}; made from Mona Sans by GitHub",
                         4: FAMILY if style == "Regular" else f"{FAMILY} {style}", 5: "Version 1.0",
                         6: f"NTKSans-{style}", 13: licence, 14: url}.items():
        if text:
            names.setName(text, number, 3, 1, 0x409)
    font["OS/2"].usWeightClass = weight
    font["OS/2"].fsSelection = font["OS/2"].fsSelection & ~0x61 | (0x20 if weight == 700 else 0x40)
    font["head"].macStyle = 1 if weight == 700 else 0
    if "STAT" in font:
        del font["STAT"]
    with tempfile.NamedTemporaryFile(suffix=".ttf") as plain:
        font.save(plain.name)
        subprocess.run(["ttfautohint", "--windows-compatibility", "--no-info", plain.name, str(OUT / f"NTKSans-{style}.ttf")], check=True)
(OUT / "OFL-NTKSans.txt").write_bytes((FONTS / "mona-sans" / "OFL-MonaSans.txt").read_bytes())
(OUT / "README.md").write_text("""# NTK Sans

Mona Sans by GitHub as two plain, hinted files for Windows, made by
scripts/windows-font.py. Don't edit them. SIL Open Font License 1.1
(OFL-NTKSans.txt); it reserves the name "Mona" for the original.
""")
print("written:", ", ".join(p.name for p in sorted(OUT.iterdir())))
