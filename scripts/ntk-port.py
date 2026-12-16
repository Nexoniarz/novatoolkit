#!/usr/bin/env python3
"""Turns a program written for FLTK into one for NTK, by changing the names.

    ./ntk port FOLDER        shows what would change
    ./ntk port FOLDER --write   changes the files

Names follow fixed rules (Fl_Window -> N_Window, Fl::run -> Ntk::run, fl_draw ->
n_draw, FL_RED -> NTK_RED, <FL/..> -> <NTK/..>, fltk-config -> ntk-config). Links,
copyright lines and files that aren't code or build files stay as they are.
"""
from __future__ import annotations

import importlib.util
import re
import sys
from pathlib import Path

_spec = importlib.util.spec_from_file_location("import_fltk", Path(__file__).with_name("import-fltk.py"))
_rules = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_rules)

SOURCE = {".c", ".cc", ".cpp", ".cxx", ".c++", ".h", ".hh", ".hpp", ".hxx", ".mm", ".m", ".fl", ".i"}
BUILD = {".cmake", ".mk", ".am", ".ac", ".in", ".pro", ".nix", ".sh"}
BUILD_NAMES = {"CMakeLists.txt", "Makefile", "makefile", "GNUmakefile", "meson.build", "configure.ac"}
SKIP_FOLDERS = {".git", ".hg", ".svn", "build", "node_modules", ".cache"}

# What a person should look at: there the names aren't all there is to it.
LOOK = [
    (re.compile(r"\bfltk_add_executable\b|\bfltk_wrap_ui\b|\bfltk_run_fluid\b", re.I), "a CMake function of FLTK: see docs/building-apps.md"),
    (re.compile(r"\bFl_(?:Widget|Window|Group)_?\s*\*?\s*\(\s*\*"), "a cast of a function pointer: check the type"),
    (re.compile(r"strn?cmp\([^;]*\"(?:Fl_|FL_|fl_)"), "compares a name of FLTK's: the lengths are different now"),
    (re.compile(r"\bFL_(?:MAJOR_|MINOR_|PATCH_|API_|ABI_)?VERSION\b"), "a version of FLTK: NTK counts its own"),
]


def wanted(p: Path) -> bool:
    return p.suffix.lower() in SOURCE | BUILD or p.name in BUILD_NAMES


def port(root: Path, write: bool) -> int:
    files = [root] if root.is_file() else sorted(
        p for p in root.rglob("*")
        if p.is_file() and not p.is_symlink() and wanted(p) and not SKIP_FOLDERS & set(p.relative_to(root).parts[:-1]))
    changed = 0
    notes: list[str] = []
    for p in files:
        data = p.read_bytes()
        if _rules.is_binary(data):
            continue
        try:
            code = "utf-8"
            text = data.decode(code)
        except UnicodeDecodeError:
            code = "latin-1"
            text = data.decode(code)
        new = _rules.rename_text(text)
        if new == text:
            continue
        lines = sum(a != b for a, b in zip(text.splitlines(), new.splitlines()))
        for n, line in enumerate(text.splitlines(), 1):
            notes += [f"{p}:{n}: {why}" for pattern, why in LOOK if pattern.search(line)]
        changed += 1
        print(f"{p}: {lines} line{'s' if lines != 1 else ''}")
        if write:
            p.write_bytes(new.encode(code))
    if not changed:
        print("nothing to change")
        return 0
    print(f"\n{changed} file{'s' if changed != 1 else ''} {'changed' if write else 'would change; add --write to do it'}")
    if notes:
        print("\nLook at these yourself:")
        print("\n".join("  " + n for n in notes))
    return 0


def main(args: list[str]) -> int:
    write = "--write" in args
    paths = [a for a in args if a != "--write"]
    if len(paths) != 1 or paths[0].startswith("-"):
        print(__doc__.strip(), file=sys.stderr)
        return 2
    root = Path(paths[0])
    if not root.exists():
        print(f"ntk port: no such file or folder: {root}", file=sys.stderr)
        return 1
    return port(root, write)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
