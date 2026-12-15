//
// Demonstrate deriving a class with draggable children.
//
// Copyright 2017 by Bill Spitzak and others.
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

// K Dmitrij <kdiman@...> wrote on Wed, 26 Jul 2017 19:54:12 +0000 in
// fltk.general, thread "[fltk.general] Draggable Group for examples NTK":
//
// "Here is class for drag widgets and/or their children inside its parent
//  widget. You can include it into examples of NTK (and to adapt/modify
//  if needs)".
//
// Thanks to Dmitrij for this contribution.

// Use `ntk-config --compile draggable-group.cxx' to build this example.


#include <NTK/Ntk.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Box.H>
#include <NTK/N_Button.H>

#include <stdio.h>

/** \class DraggableGroup
    \brief Class with draggable children, derived from N_Group.

  Use this class if you want the user to be able to drag the children
  of a group inside the borders of the group. DraggableGroup widgets
  can be nested, but only direct children of the DraggableGroup widget
  can be dragged.

  Design decisions:
    - Widgets can be dragged with the right mouse button.
      This was chosen to avoid conflicts with other mouse button
      events such as clicking a button.
    - The dragged widget is raised to the top within its group for better
      visual feedback while dragging by making it the last child of the group.
    - The order of widgets is restored when the mouse button is released.
      This can result in hiding the widget behind another widget, but this
      was chosen to keep the order given by the programmer. If this
      is not desired it can be changed easily.
*/
class DraggableGroup : public N_Group {

protected:
  int xoff, yoff;         // start offsets while dragging
  int drag_index;         // index of dragged child
  N_Widget *drag_widget; // dragged child widget

public:
  DraggableGroup(int X, int Y, int W, int H, const char *L = 0)
    : N_Group(X, Y, W, H, L)
    , xoff(0)
    , yoff(0)
    , drag_index(0)
    , drag_widget(0) {
    box(NTK_UP_BOX);
  }

  /** Raise the dragged widget to the top (last child) of its group.

    This ensures that the widget is always visible while it is dragged.
    The original index is saved in 'drag_index' and restored when the
    mouse button is released.

    \internal
    Since we allow only direct children of the DraggableGroup widget
    to be dragged the argument 'q' is always a child of 'this'.
    Note: add(q) first removes the widget from its parent group ('this')
    and then adds it again as its last child.
    This is the same as insert(*q, children()).
  */
  void top_level(N_Widget *q) {
    drag_index = find(q); // save the widget's current index
    add(q);               // raise to top (make it the last child)
  }

  /** Handle NTK_PUSH, NTK_DRAG, and NTK_RELEASE events.

    All other events are handled in N_Group::handle().
    Dragged widgets are limited inside the borders of their parent group.
  */
  int handle(int e) NTK_OVERRIDE {

    switch (e) {

      case NTK_PUSH: {
        if (Ntk::event_button() == NTK_RIGHT_MOUSE) {
          if (Ntk::belowmouse()->parent() == this) {
            drag_widget = Ntk::belowmouse();

            // save pointer offsets relative to drag_widget's x/y position
            xoff = Ntk::event_x() - drag_widget->x();
            yoff = Ntk::event_y() - drag_widget->y();

            top_level(drag_widget); // raise to top for visible feedback
            redraw();
            return 1;
          }
        }
        break;
      }

      case NTK_DRAG: {
        if (!drag_widget)
          break;

        int nX = Ntk::event_x() - xoff; // new x coordinate
        int nY = Ntk::event_y() - yoff; // new y coordinate

        int bbx = Ntk::box_dx(box()); // left and right border width
        int bby = Ntk::box_dy(box()); // top and bottom border width

        // keep the widget inside its parent's borders

        if (nX < x() + bbx) {
          nX = x() + bbx;
        } else if (nX + drag_widget->w() > x() + w() - bbx) {
          nX = x() + w() - drag_widget->w() - bbx;
        }

        if (nY < y() + bby) {
          nY = y() + bby;
        } else if (nY + drag_widget->h() > y() + h() - bby) {
          nY = y() + h() - drag_widget->h() - bby;
        }

        drag_widget->position(nX, nY); // set the new position
        redraw();
        return 1;
      }

      case NTK_RELEASE: {
        if (drag_widget && Ntk::event_button() == NTK_RIGHT_MOUSE) {

          // Optional: restore the original widget order in the group.
          // Remove the next statement (or comment it out) if not desired.
          insert(*drag_widget, drag_index);

          init_sizes(); // save widget positions for later resizing
          drag_widget = 0;
          redraw();
          if (parent())
            parent()->redraw();
          return 1;
        }
        break;
      }

      default:
        break;
    } // switch(e)

    return N_Group::handle(e);
  }
};

// clear status message box after timeout
void clear_status(void *v) {
  N_Box *status = (N_Box *)v;
  status->label("");
  status->redraw();
}

// button callback: display status message for two seconds
void button_cb(N_Widget *w, void *v) {
  static char buf[128];
  sprintf(buf, "button_cb: '%s'.\n", w->label());
  N_Box *status = (N_Box *)v;
  status->label(buf);
  status->redraw();
  Ntk::remove_timeout(clear_status); // remove any pending timeout
  Ntk::add_timeout(2.0, clear_status, v);
}

// tooltips:

const char *tt_drag =   "Drag this DraggableGroup and/or its child groups and squares. "
                        "Use the right mouse button (MB3) to drag objects.";
const char *tt_group =  "You can drag this N_Group, but not its children (squares).";
const char *tt_button = "You can drag this button with the right mouse button "
                        "and you can click it with the left mouse button.";

// main program:

int main() {

  N_Double_Window win(500, 500, "Drag children within their parent group");

  DraggableGroup area(0, 0, 500, 400, "Use the right mouse button (MB3)\nto drag objects");
  area.align(NTK_ALIGN_INSIDE);
  area.tooltip(tt_drag);

  // draggable group inside draggable area
  DraggableGroup dobj(5, 5, 140, 140, "DraggableGroup");
  dobj.align(NTK_ALIGN_INSIDE);
  N_Box b1(25, 25, 20, 20);
  b1.color(NTK_RED);
  b1.box(NTK_FLAT_BOX);
  N_Box b2(105, 105, 20, 20);
  b2.color(NTK_GREEN);
  b2.box(NTK_FLAT_BOX);
  dobj.end();
  dobj.tooltip(tt_drag);

  // regular group inside draggable area
  N_Group dobj2(5, 280, 110, 110, "N_Group");
  dobj2.box(NTK_DOWN_BOX);
  dobj2.align(NTK_ALIGN_INSIDE);
  N_Box b3(15, 290, 20, 20);
  b3.color(NTK_BLUE);
  b3.box(NTK_FLAT_BOX);
  N_Box b4(85, 360, 20, 20);
  b4.color(NTK_YELLOW);
  b4.box(NTK_FLAT_BOX);
  dobj2.end();
  dobj2.tooltip(tt_group);

  // draggable group inside draggable area
  DraggableGroup dobj3(245, 5, 150, 150, "DraggableGroup");
  dobj3.align(NTK_ALIGN_INSIDE);
  dobj3.tooltip(tt_drag);

  // nested draggable group
  DraggableGroup dobj4(250, 10, 50, 50);
  N_Box b5(255, 15, 15, 15);
  b5.color(NTK_BLACK);
  b5.box(NTK_FLAT_BOX);
  N_Box b6(275, 30, 15, 15);
  b6.color(NTK_WHITE);
  b6.box(NTK_FLAT_BOX);
  dobj4.end();
  dobj4.tooltip(tt_drag);

  dobj3.end();

  N_Button button1(200, 350, 180, 40, "N_Button inside DraggableGroup");
  button1.align(NTK_ALIGN_INSIDE | NTK_ALIGN_WRAP);
  button1.tooltip(tt_button);

  area.end();

  N_Button button2(200, 410, 180, 40, "N_Button outside DraggableGroup");
  button2.align(NTK_ALIGN_INSIDE | NTK_ALIGN_WRAP);
  button2.tooltip("This is a normal button and can't be dragged.");

  N_Box *status = new N_Box(0, 460, win.w(), 40, "Messages ...");
  status->box(NTK_DOWN_BOX);

  button1.callback(button_cb, status);
  button2.callback(button_cb, status);

  win.end();
  win.resizable(win);
  win.show();

  return Ntk::run();
}
