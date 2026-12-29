# Themes

NTK draws every widget through one object, the **theme** (`N_Theme`). The
default theme is ReliefUI. An app can have its own look without touching NTK.
Its theme only lists what is different from ReliefUI: a theme with nothing
in it *is* ReliefUI.

## Themes that come with NTK

| Id | Look |
|---|---|
| `reliefui` | NTK's own: keys that sink into a lip |
| `flat` | ReliefUI's colours, without its heights |
| `graphite` | Neutral greys and one red, for tools and editors |
| `nord` | ReliefUI's keys in the Nord palette |
| `material` | After Material 3, the look of Android and Flutter |
| `cupertino` | After iOS and macOS |
| `fluent` | After Windows 11 |
| `windows-classic` | After Windows 95 |
| `adwaita` | After GNOME |
| `breeze` | After KDE Plasma |

The last six are drawn by NTK from colours and measures alone: they contain no code, pictures
or fonts of those systems, and aren't made or endorsed by their owners. A font such as Roboto or Segoe UI is
used where it is installed.

```sh
NTK_THEME=material ./relief-gallery       # any NTK app
```

```cpp
N_Theme::use(N_Theme::named("material"));
for (const N_Theme::Info &i : N_Theme::list()) printf("%s: %s\n", i.id.c_str(), i.name.c_str());
```

### Where themes are

A theme is a file called `ID.theme.json`. The source of NTK's own is [`themes/`](../themes); they are also
inside the library, so every program has them. Other themes are found in these folders. The first one
with an id wins, so a file of your own can replace any theme:

1. those in `NTK_THEMES`, with `:` between them (`;` on Windows)
2. the user's: `~/.local/share/ntk/themes` (or `$XDG_DATA_HOME/ntk/themes`), on macOS first
   `~/Library/Application Support/ntk/themes`, on Windows `%APPDATA%\ntk\themes`
3. the app's own, from `N_Theme::add_folder()`
4. the system's: `ntk/themes` in `$XDG_DATA_DIRS`, and where NTK is installed

## What a theme changes

- **Tokens**: the colour of each role (ground, key, well, text, ...), corners,
  control heights, the lip, the fonts, the accent, the density, the shadow and how
  things move.
- **Parts**: how keys, wells, planes, check boxes, radio buttons, switches,
  sliders, focus rings and popups are drawn, each with its own style.

A new theme takes effect at once in every window that is open. An `N_Flex`
lays its `fit()` children out again at their new natural size.

## Three ways to make a theme

### 1. A theme file, with no code

```json
{
  // Comments and trailing commas are allowed.
  "name": "Quasar",
  "accent": "#c8102e",
  "density": "compact",
  "colors": {
    "ground": { "light": "#f4f4f5", "dark": "#1e1e20" },
    "key-edge": "#3a3a3f"
  },
  "radii": { "key": 4 }
}
```

```cpp
std::string error;
N_Theme *t = N_Theme::load("quasar.theme.json", &error);
if (t) N_Theme::use(t);
else   printf("%s\n", error.c_str());   // quasar.theme.json, line 7, column 13: there is no colour role called "grund"
```

You can also try a theme on **any** NTK app without changing its code:

```sh
NTK_THEME=./quasar.theme.json ./relief-widgets
```

[nord.theme.json](../themes/nord.theme.json) is a full example of a colour scheme,
[material.theme.json](../themes/material.theme.json) one of another design.

#### Starting from another theme

`extends` names the theme that this one changes. Everything it says is laid over the
other one: a colour of the palette, one property of one part. What the other theme makes of a
colour follows it.

```json
{
  "name": "Material Teal",
  "extends": "material",
  "palette": { "primary": { "light": "#006a6a", "dark": "#4cdada" } },
  "parts": { "key": { "radius": 8 } }
}
```

#### Bringing over a design

1. Put its colours into `palette`, with the names they have there.
2. Give the [roles](#colour-roles) their colours by these names.
3. Say `"style": "flat"`, and describe the [parts](#parts) that differ from the usual flat ones.

### 2. Tokens from code

```cpp
N_Theme *t = new N_Theme("Quasar");
t->accent(0xC8102E);
t->density(RELIEF_COMPACT);
t->color(RELIEF_GROUND, 0xF4F4F5, 0x18181B);   // light, dark
t->radius(RELIEF_RADIUS_KEY, 4);
t->size(RELIEF_CONTROL, 28);
t->motion(N_MOTION_STATE, 100);                // ms
N_Theme::use(t);
```

### 3. Your own parts

For shapes that styles can't describe. Override only the parts you want to change; the
others stay as their styles say.

```cpp
class Flat_Theme : public N_Theme {
public:
  void key(double x, double y, double w, double h, double r, N_Color fill,
           double down, bool active, int lip, double hover) override {
    fill_rounded(x, y, w, h, 0, shown(fill, active));
  }
};
N_Theme::use(new Flat_Theme);
```

These parts can be overridden: `key`, `well`, `well_edge` (of a field that is pointed
at or has the focus), `plane`, `box` (any box type),
`check`, `radio`, `toggle` and `toggle_width`, `slider`, `led`, `focus_ring`,
`arrow` and `popup`. To compute colours or sizes your own way, override `role`,
`radius_px`, `size_px` and `motion_ms`: each receives the value ReliefUI would use.
`eased` is the curve that motion follows.

Parts that come and go (a quiet key under the pointer, a focus ring) are drawn by the
same functions: while they do, NTK mixes what `fill_rounded` and `line_rounded` draw
with the colour behind.

Helpers for drawing parts: `fill_rounded`, `line_rounded` and `shown` (a colour,
greyed when the widget is inactive). Colours come from `N_Relief::color()`.

NTK never deletes a theme: the app owns it. If a theme in use is deleted,
NTK goes back to ReliefUI. `N_Theme::use(0)` does that, too.

## Who wins

What the app sets itself with `N_Relief::theme()` or `N_Relief::accent()` (or the
user with `NTK_RELIEF_THEME` and `NTK_RELIEF_ACCENT`) wins over the theme, and the
theme over the desktop. An accent that the app chose also replaces what the theme made
from its own (`on-accent`, `accent-lip`, `chosen`). With high contrast on, ReliefUI's own colours stay, so
that text can be read; `"contrast": true` in a colour changes that.

## Every key of a theme file

Any key not listed here is an error, so a typo is reported instead of
being silently ignored.

| Key | Value |
|---|---|
| `name` | Text. Without it, the file's path. |
| `description`, `$schema` | Text. NTK ignores them. |
| `base` | `"system"` (default: follow the desktop), `"oled"`, `"dark"` or `"light"`: where the theme starts from. |
| `extends` | The id of the theme that this one changes. |
| `author`, `license` | Text. NTK ignores them. |
| `palette` | `{ name: colour }`: colours to use by name in the rest of the file. A name can't be that of a role. |
| `accent` | A [colour](#colours), or one of ReliefUI's: `"mono"`, `"blue"`, `"signal"`, `"green"`, `"violet"`, `"rose"`. |
| `style` | How parts are drawn: `"relief"` (default), `"flat"` or `"bevel"`. |
| `parts` | `{ part: style }`, see [Parts](#parts). |
| `density` | `"comfortable"` or `"compact"`. |
| `font` | A family name (`"Inter"`), or `{ "family": "Inter, Roboto", "mono": "Fira Code", "size": 13 }`. Of several families the first that is installed, or loaded by the app, is used, and ReliefUI's if none is. (On macOS, iOS and Android NTK can't tell: put the likeliest first.) |
| `colors` (or `colours`) | `{ role: colour }`. The colour of a [role](#colour-roles), see [Colours](#colours). |
| `radii` | Corners in pixels: `key`, `small`, `plane`. Without their own, `small` and `plane` follow `key`. |
| `sizes` | Pixels: `control`, `control-small`, `control-large`, `cell`, `lip` (0 to 8), `pad`, `gap`. One number, or `{ "comfortable": 40, "compact": 32 }`. |
| `motion` | How long things move, in milliseconds (0: at once): `press` (keys and switches, 70), `state` (colours, things that appear, 140), `value` (gauges, 900), `scroll` (the wheel, 150). `ease` is the curve, as in CSS: `"linear"`, `"ease"`, `"ease-in"`, `"ease-out"`, `"ease-in-out"` or `"cubic-bezier(0.2, 0.7, 0.3, 1)"` (ReliefUI's). With reduced motion everything is at once. |
| `shadow` | `{ "color": "#000", "opacity": 0.4, "x": 0, "y": 8, "blur": 24, "spread": 0 }`, under floating planes. |

### Colours

| Written | Means |
|---|---|
| `"#c8102e"`, `"#fff"` | This colour. |
| `"primary"` | The colour of this name in the palette. |
| `"text"` | What the role has in this theme. |
| `"text 12% on key"` | The first, mixed 12% into the second. |
| `{ "light": ..., "dark": ..., "oled": ... }` | One for each base. What isn't given is taken from the nearest one that is. In `colors`, `"contrast": true` keeps it with high contrast. |

### Parts

A part that is listed is `"flat"`, unless its `"style"` or the theme's says otherwise. What
it doesn't mention is as usual for that style, so `{ "style": "flat" }` is already a whole theme.
In a part, a colour with a percentage lies over what the part has there: `"text 8%"` darkens a
light key and lightens a dark one. `"none"` is nothing. Roles follow the accent that the user chose.

| Part | What it can say | States |
|---|---|---|
| `key` | `radius`, `fill`, `edge`, `edge-color`, `bottom`, `bottom-color` | `hover`, `press` |
| `accent-key`: a key with a colour (primary, danger) | the same | `hover`, `press` |
| `well`: fields and lists | `radius`, `edge`, `edge-color`, `bottom`, `bottom-color` | `hover`, `focus` |
| `plane` | `fill`, `edge`, `edge-color`, `bottom`, `bottom-color` | |
| `popup`: menus, tooltips | `radius`, `edge`, `edge-color` | |
| `check` | `radius`, `fill`, `edge`, `edge-color`, `mark` (the tick) | `on` |
| `radio` | `fill`, `edge`, `edge-color`, `mark` (the dot), `mark-size` | `on` |
| `switch` | `radius`, `width`, `fill`, `edge`, `edge-color`, `mark` (the knob), `mark-size` | `on`, `press` |
| `slider` | `track`, `fill` (the track), `mark` (the handle), `mark-size`, `edge` and `edge-color` (a ring around the handle) | `on` (the filled part), `press` |
| `focus-ring` | `edge`, `edge-color` | |

- `radius` is in pixels, or `"pill"`; `edge`, `bottom` (a line along the bottom, following the corners)
  and `track` are in pixels.
- `width` is in percent of the switch's height, `mark-size` in percent of the part's.
- A state is an object with what is different in it: `"hover": { "fill": "text 8%" }`. NTK
  moves from one to the other.
- `"bevel"` parts have the lines of the 1990s, in the roles `key-highlight`, `key-lip` and
  `key-edge`, and turn them around when pressed.

With high contrast a theme keeps its shapes, but its parts get the usual colours, and an edge.

### Colour roles

- Surfaces: `ground`, `hover`, `plane`, `line`, `overlay`
- Keys: `key`, `key-edge`, `key-lip`, `key-highlight`, `key-hover`
- Wells: `well`, `well-edge`, `well-inset`
- Text: `text`, `text-secondary`, `text-muted`, `text-danger`
- Accent: `accent`, `on-accent`, `accent-lip`, `chosen`. They are made from the
  theme's `accent`; give them only to change one alone.
- Status: `info`, `success`, `on-success`, `warning`, `on-warning`, `danger`,
  `on-danger`, `danger-lip`
- Others: `tooltip`, `tooltip-text`, `led-off`

Change `key-edge`, `key-lip`, `key-highlight` and `key-hover` together with `key`,
and `well-edge` and `well-inset` with `well`: they are its shades.

## Sizes and layouts

Each widget reports the size it needs through `N_Widget::natural_size()`.
That size comes from the theme's control heights and padding, and from the
label's font. Give a child of an `N_Flex` that size with `fit()`:

```cpp
N_Flex bar(0, 0, 600, 32, N_Flex::ROW);
auto *open = new N_Button(0, 0, 0, 0, "Open");
auto *path = new N_Input(0, 0, 0, 0);
auto *go   = new N_Button(0, 0, 0, 0, "Export everything");
bar.end();
bar.gap(N_Relief::space(8));
bar.fit(open);   // as wide as "Open" needs
bar.fit(go);     // as wide as its label needs, in any language
                 // the field takes the rest
```

When the theme, density or text size changes, fitted children are sized
again. A label is never cut off, and nothing overlaps: if there is not
enough room, the flexible children get none. `fit_all()` fits every child,
which suits toolbars.
