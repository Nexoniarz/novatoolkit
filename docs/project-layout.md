# Project layout

```
novatoolkit/
├── ntk                   developer command (./ntk help)
├── CMakeLists.txt        top-level build
├── COPYING               license (LGPL 2 + static linking exceptions)
├── CHANGELOG.md
├── flake.nix, flake.lock Nix build environment
│
├── include/
│   ├── NTK/              public headers, installed as <NTK/...>
│   ├── GL/glut.h         GLUT compatibility header
│   ├── forms.h           XForms compatibility header
│   └── mac_endianness.h  build helper for macOS universal binaries
│
├── src/                  the toolkit itself
│   ├── N_*.cxx             widgets and core classes (one file per class)
│   ├── n_*.cxx             drawing and utility functions
│   ├── drivers/            platform backends (see below)
│   └── cairo/              optional ntk_cairo library
│
├── tools/
│   ├── fluid/            FLUID: visual UI designer + code generator
│   └── ntk-options/      edit system and user NTK settings
│
├── demos/                ~100 programs, one per feature; ./ntk run demo
├── examples/             ~50 short "how to" programs
│
├── tests/                automated tests (one program, ntk-tests); ./ntk test
│
├── third_party/          bundled libraries, used when the system has none
│   ├── jpeg/ png/ zlib/    image formats (symbols prefixed ntk_ to avoid clashes)
│   ├── nanosvg/            SVG images
│   ├── libdecor/           Wayland window decorations
│   └── fonts/ibm-plex-sans/    ReliefUI's font (SIL OFL)
│
├── cmake/                build system modules and config templates
├── docs/                 documentation (you are here)
│   ├── manual/             API manual (Doxygen)
│   └── upstream-fltk/      FLTK's licence and credits
└── scripts/
    ├── ntk.py              implementation of ./ntk
    ├── import-fltk.py      how NTK was created from FLTK (historic record)
    ├── relief-sync.py       regenerate NTK's ReliefUI tokens from the ReliefUI repo
    └── dev/                small developer utilities
```

Generated (not in git): `build/`, with `build/bin/` (tools, demos,
examples), `build/lib/` and `build/install/` (the finished NTK).

## Platform backends: `src/drivers/`

NTK separates "what a widget does" from "how a platform does it". Each
platform implements a set of *driver* classes:

| Folder | Role |
|---|---|
| `X11/`, `Xlib/` | X11 windows, events, and Xlib drawing |
| `Wayland/` | Wayland windows and events |
| `Cairo/` | Drawing with Cairo (used on Wayland, and on X11 by default) |
| `WinAPI/`, `GDI/` | Windows |
| `Cocoa/`, `Quartz/`, `Darwin/` | macOS |
| `Mobile/` | What Android and iOS share: windows in one view, touch, the queue |
| `Android/` | Android; its Java part is in `Android/java/` |
| `UIKit/` | iOS, together with `Quartz/` |
| `Posix/`, `Unix/` | Shared code for Unix-like systems |
| `OpenGL/` | OpenGL windows and drawing |
| `PostScript/`, `SVG/` | Printing and vector output |

A new platform means a new set of drivers, not changes all
over the toolkit.
