# Roadmap

All of this is in **26.12.01**, NTK's first version; the list under
[Later](#later) isn't. How versions are named: [decisions](decisions.md#versions-are-dates).

## Foundation ✅
- [x] Hard fork of FLTK 1.4.5, every name changed to NTK
- [x] New source layout
- [x] CMake-only build, Nix dev shell, `./ntk` command
- [x] Builds cleanly; verified on X11 and Wayland
- [x] First NTK fix: Wayland crash with weston-style compositors
- [x] Documentation

## Modern look (Icyus) ✅
NTK's look is [Icyus](https://github.com/Nexoniarz/Icyus), our design system.
See [icyus.md](icyus.md).
- [x] New default scheme **"icyus"**: flat surfaces with a thin rim, pill
      buttons, soft-cornered fields, card corners on big panels
- [x] Colour system ported from Icyus: one accent colour, every colour made
      from it (OKLCH tonal palettes), matching Icyus exactly
- [x] Modes: light, dark, light-contrast, dark-contrast, dark-black,
      dark-contrast-black (`N_Icyus::mode()`, `NTK_ICYUS_MODE`)
- [x] Icyus tokens generated from the Icyus repo (`scripts/icyus-sync.py`)
- [x] Mona Sans font on Linux/BSD (loaded for the app only)
- [x] Icyus check boxes, radio buttons, switches (light buttons), sliders
- [x] Hover and press state layers on buttons; focus ring in the signal colour
- [x] Gallery example: `./ntk run icyus-gallery`
- [x] Follow the desktop on Linux/BSD: dark mode, accent, contrast, reduced
      motion, live (freedesktop portal)
- [x] Follow the desktop on Windows: dark mode, accent, contrast, animations,
      text size; dark title bars
- [x] Mona Sans on Windows, as the hinted NTK Sans (apps bring the files along)
- [x] Both on macOS
- [x] Icyus drawing for menus, menu bar, scrollbars, progress, list
      selection, tooltips
- [x] Icyus tabs
- [x] Icyus counter, spinner, input choice, tree
- [x] Icyus drawing for dial, roller, adjuster
- [x] Icyus drawing for `N_Table` headers
- [x] Live colour roles; button styles (`N_Icyus::style()`)
- [x] Motion: `N_Motion` springs and fades; buttons, switches, checks,
      radios, nav, toasts; reduced motion respected
- [x] Elevation shadows (cards, toasts); shadows drawn under neighbours
- [x] Translucent windows, blur, glass panels (`N_Window::blur_behind()`, `N_Glass`)
- [x] Transparency on macOS and Android
- [x] Transparency inside windows on Windows
- [x] Shadows for menus and tooltips
- [x] Focus rings only after keyboard use (focus-visible)
- [x] Looked at in scale 1.5 (X11) and 2 (Wayland)
- [x] Wayland's fractional-scale protocol: sharp at 1.25 and the like

## Accessibility ✅
NTK apps should be usable with a screen reader, keyboard only, and high contrast.
- [x] Accessibility model in the core: every widget reports a role, name,
      value, state, text and actions (`N_Accessible`)
- [x] Linux/BSD: AT-SPI2 over D-Bus (Orca); starts when a screen reader does
- [x] `N_Data_View` rows as list items
- [x] `N_Data_View` with columns as a real table (AT-SPI Table interface)
- [x] Tables and trees: cells and items as their own objects
- [x] Menus: menu items while a menu is open
- [x] Windows: UI Automation, tested on a real Windows; heard with Narrator
- [x] macOS: NSAccessibility, tested on a real Mac
- [x] Android: accessibility nodes, heard with TalkBack on a phone
- [x] Keyboard: Tab reaches the widgets, F10 the menu bar; dials, check lists
      and positioners have keys; the focus scrolls into view
- [x] High contrast, and the desktop's text size
- [x] Accessibility checklist for new widgets (docs/accessibility.md)

## Modern widgets ✅
- [x] `N_Switch`, `N_Toast`, `N_Nav` (sidebar), `N_Search_Input`
- [x] `N_Card`, `N_Chip`, `N_Badge`, `N_Avatar`
- [x] Indeterminate progress
- [x] Desktop notifications (`N_Notify`), Linux/BSD
- [x] Icon themes (`N_Icon`), Linux/BSD
- [x] Notifications on Windows (without buttons)
- [x] Notifications on macOS and Android
- [x] Header bar: `N_Header_Bar`, a title bar with controls
- [x] Dialogs in the Icyus style (message, confirm, input); `n_message_danger()`
- [x] Adaptive layouts (window gets narrow → layout changes): `N_Split_View`
- [x] Toasts over any background
- [x] The desktop's file dialog by default (portal on Linux/BSD; native on Windows/macOS)
- [x] NTK's own file chooser in the Icyus style (the fallback)

## App building blocks ✅
See [building-apps.md](building-apps.md).
- [x] Lambdas as callbacks (`on()`), signals (`N_Signal`)
- [x] Models and views: `N_Model`, `N_Sort_Filter_Model`, `N_Data_View`
- [x] Actions and a command palette: `N_Action`, `N_Command_Palette`
- [x] Background work: `N_Task`
- [x] `N_Data_View`: editing in place, trees, hidden columns
- [x] `N_Data_View`: dragging rows
- [x] Undo stack (`N_Undo_Stack`)
- [x] Popovers, calendar and date picker
- [x] Translations (`N_Language`)
- [x] Right-to-left layout: containers, menus, data views, buttons, labels
- [x] Right-to-left: cursor and selection in mixed text; tabs, menu bar,
      sliders, progress, search field
- [x] Mixed text on Windows and macOS
- [x] Rich text editing (`N_Rich_Editor`)
- [x] Rich text: lines of different heights, pictures, tables, copying
      formats to and from other apps
- [x] Rich text: wrapped text in table cells
- [x] Rich text: scrolling by pixels

## Desktop integration ✅
- [x] xdg-desktop-portal: file chooser, color scheme, accent color, contrast, reduced motion
- [x] Theme bridge: `ntk-theme` writes NTK's colours for GTK and Qt apps
- [x] Input methods on X11 (tried with Fcitx) and Wayland (tested in sway):
      Chinese, Japanese, Korean, emoji
- [x] Input methods on Windows: composed text in the widget, underlined; the
      list of choices under the insertion point; off in passwords
- [ ] Input methods: the part being converted marked apart from the rest
      (Japanese clauses), and the cursor inside composed text
- [ ] Input methods on X11 drawn by NTK (XIM's "on the spot")

## Platforms ✅
- [x] Windows: builds with MinGW, tests pass in Wine (`./ntk windows --test`)
- [x] Windows: builds with Visual Studio, tests run on a real Windows (GitHub)
- [x] macOS: tests pass on a real Mac (GitHub)
- [x] BSD: tests pass on FreeBSD, X11 and Wayland
- [x] Touch: taps, scrolling with a fling, long press
- [x] Android: new backend, `./ntk android` (tests pass in the emulator)
- [x] ... on a real phone (Galaxy S22, Android 16: all tests pass)
- [x] ... OpenGL ES 3, with widgets on top
- [x] iOS: new backend, tests pass in the iPhone simulator (GitHub)
- [x] Versions are dates: 26.12.01

## Later
- More C++ modernization of the API where it helps (std::string, RAII),
  without breaking simple code
- Shared libraries by default
- [x] `ntk port`: turns FLTK app code into NTK code
- [x] Automated test suite (`./ntk test`, headless, X11 and Wayland)
- [x] CI: GitHub Actions, Linux and Wine on every push; a real Windows and
      macOS by hand
- [x] ... its first run, and what macOS and Visual Studio found
- Python bindings
- Releases and packages
