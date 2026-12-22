# Fitting into the desktop

What NTK does so its apps sit well next to GTK and Qt apps. Everything here
works without code; the environment variables are for testing and for
people who want something else.

## Linux and BSD

| What | How | Notes |
|---|---|---|
| Dark mode, accent colour, high contrast, reduced motion | freedesktop portal (`org.freedesktop.appearance`), live | [ReliefUI](relief.md#following-the-desktop) |
| File dialogs | the desktop's own, through the portal (`org.freedesktop.portal.FileChooser`) | GNOME's dialog on GNOME, KDE's on KDE; also inside Flatpak |
| Icons | `N_Icon` reads the desktop's icon theme (freedesktop spec) | `NTK_ICON_THEME` |
| Notifications | `N_Notify` → `org.freedesktop.Notifications`, with buttons | see below |
| Screen readers | AT-SPI2 | [Accessibility](accessibility.md) |
| Font | IBM Plex (ReliefUI), loaded for the app only | nothing installed on the system |
| Display | Wayland and X11, both first-class | `NTK_BACKEND=x11` or `wayland` |

File dialogs fall back in this order when there is no portal: zenity,
kdialog, GTK (loaded at run time if installed), NTK's own dialog. Apps use
`N_Native_File_Chooser` as before.

## Icons

```cpp
#include <NTK/N_Icon.H>          // link ntk::images

save->image(N_Icon::get("document-save-symbolic", 16));
save->align(NTK_ALIGN_IMAGE_NEXT_TO_TEXT | NTK_ALIGN_INSIDE);
big->image(N_Icon::get("folder", 48));
```

The same icons GTK and Qt apps show, by their
[freedesktop names](https://specifications.freedesktop.org/icon-naming-spec/latest/).
The theme is the desktop's (portal setting, XSETTINGS, KDE's kdeglobals or
GTK's settings.ini), then Adwaita and hicolor; `NTK_ICON_THEME=Papirus`
or `N_Icon::theme("Papirus")` picks one. `-symbolic` icons take the text
colour and follow dark mode; a missing `edit-delete-symbolic` falls back to
`edit-delete`, then `edit` (as in GTK). `N_Icon::add_folder()` adds the
app's own icons. Under ReliefUI a label's image and text get an 8 px gap.

## Notifications

```cpp
#include <NTK/N_Notify.H>

N_Notify::send("Backup done", "1 240 files, 3.1 GB");

static void answer(unsigned id, const char *button, void *data) {
  if (!strcmp(button, "Reply")) reply_to((Mail *)data);
  // "default": the notification itself was clicked
}
N_Notify::send("New mail from Ada", "Re: the engine", "Reply|Mark as read", answer, mail);
```

`replace(id, ...)` updates one (a progress message, say), `close(id)` takes
it away, `N_NOTIFY_CRITICAL` keeps it until dismissed. News that belongs
inside the window ("Message deleted — Undo") is an `N_Toast`.

## Title bars

Windows have the desktop's title bar. `N_Header_Bar` puts the app's controls
there instead, as GNOME's and many newer apps do:

```cpp
#include <NTK/N_Header_Bar.H>

N_Double_Window window(800, 600, "Notes");
N_Header_Bar bar(0, 0, 800);
N_Button add(0, 0, 90, 32, "New note");
bar.start(&add);
bar.end();
// the rest of the window goes below bar.h()
```

The desktop still moves and resizes the window, so snapping to edges works.
Try it: `build/bin/examples/header-bar`.

## Panels, docks, launchers

`N_Shell_Window` is part of the desktop instead of an app's window. It has no title bar and
is on all workspaces.

```cpp
#include <NTK/N_Shell_Window.H>

N_Shell_Window *panel = new N_Shell_Window(800, 40, "Panel");
panel->edges(N_Shell_Window::EDGE_TOP | N_Shell_Window::EDGE_LEFT | N_Shell_Window::EDGE_RIGHT);
panel->reserve(40);                                       // other windows stay out of here
```

`layer()` says what it is above (`BACKGROUND`, `BOTTOM`, `TOP`, `OVERLAY`), `keyboard()` whether
it gets the keys, `gap()` how far from the edges it is. Example: `desktop-panel`.

| Where | How |
|---|---|
| Wayland | wlr-layer-shell: Sway, Hyprland, KDE, labwc, COSMIC. **Not GNOME**, which leaves this to its extensions |
| X11 | dock and strut hints, any window manager |
| Windows | an app bar |
| macOS, phones | only a window without borders at that place; `N_Shell_Window::native()` is false |

## GTK and Qt apps in NTK's colours

```sh
build/bin/ntk-theme --theme dark --accent 3584e4 my-theme
```

writes a GTK 3/4 stylesheet, a KDE colour scheme and one for qt5ct/qt6ct into
that folder, and says where each belongs. It puts nothing there itself: those
files may hold your own settings.

## Windows

| What | How |
|---|---|
| Dark mode, accent colour, high contrast, animations, text size | the system's settings, live |
| Title bars | dark in dark mode |
| File dialogs | Windows' own |
| Notifications | `N_Notify`, in the notification area. No buttons: the callback gets `"default"` |
| Screen readers | [UI Automation](accessibility.md) |
| Font | IBM Plex if the app brings it: put the files of `third_party/fonts/ibm-plex` beside the program or into `fonts\` there. Else the system font |
| Drawing | Direct2D and DirectWrite; GDI on a Windows 7 without its platform update |
| Touch and pens | Windows 8 and newer |

The tests run in Wine and on a real Windows.

## macOS

Native file dialogs, dark mode, contrast, notifications, VoiceOver. IBM Plex if the app
brings it in its `Resources`.

## Environment variables

| Variable | Does |
|---|---|
| `NTK_BACKEND=x11\|wayland` | which display system to use |
| `NTK_SCHEME=relief\|none\|gtk+\|plastic\|gleam\|oxy` | the look (`none`: classic) |
| `NTK_RELIEF_THEME=oled\|dark\|light` | the theme |
| `NTK_RELIEF_ACCENT=blue\|#rrggbb\|system` | accent colour: ReliefUI's, any, or the desktop's |
| `NTK_RELIEF_CONTRAST=1` | stronger text and lines |
| `NTK_RELIEF_DENSITY=compact` | smaller controls |
| `NTK_RELIEF_FONTS=folder` | where IBM Plex is |
| `NTK_RELIEF_FOLLOW_SYSTEM=0` | ignore the desktop's appearance settings |
| `NTK_REDUCED_MOTION=1` | no animations |
| `NTK_MOTION_SCALE=10` | animations ten times slower (for looking at them) |
| `NTK_D2D=off` | Windows: draw with GDI |
| `NTK_VULKAN_DEVICE=name` | which graphics card `N_Vulkan_Window` takes |
| `NTK_VULKAN_DEBUG=1` | Vulkan's own checks, if they are installed |
| `NTK_A11Y=1\|0` | screen-reader support always on / off |
| `NTK_FILE_CHOOSER=portal\|zenity\|kdialog\|gtk\|ntk` | which file dialog |
| `NTK_SCALING_FACTOR=1.5` | interface scale |
