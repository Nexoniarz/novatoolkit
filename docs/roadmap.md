# Roadmap

Each milestone ends in a working NTK. Nothing is left half-built between them.

## 0.1: Foundation ✅
- [x] Hard fork of FLTK 1.4.5, every name changed to NTK
- [x] New source layout
- [x] CMake-only build, Nix dev shell, `./ntk` command
- [x] Builds cleanly; verified on X11 and Wayland
- [x] First NTK fix: Wayland crash with weston-style compositors
- [x] Documentation

## 0.2: Modern look
NTK's own visual identity. Today it looks like 2005.
- [ ] New default scheme **"nova"**: flat surfaces, rounded corners, modern
      spacing, clear focus rings, subtle shadows
- [ ] Color system: light and dark mode, one accent color, all colors from a
      small palette
- [ ] Follow the system: dark mode and accent from the desktop (freedesktop
      portal on Linux, system settings on Windows/macOS)
- [ ] Modern default font (system UI font) and sizes
- [ ] HiDPI / fractional scaling check on X11 and Wayland
- [ ] Smooth state changes (hover, press) where they help
- [ ] Gallery example showing every widget in the new look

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
- [ ] Switch / toggle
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
