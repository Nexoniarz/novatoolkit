# Changelog

Versions are dates: year, month, and which release of that month. A fourth part
means that it only repairs that release: 26.12.01.01.

## Unreleased

- **Themes:** `N_Theme` is the look of every widget, in one place. Icyus is the
  default; an app's theme only says what is different: colour roles, corners,
  gaps, control heights, font, accent, density, and how boxes, check boxes,
  switches, sliders, rows, focus rings, shadows, arrows and popups are drawn.
  From a JSON file (`N_Theme::load()`, mistakes reported with line and column),
  from code, or by overriding parts. `NTK_THEME=file.json` tries one on any app.
  Example: `examples/themes/graphite.theme.json`. See [docs/themes.md](docs/themes.md).
- **New controls:** `N_Segmented` (one of a few choices side by side, the chosen
  one sliding over: views, modes, workspaces), `N_Slider_Field` (a number field
  you drag sideways or click to type in, filled as far as its value goes) and
  `N_Color_Button` (a swatch and its code; opens the colour chooser). All three
  follow the theme, size themselves for `N_Flex::fit()`, work from the keyboard
  and show to screen readers (a tab list, a slider, a button).
- **Colour chooser:** in the Icyus look: rounded picture and brightness bar, round
  handles, the numbers in fields, before and after in one swatch, OK as the main
  action; mode names "0–1", "0–255", "Hex", "HSV".
- **Input methods on Windows:** what Chinese, Japanese and Korean input methods
  compose is now in the field itself, underlined, as on macOS and Wayland, not
  in a box of their own; the list of choices opens under the insertion point
  and never covers it. The input method is off in password fields. When focus
  moves on mid-word, on every platform, the word stays as typed, no longer
  selected.
- **Demos and examples:** about 35 old FLTK demos and 11 near-duplicate examples
  removed (the resize and line-style pictures for the manual, XForms, GLUT
  ports, overlays, X colour names, `N_Pack` and others); the demo launcher is
  sorted into Widgets, Layout, Windows, Drawing, Events, Showcase and Tutorial.
  `examples/fluid-callback` stays open now (its window was a temporary).
- **Exit crash:** a widget kept in a static (FLUID has one) could crash the
  program on its way out on Windows, macOS, iOS and Android: the screen reader
  tables it was taken out of were deleted before it. They are never deleted now.
- **Natural sizes:** `N_Widget::natural_size()` says how big a widget needs to be
  for its label, in the theme's sizes. `N_Flex::fit()` and `fit_all()` give
  children that size, so labels are never cut off; a new theme, density or text
  size lays them out again.
- **Windows:** text is measured and drawn with DirectWrite: kerning, smoother
  letters, the same widths as drawn. `NTK_DIRECTWRITE=0` goes back to GDI.
- **Labels are copied.** `label()` and constructors keep their own copy of the
  text, so a `std::string`'s `c_str()` is safe. (FLTK kept the pointer.)
  `label(type, data)` still keeps its data as given.
- **Fixed:** a field without the focus showed the end of a long value
  (`.0000` for `1.0000`); it shows the start now.
## 26.12.01

NTK's first version. It has all of the [roadmap](docs/roadmap.md) up to *Later*.

- **iOS:** a new backend for iPhones and iPads: touch, the system's keyboard with
  suggestions, dark mode, VoiceOver, files, clipboard, notifications. The same
  code as on the desktop; `ntk_ios_app()` in CMake makes the app. See
  [docs/ios.md](docs/ios.md).
- **Versions are dates.** `Ntk::version_string()` is new. `NTK_API_VERSION` is
  26120100 for 26.12.01, `NTK_RELEASE_VERSION` is new, and the CMake option
  `NTK_ABI_VERSION` is gone: what it switched on is always on.
- **Fixed:** on Wayland, a window that closed while an input method was writing in
  it could crash the app.
- **Fixed:** with some Arabic fonts the cursor stepped back a little inside لا.
- **Fixed:** `ntk-config --ldstaticflags` forgot `-lXext`.
- **Header bar:** `N_Header_Bar` is a title bar with the app's own controls.
  The desktop moves, resizes and maximizes the window as usual, on X11,
  Wayland and Windows. `N_Window::user_move()` and `user_resize()` do it for
  other windows without a border. Example: `header-bar`.
- **Android:** a new backend. Windows fill the screen, the keyboard on the
  screen works with suggestions, files come from Android's picker, dark mode
  and accent colour follow the system, screen readers can read the widgets.
  `./ntk android <name> --run` builds an app without Gradle; see
  [docs/android.md](docs/android.md).
- **OpenGL on Android:** `N_Gl_Window` with OpenGL ES 3 and shaders, NTK widgets
  on top. New example: `gl-cube`, the same code on the desktop and on Android.
- **Wayland scales such as 1.25** are sharp: NTK draws at the true scale instead
  of letting the desktop shrink a larger picture. `n_wl_buffer_scale()` returns
  a `float` now.
- **Windows:** `background_opacity()` and `blur_behind()` work there too.
- **Windows letters** are sharp and have the right weight: apps bring NTK Sans
  (`third_party/fonts/ntk-sans`), which is Mona Sans with hints.
- **Input methods on Wayland** (Chinese, Japanese, Korean, emoji) know the text
  around the cursor and the kind of field, and leave buttons and menus alone.
- **Fixed:** typing Korean on Wayland lost letters.
- **Fixed:** menus, tooltips and toasts flickered on Windows.
- **Fixed:** the label of a check box or switch got fatter while it moved.
- **Fixed:** screen readers didn't say toasts. They do now, and at once.
- **`screen-reader-check`**: a small example to try a screen reader with.
- **Touch:** a finger scrolls and flings, a long press opens the context menu
  or selects text.
- **macOS** follows the system's look, has Mona Sans, notifications, VoiceOver
  support and see-through windows.
- **Fixed:** a text buffer may be deleted before the editors that show it; that
  crashed.
- **Windows** follows the system's dark mode, accent colour, contrast, animation
  setting and text size; title bars are dark in dark mode; Mona Sans is
  used if the app brings it; `N_Notify` works.
- **File chooser:** NTK's own (the fallback) has the Icyus look, the user's
  folders at its side, and folder and file glyphs.
- **Screen readers** read tables by row and column, trees with their levels,
  and menus while they are open, on Linux/BSD and Windows.
- **Keyboard:** F10 opens the menu bar; dials, positioners and check lists have
  keys, sliders also Home, End and Page Up/Down; a widget that gets the focus
  scrolls into view (`N_Scroll::show_child()`).
- **Text size:** the desktop's setting makes the whole interface larger, on
  Wayland and Windows too.
- **Rich text** scrolls by pixels.
- **Shadows** under menus and tooltips; toasts have clean corners over any
  background; flat table headers.
- **`ntk-theme`** (`./ntk theme`) writes NTK's colours for GTK and Qt apps;
  `N_Icyus::export_theme()`.
- **`./ntk port`** turns a program for FLTK into one for NTK.
- **CI:** GitHub Actions instead of FLTK's GitLab file.
- **Fixed:** on Wayland, a window without a border ignored the desktop's request
  to close it, and didn't know when the desktop had maximized it.
- **App building blocks** ([docs/building-apps.md](docs/building-apps.md)):
  - `N_Widget::on()`: lambdas as callbacks. `N_Signal`: many listeners.
  - `N_Model`, `N_Text_Model`, `N_Sort_Filter_Model` and `N_Data_View`: lists
    and tables of any size, with sorting, search, multi-selection, column
    resizing, type-ahead and screen-reader support.
  - `N_Action`: one command for buttons, menus and shortcuts;
    `N_Command_Palette` finds actions by typing.
  - `N_Task`: work on other threads, results on the main one.
  - `N_Split_View`: sidebar and page, one at a time in narrow windows.
  - Editing in place and trees: `N_Tree_Model`, `N_Data_View::edit()`,
    hidden columns.
  - `N_Popover`, `N_Calendar`, `N_Date_Input`, `N_Date`.
  - `N_Rich_Editor`: bold, headings, lists, links, pictures, tables, undo;
    HTML and Markdown. Lines are as high as their own text.
  - Rows can be dragged in `N_Data_View` (`allow_drag()` on the model), also
    with Alt+Up/Down; in trees into other items.
  - `N_Undo_Stack`: undo and redo for everything an app does.
  - `N_Language`: translations from gettext catalogs, right-to-left layout.
  - New examples: `app-library`, `app-notes`, `see-through`. NTK's headers now
    need C++11.
- **Transparency and blur:** `N_Window::opacity()`, `background_opacity()` and
  `blur_behind()`, `n_alpha()` for drawing, and `N_Glass`, a panel that blurs
  what lies under it. Off unless an app asks. Menus, popovers and tooltips have
  real round corners where the desktop allows it.
- **Formatted text on the clipboard:** `Ntk::copy_html()` and
  `Ntk::clipboard_html`, on X11, Wayland and Windows. Ctrl+Shift+V in the rich
  editor pastes without formats.
- **Right to left:** tabs, menu bar, sliders, progress and search field are
  mirrored; cursor, selection and arrow keys are right in mixed text.
- **Icyus looks better:** even letter spacing, white fields and lists with a
  thin rim in light mode, softer shadows, NTK-drawn chevrons, its own dial,
  roller and adjuster; small buttons are no longer squeezed pills.
- **Windows:** `./ntk windows` builds for Windows on Linux, `--test` runs the
  tests in Wine. Filled shapes are smooth there now, not jagged.
- **Windows:** screen readers (Narrator, NVDA) read NTK apps through UI
  Automation.
- Menus have room at their sides.
- **Fixed:** text widgets read outside their text when their buffer was changed
  while words wrap; `N_Window::current()` pointed to a deleted window; copying
  crashed on Wayland without a keyboard and mouse.
- A window that holds the grab can move the keyboard focus inside itself.
- **Automated tests:** `./ntk test`, on X11 and Wayland, without a screen.
- **Fixed:** Icyus shapes were drawn half a pixel off: edges were blurred and
  left a line of old pixels beside widgets that changed colour.
- **Fixed:** `N_Nav` and filled cards kept their old colour when the mode
  changed (`ICYUS_SURFACE_CONTAINER_LOW` wasn't live).
- **Fixed:** the search field's focus ring was cut off at the clear button.
- **Fixed:** toasts were squashed when their window was resized.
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

### The beginning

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
