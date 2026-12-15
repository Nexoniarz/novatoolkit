#!/usr/bin/env python3
"""One-time import of FLTK into NovaToolkit (NTK).

This is how NTK was created: it is kept as a record, and so the import can be
re-done from scratch while the first NTK build is being made to work. After
that, NTK's source is edited directly; it is NTK's own code.

Usage: scripts/import-fltk.py <path-to-fltk-checkout> <destination>

What it does:
  1. copies FLTK (without .git) into <destination>
  2. deletes things NTK does not use (autoconf build, packaging files)
  3. moves FLTK's historic text files into docs/upstream-fltk/ (unchanged)
  4. renames every FLTK name to its NTK name, in file contents and file names:

        FL/            -> NTK/          header folder: #include <NTK/N_Window.H>
        Fl_Window      -> N_Window      classes and types
        Fl::run()      -> Ntk::run()    the main static class
        fl_draw()      -> n_draw()      functions and globals
        FL_RED         -> NTK_RED       constants and macros
        FLTK_...       -> NTK_...       build options, version macros
        fltk / Fltk    -> ntk / Ntk     library names: libntk, ntk::ntk

Untouched: copyright lines, URLs (fltk.org etc. must keep pointing to FLTK),
binary files, and the license/history files moved in step 3.
"""
from __future__ import annotations

import re
import shutil
import sys
from pathlib import Path

# ---------------------------------------------------------------- what to drop

DELETE = [
    # autoconf / make build (NTK builds with CMake only)
    "autogen.sh", "configure.ac", "config.guess", "config.sub", "install-sh",
    "makeinclude.in", "configh.in", "fl_config.in", "makesrcdist",
    # old packaging (RPM / EPM)
    "fltk.spec.in", "fltk.list.in",
    "ANNOUNCEMENT",
    # GitHub/CI config of the FLTK project itself
    ".github", ".gitignore", ".gitattributes", ".clang-format", ".editorconfig",
]
DELETE_NAMES = {"Makefile", "Makefile.in", "makedepend"}   # anywhere in the tree

# Moved unchanged into docs/upstream-fltk/: history and legal text stay as written.
KEEP_VERBATIM = {
    "CHANGES.txt", "CHANGES_1.0.txt", "CHANGES_1.1.txt", "CHANGES_1.3.txt",
    "CREDITS.txt", "README.txt", "README.md", "README.abi-version.txt",
    "README.Cairo.txt", "README.CMake.txt", "README.experimental.txt",
    "README.IDE.txt", "README.macOS.md", "README.Unix.txt", "README.Wayland.txt",
    "README.Windows.txt",
}
# Stays at the top level, unchanged: it is the license.
LICENSE_FILE = "COPYING"

# ---------------------------------------------------------------- rename rules

# Order matters: longer / more specific patterns first.
CONTENT_RULES = [
    (re.compile(r"the Fast Light Tool ?Kit \(FLTK\)"), "NovaToolkit (NTK)"),
    (re.compile(r"Fast Light Tool ?Kit"), "NovaToolkit"),
    (re.compile(r"\bFL/"), "NTK/"),
    # Names glued to an escape or a printf format inside a string, e.g. FLUID's
    # code generator writes "\nFl_Menu_Item" and "%sFl_Group::current()".
    (re.compile(r"(\\[ntr]|%[-0-9.]*[sd])Fl_"), r"\1N_"),
    (re.compile(r"(\\[ntr]|%[-0-9.]*[sd])FL_"), r"\1NTK_"),
    (re.compile(r"(\\[ntr]|%[-0-9.]*[sd])fl_"), r"\1n_"),
    (re.compile(r"\bFl_"), "N_"),
    (re.compile(r"\bFL_"), "NTK_"),
    (re.compile(r"\bfl_"), "n_"),
    (re.compile(r"\bFl\b"), "Ntk"),
    (re.compile(r"\bFL\b"), "NTK"),                # the header folder ".../FL", "FL's"
    (re.compile(r"FLTK"), "NTK"),
    (re.compile(r"Fltk"), "Ntk"),
    (re.compile(r"fltk"), "ntk"),
]

# Spans that must never change: replaced by placeholders before renaming.
PROTECT = re.compile(
    r"https?://\S+"                          # any URL
    r"|\b[\w.-]*fltk\.org\b\S*"              # www.fltk.org, fltk.org/...
    r"|github\.com/fltk\S*"
    r"|groups\.google\.com/\S*fltk\S*"
    r"|\bfltk\.(?:general|coredev)\b"
)

# Path components: same idea, applied to file and folder names.
PATH_RULES = [
    (re.compile(r"^FL$"), "NTK"),
    (re.compile(r"^Fl_"), "N_"),
    (re.compile(r"^fl_"), "n_"),
    (re.compile(r"^Fl\."), "Ntk."),
    (re.compile(r"FLTK"), "NTK"),
    (re.compile(r"fltk"), "ntk"),
]

# Code that depends on the *length* of a renamed name ("Fl_" was 3 characters,
# "N_" is 2; "FL_EXPORT" was 9, "NTK_EXPORT" is 10, ...). Applied after renaming,
# as exact text replacements: (file, old, new).
FIXUPS = [
    ("fluid/factory.cxx",
     'if (!strncmp(n,"N_",3)) n += 3;', 'if (!strncmp(n,"N_",2)) n += 2;'),
    ("fluid/factory.cxx",
     'if (!strncmp(n,"ntk::",6)) n += 6;', 'if (!strncmp(n,"ntk::",5)) n += 5;'),
    # Reading .fl files: accept NTK_ names, and old FL_ names from FLTK projects.
    ("fluid/factory.cxx",
     "if ((name[0]=='F') && (name[1]=='L') && (name[2]=='_'))\n    name += 3;",
     'if (!strncmp(name, "NTK_", 4)) name += 4;\n  else if (!strncmp(name, "FL_", 3)) name += 3;'),
    ("fluid/N_Widget_Type.cxx",
     "    if (i[0]=='F' && i[1]=='L' && i[2]=='_') i += 3;\n    while",
     '    if (!strncmp(i, "NTK_", 4)) i += 4;\n    else if (!strncmp(i, "FL_", 3)) i += 3;\n    while'),
    ("fluid/N_Widget_Type.cxx",
     "  if (i[0]=='F' && i[1]=='L' && i[2]=='_') i += 3;\n  for",
     '  if (!strncmp(i, "NTK_", 4)) i += 4;\n  else if (!strncmp(i, "FL_", 3)) i += 3;\n  for'),
    ("fluid/widget_browser.cxx",
     'if (!strncmp(c,"N_",3)) c += 3;', 'if (!strncmp(c,"N_",2)) c += 2;'),
    ("fluid/N_Function_Type.cxx",
     '"NTK_OVERRIDE", 11)==0 && !fd_iskeyword(nptr[12])) { nptr += 11;',
     '"NTK_OVERRIDE", 12)==0 && !fd_iskeyword(nptr[13])) { nptr += 12;'),
    ("fluid/N_Function_Type.cxx",
     '(!strncmp(c,"NTK_EXPORT",9) && isspace(c[9]))',
     '(!strncmp(c,"NTK_EXPORT",10) && isspace(c[10]))'),
    ("fluid/N_Widget_Type.cxx",
     '!strncmp(t, "N_", 3)', '!strncmp(t, "N_", 2)'),
    ("fluid/N_Widget_Type.cxx",
     'if (!strncmp(value,"NTK_NORMAL",9)) return 1;',
     'if (!strncmp(value,"NTK_NORMAL",10)) return 1;'),
    ("src/N_Preferences.cxx",
     'strncmp(filename_, "/etc/ntk/", 10)', 'strncmp(filename_, "/etc/ntk/", 9)'),
    ("src/N_Preferences.cxx",
     'strncmp(path, "/etc/ntk/", 10)', 'strncmp(path, "/etc/ntk/", 9)'),
]


def apply_fixups(root: Path) -> None:
    for rel, old, new in FIXUPS:
        p = root / rel
        text = p.read_text()
        count = text.count(old)
        if count == 0:
            sys.exit(f"fixup not found in {rel}: {old!r}")
        p.write_text(text.replace(old, new))


def is_binary(data: bytes) -> bool:
    return b"\0" in data[:8192]


# A real copyright notice: "Copyright 1998-2025 by ...", "Copyright (C) 2010 ...".
# (Not just any line containing the word, e.g. a window titled "Copyright".)
COPYRIGHT_NOTICE = re.compile(r"copyright\s+(?:\(c\)\s*|©\s*)?\d{4}", re.IGNORECASE)


def rename_text(text: str) -> str:
    out = []
    for line in text.splitlines(keepends=True):
        if COPYRIGHT_NOTICE.search(line):
            out.append(line)               # legal notices stay exactly as written
            continue
        saved: list[str] = []

        def stash(m: re.Match) -> str:
            saved.append(m.group(0))
            return f"\x00{len(saved) - 1}\x00"

        line = PROTECT.sub(stash, line)
        for pattern, repl in CONTENT_RULES:
            line = pattern.sub(repl, line)
        line = re.sub(r"\x00(\d+)\x00", lambda m: saved[int(m.group(1))], line)
        out.append(line)
    return "".join(out)


def rename_component(name: str) -> str:
    for pattern, repl in PATH_RULES:
        name = pattern.sub(repl, name)
    return name


def main() -> None:
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    src, dest = Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve()
    if not (src / "FL" / "Fl.H").exists():
        sys.exit(f"{src} does not look like an FLTK checkout")
    stage = dest / ".import-staging"
    if stage.exists():
        shutil.rmtree(stage)

    print("[1/4] copying FLTK")
    shutil.copytree(src, stage, symlinks=True, ignore=shutil.ignore_patterns(".git"))

    print("[2/4] deleting unused files")
    for rel in DELETE:
        p = stage / rel
        if p.is_dir():
            shutil.rmtree(p)
        elif p.exists():
            p.unlink()
    for p in list(stage.rglob("*")):
        if p.name in DELETE_NAMES and p.is_file():
            p.unlink()

    print("[3/4] moving FLTK history/license text to docs/upstream-fltk/")
    hist = stage / "docs" / "upstream-fltk"
    hist.mkdir(parents=True)
    for name in sorted(KEEP_VERBATIM):
        if (stage / name).exists():
            shutil.move(stage / name, hist / name)
    shutil.copy2(stage / LICENSE_FILE, hist / LICENSE_FILE)

    print("[4/4] renaming FLTK -> NTK")
    changed = 0
    for p in sorted(stage.rglob("*")):
        if not p.is_file() or p.is_symlink():
            continue
        rel = p.relative_to(stage)
        if rel.parts[0] == "docs" or rel.as_posix() == LICENSE_FILE:
            continue
        data = p.read_bytes()
        if is_binary(data):
            continue
        try:
            text = data.decode("utf-8")
        except UnicodeDecodeError:
            text = data.decode("latin-1")
            new = rename_text(text)
            if new != text:
                p.write_bytes(new.encode("latin-1"))
                changed += 1
            continue
        new = rename_text(text)
        if new != text:
            p.write_text(new, encoding="utf-8")
            changed += 1
    # Rename paths deepest-first so parents still exist while renaming children.
    renamed = 0
    for p in sorted(stage.rglob("*"), key=lambda x: len(x.parts), reverse=True):
        if p.relative_to(stage).parts[0] == "docs":
            continue
        new_name = rename_component(p.name)
        if new_name != p.name:
            p.rename(p.with_name(new_name))
            renamed += 1
    print(f"      {changed} files edited, {renamed} files/folders renamed")
    apply_fixups(stage)
    print(f"      {len(FIXUPS)} length fixups applied")

    # Move into place (destination may already hold NTK's own files).
    for item in stage.iterdir():
        target = dest / item.name
        if target.exists():
            if target.is_dir() and item.is_dir():
                shutil.copytree(item, target, dirs_exist_ok=True)
                continue
            sys.exit(f"refusing to overwrite existing {target}")
        shutil.move(item, target)
    shutil.rmtree(stage)
    print("done")


if __name__ == "__main__":
    main()
