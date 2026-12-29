# Themes

NTK draws every widget through one object, the **theme** (`N_Theme`). The
default theme is ReliefUI. An app can have its own look without touching NTK.
Its theme only lists what is different from ReliefUI: a theme with nothing
in it *is* ReliefUI.

A theme changes two kinds of thing:

- **Tokens**: the colour of each role (ground, key, well, text, ...), corners,
  control heights, the lip, the fonts, the accent, the density, the shadow and how
  things move.
- **Parts**: how keys, wells, planes, check boxes, radio buttons, switches,
  sliders, lights, focus rings, arrows and popups are drawn.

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
NTK_THEME=examples/themes/graphite.theme.json ./relief-widgets
```

[graphite.theme.json](../examples/themes/graphite.theme.json) is a full example:
neutral greys and one red accent.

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

Override only the parts you want to change. Everything else stays ReliefUI.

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
theme over the desktop. With high contrast on, ReliefUI's own colours stay, so
that text can be read; `"contrast": true` in a colour changes that.

## Every key of a theme file

Any key not listed here is an error, so a typo is reported instead of
being silently ignored.

| Key | Value |
|---|---|
| `name` | Text. Without it, the file's path. |
| `description`, `$schema` | Text. NTK ignores them. |
| `base` | `"system"` (default: follow the desktop), `"oled"`, `"dark"` or `"light"`: where the theme starts from. |
| `accent` | `"#rrggbb"`, `"#rgb"`, or one of ReliefUI's: `"mono"`, `"blue"`, `"signal"`, `"green"`, `"violet"`, `"rose"`. |
| `density` | `"comfortable"` or `"compact"`. |
| `font` | A family name (`"Inter"`), or `{ "family": "Inter", "mono": "Fira Code", "size": 13 }`. The family must be installed or loaded by the app. |
| `colors` (or `colours`) | `{ role: colour }`. The colour is `"#rrggbb"`, or `{ "light": ..., "dark": ..., "oled": ..., "contrast": true }`. What isn't given is taken from the nearest one that is. |
| `radii` | Corners in pixels: `key`, `small`, `plane`. Without their own, `small` and `plane` follow `key`. |
| `sizes` | Pixels: `control`, `control-small`, `control-large`, `cell`, `lip` (0 to 8), `pad`, `gap`. |
| `motion` | How long things move, in milliseconds (0: at once): `press` (keys and switches, 70), `state` (colours, things that appear, 140), `value` (gauges, 900), `scroll` (the wheel, 150). `ease` is the curve, as in CSS: `"linear"`, `"ease"`, `"ease-in"`, `"ease-out"`, `"ease-in-out"` or `"cubic-bezier(0.2, 0.7, 0.3, 1)"` (ReliefUI's). With reduced motion everything is at once. |
| `shadow` | `{ "color": "#000", "opacity": 0.4, "x": 0, "y": 8, "blur": 24, "spread": 0 }`, under floating planes. |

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
