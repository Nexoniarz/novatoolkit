# Roadmap

Each milestone ends in a working NTK. Nothing is left half-built between them.

## 0.1: Foundation ✅
- [x] Hard fork of FLTK 1.4.5, every name changed to NTK
- [x] New source layout
- [x] CMake-only build, Nix dev shell, `./ntk` command
- [x] Builds cleanly; verified on X11 and Wayland
- [x] First NTK fix: Wayland crash with weston-style compositors
- [x] Documentation

## 0.2: Modern look (Icyus)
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
- [ ] Follow the desktop on Windows and macOS
- [ ] Mona Sans on Windows and macOS
- [x] Icyus drawing for menus, menu bar, scrollbars, progress, list
      selection, tooltips
- [x] Icyus tabs
- [x] Icyus counter, spinner, input choice, tree
- [x] Icyus drawing for dial, roller, adjuster
- [ ] Icyus drawing for `N_Table` headers
- [x] Live colour roles; button styles (`N_Icyus::style()`)
- [x] Motion: `N_Motion` springs and fades; buttons, switches, checks,
      radios, nav, toasts; reduced motion respected
- [x] Elevation shadows (cards, toasts); shadows drawn under neighbours
- [x] Translucent windows, blur, glass panels (`N_Window::blur_behind()`, `N_Glass`)
- [ ] Transparency on Windows (only whole windows now) and macOS
- [ ] Shadows for menus and tooltips
- [x] Focus rings only after keyboard use (focus-visible)
- [ ] HiDPI / fractional scaling check on X11 and Wayland

## 0.3: Accessibility
NTK apps should be usable with a screen reader, keyboard only, and high contrast.
- [x] Accessibility model in the core: every widget reports a role, name,
      value, state, text and actions (`N_Accessible`)
- [x] Linux/BSD: AT-SPI2 over D-Bus (Orca); starts when a screen reader does
- [x] `N_Data_View` rows as list items
- [ ] `N_Data_View` with columns as a real table (AT-SPI Table interface)
- [ ] Tables and trees: rows and cells as their own objects
- [ ] Menus: menu items while a menu is open
- [x] Windows: UI Automation (tested in Wine)
- [ ] ... heard with Narrator and NVDA on a real machine
- [ ] macOS: NSAccessibility
- [ ] Keyboard: every widget reachable and usable without a mouse, visible
      focus everywhere
- [ ] High-contrast mode and larger-text support
- [x] Accessibility checklist for new widgets (docs/accessibility.md)

## 0.4: Modern widgets
- [x] `N_Switch`, `N_Toast`, `N_Nav` (sidebar), `N_Search_Input`
- [x] `N_Card`, `N_Chip`, `N_Badge`, `N_Avatar`
- [x] Indeterminate progress
- [x] Desktop notifications (`N_Notify`), Linux/BSD
- [x] Icon themes (`N_Icon`), Linux/BSD
- [ ] Notifications on Windows and macOS
- [ ] Header bar (title bar with controls; client-side decorations on Wayland)
- [x] Dialogs in the Icyus style (message, confirm, input); `n_message_danger()`
- [x] Adaptive layouts (window gets narrow → layout changes): `N_Split_View`
- [ ] Toasts over any background (their corners show the window colour)
- [x] The desktop's file dialog by default (portal on Linux/BSD; native on Windows/macOS)
- [ ] NTK's own file chooser in the Icyus style (the fallback)

## App building blocks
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
- [ ] Mixed text on Windows and macOS (needs their text engines)
- [x] Rich text editing (`N_Rich_Editor`)
- [x] Rich text: lines of different heights, pictures, tables, copying
      formats to and from other apps
- [x] Rich text: wrapped text in table cells
- [ ] Rich text: scrolling by pixels

## 0.5: Desktop integration
- [x] xdg-desktop-portal: file chooser, color scheme, accent color, contrast, reduced motion
- [ ] Theme bridge: GTK and Qt apps follow NTK's colors (export a GTK theme
      and Qt color scheme)
- [ ] Input methods: verify IBus/Fcitx on X11 and Wayland, emoji input

## 0.6: Platforms
- [x] Windows: builds with MinGW, tests pass in Wine (`./ntk windows --test`)
- [ ] Windows verified on a real machine (Visual Studio, demos, HiDPI)
- [ ] macOS verified
- [ ] BSD verified (X11 and Wayland)
- [ ] Android: new backend, long-term
- [ ] iOS: new backend, long-term

## Later
- More C++ modernization of the API where it helps (std::string, RAII),
  without breaking simple code
- Shared libraries by default
- `ntk port` tool: convert FLTK app code to NTK names
- [x] Automated test suite (`./ntk test`, headless, X11 and Wayland)
- [ ] Run it in CI (`.gitlab-ci.yml` is still FLTK's and doesn't work for NTK)
- Python bindings
- Releases and packages
