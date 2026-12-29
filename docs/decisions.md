# Decisions

Why NTK is the way it is. Newest decisions go at the bottom.

## Base NTK on FLTK

*2026-12-15*

NTK should be a toolkit that is **really its own**: small enough to own fully,
not tied to a company's direction, no GObject, X11 kept, C++.

What was considered:

| Base | Result |
|---|---|
| **Qt** (qtbase) | Tried first (branch `qt-attempt`). Complete, but ~1.2M lines that can only be followed with patches, not owned; NTK would always be "Qt with another name", and Qt's direction is set by The Qt Group. |
| **GTK 4** | Built on GObject (~80% of files). Removing it is a rewrite. Upstream is phasing out X11. |
| **iced / Rust toolkits** | Rust isn't the project's language. |
| **FLTK** ✅ | ~200k lines, few dependencies, X11 + Wayland + Windows + macOS, LGPL with static linking exceptions, community-run. Missing: modern look, accessibility, mobile, so those become NTK's work. |

## Hard fork

*2026-12-15*

NTK does not track FLTK. The code was converted once (its rules live on in `tools/ntk-port/`)
and is NTK's own code from then on. FLTK fixes can still be ported by hand
when useful.

## Names: `N_`, `Ntk::`, `n_`, `NTK_`

*2026-12-15*

Short prefixes, like FLTK's, but NTK's own. `N_` for classes was chosen for
brevity. The main class is `Ntk` (not `N`) because one-letter names
collide with template parameters and macros. See [Names](names.md).

## Keep upstream copyright notices and license

*2026-12-15*

FLTK's copyright lines stay in every file, and NTK keeps FLTK's license
(LGPL 2 with static linking exceptions). Both are required, and the license
is good for apps: any app license is allowed.

## Source layout

*2026-12-15*

`include/ src/ tools/ demos/ examples/ third_party/ cmake/ docs/ scripts/`
instead of FLTK's flat top level. Bundled libraries are separated from NTK's
own code, and generated files all go to `build/`.

## Accessibility and modernization are core goals

*2026-12-15*

They come first on the [roadmap](roadmap.md), before new
widgets: a toolkit that looks dated or can't be used with a screen reader
is not finished.

## C++11 in public headers

*2026-12-15*

`on()`, `N_Signal`, `N_Model` and `N_Task` need lambdas, `std::function` and
`std::string`. C++11 is the oldest standard that has them, and every compiler
in use does. `ntk::ntk` asks for it, so apps need to set nothing. Callbacks
with a function pointer and `void *` keep working.

## Data views are new widgets, not a new N_Browser

*2026-12-15*

`N_Browser` and `N_Table` keep their data or draw through one virtual
function; apps and FLUID files depend on how they behave. Separating data and
view inside them would break that, so `N_Model` / `N_Data_View` stand beside
them, with one model interface for lists and tables, not two.

## Rich text stands on N_Text_Editor

*2026-12-15*

`N_Rich_Editor` adds formats, its own undo, HTML and Markdown to the text
editor we have, instead of a new layout engine. `N_Text_Display` got a few
hooks for it (height of a line, pictures, parts of a line for table cells); plain
text editors work as before. It
scrolls by pixels, so a high picture or table row leaves little by little.

## Header bars are the app's choice

*2026-12-16*

Windows keep the desktop's title bar unless an app adds an `N_Header_Bar`: people
choose how their title bars look, and XFCE, KDE and others draw them. With one,
moving and resizing are still left to the desktop (`_NET_WM_MOVERESIZE`,
`xdg_toplevel`, a real frame on Windows), so that snapping works.

## ntk-theme installs nothing

*2026-12-16*

Colours for GTK and Qt go into a folder the user names. The places where they
take effect (`~/.config/gtk-4.0/gtk.css`) may hold the user's own rules.

## Larger text is a larger interface

*2026-12-16*

Widgets in NTK have fixed sizes. Text that grows alone would be cut off, so the
desktop's text size is part of the interface's scale.

## Blur is there, but NTK's look doesn't use it

*2026-12-15*

ReliefUI has no glass, so nothing in NTK's own look is see-through. Apps
can ask for it: `N_Window::blur_behind()`, `N_Glass`. What lies behind a window
only the desktop can blur (KWin, and compositors with `ext-background-effect-v1`);
elsewhere `background_opacity()` alone is hard to read, so apps should ask
`translucent()` and keep it high.

## NTK's look is ReliefUI

*2026-12-21*

NTK's default look is [ReliefUI](https://github.com/Nexoniarz/ReliefUI), the
project owner's own design system. It took the place of Icyus, their first
one. A key looks like something to press and a well like something to fill, which a
flat look has to say with colour. So colour is free to mean state.

- **ReliefUI is the source of truth.** Its tokens are read by
  `cmake/relief-sync.cmake` into generated files; they are never edited by hand.
- **Icyus is gone**, names and all, without a second scheme to keep alive. Of the classic
  schemes only `none` is left (see "No compatibility with FLTK").
- **The desktop's accent isn't taken by default.** ReliefUI's own is no colour.
- **Text isn't hinted.** Hinting moved letters to whole pixels, so the gaps
  between them were uneven. This is for every scheme.
- **Licences.** ReliefUI is Apache-2.0. IBM Plex is SIL OFL 1.1 and ships unchanged
  with its licence in `third_party/fonts/ibm-plex/`.

## Android: one view, NTK's own windows in it

- **One activity, one view.** Android has no small windows for an app to place,
  but NTK needs them for menus, tooltips and dialogs. So every NTK window draws
  on a bitmap and the view puts them together.
- **`main()` has its own thread.** Programs call `Ntk::run()` and modal dialogs
  wait in loops; Android's thread may never wait.
- **The on-screen keyboard edits a copy** of the text, with Android's own
  rules, and NTK gets the difference. Suggestions and autocorrect then work in
  every field.
- **No Gradle.** CMake calls the SDK's tools; an app needs nothing else.

## iOS: Android's windows, macOS's drawing

- **Shared with Android:** one view with NTK's windows in it, `main()` in its own
  thread, a keyboard that edits a copy of the text. That code is in
  `src/drivers/Mobile/`.
- **Shared with macOS:** drawing with Quartz and Core Text, and the keys that
  edit text.
- **The program's entry is NTK's.** UIKit wants the first thread for itself, so
  the linker starts `n_ios_start()`, which calls the app's `main()` in another
  one. Apps stay the same on every system.
- **No OpenGL.** Apple wants it gone; there is Metal instead.

## Versions are dates

`YY.MM.VV`: year, month, and which release of that month, e.g. 26.12.01. One that
only repairs it gets a fourth part, 26.12.01.01; nobody sees that part otherwise.

- A date says how old a version is. "0.3" or "2.1" says nothing about that.
- The number is in `include/NTK/Enumerations.H` only; CMake reads it there.
- Shared libraries of the same `YY.MM.VV` fit each other.

## Windows draws with Direct2D

*2026-12-21*

GDI knows no transparency and no smooth edges; GDI+ does, slowly, and Microsoft
stopped working on it. Direct2D and DirectWrite do both, and are in every Windows
since 7 with its platform update.

- It draws into a GDI bitmap (`ID2D1DCRenderTarget`), so that windows, printing and
  programs that ask for an `HDC` work as before.
- GDI stays for printing, and where Direct2D can't start.
- `n_win32_gc()` gives the `HDC`: Direct2D has to finish what it has drawn before
  others draw there. The variable `n_gc` can't know that.

## 3D windows get a layer with the widgets

*2026-12-21*

FLTK drew widgets in an OpenGL window with OpenGL commands of 1992, which don't
exist in OpenGL ES, in core profiles, or in Vulkan and Metal. NTK draws them with the
system's own drawing into a transparent picture (`src/N_Layer.cxx`) and lays it over the
scene. It is the same for OpenGL, Vulkan and Metal, and text looks as it does
everywhere else.

Vulkan isn't there on macOS and iOS: it would need MoltenVK to be shipped with every
app. `N_Metal_Window` is its sister, with the same functions.

## Fingers are a mouse that knows more

*2026-12-21*

A finger or a pen sends `NTK_PUSH`, `NTK_DRAG` and `NTK_RELEASE`, so that every widget
works. `event_pointer()`, `event_pressure()` and `event_tilt_x()` say the rest to those
who ask. There are no events for single fingers: what two fingers mean is a zoom or
a scroll, and the same code (`src/n_touch.cxx`) decides it on every system.

## CMake is the only build system

*2026-12-22*

`./ntk` and its Python scripts are gone. `CMakePresets.json` has the builds, ctest
starts the tests with their desktops, phones or Wine, `ntk_android_app()` makes Android
apps, and `ntk-port` is a program like the others. There is one thing to learn, and most
people know it. Shell scripts are left where a test needs a desktop around it (`tests/*.sh`).

## NUID is one window and keeps `.fl`

FLUID opened a window for each design, list and property panel. NUID puts them side by side,
so nothing gets lost behind something else. The file format and the generated code stay as they
were: old designs open, and builds that ran `fluid -c` run `nuid -c`. New things are new
properties or widget names in the same format.

## Parts of a desktop are windows

`N_Shell_Window` takes its layers, edges and reserved space from wlr-layer-shell, the most
exact of the systems, and translates them for X11 and Windows. It is an ordinary
`N_Double_Window` otherwise, so every widget works in it.

## Themes say how parts look in files, not in code

*2026-12-29*

A theme file could only change ReliefUI's colours and sizes; the shape of a check box or the
line below a field needed a C++ class, so a look such as Material's couldn't be shared as a file. Now
one renderer (`src/n_theme_parts.cxx`) draws every part from a style: a drawing (flat, bevelled), corners,
edges, and what each state changes. ReliefUI's own drawing stays as it is, since its three
heights are more than edges and colours. `N_Theme`'s functions can still be overridden for what
styles can't describe.

Themes after other systems contain only colours and measures, no code, pictures or fonts of theirs.

## Layout is in the core, not beside it

*2026-12-29*

Until now new things were put beside FLTK's classes, so that these kept behaving as they did. For layout that
didn't work: sizes were numbers in every app, `N_Flex` and `N_Grid` each had their own idea of
them, and a longer translation or another theme broke windows. So `N_Widget` itself answers how large it
wants to be and how small it can get, and a changed label makes the layouts around it run again. Containers, windows
and popovers are built on that. Places and sizes given by hand still work, for what is drawn or placed freely.

## No compatibility with FLTK

*2026-12-29*

NTK began as FLTK with other names, and programs for FLTK were meant to go on working after the names were changed. That
promise held new things back: the layout, themes and lists each had to leave the old behaviour in place, and four old
schemes, XForms and GLUT had to be kept working for programs nobody had. It is given up:

- NTK changes a class where that makes it better. The changelog says what changed, under **Changed** and **Removed**.
- `ntk-port` is the way from FLTK to NTK, once and in one direction. It names what it can't change.
- What is good stays, wherever it is from. Being FLTK's is neither a reason to keep something nor to remove it.
- FLTK's copyright notices and licence stay in every file they apply to. That isn't compatibility, it is owed.
