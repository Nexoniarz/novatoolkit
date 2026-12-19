# Themes

NTK draws every widget through one object, the **theme** (`N_Theme`). The
default theme is Icyus. An app can have its own look without touching NTK.
Its theme only lists what is different from Icyus: a theme with nothing
in it *is* Icyus.

A theme changes two kinds of thing:

- **Tokens**: the colour of each role (surface, primary, outline, ...),
  corner radii, gaps, control heights, the font, the accent colour and the
  density.
- **Parts**: how boxes, check boxes, radio buttons, switches, sliders, list
  rows, focus rings, shadows, arrows and popups are drawn.

A new theme takes effect at once in every window that is open. Colours,
the font and layouts all change: an `N_Flex` lays its `fit()` children out
again at their new natural size.

## Three ways to make a theme

### 1. A theme file, with no code

```json
{
  // Comments and trailing commas are allowed.
  "name": "Quasar",
  "accent": "#c8102e",
  "density": "compact",
  "colors": {
    "surface": { "light": "#f4f4f5", "dark": "#1e1e20" },
    "outline-variant": "#3a3a3f"
  },
  "shapes": { "md": 6 }
}
```

```cpp
std::string error;
N_Theme *t = N_Theme::load("quasar.theme.json", &error);
if (t) N_Theme::use(t);
else   printf("%s\n", error.c_str());   // e.g. "quasar.theme.json, line 7, column 5: there is no colour role called "surfase""
```

You can also try a theme on **any** NTK app without changing its code:

```powershell
$env:NTK_THEME = "C:\path\to\graphite.theme.json"; .\icyus-widgets.exe
```

`examples/themes/graphite.theme.json` is a full example: neutral grey
surfaces and one red accent.

### 2. Tokens from code

```cpp
N_Theme *t = new N_Theme("Quasar");
t->accent(0xC8102E);
t->density(ICYUS_DENSITY_COMPACT);
t->color(ICYUS_SURFACE, 0xF4F4F5, 0x18181B);   // light, dark
t->shape(ICYUS_SHAPE_MD, 6);
t->size(ICYUS_SIZE_CONTROL_MD, 28);
N_Theme::use(t);
```

### 3. Your own parts

Override only the parts you want to change. Everything else stays Icyus.

```cpp
class Square_Theme : public N_Theme {
public:
  void box(N_Boxtype type, int x, int y, int w, int h, N_Color c) override {
    if (type != NTK_UP_BOX) return N_Theme::box(type, x, y, w, h, c);
    fill_rounded(x, y, w, h, 0, box_fill(c));
    line_rounded(x, y, w, h, 0, rim(), 1);
  }
  double radius(N_Boxtype, int, int) override { return 0; }  // focus rings follow
};
N_Theme::use(new Square_Theme);
```

These parts can be overridden: `box`, `radius`, `focus_ring`, `check`,
`radio`, `toggle` and `toggle_width`, `slider`, `row`, `shadow`, `arrow`
and `popup`. To compute colours or sizes your own way, override `role`,
`shape_px`, `space_px` and `size_px`. Each one receives the value Icyus
would use, so you can adjust it instead of starting from nothing.

Helpers for drawing parts: `fill_rounded`, `line_rounded`, `role_color`,
`rim` and `box_fill`.

NTK never deletes a theme: the app owns it. If a theme in use is deleted,
NTK goes back to Icyus. `N_Theme::use(0)` also goes back to Icyus.

## Every key of a theme file

Any key not listed here is an error, so a typo is reported instead of
being silently ignored.

| Key | Value |
|---|---|
| `name` | Text. Defaults to the file's path. |
| `description`, `$schema` | Any value. NTK ignores them. |
| `accent` | `"#rrggbb"` or `"#rgb"`. All colours are made from it. If it is missing, NTK uses the app's accent (`N_Icyus::accent()`), then the desktop's, then Icyus blue. |
| `mode` | `"system"`, `"light"`, `"dark"`, `"light-contrast"`, `"dark-contrast"`, `"dark-black"`, `"dark-contrast-black"`. If the app has set a mode itself, the app's mode wins. |
| `density` | `"comfortable"` or `"compact"`. Compact uses smaller controls and gaps and 13 px text. |
| `vivid` | `true` or `false`: a saturated primary colour instead of Icyus's softer one. |
| `font` | A family name (`"Inter"`), or `{ "family": "Inter", "size": 13 }`. The family must be installed or loaded by the app. |
| `colors` (or `colours`) | `{ role: colour }`. The colour is `"#rrggbb"`, or `{ "light": ..., "dark": ..., "contrast": true }`. If only `light` is given, it is used in dark mode too. High-contrast modes keep Icyus's colours unless `"contrast": true`. |
| `shapes` | Corner radii in pixels: `none`, `xs`, `sm`, `md`, `lg`, `xl`, `2xl`, `full`, `drift`, `press`. |
| `spaces` | Gaps in pixels: `"0"`, `"0.5"`, `"1"`, `"1.5"`, `"2"`, `"3"`, `"4"`, `"5"`, `"6"`, `"8"`, `"10"`, `"12"`, `"16"`, `"20"`. These names are Icyus's spacing steps, not pixels: `"4"` is 16 px when comfortable. |
| `sizes` | Heights in pixels: `control-sm`, `control-md`, `control-lg` (buttons), `field` (text fields, choices) and `row` (list and menu rows). |

### Colour roles

Surfaces:
`surface`, `surface-dim`, `surface-bright`, `surface-container-lowest`,
`surface-container-low`, `surface-container`, `surface-container-high`,
`surface-container-highest`.

Text and lines on surfaces:
`on-surface`, `on-surface-variant`, `outline`, `outline-variant`, `rim`.

Accent families (each also has `on-…`, `…-container` and
`on-…-container`):
`primary`, `secondary`, `tertiary`, `error`, `success`.

Other:
`signal` (focus rings), `inverse-surface`, `inverse-on-surface`,
`inverse-primary`, `scrim`, `shadow`.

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
bar.gap(N_Icyus::space(ICYUS_SPACE_2));
bar.fit(open);   // as wide as "Open" needs
bar.fit(go);     // as wide as its label needs, in any language
                 // the field takes the rest
```

When the theme, density or text size changes, fitted children are sized
again. A label is never cut off, and nothing overlaps: if there is not
enough room, the flexible children get none. `fit_all()` fits every child,
which suits toolbars.
