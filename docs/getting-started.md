# Getting started

## Build NTK

### With Nix (recommended)

Needs Nix with flakes enabled. Nothing else.

```sh
./ntk build
```

The first build takes a few minutes. It builds the library, FLUID,
ntk-options, ~100 demos and ~50 examples, and installs NTK into
`build/install/`. Later builds only recompile what changed.

### Without Nix

Install CMake ≥ 3.15, Ninja, a C++11 compiler, Python 3, and the development
packages for:

| Platform | Packages |
|---|---|
| Linux, X11 | libx11, libxext, libxft, libxinerama, libxcursor, libxrender, libxfixes, fontconfig, freetype |
| Linux, Wayland | wayland, wayland-protocols, libxkbcommon, cairo, pango, libdecor (optional), dbus |
| Linux, OpenGL | mesa (GL, GLU, EGL) |
| Windows | Visual Studio 2019+ or MinGW. Nothing else. |
| macOS | Xcode command line tools. Nothing else. |
| Android | See [android.md](android.md) |
| iOS | See [ios.md](ios.md) |

Then `./ntk build` works the same way, or with plain CMake:

```sh
cmake -S . -B build -G Ninja -DCMAKE_INSTALL_PREFIX=$PWD/build/install
cmake --build build
cmake --install build
```

## Try it

```sh
./ntk run welcome       # the smallest NTK app
./ntk run relief-gallery # every control in NTK's look (ReliefUI)
./ntk run demo          # launcher for all demos
./ntk run               # list everything
./ntk fluid             # visual UI designer
```

Choose the display backend on Linux:

```sh
NTK_BACKEND=wayland ./ntk run welcome
NTK_BACKEND=x11     ./ntk run welcome
```

Without `NTK_BACKEND`, NTK uses Wayland when available and falls back to X11.

## Your first app

`main.cxx`:

```cpp
#include <NTK/Ntk.H>
#include <NTK/N_Window.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>

int main(int argc, char **argv) {
  N_Window window(340, 160, "My first NTK app");

  N_Box label(20, 20, 300, 50, "Hello!");
  label.labelsize(24);

  N_Button quit(120, 90, 100, 36, "Quit");
  quit.callback([](N_Widget *, void *win) { ((N_Window *)win)->hide(); }, &window);

  window.end();
  window.show(argc, argv);
  return Ntk::run();
}
```

`CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.15)
project(myapp CXX)

find_package(NTK REQUIRED CONFIG)

add_executable(myapp main.cxx)
target_link_libraries(myapp PRIVATE ntk::ntk)
```

Build it against your NTK install:

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/novatoolkit/build/install
cmake --build build
./build/myapp
```

Other libraries: `ntk::images` (PNG/JPEG/SVG/GIF loading), `ntk::gl` (OpenGL),
`ntk::forms` (old XForms compatibility).

Or without CMake:

```sh
c++ main.cxx -o myapp $(/path/to/novatoolkit/build/install/bin/ntk-config --cxxflags --ldflags)
```

## Next

- Learn by example: `examples/` is a set of short "how to" programs, and
  `demos/` has a program for nearly every widget.
- API: the headers in `include/NTK/` are documented; the [manual](manual/)
  has the long-form guide.
- Coming from FLTK? See [Names](names.md).
