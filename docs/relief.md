# ReliefUI: NTK's look

NTK draws its widgets with [ReliefUI](https://github.com/Nexoniarz/ReliefUI), a
design system with one idea: **height says what a thing is**.

| Height | | What |
|---|---|---|
| +1 | **key** | can be pressed: it stands up on a lip, and goes down under the finger |
| 0 | **plane** | content and groups: flat, with a hairline |
| −1 | **well** | data goes in or is read there: fields, lists, gauges |

Colour is for state only, and the accent is for the one main action and for what
is on. ReliefUI is the default scheme, `"relief"`: you don't need to do anything
to get it.

![NTK's widgets in ReliefUI, on black](images/relief-widgets-oled.png)

## Themes, accents, density

```cpp
#include <NTK/N_Relief.H>

N_Relief::theme(RELIEF_LIGHT);         // or RELIEF_DARK, RELIEF_OLED (true black)
N_Relief::accent(RELIEF_BLUE);         // or any colour: N_Relief::accent(0x00796b)
N_Relief::density(RELIEF_COMPACT);     // before the widgets are made
N_Relief::high_contrast(true);
```

Or with no code at all:

```sh
NTK_RELIEF_THEME=light NTK_RELIEF_ACCENT=blue build/bin/examples/relief-gallery
```

| | Choices |
|---|---|
| Theme | `oled` (default), `dark`, `light` |
| Accent | `mono` (default: no colour at all), `blue`, `signal`, `green`, `violet`, `rose`, any `#rrggbb`, `system` |
| Density | `comfortable` (default), `compact` for editors and other tools full of controls |
| Contrast | `NTK_RELIEF_CONTRAST=1`: stronger text and lines |

On an accent of your own the text is white or black, whichever reads better.

## Following the desktop

**Dark mode, high contrast and reduced motion** come from the desktop, and change in
a running app the moment you change them in the system settings. On Linux and BSD
that is the freedesktop portal (GNOME, KDE and most others; also inside Flatpak).
What the app or the environment sets wins; `N_Relief::follow_system(true)` gives
it back to the desktop.

The desktop's **accent colour** is taken only when asked for, since ReliefUI's own
is no colour: `N_Relief::system_accent(true)`, or `NTK_RELIEF_ACCENT=system`.

## Colours

Use **roles**, not fixed colours:

```cpp
n_color(N_Relief::color(RELIEF_ACCENT));
box->labelcolor(N_Relief::color(RELIEF_TEXT_SECONDARY));
```

The common roles are **live**: `N_Relief::color()` returns an entry of NTK's
colour map, so a widget given that colour follows theme and accent changes by
itself. The others come back as fixed colours; to keep them in step, listen:

```cpp
N_Relief::add_listener(my_update, my_data);   // called after every change
```

(The live roles use `NTK_FREE_COLOR` .. `NTK_FREE_COLOR + 15`.)

"On" colours go on their own background: `RELIEF_ON_ACCENT` on `RELIEF_ACCENT`.
`RELIEF_DANGER` is only for what deletes or failed, and red text is
`RELIEF_TEXT_DANGER`. All roles: `include/NTK/relief_tokens.H`.

NTK's own colours follow: `NTK_BACKGROUND_COLOR` is the ground,
`NTK_BACKGROUND2_COLOR` the wells, `NTK_FOREGROUND_COLOR` the text,
`NTK_SELECTION_COLOR` what is selected.

## Buttons

```cpp
N_Relief::style(save,   RELIEF_STYLE_PRIMARY);   // the one main action
N_Relief::style(tool,   RELIEF_STYLE_QUIET);     // flat until pointed at: toolbars
N_Relief::style(remove, RELIEF_STYLE_DANGER);    // deletes or discards
```

Without a style a button is a plain key. `N_Return_Button`, the one that Enter
presses, is the primary key.

## Sizes and type

Sizes depend on the density, so ask for them:

```cpp
button->size(120, N_Relief::size(RELIEF_CONTROL));
int gap = N_Relief::size(RELIEF_GAP), corner = N_Relief::radius(RELIEF_RADIUS_KEY);
Relief_Type_Style t = N_Relief::type(RELIEF_TYPE_XL);
title->labelsize(t.size);
```

## Motion

Keys go down and come up, switches turn, lights fade. It is quick, and nothing
bounces. In your own widgets:

```cpp
#include <NTK/N_Motion.H>

void My_Widget::draw() {
  double t = N_Motion::value(this, 0, open() ? 1 : 0, N_MOTION_STATE);
  // draw with t going 0 .. 1
}
```

`N_MOTION_PRESS` (70 ms) is for keys, `N_MOTION_STATE` (140 ms) for colours and what
appears, `N_MOTION_VALUE` (900 ms) for gauges. The first value never animates, so
windows open still. **Reduced motion** (the desktop's setting, or
`NTK_REDUCED_MOTION=1`) turns it all off. `NTK_MOTION_SCALE=10` plays it ten times
slower, for looking at it.

## Focus

The keyboard focus shows as a ring, after keyboard use only: clicking doesn't leave
rings behind (like CSS `:focus-visible`). In your own widgets ask
`N_Relief::focus_visible()`.

## Dialogs

`n_message()`, `n_alert()`, `n_choice()`, `n_input()` and `n_password()`: the first
line of the text is the title, the rest a quieter description, and the main button
is at the end. Write them as "what happened / what to do":

```cpp
n_message_danger();       // the main button deletes: draw it red
if (n_choice("Delete \"Trip photos\"?\nIt will be gone for good.",
             "Cancel", "Delete", 0) == 1)
  delete_album();
```

Ask only when the answer is needed before going on. If the action can be
undone, do it and offer Undo in an `N_Toast` instead.

## Modern widgets

| Widget | What for |
|---|---|
| `N_Switch` | one setting on or off, right away |
| `N_Card` | groups related things; `N_CARD_PLANE`, `N_CARD_WELL`, `N_CARD_FLOATING` |
| `N_Chip` | filters and small choices |
| `N_Badge` | "New", "Beta", "3" |
| `N_Avatar` | a person: picture or initials |
| `N_Nav` | sidebar navigation |
| `N_Search_Input` | search field with hint and clear button |
| `N_Toast` | "Message deleted — Undo" at the bottom of the window |

Look at `relief-gallery` (every control) and `relief-widgets` (a small app) in
`build/bin/examples/`.

## The fonts

ReliefUI uses **IBM Plex** Sans and Mono (SIL OFL), unchanged. They are loaded for
your app only, nothing is installed on the system. NTK looks in
`$NTK_RELIEF_FONTS`, in its install folder (`share/ntk/fonts`) and in its source
tree. Apps for Windows and macOS bring the files along
([how](desktop.md#windows)); `ntk_android_app()` and `ntk_ios_app()` do that by
themselves.

## Changing ReliefUI

Its tokens are the source of truth. After changing and building them there:

```sh
git clone https://github.com/Nexoniarz/ReliefUI ../ReliefUI      # once
cmake -DFROM=../ReliefUI -P cmake/relief-sync.cmake
cmake -DFROM=../ReliefUI -P cmake/relief-pictures.cmake          # needs Chrome or Chromium
cmake --workflow --preset default
```

The first rewrites `include/NTK/relief_tokens.H` and `src/relief_themes.h`, the second
the pictures in `tests/relief/`. Don't edit those by hand.

## Is it really ReliefUI?

`tests/test_relief.cxx` compares NTK's drawing with ReliefUI's own CSS, as Chrome draws
it: keys, wells, planes, check boxes, radio buttons, switches, a slider and progress
bars, in every theme and density. Where the browser's picture is flat, NTK's has to be
the same, pixel for pixel; along round edges, which two programs never smooth alike, it
may differ a little.

## Turning it off

```cpp
Ntk::scheme("none");     // classic look; also "gtk+", "gleam", "oxy", "plastic"
```

or `NTK_SCHEME=none`, or `-scheme none` on the command line.
