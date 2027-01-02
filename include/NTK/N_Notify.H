//
// N_Notify: desktop notifications.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Notify.H
  Desktop notifications: the message that shows up in the corner of the
  screen and in the desktop's notification list, also when the app's
  window is hidden.

  \code
  N_Notify::send("Download finished", "trip-photos.zip, 120 MB");

  // with buttons
  static void answer(unsigned id, const char *action, void *) {
    if (!strcmp(action, "Open")) open_folder();
  }
  N_Notify::send("Download finished", "trip-photos.zip", "Open|Show in folder", answer);
  \endcode

  For news inside the app ("Message deleted — Undo") use N_Toast instead.

  Linux and BSD: org.freedesktop.Notifications (every desktop has it).
  Windows: the notification area; it has no buttons, so the callback gets
  "default" only. macOS: an app bundle has buttons; a program outside of one can
  only show the text. Android: asks the user for permission the first time.
*/

#ifndef N_Notify_H
#define N_Notify_H

#include "Enumerations.H"

/** How important a notification is. */
enum N_Notify_Urgency {
  N_NOTIFY_LOW = 0,      ///< can wait ("backup done")
  N_NOTIFY_NORMAL = 1,
  N_NOTIFY_CRITICAL = 2  ///< stays until dismissed ("battery at 3%")
};

class NTK_EXPORT N_Notify {
public:
  /** Called when a button of the notification is clicked: \p action is the
    button's text, or "default" when the notification itself was clicked. */
  typedef void (Callback)(unsigned id, const char *action, void *data);

  /** Shows a notification. \p buttons: texts separated by '|'.
    Returns its id (for replace() and close()), or 0 if it could not be shown. */
  static unsigned send(const char *title, const char *body = 0, const char *buttons = 0,
                       Callback *cb = 0, void *data = 0,
                       N_Notify_Urgency urgency = N_NOTIFY_NORMAL);

  /** Changes a notification that is shown (same arguments as send()). */
  static unsigned replace(unsigned id, const char *title, const char *body = 0,
                          const char *buttons = 0, Callback *cb = 0, void *data = 0,
                          N_Notify_Urgency urgency = N_NOTIFY_NORMAL);

  /** Takes a notification away. */
  static void close(unsigned id);

  /** The app's name shown with notifications (default: the first window's
    label, else the program name). */
  static void app_name(const char *name);
  /** Icon: a name from the icon theme ("mail-unread") or a file path. */
  static void icon(const char *name_or_path);

  /** True if the desktop shows notifications. */
  static bool available();
};

#endif
