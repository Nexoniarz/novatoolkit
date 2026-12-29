# Names

NTK uses short, consistent prefixes so its names never clash with your code
or other libraries.

| Kind | NTK | Example |
|---|---|---|
| Classes and types | `N_` | `N_Window`, `N_Button`, `N_Color` |
| Toolkit-wide functions | `Ntk::` | `Ntk::run()`, `Ntk::add_timeout()` |
| Drawing and utility functions | `n_` | `n_color()`, `n_rectf()`, `n_draw()` |
| Constants, enums, macros | `NTK_` | `NTK_RED`, `NTK_BOLD`, `NTK_UP_BOX` |
| Headers | `<NTK/...>` | `#include <NTK/N_Window.H>` |
| Libraries | `ntk` | `libntk`, `libntk_images`, `libntk_gl` |
| CMake | `NTK` / `ntk::` | `find_package(NTK)`, `ntk::ntk` |
| Environment variables | `NTK_` | `NTK_BACKEND=wayland` |

Why `Ntk::` and not `N::`: a single-letter class name collides too easily with
template parameters and macros (`template <int N>`, `#define N 10`).

## Coming from FLTK

NTK started as FLTK 1.4.5 with other names, and has gone its own way since. It is not compatible with
FLTK and doesn't try to be. Most names still follow from FLTK's:

| FLTK | NTK |
|---|---|
| `Fl_Window`, `Fl_Button`, … | `N_Window`, `N_Button`, … |
| `Fl::run()`, `Fl::scheme()` | `Ntk::run()`, `Ntk::scheme()` |
| `fl_color()`, `fl_draw()` | `n_color()`, `n_draw()` |
| `FL_RED`, `FL_BOLD`, `FL_UP_BOX` | `NTK_RED`, `NTK_BOLD`, `NTK_UP_BOX` |
| `#include <FL/Fl.H>` | `#include <NTK/Ntk.H>` |
| `#include <FL/Fl_Window.H>` | `#include <NTK/N_Window.H>` |
| `FLTK_BACKEND`, `FLTK_...` macros | `NTK_BACKEND`, `NTK_...` |
| `fltk::fltk`, `fltk-config` | `ntk::ntk`, `ntk-config` |
| FLUID, `fluid`, `fltk_run_fluid()` | NUID, `nuid`, `ntk_run_nuid()` |

`build/bin/ntk-port my-app` shows what would change in a program, and `--write`
changes it. It also lists the lines to look at yourself: what NTK doesn't have (XForms, GLUT, FLTK's schemes)
or counts differently. After that, the [changelog](../CHANGELOG.md) says what behaves differently.

The exact rules NTK itself was converted with are in `tools/ntk-port/`. NUID opens `.fl` design files with either `FL_` or `NTK_`
names.

FLTK's changes are not merged automatically.
