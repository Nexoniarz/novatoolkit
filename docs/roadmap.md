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
- [ ] Follow the system: dark mode and accent from the desktop (freedesktop
      portal on Linux, system settings on Windows/macOS)
- [ ] Mona Sans on Windows and macOS
- [ ] Icyus drawing for the rest: menus, tabs, scrollbars, choice, counter,
      dial, progress, browser selection
- [ ] Primary / tonal / danger button styles as API (today: set colours)
- [ ] Motion: springs for press, switch and radio (reduced-motion aware)
- [ ] Elevation shadows for menus, tooltips and dialogs
- [ ] HiDPI / fractional scaling check on X11 and Wayland

## 0.3: Accessibility
NTK apps should be usable with a screen reader, keyboard only, and high contrast.
- [ ] Accessibility model in the core: every widget reports a role, name,
      value, state and actions (`N_Widget::accessible()` or similar)
- [ ] Linux: AT-SPI over D-Bus (Orca screen reader)
- [ ] Windows: UI Automation
- [ ] macOS: NSAccessibility
- [ ] Keyboard: every widget reachable and usable without a mouse, visible
      focus everywhere
- [ ] High-contrast mode and larger-text support
- [ ] Accessibility checklist for new widgets

## 0.4: Modern widgets
- [ ] Switch as its own widget (today: `N_Light_Button` draws as a switch)
- [ ] Toast / in-app notification
- [ ] Header bar (title bar with controls; client-side decorations on Wayland)
- [ ] Sidebar / navigation list
- [ ] Search field
- [ ] Spinner / indeterminate progress
- [ ] Adaptive layouts (window gets narrow → layout changes)
- [ ] Modern file chooser (or the native one by default)

## 0.5: Desktop integration
- [ ] xdg-desktop-portal: file chooser, color scheme, accent color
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
