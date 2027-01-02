# NovaToolkit (NTK)

**NTK is a small, fast, cross-platform C++ GUI toolkit.**
It draws its own widgets, has almost no dependencies, and runs natively on
**X11 and Wayland**, Windows, macOS, BSD, Android and iOS.

NTK started as a hard fork of [FLTK](https://www.fltk.org) 1.4.5 and is now
its own toolkit, with its own names, layout, themes and direction. It is not compatible with FLTK.

> **Version 27.01.01** (year, month, release). NTK draws with its own look,
> [ReliefUI](docs/relief.md), and its tests run on all the systems below.
> What's new: the [changelog](CHANGELOG.md).

<p>
  <img src="docs/images/relief-widgets-oled.png" width="49%" alt="An NTK app in ReliefUI on black: sidebar, search, chips, cards, switches and a toast">
  <img src="docs/images/relief-widgets-light.png" width="49%" alt="The same NTK app in the light theme with a blue accent">
</p>

```cpp
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Button.H>

int main(int argc, char **argv) {
  N_Window window(300, 120, "Hello");
  N_Button button(90, 40, 120, 40, "Click me");
  window.end();
  window.show(argc, argv);
  return Ntk::run();
}
```

```cmake
find_package(NTK REQUIRED CONFIG)
target_link_libraries(myapp PRIVATE ntk::ntk)
```

## Where it runs

| | Drawing | Tested |
|---|---|---|
| **Linux**, X11 and Wayland | Cairo, Pango | `ctest --preset default`: X11, weston, sway |
| **Windows** | Direct2D, DirectWrite | Wine, and Windows on GitHub with Visual Studio |
| **macOS** | Quartz, Core Text | a Mac on GitHub |
| **FreeBSD**, X11 and Wayland | Cairo, Pango | a virtual machine on GitHub |
| **Android** 8 and newer | Android's Canvas | a phone and the emulator, `ctest --preset android-emulator` |
| **iOS** 15 and newer | Quartz, Core Text | the iPhone simulator on GitHub |

The tests are automatic. One program, the same code, on a phone:

<p>
  <img src="docs/images/ios.png" width="49%" alt="The app-library example on an iPhone, light and dark">
  <img src="docs/images/android.png" width="49%" alt="The app-library example on Android, light and dark">
</p>

## Why NTK

- **Small enough to own.** About 200k lines for the whole toolkit, so it can
  be understood, changed and kept clean.
- **Few dependencies.** No GObject, no GLib-based object system, no code
  generators, no runtime. Ships its own image libraries.
- **Fast.** Starts instantly, small binaries, can link statically.
- **X11 and Wayland, both first-class.**
- **Accessible.** Screen readers (Orca, Narrator, NVDA, VoiceOver, TalkBack) can read every
  widget: role, name, state, value, text. Nothing to add for most apps; see
  [accessibility](docs/accessibility.md).
- **Touchscreens and pens**, on every system: scrolling, pinching, pressure and
  tilt.
- **3D under the widgets:** windows for OpenGL, Vulkan and Metal, with NTK's widgets
  on top. See [Building apps](docs/building-apps.md#3d-opengl-vulkan-metal).
- **Phones, too.** Touch, the system's keyboard, its file picker and dark mode
  work on [Android](docs/android.md) and [iOS](docs/ios.md) without extra code.
- **Looks current and fits the desktop.** Its look is [ReliefUI](docs/relief.md):
  keys stand up, data goes into wells, colour means something. It follows the
  desktop's dark mode, contrast and reduced-motion settings live.
- **Made for whole apps.** Models and views for millions of rows, actions,
  a command palette, background tasks and adaptive windows are part of NTK;
  see [Building apps](docs/building-apps.md).
- **Its own direction.** No company decides what NTK keeps or drops.

## Quick start

NTK is built with CMake (3.25 or newer for the presets) and nothing else. With
[Nix](https://nixos.org), `nix develop` opens a shell that has all it needs;
without, see [Getting started](docs/getting-started.md).

```sh
cmake --workflow --preset default          # configure, build, run the tests (no screen needed)

build/bin/examples/welcome                 # the welcome example
build/bin/examples/app-library             # a small but whole app
build/bin/examples/app-notes               # another: trees, rich text, tables, dates
build/bin/examples/see-through             # transparency and blur
build/bin/examples/sketch                  # draw with a pen or a finger
build/bin/demos/demo                       # all the demos
build/bin/nuid                            # NUID, the studio: see docs/nuid.md

cmake --workflow --preset windows          # the programs for Windows, tested in Wine
cmake --preset android && cmake --build --preset android --target app-notes-run   # on your phone
```

## Project layout

```
novatoolkit/
├── CMakePresets.json   ready-made builds: this computer, Windows, Android, iOS
├── include/NTK/        public headers (#include <NTK/N_Window.H>)
├── src/                the toolkit
│   └── drivers/          platform backends: X11, Wayland, Windows, macOS, Android, iOS, …
├── tools/
│   ├── nuid/            NUID, the visual UI designer
│   ├── ntk-options/      system-wide NTK settings
│   ├── ntk-port/         turns FLTK programs into NTK ones
│   └── ntk-theme/        NTK's colours for GTK and Qt apps
├── demos/              ~100 demo programs, one per feature
├── examples/           ~50 short "how to" programs
├── third_party/        bundled libraries: jpeg, png, zlib, nanosvg, libdecor
├── tests/              automated tests (ctest)
├── cmake/              build system
└── docs/               documentation
```

More: [Project layout](docs/project-layout.md).

## Documentation

| | |
|---|---|
| [Getting started](docs/getting-started.md) | Build NTK and write the first app |
| [Building apps](docs/building-apps.md) | Data views, actions, command palette, background work, adaptive windows |
| [ReliefUI](docs/relief.md) | NTK's look: themes, accents, colour roles |
| [Themes](docs/themes.md) | A look of your own, from a file or from code |
| [Android](docs/android.md) | Build an app for phones and tablets |
| [iOS](docs/ios.md) | Build an app for iPhones and iPads |
| [Fitting into the desktop](docs/desktop.md) | Portal, file dialogs, environment variables |
| [Accessibility](docs/accessibility.md) | Screen readers: names, roles, a checklist for new widgets |
| [Names](docs/names.md) | How NTK names things, and the FLTK → NTK name map |
| [Project layout](docs/project-layout.md) | What lives where |
| [Working on NTK](docs/working-on-ntk.md) | Building, debugging, testing on X11 and Wayland |
| [Roadmap](docs/roadmap.md) | What is done, and ideas for later |
| [Decisions](docs/decisions.md) | Why things are the way they are |
| [Manual](docs/manual/) | Full API manual (inherited from FLTK, being updated) |

## License

NTK is licensed under the **GNU LGPL 2 with exceptions that allow static
linking**: apps using NTK may use any license, including closed source.
The full text is in [COPYING](COPYING).

NTK is based on FLTK, Copyright 1998-2025 by Bill Spitzak and others. Those
copyright notices are kept in every file they apply to, and FLTK's licence and
credits are in [docs/upstream-fltk/](docs/upstream-fltk/). NTK is not affiliated
with or endorsed by the FLTK project.
