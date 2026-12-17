# Icyus: NTK's look

NTK draws its widgets with [Icyus](https://github.com/Nexoniarz/Icyus), a
design system with flat surfaces, a thin rim, pill buttons and soft corners.
Every colour comes from **one accent colour**.

Icyus is the default scheme. You don't need to do anything to get it.

## Following the desktop

By default NTK follows the desktop: **dark mode, high contrast, accent colour
and reduced motion** come from the system, and change in a running app the
moment you change them in the system settings. On Linux and BSD this is read
through the freedesktop portal (GNOME, KDE and most others; also inside
Flatpak). On Windows
it reads the system's settings. macOS: not yet.

What the app chooses wins over the desktop:

```cpp
#include <NTK/N_Icyus.H>

N_Icyus::accent(0x00796b);        // teal; any colour works
N_Icyus::mode(ICYUS_DARK);        // see the list below
N_Icyus::follow_system(true);     // give both back to the desktop
```

Or with no code at all:

```sh
NTK_ICYUS_ACCENT=#00796b NTK_ICYUS_MODE=dark ./ntk run icyus-gallery
NTK_ICYUS_FOLLOW_SYSTEM=0 ./ntk run icyus-gallery     # ignore the desktop
```

| Mode | Use |
|---|---|
| `ICYUS_LIGHT` / `light` | default |
| `ICYUS_DARK` / `dark` | dark |
| `ICYUS_LIGHT_CONTRAST` / `light-contrast` | high contrast, light |
| `ICYUS_DARK_CONTRAST` / `dark-contrast` | high contrast, dark |
| `ICYUS_DARK_BLACK` / `dark-black` | dark with true-black surfaces (OLED) |
| `ICYUS_DARK_CONTRAST_BLACK` / `dark-contrast-black` | both |

## Colours

Use **roles**, not fixed colours:

```cpp
n_color(N_Icyus::color(ICYUS_PRIMARY));            // main accent
box->labelcolor(N_Icyus::color(ICYUS_ON_SURFACE_VARIANT));
```

The common roles are **live**: `N_Icyus::color()` returns an entry of NTK's
colour map, so a widget given that colour follows accent and mode changes
by itself. Live roles: surface, surface-container(-low/-high/-highest),
on-surface(-variant), outline(-variant), primary, on-primary,
primary-container, on-primary-container, secondary-container,
on-secondary-container, signal, error, on-error, success, on-success.
Others come back as a fixed colour; to keep them in step, listen:

```cpp
N_Icyus::add_listener(my_update, my_data);   // called after every change
```

(Icyus uses NTK_FREE_COLOR .. NTK_FREE_COLOR+15 for the live roles.)

"On" colours go on their own background: `ICYUS_ON_PRIMARY` on
`ICYUS_PRIMARY`. Red (`ICYUS_ERROR`) is only for errors, green
(`ICYUS_SUCCESS`) only for success. All roles: `include/NTK/icyus_tokens.H`.

NTK's own colour map follows Icyus: `NTK_BACKGROUND_COLOR` is the surface,
`NTK_BACKGROUND2_COLOR` the field colour, `NTK_FOREGROUND_COLOR` the text,
`NTK_SELECTION_COLOR` primary-container (selected text and rows).

## Button styles

```cpp
N_Icyus::style(save,   ICYUS_STYLE_PRIMARY);   // the one main action
N_Icyus::style(more,   ICYUS_STYLE_TONAL);     // important, not the main one
N_Icyus::style(filter, ICYUS_STYLE_SUBTLE);
N_Icyus::style(remove, ICYUS_STYLE_DANGER);    // deletes or discards
```

Default buttons are outlined. Filled buttons have no rim.

## Sizes and type

`include/NTK/icyus_tokens.H` has the Icyus tokens as constants:
`ICYUS_SHAPE_*` (corners), `ICYUS_SPACE_*` (spacing), `ICYUS_SIZE_*` (control
heights), `ICYUS_STATE_*` (hover, press...), motion and elevation. Text styles:

```cpp
const Icyus_Type_Style &t = N_Icyus::type(ICYUS_TYPE_HEADLINE_SM);
title->labelsize(t.size);
```

## Motion

Buttons fade their hover layer in and out and their corners tighten while
pressed; switches spring across; check boxes fill and draw their tick;
radio dots grow in; the navigation indicator grows into place; toasts grow
in. Things grow, they never slide.

Use the same springs in your own widgets:

```cpp
#include <NTK/N_Motion.H>

void My_Widget::draw() {
  double t = N_Motion::value(this, 0, open() ? 1 : 0, N_MOTION_DEFAULT);
  // draw with t going 0 .. 1 (springs pass 1 a little and settle)
}
```

`N_MOTION_FAST`, `N_MOTION_DEFAULT`, `N_MOTION_SLOW` are Icyus's springs;
`N_MOTION_FADE` is for colours. The first value never animates, so windows
open still. **Reduced motion** (desktop setting, or `NTK_REDUCED_MOTION=1`)
turns all motion off. `NTK_MOTION_SCALE=10` plays motion ten times slower
for looking at it.

## Focus

Keyboard focus shows as a 2px ring in the signal colour, after keyboard
use only: clicking doesn't leave rings behind (like CSS `:focus-visible`).
In your own widgets use `N_Icyus::focus_visible()`.

## How standard widgets look

| Widget | Icyus |
|---|---|
| Buttons (`NTK_UP_BOX`) | pill; rim on outlined ones; hover and press layers |
| Fields, lists (`NTK_DOWN_BOX`) | field colour, soft corners, no border |
| Big panels | card corners (18) |
| `N_Check_Button` / `N_Round_Button` | Icyus check box / radio button |
| `N_Light_Button` | a switch |
| `N_Slider`, `N_Scrollbar` | accent track and thin handle (fill sliders: a meter); pill thumb |
| `N_Spinner`, `N_Input_Choice` | one field with the arrows inside |
| `N_Counter` | plain arrows beside a field |
| `N_Tree` | chevrons, no connector lines |
| `N_Progress` | pill, primary-to-signal gradient; `indeterminate(true)` |
| Menus, menu bar | flat container, rounded hover rows; flat bar |
| `N_Tabs` | labels over a thin line; the chosen one in the accent colour with a growing gradient line; flat page |
| Dialogs (`n_choice`…) | title + description, main button filled at the end |
| List rows | rounded selection in primary-container |
| Tooltips | inverse surface |

## Dialogs

`n_message()`, `n_alert()`, `n_choice()`, `n_input()` and `n_password()`
follow Icyus: the first line of the text is the title, the rest a quieter
description, and the main button sits at the end, filled. Write them as
"what happened / what to do":

```cpp
n_message_danger();       // the main button deletes: draw it red
if (n_choice("Delete \"Trip photos\"?\nIt will be gone for good.",
             "Cancel", "Delete", 0) == 1)
  delete_album();
```

Ask only when the answer is needed before going on. If the action can be
undone, do it and offer Undo in an `N_Toast` instead.

`N_Return_Button` (the button that Enter presses) is the filled primary
button, without the old arrow.

## Modern widgets

| Widget | What for |
|---|---|
| `N_Switch` | one setting on or off, right away |
| `N_Card` | groups related things; `N_CARD_FILLED`, `OUTLINED`, `INSET`, `ELEVATED`, `FLOATING` |
| `N_Chip` | filters and small choices |
| `N_Badge` | "New", "Beta", "3" |
| `N_Avatar` | a person: picture or initials |
| `N_Nav` | sidebar navigation |
| `N_Search_Input` | search field with hint and clear button |
| `N_Toast` | "Message deleted — Undo" at the bottom of the window |

See `examples/icyus-widgets.cxx` (`./ntk run icyus-widgets`).

## The font

Icyus uses **Mona Sans**. On Linux and BSD NTK loads it for your app only
(nothing is installed on the system). It is looked for in, in order:
`$NTK_ICYUS_FONT`, NTK's install folder (`share/ntk/fonts`), and the NTK
source tree. On Windows apps bring it along as `NTKSans-Regular.ttf` and `NTKSans-Bold.ttf` ([how](desktop.md#windows));
on macOS the system font is used for now.

## Updating Icyus

Icyus's tokens are the source of truth. When Icyus changes:

```sh
git clone https://github.com/Nexoniarz/Icyus ../Icyus
python3 scripts/icyus-sync.py ../Icyus
./ntk build && ./ntk run icyus-gallery
```

This rewrites `include/NTK/icyus_tokens.H`, `src/icyus_recipe.h` and the font
in `third_party/fonts/mona-sans/`. Don't edit those by hand.

## Turning it off

```cpp
Ntk::scheme("none");     // classic look; also "gtk+", "gleam", "oxy", "plastic"
```

or `NTK_SCHEME=none`, or `-scheme none` on the command line.
