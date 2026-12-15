# Changelog

## 0.2: Modern look (in progress)

- **Accessibility (screen readers):** new `N_Accessible`. Every widget has
  a role, name, state, value, text and actions, worked out from the widget
  itself. Linux/BSD: AT-SPI2 bridge (Orca), on when assistive technology
  runs. List and nav items, tabs, focus, checked, value and text events.
  See docs/accessibility.md.
- **Dialogs** (`n_message`, `n_choice`, `n_input`…) in the Icyus layout:
  title and description, main button filled at the end; `n_message_danger()`.
  `N_Return_Button` is the primary button.
- **Tabs** in the Icyus style: label row, accent label, growing gradient line, hover.
- Icyus polish: fill sliders as meters, sliders put the accent on the right
  side when reversed, bigger scrollbar thumbs, spinner and input choice as
  one field, counter arrows, tree chevrons without connectors,
  `N_Scheme_Choice` knows "icyus".
- **File dialogs** through the freedesktop portal: the desktop's own dialog
  (GNOME, KDE), also in Flatpak; filters, folders, multi-select.
  `NTK_FILE_CHOOSER` picks a backend. docs/desktop.md lists all settings.
- **Icons:** new `N_Icon` loads icons by name from the desktop's icon theme; symbolic icons follow the text colour and dark mode.
- **Notifications:** new `N_Notify` (desktop notifications with buttons and callbacks; Linux/BSD).
- `N_Browser::line_box()`; `N_Nav::item_at()` and `item_box()` are public.

**NTK's look is now [Icyus](https://github.com/Nexoniarz/Icyus).**

- New default scheme `"icyus"`. `Ntk::scheme("none")` or `NTK_SCHEME=none`
  still gives the classic look; `gtk+`, `gleam`, `oxy`, `plastic` still work.
- New class `N_Icyus`: accent colour, colour mode, every colour role, text
  styles, state layers. Env vars `NTK_ICYUS_ACCENT`, `NTK_ICYUS_MODE`,
  `NTK_ICYUS_TURN`.
- Colour maths ported from Icyus; all 210 palette colours match Icyus 3.0.0.
- Generated from Icyus: `include/NTK/icyus_tokens.H`, `src/icyus_recipe.h`
  (`scripts/icyus-sync.py`).
- Mona Sans font bundled (SIL OFL) and installed to `share/ntk/fonts`.
- Check boxes, radio buttons, switches and sliders drawn the Icyus way;
  buttons show hover and press layers; focus ring uses the signal colour.
- New example: `icyus-gallery`.
- **Live colours:** common Icyus roles live in NTK's colour map, so widgets
  follow accent and mode changes by themselves. `N_Icyus::style()` for
  primary, tonal, subtle, danger and success buttons. `add_listener()`.
- **Follows the desktop** (Linux/BSD, freedesktop portal): dark mode,
  accent colour, high contrast, reduced motion; live.
- **Motion:** new `N_Motion` (Icyus springs and fades). Buttons, switches,
  check boxes, radio buttons, navigation and toasts move; reduced motion
  turns it off.
- **More Icyus drawing:** menus, menu bar, scrollbars, list selection,
  progress (gradient, `indeterminate()`), tooltips.
- **New widgets:** `N_Switch`, `N_Card`, `N_Chip`, `N_Badge`, `N_Avatar`,
  `N_Nav`, `N_Search_Input`, `N_Toast`.
- `N_Widget::draw_shadow()`: shadows are drawn under every neighbour.
- Focus rings show after keyboard use only.
- New example: `icyus-widgets`.
- Verified on X11 and Wayland.

## 0.1: Foundation (unreleased)

**NTK is created as a hard fork of FLTK 1.4.5.**

- Every name changed: `Fl_Window` → `N_Window`, `Fl::run()` → `Ntk::run()`,
  `fl_draw()` → `n_draw()`, `FL_RED` → `NTK_RED`, `<FL/...>` → `<NTK/...>`,
  `libfltk` → `libntk`, CMake package `NTK` with target `ntk::ntk`.
  See [docs/names.md](docs/names.md).
- New source layout: `include/`, `src/`, `tools/`, `demos/`, `examples/`,
  `third_party/`, `cmake/`, `docs/`, `scripts/`.
- Removed the autoconf/make build (CMake only) and old packaging files.
- FLUID still loads design files that use the old `FL_` names.
- **Fixed:** crash on Wayland when the compositor announces the clipboard
  interface before the seat (e.g. weston). Also present in FLTK 1.4.5.
- `./ntk` developer command: `build`, `run`, `fluid`, `clean`.
- Nix dev shell (`flake.nix`) with ccache.
- New example: `welcome`.
- Verified: builds cleanly; runs on X11 and Wayland.
