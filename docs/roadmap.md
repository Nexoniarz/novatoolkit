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
- [ ] Icyus drawing for dial, roller, adjuster, table headers
- [x] Live colour roles; button styles (`N_Icyus::style()`)
- [x] Motion: `N_Motion` springs and fades; buttons, switches, checks,
      radios, nav, toasts; reduced motion respected
- [x] Elevation shadows (cards, toasts); shadows drawn under neighbours
- [ ] Shadows for menus and tooltips (needs translucent windows)
- [x] Focus rings only after keyboard use (focus-visible)
- [ ] HiDPI / fractional scaling check on X11 and Wayland

## 0.3: Accessibility
NTK apps should be usable with a screen reader, keyboard only, and high contrast.
- [x] Accessibility model in the core: every widget reports a role, name,
      value, state, text and actions (`N_Accessible`)
- [x] Linux/BSD: AT-SPI2 over D-Bus (Orca); starts when a screen reader does
- [ ] Tables and trees: rows and cells as their own objects
- [ ] Menus: menu items while a menu is open
- [ ] Windows: UI Automation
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
- [ ] Adaptive layouts (window gets narrow → layout changes)
- [x] The desktop's file dialog by default (portal on Linux/BSD; native on Windows/macOS)
- [ ] NTK's own file chooser in the Icyus style (the fallback)

## 0.5: Desktop integration
- [x] xdg-desktop-portal: file chooser, color scheme, accent color, contrast, reduced motion
- [ ] Theme bridge: GTK and Qt apps follow NTK's colors (export a GTK theme
      and Qt color scheme)
- [ ] Input methods: verify IBus/Fcitx on X11 and Wayland, emoji input

## 0.6: Platforms
- [ ] Windows verified (build, demos, HiDPI)
- [ ] macOS verified
- [ ] BSD verified (X11 and Wayland)
- [ ] Android: new backend, long-term
- [ ] iOS: new backend, long-term

## Later
- C++ modernization of the API where it helps (std::string, lambdas, RAII),
  without breaking simple code
- Shared libraries by default
- `ntk port` tool: convert FLTK app code to NTK names
- Automated test suite (headless, runs on X11 and Wayland in CI)
- Python bindings
- Releases and packages
