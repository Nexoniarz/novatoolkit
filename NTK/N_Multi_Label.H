//
// Multi-label header file for NovaToolkit (NTK).
//
// Copyright 1998-2023 by Bill Spitzak and others.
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

#ifndef N_Multi_Label_H
#define N_Multi_Label_H

class N_Widget;
struct N_Menu_Item;

/** Allows a mixed text and/or graphics label to be applied to an N_Menu_Item or N_Widget.

  Most regular NTK widgets now support the ability to associate both images and text
  with a label but some special cases, notably the non-widget N_Menu_Item objects, do not.
  N_Multi_Label may be used to create menu items that have an icon and text, which would
  not normally be possible for an N_Menu_Item.
  For example, N_Multi_Label is used in the New->Code submenu in fluid, and others.

  \image html N_Multi_Label-menu-item.png "Menu items with icons using N_Multi_Label"
  \image latex N_Multi_Label-menu-item.png "Menu items with icons using N_Multi_Label" width=4cm

  Each N_Multi_Label holds two elements, \p labela and \p labelb; each may hold either a
  text label (const char*) or an image (N_Image*). When displayed, \p labela is drawn first
  and \p labelb is drawn immediately to its right.

  More complex labels can be constructed by setting labelb as another N_Multi_Label and
  thus chaining up a series of label elements.

  When assigning a label element to one of \p labela or \p labelb, they should be
  explicitly cast to (const char*) if they are not of that type already.

  \note An N_Multi_Label object and all its components (label text, images, chained
    N_Multi_Label's and their linked objects) must exist during the lifetime of the
    widget or menu item they are assigned to. It is the responsibility of the user's
    code to release these linked objects if necessary after the widget or menu is deleted.

  Example Use: N_Menu_Bar
  \code
    N_Pixmap *image = new N_Pixmap(..);     // image for menu item; any N_Image based widget
    N_Menu_Bar *menu = new N_Menu_Bar(..);  // can be any N_Menu_ oriented widget (N_Choice, N_Menu_Button..)

    // Create a menu item
    int i = menu->add("File/New", ..);
    N_Menu_Item *item = (N_Menu_Item*)&(menu->menu()[i]);

    // Create a multi label, assign it an image + text
    N_Multi_Label *ml = new N_Multi_Label;

    // Left side of label is an image
    ml->typea  = NTK_IMAGE_LABEL;
    ml->labela = (const char*)image;           // any N_Image widget: N_Pixmap, N_PNG_Image, etc..

    // Right side of label is label text
    ml->typeb  = NTK_NORMAL_LABEL;
    ml->labelb = item->label();

    // Assign the multilabel to the menu item
    // ml->label(item); // deprecated since 1.4.0; backwards compatible with 1.3.x
    item->label(ml);    // new method since 1.4.0
  \endcode

  \see N_Label and N_Labeltype and examples/howto-menu-with-images.cxx
*/
struct NTK_EXPORT N_Multi_Label {
  /** Holds the "leftmost" of the two elements in the composite label.
      Typically this would be assigned either a text string (const char*),
      a (N_Image*) or a (N_Multi_Label*). */
  const char* labela;
  /** Holds the "rightmost" of the two elements in the composite label.
      Typically this would be assigned either a text string (const char*),
      a (N_Image*) or a (N_Multi_Label*). */
  const char* labelb;
  /** Holds the "type" of labela.
    Typically this is set to NTK_NORMAL_LABEL for a text label,
    NTK_IMAGE_LABEL for an image (based on N_image) or NTK_MULTI_LABEL
    if "chaining" multiple N_Multi_Label elements together. */
  uchar typea;
  /** Holds the "type" of labelb.
    Typically this is set to NTK_NORMAL_LABEL for a text label,
    NTK_IMAGE_LABEL for an image (based on N_image) or NTK_MULTI_LABEL
    if "chaining" multiple N_Multi_Label elements together. */
  uchar typeb;

  // This method is used to associate a N_Multi_Label with a N_Widget.
  void label(N_Widget*);

  // This method is used to associate a N_Multi_Label with a N_Menu_Item.
  void label(N_Menu_Item*);
};

#endif
