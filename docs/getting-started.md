# Getting started

## Build NTK

### With Nix (recommended)

Needs Nix with flakes enabled. Nothing else.

```sh
nix develop                          # a shell with everything NTK needs
cmake --preset default
cmake --build --preset default
cmake --install build                # into build/install
```

The first build takes a few minutes. It builds the library, NUID and the other
tools, ~100 demos and ~50 examples. Later builds only recompile what changed.

### Without Nix

Install CMake, Ninja, a C++ compiler (C++17 for one of the tools, C++11 for the
rest), and the development packages for:

| Platform | Packages |
|---|---|
| Linux, X11 | libx11, libxext, libxft, libxinerama, libxcursor, libxrender, libxfixes, libxi (touch and pens), fontconfig, freetype |
| Linux, Wayland | wayland, wayland-protocols, libxkbcommon, cairo, pango, libdecor (optional), dbus |
| Linux, OpenGL | mesa (GL, GLU, EGL) |
| Vulkan | vulkan-headers. Programs load Vulkan itself when they start. |
| Windows | Visual Studio 2019+ or MinGW. Nothing else. |
| macOS | Xcode command line tools. Nothing else. |
| Android | See [android.md](android.md) |
| iOS | See [ios.md](ios.md) |

Then the commands above work the same way. The presets need CMake 3.25; with an older
one (3.15 at least), say it all yourself:

```sh
cmake -S . -B build -G Ninja -DCMAKE_INSTALL_PREFIX=$PWD/build/install
cmake --build build
cmake --install build
```

## Try it

```sh
build/bin/examples/welcome          # the smallest NTK app
build/bin/examples/relief-gallery   # every control in NTK's look (ReliefUI)
build/bin/demos/demo                # launcher for all demos
build/bin/nuid                     # visual UI designer
ls build/bin/examples build/bin/demos
```

Choose the display backend on Linux:

```sh
NTK_BACKEND=wayland build/bin/examples/welcome
NTK_BACKEND=x11     build/bin/examples/welcome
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
`ntk::vulkan`, `ntk::metal` (macOS and iOS),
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
