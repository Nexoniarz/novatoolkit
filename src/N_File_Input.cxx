//
// File_Input header file for NovaToolkit (NTK).
//
// Copyright 1998-2010 by Bill Spitzak and others.
// Original version Copyright 1998 by Curtis Edwards.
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

#include <NTK/Ntk.H>
#include "N_System_Driver.H"
#include <NTK/N_File_Input.H>
#include <NTK/N_Group.H>
#include <NTK/N_Icyus.H>
#include <NTK/N_Window.H>
#include <NTK/n_draw.H>
#include <NTK/filename.H>
#include <stdio.h>
#include "flstring.h"


//
// Height of directory buttons...
//

#define DIR_HEIGHT      10


//
// Redraw bit for directory bar...
//

#define NTK_DAMAGE_BAR   0x10


/**
  Creates a new N_File_Input widget using the given position,
  size, and label string. The default boxtype is NTK_DOWN_BOX.
  \param[in] X, Y, W, H position and size of the widget
  \param[in] L widget label, default is no label
*/
N_File_Input::N_File_Input(int X, int Y, int W, int H, const char *L)
  : N_Input(X, Y, W, H, L) {
  buttons_[0] = 0;
  ok_entry_   = 1;
  pressed_    = -1;

  down_box(NTK_UP_BOX);
}

/**
  Draw directory buttons.
*/
void N_File_Input::draw_buttons() {
  int   i,                                      // Looping var
        X;                                      // Current X position


  if (damage() & (NTK_DAMAGE_BAR | NTK_DAMAGE_ALL)) {
    update_buttons();
  }

  if (N_Icyus::active()) {                       // a thin line for each folder, ours while pressed
    n_rectf(x(), y(), w(), DIR_HEIGHT, parent() ? parent()->color() : color());
    n_push_clip(x(), y(), w(), DIR_HEIGHT);
    for (X = x() - xscroll(), i = 0; buttons_[i]; X += buttons_[i++])
      n_rectf(X + (i ? 2 : 8), y() + 3, buttons_[i] - (i ? 4 : 10), 3,
              N_Icyus::color(pressed_ == i ? ICYUS_PRIMARY : ICYUS_OUTLINE_VARIANT));
    n_pop_clip();
    return;
  }

  for (X = 0, i = 0; buttons_[i]; i ++)
  {
    if ((X + buttons_[i]) > xscroll()) {
      if (X < xscroll()) {
        draw_box(pressed_ == i ? n_down(down_box()) : down_box(),
                 x(), y(), X + buttons_[i] - xscroll(), DIR_HEIGHT, NTK_GRAY);
      } else if ((X + buttons_[i] - xscroll()) > w()) {
        draw_box(pressed_ == i ? n_down(down_box()) : down_box(),
                 x() + X - xscroll(), y(), w() - X + xscroll(), DIR_HEIGHT,
                 NTK_GRAY);
      } else {
        draw_box(pressed_ == i ? n_down(down_box()) : down_box(),
                 x() + X - xscroll(), y(), buttons_[i], DIR_HEIGHT, NTK_GRAY);
      }
    }

    X += buttons_[i];
  }

  if (X < w()) {
    draw_box(pressed_ == i ? n_down(down_box()) : down_box(),
             x() + X - xscroll(), y(), w() - X + xscroll(), DIR_HEIGHT, NTK_GRAY);
  }
}

/**
  Update the sizes of the directory buttons.
*/
void N_File_Input::update_buttons() {
  int           i;                              // Looping var
  const char    *start,                         // Start of path component
                *end;                           // End of path component


//  puts("update_buttons()");

  // Set the current font & size...
  n_font(textfont(), textsize());

  // Loop through the value string, setting widths...
  for (i = 0, start = value();
       start && i < (int)(sizeof(buttons_) / sizeof(buttons_[0]) - 1);
       start = end, i ++) {
//    printf("    start = \"%s\"\n", start);
    if ((end = Ntk::system_driver()->next_dir_sep(start)) == NULL)
      break;

    end ++;

    buttons_[i] = (short)n_width(start, (int) (end - start));
    if (!i) buttons_[i] += Ntk::box_dx(box()) + 6;
  }

//  printf("    found %d components/buttons...\n", i);

  buttons_[i] = 0;
}


/**
  Sets the value of the widget given a new string value and its length.
  Returns non 0 on success.
  \param[in] str new string value
  \param[in] len lengh of value
*/
int                                             // O - TRUE on success
N_File_Input::value(const char *str,           // I - New string value
                     int        len) {          // I - Length of value
  damage(NTK_DAMAGE_BAR);
  return N_Input::value(str,len);
}


/**
  Sets the value of the widget given a new string value.
  Returns non 0 on success.
  \param[in] str new string value
*/
int                                             // O - TRUE on success
N_File_Input::value(const char *str) {         // I - New string value
  damage(NTK_DAMAGE_BAR);
  return N_Input::value(str);
}


/**
  Draws the file input widget
*/
void N_File_Input::draw() {
  N_Boxtype b = box();
  if (damage() & (NTK_DAMAGE_BAR | NTK_DAMAGE_ALL)) draw_buttons();
  // this flag keeps N_Input_::drawtext from drawing a bogus box!
  char must_trick_fl_input_ =
    Ntk::focus()!=this && !size() && !(damage()&NTK_DAMAGE_ALL);
  if ((damage() & NTK_DAMAGE_ALL) || must_trick_fl_input_)
    draw_box(b,x(),y()+DIR_HEIGHT,w(),h()-DIR_HEIGHT,color());
  if (!must_trick_fl_input_)
    N_Input_::drawtext(x()+Ntk::box_dx(b)+3, y()+Ntk::box_dy(b)+DIR_HEIGHT,
                        w()-Ntk::box_dw(b)-6, h()-Ntk::box_dh(b)-DIR_HEIGHT);
}



/**
  Handle events in the widget.
  Return non zero if event is handled.
  \param[in] event
*/
int                                             // O - TRUE if we handled event
N_File_Input::handle(int event)                // I - Event
{
//  printf("handle(event = %d)\n", event);
  static char inButtonBar = 0;

  switch (event) {
    case NTK_MOVE :
    case NTK_ENTER :
      if (active_r()) {
        if (Ntk::event_y() < (y() + DIR_HEIGHT))
          window()->cursor(NTK_CURSOR_DEFAULT);
        else
          window()->cursor(NTK_CURSOR_INSERT);
      }

      return 1;

    case NTK_PUSH :
      inButtonBar = (Ntk::event_y() < (y() + DIR_HEIGHT));
    case NTK_RELEASE :
    case NTK_DRAG :
      if (inButtonBar)
        return handle_button(event);
      else
        return N_Input::handle(event);

    default :
      { N_Widget_Tracker wp(this);
        if (N_Input::handle(event)) {
          if (wp.exists())
            damage(NTK_DAMAGE_BAR);
          return 1;
        }
      }
      return 0;
  }
}



/**
  Handles button events in the widget.
  Return non zero if event is handled.
  \param[in] event
*/
int                                             // O - TRUE if we handled event
N_File_Input::handle_button(int event)         // I - Event
{
  int           i,                              // Looping var
                X;                              // Current X position
  char          *start,                         // Start of path component
                *end;                           // End of path component
  char          newvalue[NTK_PATH_MAX];          // New value


  // Figure out which button is being pressed...
  for (X = 0, i = 0; buttons_[i]; i ++)
  {
    X += buttons_[i];

    if (X > xscroll() && Ntk::event_x() < (x() + X - xscroll())) break;
  }

//  printf("handle_button(event = %d), button = %d\n", event, i);

  // Redraw the directory bar...
  if (event == NTK_RELEASE) pressed_ = -1;
  else pressed_ = (short)i;

  window()->make_current();
  draw_buttons();

  // Return immediately if the user is clicking on the last button or
  // has not released the mouse button...
  if (!buttons_[i] || event != NTK_RELEASE) return 1;

  // Figure out where to truncate the path...
  strlcpy(newvalue, value(), sizeof(newvalue));

  for (start = newvalue, end = start; start && i >= 0; start = end, i --) {
//    printf("    start = \"%s\"\n", start);
    if ((end = (char*)Ntk::system_driver()->next_dir_sep(start)) == NULL)
      break;

    end ++;
  }

  if (i < 0) {
    // Found the end; truncate the value and update the buttons...
    *start = '\0';
    value(newvalue, (int) (start - newvalue) );

    // Then do the callbacks, if necessary...
    set_changed();
    if (when() & (NTK_WHEN_CHANGED|NTK_WHEN_RELEASE) ) do_callback(NTK_REASON_CHANGED);
  }

  return 1;
}
