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

NTK does not track FLTK. The code was converted once (`scripts/import-fltk.py`)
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

## Blur is there, but Icyus doesn't use it

*2026-12-15*

Icyus says "no glass or blur", so nothing in NTK's own look is see-through. Apps
can ask for it: `N_Window::blur_behind()`, `N_Glass`. What lies behind a window
only the desktop can blur (KWin, and compositors with `ext-background-effect-v1`);
elsewhere `background_opacity()` alone is hard to read, so apps should ask
`translucent()` and keep it high.

## NTK's look is Icyus
NTK's default look is [Icyus](https://github.com/Nexoniarz/Icyus), the
project owner's own design system, not a new style made up for NTK. Icyus
already has a tested colour system (one accent, OKLCH tonal palettes, light,
dark, contrast and black modes, contrast checks) and clear rules for shape,
motion and type. NTK apps and Icyus web pages then look like one family.

- **Icyus is the source of truth.** Its tokens are read by
  `scripts/icyus-sync.py` into generated files; they are never edited by hand.
  The colour maths in `src/N_Icyus.cxx` is a direct port of Icyus's and must
  give the same colours (checked: all 210 palette colours match).
- **Classic schemes stay.** `none`, `gtk+`, `gleam`, `oxy`, `plastic` still work.
- **Where NTK differs from Icyus.** Fields and lists use
  `surface-container-lowest` with a thin rim, not `surface-container-highest`:
  desktop windows are full of them, and grey boxes looked disabled. Buttons are
  pills only from 28px height. Arrows are chevrons.
- **Text isn't hinted.** Hinting moved letters to whole pixels, so the gaps
  between them were uneven. This is for every scheme.
- **Licences.** Icyus is Apache-2.0 and belongs to the NTK project owner, who
  chose to use it here. Mona Sans is SIL OFL 1.1 and ships unchanged with its
  licence in `third_party/fonts/mona-sans/`.
  For Windows it is changed (one weight a file, hints), so it has to have
  another name: NTK Sans, in `third_party/fonts/ntk-sans/`.

## Android: one view, NTK's own windows in it

- **One activity, one view.** Android has no small windows for an app to place,
  but NTK needs them for menus, tooltips and dialogs. So every NTK window draws
  on a bitmap and the view puts them together.
- **`main()` has its own thread.** Programs call `Ntk::run()` and modal dialogs
  wait in loops; Android's thread may never wait.
- **The on-screen keyboard edits a copy** of the text, with Android's own
  rules, and NTK gets the difference. Suggestions and autocorrect then work in
  every field.
- **No Gradle.** A script calls the SDK's tools; an app needs nothing else.

## iOS: Android's windows, macOS's drawing

- **Shared with Android:** one view with NTK's windows in it, `main()` in its own
  thread, a keyboard that edits a copy of the text. That code is in
  `src/drivers/Mobile/`.
- **Shared with macOS:** drawing with Quartz and Core Text, and the keys that
  edit text.
- **The program's entry is NTK's.** UIKit wants the first thread for itself, so
  the linker starts `n_ios_start()`, which calls the app's `main()` in another
  one. Apps stay the same on every system.
- **No OpenGL.** Apple wants it gone, and Metal would be another API.

## Versions are dates

`YY.MM.VV`: year, month, and which release of that month, e.g. 26.12.01. One that
only repairs it gets a fourth part, 26.12.01.01; nobody sees that part otherwise.

- A date says how old a version is. "0.3" or "2.1" says nothing about that.
- The number is in `include/NTK/Enumerations.H` only; CMake reads it there.
- Shared libraries of the same `YY.MM.VV` fit each other.
