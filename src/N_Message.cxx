//
// Common dialog implementation for NovaToolkit (NTK).
//
// Copyright 1998-2022 by Bill Spitzak and others.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.  If this
// file is missing or damaged, see the license at:
//
//     https://www.fltk.org/COPYING.php
//
// Please see the following page on how to report bugs and issues:
//
//     https://www.fltk.org/bugs.php
//

/**
  \cond DriverDev
  \addtogroup DriverDeveloper
  \{
*/

/**
  \file N_Message.cxx - Base class for common dialogs.

  This is the base class for all common NTK dialog windows used in
  n_message(), n_ask(), n_choice(), n_input(), and n_password().

  \note <b>Internal use only. This class may be changed as required
    without notice.</b>\n
    This class is reserved for NTK's internal usage in common dialogs
    in NTK 1.4.x and later. The header file is "hidden" in the src/
    folder and not installed with the public header files.

  \since 1.4.0

  All common dialogs can be altered by changing the contents of some
  static class variables. This is done by accessor methods like
  n_message_title() and others defined in NTK/n_ask.H. This is for
  backwards compatibility with NTK 1.3.x and earlier.

  \note The documentation is only visible if the CMake option
    \c 'NTK_INCLUDE_DRIVER_DOCS' is enabled.
*/

#include <NTK/Ntk.H>
#include "flstring.h"
#include <NTK/n_ask.H>
#include "N_Message.h"     // intentionally "hidden" in src/...
#include "NTK/n_string_functions.h"   // n_strdup()

#include <NTK/N_Window.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Return_Button.H>
#include <NTK/N_Input.H>
#include <NTK/N_Secret_Input.H>
#include <NTK/n_draw.H>

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>

// N_Message static variables

const char *N_Message::message_title_default_;
const char *N_Message::message_title_;

const char *N_Message::message_icon_label_;

N_Box *N_Message::message_icon_;

char *N_Message::input_buffer_;
int N_Message::input_size_;

int N_Message::enable_hotspot_ = 1;
int N_Message::danger_ = 0;
int N_Message::form_x_ = 0;
int N_Message::form_y_ = 0;
int N_Message::form_position_ = 0; // 0 = not set, 1 = absolute, 2 = centered

/**
  N_Message's internal button callback.

  This callback function is used when the user pushes a button, presses the
  \c Return key, or uses a valid shortcut for one of the buttons.

  The internal return value \p retval_ is set according to the button that
  was invoked (0, 1, 2) and \p window_closed_ is set to 0 (dialog closed
  by dialog button). Then the dialog window is closed (hidden).
*/

void N_Message::button_cb_(N_Widget *w, void *d) {
  N_Window *window = w->window();
  N_Message *dialog = (N_Message *)window->user_data();
  dialog->window_closed_ = 0;
  dialog->retval_ = n_int(d); // button
  window->hide();
} // button_cb_()

/**
  N_Message's internal window callback.

  This callback function is used internally when the dialog window is closed
  by the user with the window close button or by pressing \c Escape.

  The internal return value \p retval_ is set to 0 (i.e. button 0) and
  \p window_closed_ is set to -1 (Escape) or -2 (window close button).
  Then the dialog window is closed (hidden).
*/

void N_Message::window_cb_(N_Widget *w, void *d) {
  N_Window *window = (N_Window *)w;
  N_Message *dialog = (N_Message *)window->user_data();
  if ((Ntk::event() == NTK_KEYBOARD || Ntk::event() == NTK_SHORTCUT) &&
      (Ntk::event_key() == NTK_Escape))
    dialog->window_closed_ = -1;
  else
    dialog->window_closed_ = -2;
  dialog->retval_ = 0; // either window or button 0
  window->hide();
} // window_cb_()

/**
  N_Message constructor.

  The constructor creates a default message window and sets the icon type
  to the given \p iconlabel which can be any character (or string).

  If n_message_icon_label() has been called before this label is used
  instead and reset to NULL after the message window has been created.

  Message text box (N_Box), icon (N_Box), and an input (N_Input) widgets
  are created and initialized. Three buttons are created and arranged right to
  left in the message window. The second (middle) button is an N_Return_Button.

  The message window is set to modal()
*/
N_Message::N_Message(const char *iconlabel)
  : window_(0)
  , retval_(0)
  , window_closed_(0) {

  // Make sure that the dialog does not become the child of some current group.

  N_Group *previous_group = N_Group::current();
  if (previous_group)
    N_Group::current(0);

  // create widgets

  window_ = new N_Window(400, 150, NULL);
  message_ = new N_Message_Box(60, 25, 340, 20);
  message_->align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE | NTK_ALIGN_WRAP);

  input_ = new N_Input(60, 37, 340, 23);
  input_->hide();

  heading_ = new N_Box(60, 10, 340, 20);
  heading_->align(NTK_ALIGN_LEFT | NTK_ALIGN_INSIDE | NTK_ALIGN_WRAP);
  heading_->hide();
  heading_text_ = body_text_ = 0;

  N_Box *icon_template = message_icon(); // use template for icon box

  icon_ = new N_Box(10, 10, 50, 50);
  icon_->box(icon_template->box());
  icon_->labelfont(icon_template->labelfont());
  icon_->labelsize(icon_template->labelsize());
  icon_->color(icon_template->color());
  icon_->labelcolor(icon_template->labelcolor());
  icon_->image(icon_template->image());
  icon_->align(icon_template->align());

  if (message_icon_label_) {                // n_message_icon_label() has been called
    icon_->copy_label(message_icon_label_);
    message_icon_label_ = 0;
  } else if (icon_template->label()) {      // sticky icon template label() has been set
    icon_->copy_label(icon_template->label());
  } else {                                  // default string (c'tor argument)
    icon_->label(iconlabel);
  }

  window_->end(); // don't add the buttons automatically

  // create the buttons (positions: right to left)
  // button 1 is a return button

  for (int b = 0, x = 310; b < 3; b++, x -= 100) {
    if (b == 1) {
      button_[b] = new N_Return_Button(x, 70, 90, 23);
    } else {
      button_[b] = new N_Button(x, 70, 90, 23);
    }
    button_[b]->align(NTK_ALIGN_INSIDE | NTK_ALIGN_WRAP);
    button_[b]->callback(button_cb_, n_voidptr(b));
  }

  // add the buttons left to right for tab navigation

  for (int b = 2; b >= 0; b--) {
    window_->add(button_[b]);
  }

  window_->begin();
  window_->resizable(new N_Box(60, 10, 110 - 60, 27));
  window_->end();
  window_->callback(window_cb_, this);
  window_->set_modal();

  // restore previous group
  N_Group::current(previous_group);
}

/**
  Resizes the form and widgets so that they hold everything
  that is asked of them.
*/
void N_Message::resizeform() {
  int i;
  int message_w, message_h;
  int text_height;
  int button_w[3], button_h[3];
  int x, w, h, max_w, max_h;
  const int icon_size = 50;

  n_font(message_->labelfont(), message_->labelsize());
  message_w = message_h = 0;
  n_measure(message_->label(), message_w, message_h);

  message_w += 10;
  message_h += 10;
  if (message_w < 340)
    message_w = 340;
  if (message_h < 30)
    message_h = 30;

  n_font(button_[0]->labelfont(), button_[0]->labelsize());

  memset(button_w, 0, sizeof(button_w));
  memset(button_h, 0, sizeof(button_h));

  for (max_h = 25, i = 0; i < 3; i++)
    if (button_[i]->visible()) {
      n_measure(button_[i]->label(), button_w[i], button_h[i]);

      if (i == 1)
        button_w[1] += 20; // account for return button arrow

      button_w[i] += 30;
      button_h[i] += 10;

      if (button_h[i] > max_h)
        max_h = button_h[i];
    }

  if (input_->visible())
    text_height = message_h + 25;
  else
    text_height = message_h;

  max_w = message_w + 10 + icon_size;
  w = button_w[0] + button_w[1] + button_w[2] - 10;

  if (w > max_w)
    max_w = w;

  // if the button horizontally overlap the icon, make sure that they are drawn
  // below to icon by making the text part at least as tall as the icon.
  if (w > message_w && text_height < icon_size) {
    int pad_h = icon_size-text_height;
    message_h += pad_h;
    text_height += pad_h;
  }

  message_w = max_w - 10 - icon_size;

  w = max_w + 20;
  h = max_h + 30 + text_height;

  window_->size(w, h);
  window_->size_range(w, h, w, h);

  message_->resize(20 + icon_size, 10, message_w, message_h);
  icon_->resize(10, 10, icon_size, icon_size);
  icon_->labelsize(icon_size - 10);
  input_->resize(20 + icon_size, 10 + message_h, message_w, 25);

  for (x = w, i = 0; i < 3; i++) {
    if (button_w[i]) {
      x -= button_w[i];
      button_[i]->resize(x, h - 10 - max_h, button_w[i] - 10, max_h);
    }
  }
  window_->init_sizes();
}

/*
  Icyus dialog: surface-container-high, 24px padding, the first line as a
  title and the rest as a quieter description, no icon, buttons at the end
  with the main one filled (primary, or danger after n_message_danger()).
*/
void N_Message::resizeform_icyus() {
  const int pad = N_Icyus::space(ICYUS_SPACE_6), gap = N_Icyus::space(ICYUS_SPACE_2), bh = N_Icyus::size(ICYUS_SIZE_CONTROL_MD);
  const int min_inner = 360 - 2 * pad, max_inner = 560 - 2 * pad;

  icon_->hide();
  window_->color(N_Icyus::color(ICYUS_SURFACE_CONTAINER_HIGH));

  // split "Title\nDescription"
  free(heading_text_); free(body_text_);
  heading_text_ = body_text_ = 0;
  const char *msg = message_->label() ? message_->label() : "";
  const char *nl = strchr(msg, '\n');
  if (nl && nl[1]) {
    heading_text_ = (char *)malloc(nl - msg + 1);
    memcpy(heading_text_, msg, nl - msg);
    heading_text_[nl - msg] = 0;
    body_text_ = strdup(nl + 1);
  } else {
    body_text_ = strdup(msg);
  }
  const Icyus_Type_Style &ht = N_Icyus::type(ICYUS_TYPE_TITLE_LG);
  heading_->label(heading_text_);
  heading_->labelsize(ht.size);
  heading_->labelfont(ht.weight >= 600 ? NTK_HELVETICA_BOLD : NTK_HELVETICA);
  heading_->labelcolor(N_Icyus::color(ICYUS_ON_SURFACE));
  message_->label(body_text_);
  message_->labelcolor(N_Icyus::color(heading_text_ ? ICYUS_ON_SURFACE_VARIANT : ICYUS_ON_SURFACE));

  // buttons: text + padding; the main one is wider
  int bw[3] = { 0, 0, 0 }, total = 0, shown = 0;
  for (int i = 0; i < 3; i++) {
    if (!button_[i]->visible()) continue;
    int tw = 0, th = 0;
    n_font(button_[i]->labelfont(), button_[i]->labelsize());
    n_measure(button_[i]->label(), tw, th, 0);
    bw[i] = tw + (i == 1 ? 2 * N_Icyus::space(ICYUS_SPACE_6) : 2 * N_Icyus::space(ICYUS_SPACE_4));
    if (bw[i] < (i == 1 ? 96 : 80)) bw[i] = (i == 1 ? 96 : 80);
    total += bw[i];
    shown++;
  }
  if (shown > 1) total += (shown - 1) * gap;

  // width: the text's own width, between the compact and default sizes
  int inner, th = 0, tw = 0;
  n_font(message_->labelfont(), message_->labelsize());
  n_measure(body_text_, tw, th, 0);
  inner = tw;
  if (heading_text_) {
    int hw = 0, hh = 0;
    n_font(heading_->labelfont(), heading_->labelsize());
    n_measure(heading_text_, hw, hh, 0);
    if (hw > inner) inner = hw;
  }
  if (input_->visible() && inner < 400 - 2 * pad) inner = 400 - 2 * pad;
  if (total > inner) inner = total;
  if (inner < min_inner) inner = min_inner;
  if (inner > max_inner) inner = max_inner;

  // heights, wrapped to that width
  int y = pad;
  if (heading_text_) {
    int hw = inner, hh = 0;
    n_font(heading_->labelfont(), heading_->labelsize());
    n_measure(heading_text_, hw, hh);
    heading_->resize(pad, y, inner, hh);
    heading_->show();
    y += hh + N_Icyus::space(ICYUS_SPACE_3);
  } else {
    heading_->hide();
  }
  int mw = inner, mh = 0;
  n_font(message_->labelfont(), message_->labelsize());
  n_measure(body_text_, mw, mh);
  if (mh < message_->labelsize() + 4) mh = message_->labelsize() + 4;
  message_->resize(pad, y, inner, mh);
  y += mh;
  if (input_->visible()) {
    y += N_Icyus::space(ICYUS_SPACE_4);
    input_->resize(pad, y, inner, N_Icyus::size(ICYUS_SIZE_FIELD) - 4);
    y += N_Icyus::size(ICYUS_SIZE_FIELD) - 4;
  }
  y += pad;

  // footer, right to left: the main button at the end, then the others
  int W = inner + 2 * pad, H = y + bh + pad;
  static const int order[3] = { 1, 0, 2 };
  int x = W - pad;
  for (int k = 0; k < 3; k++) {
    int i = order[k];
    if (!bw[i]) continue;
    x -= bw[i];
    button_[i]->resize(x, y, bw[i], bh);
    x -= gap;
    if (i == 1) N_Icyus::style(button_[i], danger_ ? ICYUS_STYLE_DANGER : ICYUS_STYLE_PRIMARY);
    else N_Icyus::style(button_[i], ICYUS_STYLE_SUBTLE);
  }
  // Tab goes left to right
  for (int k = 2; k >= 0; k--) {
    window_->remove(button_[order[k]]);
    window_->add(button_[order[k]]);
  }

  // size the window without stretching what was just placed
  N_Widget *r = window_->resizable();
  window_->resizable(0);
  window_->size(W, H);
  window_->resizable(r);
  window_->size_range(W, H, W, H);
  window_->init_sizes();
}

/**
  Does all N_Message window internals for messages with and w/o an input field.

  This method finalizes the layout of the message window, arranges (shows or hides)
  the buttons and the optional text input widget, sets the message window title,
  pops up the window, and waits for user input.

  The message window is positioned according to the positioning options set before
  calling the message function.

  The private variables \p retval_ and \p window_closed_ are set depending
  on the user action (pushing a button or closing the window).

  \note The above mentioned variables must be evaluated before the event
    loop is called because they might be overwritten by another dialog.
    It is safe to evaluate the variables before the message function returns.

  \param[in] fmt  printf style format used in the user function call
  \param[in] ap   argument list provided by the user function call
  \param[in] b0   text of button 0 (right: usually the "cancel" button)
  \param[in] b1   text of button 1 (middle)
  \param[in] b2   text of button 2 (left)

  \returns    return code
  \retval  0  for Escape, window close, or button 0
  \retval  1  button 1 was pushed
  \retval  2  button 2 was pushed
*/

int N_Message::innards(const char *fmt, va_list ap, const char *b0, const char *b1, const char *b2) {
  Ntk::pushed(0); // stop dragging (STR #2159)

  char buffer[1024];
  if (!strcmp(fmt, "%s")) {
    message_->label(va_arg(ap, const char *));
  } else {
    ::vsnprintf(buffer, sizeof(buffer) - 1, fmt, ap);
    message_->label(buffer);
  }

  message_->labelfont(n_message_font_);
  if (n_message_size_ == -1)
    message_->labelsize(NTK_NORMAL_SIZE);
  else
    message_->labelsize(n_message_size_);

  if (b0) {
    button_[0]->show();
    button_[0]->label(b0);
    button_[1]->position(210, 70);
  } else {
    button_[0]->hide();
    button_[1]->position(310, 70);
  }
  if (b1) {
    button_[1]->show();
    button_[1]->label(b1);
  } else
    button_[1]->hide();
  if (b2) {
    button_[2]->show();
    button_[2]->label(b2);
  } else
    button_[2]->hide();

  extern bool n_scheme_chosen;               // a dialog may be the first window
  if (!n_scheme_chosen) Ntk::scheme(NULL);
  if (N_Icyus::active()) resizeform_icyus();
  else resizeform();
  danger_ = 0;

  if (button_[1]->visible() && !input_->visible())
    button_[1]->take_focus();

  if (form_position_) {
    if (form_position_ == 2) { // centered
      form_x_ -= window_->w() / 2;
      form_y_ -= window_->h() / 2;
    }
    window_->position(form_x_, form_y_);
    form_x_ = form_y_ = form_position_ = 0;
  } else if (enable_hotspot_)
    window_->hotspot(b0 ? button_[0] : button_[1]);
  else
    window_->free_position();

  if (b0 && N_Widget::label_shortcut(b0))
    button_[0]->shortcut(0);

  // set the one-time window title, if defined and a specific title is not set
  if (!window_->label() && message_title_) {
    window_->copy_label(message_title_);
    message_title(0); // reset global message title (compat.)
  }

  // set default window title, if defined and a specific title is not set
  if (!window_->label() && message_title_default_)
    window_->copy_label(message_title_default_);

  // deactivate Ntk::grab() because it is incompatible with modal windows
  N_Window *g = Ntk::grab();
  if (g)
    Ntk::grab(0);
  N_Group *current_group = N_Group::current(); // make sure the dialog does not interfere with any active group
  N_Group::current(0);
  window_->show();
  N_Group::current(current_group);
  while (window_->shown())
    Ntk::wait();
  if (g) // regrab the previous popup menu, if there was one
    Ntk::grab(g);

  return retval_;
}

/**
  Gets the default icon container (N_Box) used in common dialogs.

  Many common dialogs like n_message(), n_alert(), n_ask(),
  n_choice(), n_input(), and n_password() display an icon.

  You can use this method to get the icon box (N_Box) and modify
  the icon's box type, font, fontsize etc.

  \since NTK 1.4.0

  \note This method replaces the deprecated method n_message_icon().
  Note that this new method correctly returns an N_Box * pointer,
  whereas n_message_icon() returns N_Widget *.

  The current icon default values are:

    - width and height: 50 (currently not changeable)
    - box(NTK_THIN_UP_BOX)
    - labelfont(NTK_TIMES_BOLD)
    - labelsize(34)
    - color(NTK_WHITE)
    - labelcolor(NTK_BLUE)

  These values may be changed in a future NTK version (although this
  is not very likely to happen).

  If you change this then the changed values are used for subsequently
  started common dialogs. This is intended to change the icon layout
  for your application at startup time. It is not recommended to change
  the default values for each message.
*/
N_Box *N_Message::message_icon() {

  if (!N_Message::message_icon_) { // not yet initialized

    N_Group *current_group = N_Group::current();
    N_Group::current(0);

    N_Box *o = N_Message::message_icon_ = new N_Box(10, 10, 50, 50);
    o->box(NTK_THIN_UP_BOX);
    o->labelfont(NTK_TIMES_BOLD);
    o->labelsize(34);
    o->color(NTK_WHITE);
    o->labelcolor(NTK_BLUE);
    N_Group::current(current_group);
  }
  return N_Message::message_icon_;
}

/**
  Does all N_Message window internals for messages with a text input field.

  \param[in] fmt      printf style format used in the user function call
  \param[in] ap       argument list provided by the user function call
  \param[in] defstr   default string given by the user
  \param[in] type     either NTK_NORMAL_INPUT or NTK_SECRET_INPUT (password)
  \param[in] maxchar  max. number of allowed characters (not bytes)
  \param[in] str      true: return type is string, false: internal buffer

  \returns    pointer to string or NULL if cancel or escape were hit

  \see innards()
*/
const char *N_Message::input_innards(const char *fmt, va_list ap, const char *defstr, uchar type, int maxchar, bool str) {
  message_->position(60, 10);
  input_->type(type);
  input_->show();
  input_->value(defstr);
  input_->take_focus();
  if (maxchar > 0)
    input_->maximum_size(maxchar);

  int r = innards(fmt, ap, n_cancel, n_ok, 0);

  if (!r)
    return 0;

  if (input_->value()) {

    int size = input_->size() + 1;

    if (!str) { // need to store the value in pre-allocated buffer

      // The allocated input buffer starts with size 0 and is allocated
      // in multiples of 128 bytes >= size. If both the size and the pointer
      // are 0 (NULL) then realloc() allocates a /new/ buffer.

      if (size > input_size_) {
        size += 127;
        size &= ~127;
        input_buffer_ = (char *)realloc(input_buffer_, size);
        input_size_ = size;
      }

      // Store the input. Note that value() can contain null bytes,
      // so we use memcpy and add a terminating null byte as well.

      memcpy(input_buffer_, input_->value(), input_->size());
      input_buffer_[input_->size()] = '\0';
      return (input_buffer_);

    } else { // string version: return value() which will be copied

      return input_->value();
    }

  } else
    return 0;
}

/** Sets the title of the dialog window used in many common dialogs.

  This window \p title will be used in the next call of one of the
  common dialogs like n_message(), n_alert(), n_ask(), n_choice(),
  n_input(), n_password().

  The \p title string is copied internally, so that you can use a
  local variable or free the string immediately after this call. It
  applies only to the \b next call of one of the common dialogs and
  will be reset to an empty title (the default for all dialogs) after
  that call.

  \param[in] title      window label, string copied internally
*/
void N_Message::message_title(const char *title) {
  if (message_title_) {
    free((void *)message_title_);
    message_title_ = 0;
  }
  if (title)
    message_title_ = n_strdup(title);
}

/** Sets the default title of the dialog window used in many common dialogs.

  This window \p title will be used in all subsequent calls of one of the
  common dialogs like n_message(), n_alert(), n_ask(), n_choice(),
  n_input(), n_password(), unless a specific title has been set
  with n_message_title(const char *title).

  The default is no title. You can override the default title for a
  single dialog with n_message_title(const char *title).

  The \p title string is copied internally, so that you can use a
  local variable or free the string immediately after this call.

  \param[in] title      default window label, string copied internally
*/
void N_Message::message_title_default(const char *title) {
  if (message_title_default_) {
    free((void *)message_title_default_);
    message_title_default_ = 0;
  }
  if (title)
    message_title_default_ = n_strdup(title);
}

void N_Message::icon_label(const char *str) {
  message_icon_label_ = str;
}

// handle ctrl-c (command-c on macOS) to copy message text

int N_Message_Box::handle(int e) {
  int mods = Ntk::event_state() & (NTK_META|NTK_CTRL|NTK_ALT);
  switch (e) {
    case NTK_KEYBOARD:
    case NTK_SHORTCUT:
      if (Ntk::event_key() == 'c' && mods == NTK_COMMAND) {
        Ntk::copy(label(), int(strlen(label())), 1);
        return 1;
      }
      break;
    default:
      break;
  }
  return N_Box::handle(e);
}

/**
  \}
  \endcond
*/
