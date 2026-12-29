# Project layout

```
novatoolkit/
├── CMakeLists.txt        top-level build
├── CMakePresets.json     ready-made builds (cmake --list-presets)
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
│   ├── nuid/            NUID: visual UI designer + code generator
│   ├── ntk-options/      edit system and user NTK settings
│   ├── ntk-port/         turns FLTK programs into NTK ones
│   └── ntk-theme/        NTK's colours for GTK and Qt apps
│
├── demos/                ~100 programs, one per feature; start with build/bin/demos/demo
├── examples/             ~50 short "how to" programs
│
├── themes/               the themes that come with NTK, one file each; also inside the library
│
├── tests/                automated tests (one program, ntk-tests); ctest starts it on every desktop
│
├── third_party/          bundled libraries, used when the system has none
│   ├── jpeg/ png/ zlib/    image formats (symbols prefixed ntk_ to avoid clashes)
│   ├── nanosvg/            SVG images
│   ├── libdecor/           Wayland window decorations
│   └── fonts/ibm-plex/     ReliefUI's fonts (SIL OFL)
│
├── cmake/                build system modules and config templates; ntk_android_app(),
│                         ntk_ios_app(), and relief-sync.cmake for ReliefUI's tokens
├── docs/                 documentation (you are here)
│   ├── manual/             API manual (Doxygen)
│   └── upstream-fltk/      FLTK's licence and credits
└── scripts/dev/          small old utilities and character set samples from FLTK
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
| `WinAPI/` | Windows: windows, events, touch and pens |
| `Direct2D/` | Drawing on Windows, with DirectWrite for text |
| `GDI/` | Printing on Windows, and drawing where there is no Direct2D |
| `Cocoa/`, `Quartz/`, `Darwin/` | macOS |
| `Mobile/` | What Android and iOS share: windows in one view, touch, the queue |
| `Android/` | Android; its Java part is in `Android/java/` |
| `UIKit/` | iOS, together with `Quartz/` |
| `Posix/`, `Unix/` | Shared code for Unix-like systems |
| `Vulkan/`, `Metal/` | Windows for these; OpenGL's are in each platform's folder. The widgets on top come from `src/N_Layer.cxx` |
| `PostScript/`, `SVG/` | Printing and vector output |

A new platform means a new set of drivers, not changes all
over the toolkit.
