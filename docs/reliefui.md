# ReliefUI: NTK's look

NTK draws its widgets with [ReliefUI](https://github.com/Nexoniarz/ReliefUI).
Everything sits at one of three heights, and the height says what you can do:

| Height | What it is | In NTK |
|---|---|---|
| **+1 · Key** | can be pressed: it has a lip and sinks into it | `N_Button`, `N_Choice`, `N_Menu_Button`, a slider's thumb, a chosen tab or row |
| **0 · Plane** | content: flat, a hairline around it | `NTK_UP_BOX`, `N_Card` |
| **−1 · Well** | takes input: its top edge throws a shade into it | `N_Input`, lists, `NTK_DOWN_BOX`, the track of a switch |

It is the default scheme. You don't need to do anything to get it.

## Theme and accent

```cpp
#include <NTK/N_Relief.H>

N_Relief::mode(RELIEF_DARK);       // see the list below
N_Relief::accent(RELIEF_BLUE);     // MONO, BLUE, SIGNAL, GREEN, VIOLET, ROSE
N_Relief::accent(0xe0218a);        // or any colour: its lip, tint and text colour are worked out
N_Relief::follow_system(true);     // give both back to the desktop
```

Or with no code at all:

```sh
NTK_RELIEF_ACCENT=blue NTK_RELIEF_MODE=dark ./ntk run relief-gallery
```

| Mode | |
|---|---|
| `RELIEF_OLED` / `oled` | ReliefUI's default: black and white |
| `RELIEF_DARK` / `dark` | dark grey |
| `RELIEF_LIGHT` / `light` | light |
| `RELIEF_OLED_CONTRAST`, `RELIEF_DARK_CONTRAST`, `RELIEF_LIGHT_CONTRAST` | the same with the strongest text and edges. ReliefUI has no such themes; these are NTK's |

The default accent, `RELIEF_MONO`, is the text colour itself.

## Following the desktop

By default NTK follows the desktop: **dark mode, high contrast, accent colour
and reduced motion** come from the system, and change in a running app the
moment they change there. A dark desktop gets `RELIEF_OLED`, and so does one that
doesn't say. On Linux and BSD this is read through the freedesktop portal, on
Windows and macOS from the system's settings. What the app or the environment
chooses wins. `NTK_RELIEF_FOLLOW_SYSTEM=0` ignores the desktop.

## Colours

Use **roles**, not fixed colours:

```cpp
n_color(N_Relief::color(RELIEF_ACCENT));
box->labelcolor(N_Relief::color(RELIEF_TEXT_SECONDARY));
```

The common roles are **live**: `N_Relief::color()` returns an entry of NTK's
colour map, so a widget given that colour follows accent and theme changes by
itself. Live are: ground, hover, plane, line, key, key-edge, key-hover, well, text,
text-secondary, text-muted, text-danger, accent, on-accent, accent-soft, danger,
on-danger, success, on-success, warning. Others come back as a fixed colour; to
keep them in step, listen:

```cpp
N_Relief::add_listener(my_update, my_data);   // called after every change
```

(They use NTK_FREE_COLOR .. NTK_FREE_COLOR+15.) "On" colours go on their own
background: `RELIEF_ON_ACCENT` on `RELIEF_ACCENT`. All roles are in
`include/NTK/relief_tokens.H`. NTK's own entries follow too:
`NTK_BACKGROUND_COLOR` is the ground, `NTK_BACKGROUND2_COLOR` the well,
`NTK_FOREGROUND_COLOR` the text, `NTK_SELECTION_COLOR` the accent.

## Buttons

```cpp
N_Relief::style(save,   RELIEF_STYLE_PRIMARY);         // the one main action
N_Relief::style(remove, RELIEF_STYLE_DANGER);          // deletes or discards
N_Relief::style(leave,  RELIEF_STYLE_OUTLINE_DANGER);  // the same, but not the main action
```

`N_Return_Button`, the one that Enter presses, is a primary key by itself. A
toggle that is on stays down.

**The lip is inside the widget.** In CSS a key 40 px high has 3 px of lip below it; here
a button 43 px high looks like that, and one of 40 px has a face of 37.

## Sizes and type

```cpp
N_Relief::density(RELIEF_COMPACT);            // before the widgets are made; also NTK_RELIEF_DENSITY=compact
int h = N_Relief::control() + N_Relief::lip();  // also control_sm, radius, plane_radius, pad, gap
title->labelsize(N_Relief::type(RELIEF_TYPE_2XL).size);
```

## Motion

Little, and all of it means something: a key sinks in 70 ms, a colour changes in
140, a progress bar follows its value in 900 and has stripes only while it moves.
Nothing bounces. Use the same in your own widgets:

```cpp
#include <NTK/N_Motion.H>

void My_Widget::draw() {
  double t = N_Motion::value(this, 0, open() ? 1 : 0, N_MOTION_DEFAULT);
  // draw with t going 0 .. 1
}
```

**Reduced motion** (desktop setting, or `NTK_REDUCED_MOTION=1`) turns it all off.
`NTK_MOTION_SCALE=10` plays it ten times slower, for looking at it.

## Focus

A ring in the accent colour, after keyboard use only (like CSS `:focus-visible`).
ReliefUI draws it around a widget; NTK can't draw outside one, so the ring takes the
place of the edge. In your own widgets use `N_Relief::focus_visible()`.

## Dialogs

`n_message()`, `n_alert()`, `n_choice()`, `n_input()` and `n_password()`: the first
line of the text is the title, the rest a quieter description, and the main button
sits at the end. Write them as "what happened / what to do":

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
| `N_Card` | groups related things; `N_CARD_FILLED`, `OUTLINED`, `INSET`, `ELEVATED`, `FLOATING` |
| `N_Chip` | filters and small choices: flat, stands up with a lit light when on |
| `N_Badge` | "New", "Beta", "3" |
| `N_Avatar` | a person: picture or initials |
| `N_Nav` | sidebar navigation |
| `N_Search_Input` | search field with hint and clear button |
| `N_Toast` | "Message deleted, Undo" at the bottom of the window |

See `examples/relief-widgets.cxx` (`./ntk run relief-widgets`).

## The font

ReliefUI uses **IBM Plex Sans**. On Linux and BSD NTK loads it for your app only
(nothing is installed on the system). It is looked for in, in order:
`$NTK_RELIEF_FONT`, NTK's install folder (`share/ntk/fonts`), and the NTK
source tree. On Windows apps bring it along as `NTKSans-Regular.ttf` and `NTKSans-Bold.ttf`
([how](desktop.md#windows)); on macOS they bring `IBMPlexSans.ttf`.

## Is it really ReliefUI?

`tests/test_relief.cxx` compares NTK's drawing with ReliefUI's own CSS, as Chrome
draws it: 16 parts (keys, wells, planes, check boxes, switches, a slider, progress
bars...) in every theme and density. Where the browser's picture is flat, NTK's has to
be the same, pixel for pixel; along round edges, which two programs never smooth
alike, it may differ a little.

## When ReliefUI changes

```sh
git clone https://github.com/Nexoniarz/ReliefUI ../ReliefUI
python3 scripts/relief-sync.py ../ReliefUI          # include/NTK/relief_tokens.H, src/relief_themes.h
python3 scripts/relief-pictures.py ../ReliefUI      # tests/relief_pictures.h; needs Chrome
./ntk test
```

Don't edit those files by hand.

## Turning it off

```cpp
Ntk::scheme("none");     // classic look; also "gtk+", "gleam", "oxy", "plastic"
```

or `NTK_SCHEME=none`, or `-scheme none` on the command line.
