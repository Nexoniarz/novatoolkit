# Changelog

Versions are dates: year, month, and which release of that month. A fourth part
means that it only repairs that release: 26.12.01.01.

## 27.01.01

- **Removed:** what kept programs for FLTK 1.x and older toolkits compiling: the XForms library (`ntk::forms`,
  `NTK/forms.H`), GLUT (`NTK/glut.H`, `GL/glut.h`) and the options `NTK_BUILD_FORMS` and `NTK_INSTALL_LINKS`.
  `N_Gl_Window` does what GLUT did.
- **Removed:** the schemes `gtk+`, `gleam`, `plastic` and `oxy` with their box types (`NTK_GTK_UP_BOX` and so on), `N_Scheme`
  and `N_Scheme_Choice`. Themes do what they did, and `N_Theme_Choice` is a menu of them. `Ntk::scheme()` knows `relief`
  and `none`; any other name is `relief`.
- **NTK no longer promises to stay compatible with FLTK.** `ntk-port` still turns a program for FLTK into one for NTK,
  gives it plain boxes in place of those of a scheme, and names the lines that use what NTK doesn't have.
- **Layout is a part of every widget:** each one says how large it wants to be, how high at a given
  width, and how small it can get (`natural_size()`, `height_for()`, `least_width()`, `least_height()`). A label,
  font or picture that changes, or a child that is shown or hidden, makes the layouts around it place their children
  again by themselves. See [Layout](docs/layout.md).
- **New: `N_Row`, `N_Column` and `N_Text`,** with `grow()`, `space()`, `across()` and `wrap()`, also in `N_Flex`.
- **Windows fit their content:** `N_Window::content()` and `fit()`; never larger than the screen's work
  area. `N_Popover` does so too, `N_Scroll::content()` scrolls what is too high, `N_Grid::fit_all()` makes forms.
- **Changed:** rows of `N_Browser`, `N_File_Browser`, `N_Check_Browser` and `N_Tree` have room around their text,
  which follows the theme and the density. They were only as high as the font.
- **Fixed:** shortcuts went to the window below the mouse, even when another one of the program had the keyboard: Escape did
  something there, and the active window stayed open.
- **Fixed (Windows):** `n_stat()` gave wrong sizes and times of files, so a theme file that was changed wasn't read again.
- **Fixed (X11):** a window of another program that came over ours, such as a game in full screen, left the widget below the mouse
  lit, or lit it up again with the next change of the focus, and its tooltip or popup came over that program.
- **New: SVG pictures and icons have clip paths and masks.** They were left out, and an icon made with them was a plain square.
- **Fixed:** gradients in SVG pictures whose ends are given as numbers from 0 to 1 showed only their last colour, and one of a
  single colour read beyond its end.
- **Changed:** the theme `windows-classic` is now `retro`, after Motif and CDE, and has a dark and a black version too. The old
  id still works. Bevels are two pixels deep.
- **Fixed:** the mouse cursor stayed hidden in the whole window when a text field went away after typing in it, such as that
  for the new name of a file.
- **Fixed:** Enter in an `N_Spinner` only took the value, and had to be pressed again for the window's return button.
- **Fixed:** the value of an `N_Value_Slider` covered a part of its focus ring.
- **Fixed:** a window that can't be resized kept the size of the first time it was shown, where window managers follow its limits.
- **Fixed:** the handle of `N_Color_Chooser` moved in a circle, though its picture is a square: the corners had one colour each.
- **Fixed:** in flat themes, lists drew over the upper border of their field. Check marks in an `N_Check_Browser` look like
  the theme's.
- **Fixed:** `N_Browser` counted its height wrong after the theme or font changed; `line_box()` ignored `linespacing()`.
- **Fixed:** on X11, programs follow a changed `Xft.dpi` at once, and hear `NTK_SCREEN_CONFIGURATION_CHANGED`, as the screen
  has another size in their units.
- **Fixed:** a submenu without room at the edge of the screen opens at the other side of its menu, not over it.
- **Fixed:** `N_Icon` takes a larger PNG where the screen is scaled, and makes it smaller from all of its pixels. Icons
  without an SVG were blurred or full of steps there.
- **Fixed:** `N_Icon` read only 4096 letters of a theme's list of folders. That of `hicolor` can be longer, and the icons
  of many programs weren't found.
- **New:** `N_SVG_Image` draws PNG and JPEG pictures that are embedded in the file; icons made of them were empty.
- **Fixed:** a name typed into `N_File_Chooser` is one in the folder it shows, not in the one the program was started in.
- **Fixed:** `N_Grid::widget()` wrote past the end when given the row or column after the last one.
- **Fixed:** functions given to `N_Task::post()` never ran in an app that had not used threads before.
- **Fixed:** Enter presses an `N_Return_Button` also when the pointer is over a group with fields. It went to
  the next field.
- **Fixed:** measuring text right after its font was replaced used freed memory.
- **Themes that look like other systems:** NTK comes with `material`, `cupertino`, `fluent`,
  `windows-classic`, `adwaita`, `breeze`, `nord`, `graphite` and `flat`. `NTK_THEME=material` tries one
  on any app, `N_Theme::named("material")` uses it. They are files in `themes/`, and inside the library.
- **Themes are found by name:** `N_Theme::list()` and `named()` look for `ID.theme.json` in the user's
  and the system's `ntk/themes` folders, in those of `NTK_THEMES`, and in `N_Theme::add_folder()`.
- **Theme files say how parts are drawn:** `"style"` and `"parts"` give keys, fields, check boxes,
  switches, sliders, popups and focus rings a flat or bevelled drawing with their own corners, edges,
  colours and states (`N_Part_Style` in code). `"extends"` starts from another theme, `"palette"` names
  colours, and `"text 12% on key"` mixes them. Sizes can differ between the densities, accents between
  light and dark. See [Themes](docs/themes.md).
- **Changed:** a theme's font can be several families, of which the first one that is installed is used; if none is,
  ReliefUI's stays. An accent that the app chose replaces all that the theme made of its own.
- **Motion is a part of the theme:** `N_Theme::motion()` and `ease()`, or `"motion"` in a theme
  file, say how long keys, colours, gauges and the wheel take and on which curve. A new part,
  `N_Theme::well_edge()`, draws the edge of a field that is pointed at or has the focus.
- **More of ReliefUI's motion:** the edge and the focus ring of fields, quiet keys, tabs, `N_Nav`
  and `N_Segmented`, lights, rows of `N_Data_View`, the arrows of trees, the keys of `N_Choice`
  and `N_Menu_Button`, and tooltips change smoothly. `N_Motion::appear()` does it for things
  that come and go.
- **Smooth wheel:** `N_Scroll` and `N_Data_View` glide (`N_Scrollbar::glide()`, `glides()`) in
  place of jumping. One at its end no longer scrolls the one beside it.
- **`N_Segmented`** chooses when the mouse goes down; it doesn't sink first. A finger still
  chooses when it goes up.
- **A click where nothing is** takes the focus from a field: a number typed into an
  `N_Slider_Field` is kept, focus rings go. Tab goes back to where the focus was.
- **`N_Slider_Field`:** what is typed stands where the value was, and the label stays.
- **Popovers stay on the screen:** an `N_Popover` without room below and above its anchor went
  past the lower edge. One that is taller than the screen gets shorter if its `resizable()` is a child.
- **Fixed:** the chosen key of an `N_Segmented` looked pressed in dark themes.
- **Fixed:** an `N_Choice` could stay lit after the pointer left it.
- **Round menus without a compositor:** on X11 menus, popovers and tooltips have round corners
  there too, cut out of the window.
- **OpenGL in see-through windows:** on X11 an `N_Gl_Window` with `NTK_ALPHA` inside of a window
  with `background_opacity()` below 1 is blended with the desktop too, by its alpha channel.
- **Fixed:** on X11 with a window manager, a click outside an `N_Popover` (calendars, date
  fields) didn't close it unless it was on one of the program's own windows.
- **Fixed:** `n_copy_offscreen()` ignored the clip region on X11, so a window that was redrawn
  in part could lose what is on top of the copied picture.
- **Security:** picture files that lie about their size or their number of colours could write
  outside of memory (PNG, BMP, PNM, JPEG, SVG) or end the program (GIF). All readers now use
  the same check, `N_RGB_Image::size_ok()`.
- **Fixed:** `N_Rich_Editor::table()` on a last line used memory that it had just given back.
- **Fixed:** a PNG file that ends too early left a little memory behind.

## 26.12.02

- **Your own themes:** `N_Theme` is the look of every widget, in one place. A theme
  only says what is different from ReliefUI: colours, corners, sizes, fonts, accent,
  density, shadow, or how parts are drawn. From a JSON file (`N_Theme::load()`, mistakes
  reported with line and column), from code, or by overriding parts.
  `NTK_THEME=file.json` tries one on any app. See [docs/themes.md](docs/themes.md).
- **`N_Dock`:** panels round a centre that are moved, resized, torn off into windows and
  docked again. Example: `relief-dock`.
- **New controls:** `N_Segmented` (one of a few choices side by side), `N_Slider_Field`
  (a number you drag, or click to type) and `N_Color_Button`.
- **Colour chooser** in the ReliefUI look, with the old and the new colour side by side.
- **Natural sizes:** `N_Widget::natural_size()` says how big a widget needs to be;
  `N_Flex::fit()` and `fit_all()` give children that size, so labels are never cut off.
- **Labels are copied:** a `std::string`'s `c_str()` is safe in `label()` and constructors.
  (FLTK kept the pointer.) `label(type, data)` still keeps its data as given.
- **Sharp lines at 125%, 150% and 175%:** edges lie on whole pixels of the screen.
- **Input methods on Windows:** what Chinese, Japanese and Korean input methods compose is
  in the field itself, and their list never covers it. They are off in password fields.
- **Demos and examples:** about 40 old or nearly equal ones removed, the rest sorted.
- **Faster:** sorting and searching text models (`N_Model::text_ref()`), shadows, and
  motion that keeps its speed when frames are late.
- **Fixed:** a widget kept in a static could crash the program at its end on Windows,
  macOS, iOS and Android.
- **Fixed:** a field without the focus showed the end of a long value; it shows the start.
- **NTK's look is now [ReliefUI](https://github.com/Nexoniarz/ReliefUI)**; Icyus is gone.
  Keys stand up, data goes into wells, colour is for state. `N_Icyus` became `N_Relief`,
  `N_Icyus.H` `N_Relief.H`, the scheme `"icyus"` `"relief"`, `NTK_ICYUS_*` `NTK_RELIEF_*`,
  and `mode()` `theme()`. New: `density()`, `high_contrast()`, `system_accent()`. The
  fonts are IBM Plex. See [docs/relief.md](docs/relief.md). The tests compare NTK's drawing
  with ReliefUI's own CSS as Chrome draws it, pixel by pixel.
- **Windows draws with Direct2D** and DirectWrite, no more GDI+. `NTK_D2D=off` draws
  with GDI.
- **Vulkan:** `N_Vulkan_Window` (`ntk::vulkan`) on Linux, BSD, Windows and Android. Example:
  `vulkan-cube`.
- **Metal:** `N_Metal_Window` (`ntk::metal`) on macOS and iOS. Example: `metal-cube`.
- **OpenGL:** widgets on top of a scene look as they do elsewhere, work in core profiles
  and may be see-through.
- **Touchscreens** work on X11, Wayland and Windows: scrolling, holding, and two
  fingers to zoom (`NTK_ZOOM_GESTURE`).
- **Pens:** `Ntk::event_pointer()`, `event_pressure()`, `event_tilt_x()`, `event_tilt_y()`
  on every system. Example: `sketch`.
- **FLUID is NUID**, a studio in one window: widgets with search, outline, design, properties
  and code side by side. Starting points for computer, phone and tablet apps and for
  parts of a desktop, a preview at the sizes of devices, and NTK's own widgets (cards,
  switches, split views, data views...). `.fl` files stay as they are.
  See [docs/nuid.md](docs/nuid.md).
- **`N_Shell_Window`:** panels, docks, launchers, wallpapers and notifications, on Wayland
  (wlr-layer-shell), X11 and Windows. Example: `desktop-panel`.
- **Fixed:** the designer of 26.12.01 moved the widgets inside groups each time it saved a
  design. Files it saved more than once may need their places put right.
- **Fixed:** timeouts stopped, or all came at once, when the computer's clock was set.
- **Fixed:** a program with an OpenGL window ended on Wayland computers without an OpenGL
  driver. `N_Gl_Window::can_do()` now says false there.
- **Fixed:** on Wayland, a program hung or crashed when the desktop closed a menu while it
  was opening, for instance because another window got the focus.
- **Fixed:** a long press was lost when the mouse moved meanwhile.
- **CMake only:** `./ntk` and the Python scripts are gone. `cmake --workflow --preset default`
  builds and tests; `ntk_android_app()` makes Android apps; `ntk-port` is a program.
  See [docs/working-on-ntk.md](docs/working-on-ntk.md).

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
