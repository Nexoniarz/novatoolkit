# Icyus: NTK's look

NTK draws its widgets with [Icyus](https://github.com/Nexoniarz/Icyus), a
design system with flat surfaces, a thin rim, pill buttons and soft corners.
Every colour comes from **one accent colour**.

Icyus is the default scheme. You don't need to do anything to get it.

## Accent and mode

```cpp
#include <NTK/N_Icyus.H>

N_Icyus::accent(0x00796b);        // teal; any colour works
N_Icyus::mode(ICYUS_DARK);        // see the list below
```

Or with no code at all:

```sh
NTK_ICYUS_ACCENT=#00796b NTK_ICYUS_MODE=dark ./ntk run icyus-gallery
```

| Mode | Use |
|---|---|
| `ICYUS_LIGHT` / `light` | default |
| `ICYUS_DARK` / `dark` | dark |
| `ICYUS_LIGHT_CONTRAST` / `light-contrast` | high contrast, light |
| `ICYUS_DARK_CONTRAST` / `dark-contrast` | high contrast, dark |
| `ICYUS_DARK_BLACK` / `dark-black` | dark with true-black surfaces (OLED) |
| `ICYUS_DARK_CONTRAST_BLACK` / `dark-contrast-black` | both |

## Colours in your own drawing

Use **roles**, not fixed colours, so your app follows the accent and mode:

```cpp
n_color(N_Icyus::color(ICYUS_PRIMARY));            // main accent
button->color(N_Icyus::color(ICYUS_PRIMARY));      // a main button
button->labelcolor(N_Icyus::color(ICYUS_ON_PRIMARY));
```

"On" colours go on their own background: `ICYUS_ON_PRIMARY` on
`ICYUS_PRIMARY`, `ICYUS_ON_SURFACE` on `ICYUS_SURFACE`. Red (`ICYUS_ERROR`) is
only for errors, green (`ICYUS_SUCCESS`) only for success. The full list of
roles is in `include/NTK/icyus_tokens.H`.

If you store a role's colour in a widget, set it again after changing the
accent or mode (see `examples/icyus-gallery.cxx`, `recolor()`).

NTK's own colour map follows Icyus too: `NTK_BACKGROUND_COLOR` is the
surface, `NTK_BACKGROUND2_COLOR` the field colour, `NTK_FOREGROUND_COLOR`
the text, `NTK_SELECTION_COLOR` the accent.

## Sizes, type and motion

`include/NTK/icyus_tokens.H` has the Icyus tokens as constants:
`ICYUS_SHAPE_*` (corners), `ICYUS_SPACE_*` (spacing), `ICYUS_SIZE_*` (control
heights), `ICYUS_STATE_*` (hover, press...), `ICYUS_DURATION_*` and
`ICYUS_SPRING_*` (motion). Text styles:

```cpp
const Icyus_Type_Style &t = N_Icyus::type(ICYUS_TYPE_HEADLINE_SM);
title->labelsize(t.size);
```

## How widgets look

| Widget | Icyus |
|---|---|
| Buttons (`NTK_UP_BOX`) | pill with a thin rim; 8% hover layer, 12% press layer |
| Fields, lists (`NTK_DOWN_BOX`) | field colour, soft corners, no border |
| Big panels | card corners (18) |
| `N_Check_Button` | 18px rounded square, accent fill and tick |
| `N_Round_Button` | ring with an accent dot |
| `N_Light_Button` | a switch |
| `N_Slider` | accent track, thin handle, quiet track after it |
| Keyboard focus | 2px ring in the signal colour |

## The font

Icyus uses **Mona Sans**. On Linux and BSD NTK loads it for your app only
(nothing is installed on the system). It is looked for in, in order:
`$NTK_ICYUS_FONT`, NTK's install folder (`share/ntk/fonts`), and the NTK
source tree. On Windows and macOS the system font is used for now.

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
