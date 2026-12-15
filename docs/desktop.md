# Fitting into the desktop

What NTK does so its apps sit well next to GTK and Qt apps. Everything here
works without code; the environment variables are for testing and for
people who want something else.

## Linux and BSD

| What | How | Notes |
|---|---|---|
| Dark mode, accent colour, high contrast, reduced motion | freedesktop portal (`org.freedesktop.appearance`), live | [Icyus](icyus.md#following-the-desktop) |
| File dialogs | the desktop's own, through the portal (`org.freedesktop.portal.FileChooser`) | GNOME's dialog on GNOME, KDE's on KDE; also inside Flatpak |
| Icons | `N_Icon` reads the desktop's icon theme (freedesktop spec) | `NTK_ICON_THEME` |
| Notifications | `N_Notify` → `org.freedesktop.Notifications`, with buttons | see below |
| Screen readers | AT-SPI2 | [Accessibility](accessibility.md) |
| Font | Mona Sans (Icyus), loaded for the app only | nothing installed on the system |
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
app's own icons. Under Icyus a label's image and text get an 8 px gap.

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

## Windows and macOS

Native file dialogs and the system font, as before. Following the system's
dark mode and accent is on the [roadmap](roadmap.md). Windows has a
[screen-reader](accessibility.md) bridge (UI Automation); macOS has none yet.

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
