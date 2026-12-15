# Fitting into the desktop

What NTK does so its apps sit well next to GTK and Qt apps. Everything here
works without code; the environment variables are for testing and for
people who want something else.

## Linux and BSD

| What | How | Notes |
|---|---|---|
| Dark mode, accent colour, high contrast, reduced motion | freedesktop portal (`org.freedesktop.appearance`), live | [Icyus](icyus.md#following-the-desktop) |
| File dialogs | the desktop's own, through the portal (`org.freedesktop.portal.FileChooser`) | GNOME's dialog on GNOME, KDE's on KDE; also inside Flatpak |
| Screen readers | AT-SPI2 | [Accessibility](accessibility.md) |
| Font | Mona Sans (Icyus), loaded for the app only | nothing installed on the system |
| Display | Wayland and X11, both first-class | `NTK_BACKEND=x11` or `wayland` |

File dialogs fall back in this order when there is no portal: zenity,
kdialog, GTK (loaded at run time if installed), NTK's own dialog. Apps use
`N_Native_File_Chooser` as before.

## Windows and macOS

Native file dialogs and the system font, as before. Following the system's
dark mode and accent, and the screen-reader bridges (UI Automation,
NSAccessibility), are on the [roadmap](roadmap.md).

## Environment variables

| Variable | Does |
|---|---|
| `NTK_BACKEND=x11\|wayland` | which display system to use |
| `NTK_SCHEME=icyus\|none\|gtk+\|plastic\|gleam\|oxy` | the look (`none`: classic) |
| `NTK_ICYUS_ACCENT=#rrggbb` | accent colour |
| `NTK_ICYUS_MODE=light\|dark\|…` | light, dark, contrast, black |
| `NTK_ICYUS_FOLLOW_SYSTEM=0` | ignore the desktop's appearance settings |
| `NTK_REDUCED_MOTION=1` | no animations |
| `NTK_MOTION_SCALE=10` | animations ten times slower (for looking at them) |
| `NTK_A11Y=1\|0` | screen-reader support always on / off |
| `NTK_FILE_CHOOSER=portal\|zenity\|kdialog\|gtk\|ntk` | which file dialog |
| `NTK_SCALING_FACTOR=1.5` | interface scale |
