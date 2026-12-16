# NovaToolkit (NTK)

**NTK is a small, fast, cross-platform C++ GUI toolkit.**
It draws its own widgets, has almost no dependencies, and runs natively on
**X11 and Wayland**, Windows and macOS.

NTK started as a hard fork of [FLTK](https://www.fltk.org) 1.4.5 and is now
developed as its own toolkit: own names, own layout, own direction.

> **Status: 0.2 in progress.** NTK builds and runs on X11 and Wayland, and
> draws with its own look, [Icyus](docs/icyus.md).
> What is done and what isn't: the [roadmap](docs/roadmap.md).

<p>
  <img src="docs/images/icyus-widgets-light.png" width="49%" alt="An NTK app in the Icyus light mode: sidebar, search, chips, cards, switches and a toast">
  <img src="docs/images/icyus-widgets-dark.png" width="49%" alt="The same NTK app in dark mode with a teal accent">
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

## Why NTK

- **Small enough to own.** About 200k lines for the whole toolkit, so it can
  be understood, changed and kept clean.
- **Few dependencies.** No GObject, no GLib-based object system, no code
  generators, no runtime. Ships its own image libraries.
- **Fast.** Starts instantly, small binaries, can link statically.
- **X11 and Wayland, both first-class.**
- **Accessible.** Screen readers (Orca; Narrator and NVDA on Windows) read every widget: role, name,
  state, value, text. Nothing to add for most apps; see
  [accessibility](docs/accessibility.md).
- **Looks current and fits the desktop.** Its look is [Icyus](docs/icyus.md):
  one accent colour, light and dark, springy motion. It follows the
  desktop's dark mode, accent colour, contrast and reduced-motion settings
  live.
- **Made for whole apps.** Models and views for millions of rows, actions,
  a command palette, background tasks and adaptive windows are part of NTK;
  see [Building apps](docs/building-apps.md).
- **Its own direction.** No company decides what NTK keeps or drops.

## Quick start

With [Nix](https://nixos.org) (flakes enabled):

```sh
./ntk build          # build NTK, tools, demos and examples
./ntk run welcome    # open the welcome example
./ntk run            # list all ~150 demos and examples
./ntk run app-library  # a small but whole app
./ntk run app-notes    # another: trees, rich text, tables, dates
./ntk run see-through  # transparency and blur
./ntk test           # run the automated tests (X11 and Wayland, no screen needed)
./ntk fluid          # open FLUID, the visual UI designer
```

`./ntk` enters the project's Nix dev shell by itself, so nothing has to be
installed. Without Nix, see [Getting started](docs/getting-started.md).

## Project layout

```
novatoolkit/
├── ntk                 developer command: ./ntk help
├── include/NTK/        public headers (#include <NTK/N_Window.H>)
├── src/                the toolkit
│   └── drivers/          platform backends: X11, Wayland, Windows, macOS, Cairo, …
├── tools/
│   ├── fluid/            FLUID, the visual UI designer
│   ├── ntk-options/      system-wide NTK settings
│   └── ntk-theme/        NTK's colours for GTK and Qt apps
├── demos/              ~100 demo programs, one per feature
├── examples/           ~50 short "how to" programs
├── third_party/        bundled libraries: jpeg, png, zlib, nanosvg, libdecor
├── tests/              automated tests (./ntk test)
├── cmake/              build system
├── docs/               documentation
└── scripts/            ntk command, import script, developer utilities
```

More: [Project layout](docs/project-layout.md).

## Documentation

| | |
|---|---|
| [Getting started](docs/getting-started.md) | Build NTK and write the first app |
| [Building apps](docs/building-apps.md) | Data views, actions, command palette, background work, adaptive windows |
| [Icyus](docs/icyus.md) | NTK's look: accent colour, dark mode, colour roles |
| [Names](docs/names.md) | How NTK names things, and the FLTK → NTK name map |
| [Project layout](docs/project-layout.md) | What lives where |
| [Working on NTK](docs/working-on-ntk.md) | Building, debugging, testing on X11 and Wayland |
| [Roadmap](docs/roadmap.md) | Modernization, accessibility, new widgets |
| [Decisions](docs/decisions.md) | Why things are the way they are |
| [Manual](docs/manual/) | Full API manual (inherited from FLTK, being updated) |

## License

NTK is licensed under the **GNU LGPL 2 with exceptions that allow static
linking**: apps using NTK may use any license, including closed source.
The full text is in [COPYING](COPYING).

NTK is based on FLTK, Copyright 1998-2025 by Bill Spitzak and others. Those
copyright notices are kept in every file they apply to, and FLTK's original
documents are in [docs/upstream-fltk/](docs/upstream-fltk/). NTK is not
affiliated with or endorsed by the FLTK project.
