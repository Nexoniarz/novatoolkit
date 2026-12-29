# Roadmap

What has a tick is done; the list under [Later](#later) is for some day. How versions are named: [decisions](decisions.md#versions-are-dates).

## Foundation ✅
- [x] Hard fork of FLTK 1.4.5, every name changed to NTK
- [x] New source layout
- [x] CMake-only build, Nix dev shell, presets, ctest
- [x] Builds cleanly; verified on X11 and Wayland
- [x] First NTK fix: Wayland crash with weston-style compositors
- [x] Documentation

## Modern look (ReliefUI) ✅
NTK's look is [ReliefUI](https://github.com/Nexoniarz/ReliefUI), our design system.
See [relief.md](relief.md). It replaced Icyus.
- [x] New default scheme **"relief"**: keys, planes and wells, for every widget
- [x] Themes: oled, dark, light; six accents or any colour; high contrast; two densities
- [x] Tokens generated from the ReliefUI repo (`cmake/relief-sync.cmake`)
- [x] IBM Plex on every system
- [x] Follow the desktop, live, on Linux/BSD, Windows and macOS: dark mode, contrast,
      reduced motion, text size; the accent when asked
- [x] Live colour roles; button styles (`N_Relief::style()`)
- [x] Motion (`N_Motion`); reduced motion respected
- [x] Translucent windows, blur, glass panels (`N_Window::blur_behind()`, `N_Glass`)
- [x] Shadows for menus, tooltips and floating cards
- [x] Focus rings only after keyboard use (focus-visible)
- [x] Wayland's fractional-scale protocol: sharp at 1.25 and the like
- [x] Gallery examples: `relief-gallery`, `relief-widgets`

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
- [x] Dialogs in the ReliefUI style (message, confirm, input); `n_message_danger()`
- [x] Adaptive layouts (window gets narrow → layout changes): `N_Split_View`
- [x] Toasts over any background
- [x] The desktop's file dialog by default (portal on Linux/BSD; native on Windows/macOS)
- [x] NTK's own file chooser in the ReliefUI style (the fallback)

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

## Platforms ✅
- [x] Windows: builds with MinGW, tests pass in Wine (preset `windows`)
- [x] Windows: builds with Visual Studio, tests run on a real Windows (GitHub)
- [x] macOS: tests pass on a real Mac (GitHub)
- [x] BSD: tests pass on FreeBSD, X11 and Wayland
- [x] Touch: taps, scrolling with a fling, long press
- [x] Android: new backend, `ntk_android_app()` (tests pass in the emulator)
- [x] ... on a real phone (Galaxy S22, Android 16: all tests pass)
- [x] ... OpenGL ES 3, with widgets on top
- [x] iOS: new backend, tests pass in the iPhone simulator (GitHub)
- [x] Windows draws with Direct2D and DirectWrite
- [x] Touch and pens (pressure, tilt, eraser) on X11, Wayland, Windows, macOS (pens),
      Android and iOS
- [x] OpenGL with widgets on top everywhere but iOS; Vulkan on Linux, BSD, Windows and Android
- [ ] Metal on macOS and iOS: written, to be tried on a Mac
- [ ] Try on real devices: pens and touch on Windows, the Pencil, Vulkan on a phone
- [x] Versions are dates: 26.12.01

## NUID, the studio ✅
- [x] One window, new layout, preview at device sizes
- [x] Starting points: computer, phone, tablet, parts of a desktop
- [x] NTK's own widgets, `N_Shell_Window`

## Later
- More C++ modernization of the API where it helps (std::string, RAII),
  without breaking simple code
- Shared libraries by default
- [x] `ntk-port`: turns FLTK app code into NTK code, once; NTK itself is not compatible with FLTK
- [x] Automated test suite (ctest, headless, X11 and Wayland)
- [x] CI: GitHub Actions, Linux and Wine on every push; a real Windows and
      macOS by hand
- [x] ... its first run, and what macOS and Visual Studio found
- Python bindings
- Releases and packages
