//

//////////////////////
// N_Tree_Prefs.cxx
//////////////////////
//
// N_Tree -- This file is part of the N_Tree widget for NTK
// Copyright (C) 2009-2010 by Greg Ercolano.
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

#include <config.h>

#include "N_System_Driver.H"
#include <NTK/Ntk.H>
#include <NTK/N_Image.H>
#include <NTK/N_Tree_Prefs.H>
#include <NTK/n_draw.H>
#include <NTK/N_Relief.H>

/**
 \cond DriverDev
 \addtogroup DriverDeveloper
 \{
 */

// Draw non-OS specific N_Tree open/close icons
//    ┌───┐   ┌───┐
//    │ + │   │ - │
//    └───┘   └───┘
void N_System_Driver::tree_draw_expando_button(int x, int y, bool state, bool active) {
  if (N_Relief::active()) {
    // ReliefUI: a chevron, pointing right when closed and down when open
    N_Color c = N_Relief::color(RELIEF_TEXT_SECONDARY);
    n_color(active ? c : n_inactive(c));
    n_line_style(NTK_SOLID | NTK_CAP_ROUND | NTK_JOIN_ROUND, 2);
    if (state) { n_line(x + 4, y + 2, x + 7, y + 5); n_line(x + 7, y + 5, x + 4, y + 8); }
    else       { n_line(x + 2, y + 4, x + 5, y + 7); n_line(x + 5, y + 7, x + 8, y + 4); }
    n_line_style(0);
    return;
  }
  n_rectf(x, y, 11, 11, active ? NTK_BACKGROUND2_COLOR : n_inactive(NTK_BACKGROUND2_COLOR)); // fill
  n_rect(x, y, 11, 11, NTK_INACTIVE_COLOR);             // outline
  n_color(active ? NTK_FOREGROUND_COLOR : NTK_INACTIVE_COLOR);
  n_line(x + 3, y + 5, x + 7, y + 5);                  // horiz line
  if (state) n_line(x + 5, y + 3, x + 5, y + 7);       // vert line
}

int N_System_Driver::tree_connector_style() {
  return NTK_TREE_CONNECTOR_DOTTED;
}

/**
 \}
 \endcond
 */


/// Sets the default icon to be used as the 'open' icon
/// when items are add()ed to the tree.
/// This overrides the built in default '[+]' icon.
///
/// \param[in] val -- The new image, or zero to use the default [+] icon.
///
void N_Tree_Prefs::openicon(N_Image *val) {
  _openimage = val ? val : 0;
  // Update deactivated version of icon..
  if ( _opendeimage ) delete _opendeimage;
  if ( _openimage ) {
    _opendeimage = _openimage->copy();
    _opendeimage->inactive();
  } else {
    _opendeimage = 0;
  }
}

/// Sets the icon to be used as the 'close' icon.
/// This overrides the built in default '[-]' icon.
///
/// \param[in] val -- The new image, or zero to use the default [-] icon.
///
void N_Tree_Prefs::closeicon(N_Image *val) {
  _closeimage = val ? val : 0;
  // Update deactivated version of icon..
  if ( _closedeimage ) delete _closedeimage;
  if ( _closeimage ) {
    _closedeimage = _closeimage->copy();
    _closedeimage->inactive();
  } else {
    _closedeimage = 0;
  }
}

/// N_Tree_Prefs constructor
N_Tree_Prefs::N_Tree_Prefs() {
  _labelfont              = NTK_HELVETICA;
  _labelsize              = NTK_NORMAL_SIZE;
  _marginleft             = 6;
  _margintop              = 3;
  _marginbottom           = 20;
  _openchild_marginbottom = 0;
  _usericonmarginleft     = 3;
  _labelmarginleft        = 3;
  _widgetmarginleft       = 3;
  _linespacing            = 0;
  _labelfgcolor           = NTK_FOREGROUND_COLOR;
  _labelbgcolor           = 0xffffffff;         // we use this as 'transparent'
  _connectorcolor         = NTK_INACTIVE_COLOR;
  _connectorstyle         = (N_Tree_Connector)Ntk::system_driver()->tree_connector_style();
  _openimage              = 0;
  _closeimage             = 0;
  _userimage              = 0;
  _opendeimage            = 0;
  _closedeimage           = 0;
  _userdeimage            = 0;
  _showcollapse           = 1;
  _showroot               = 1;
  _connectorwidth         = 17;
  _sortorder              = NTK_TREE_SORT_NONE;
  _selectbox              = NTK_THIN_UP_BOX;
  _selectmode             = NTK_TREE_SELECT_SINGLE;
  _itemreselectmode       = NTK_TREE_SELECTABLE_ONCE;
  _itemdrawmode           = NTK_TREE_ITEM_DRAW_DEFAULT;
  _itemdrawcallback       = 0;
  _itemdrawuserdata       = 0;
}

/// N_Tree_Prefs destructor
N_Tree_Prefs::~N_Tree_Prefs() {
  if ( _opendeimage )  delete _opendeimage;
  if ( _closedeimage ) delete _closedeimage;
  if ( _userdeimage )  delete _userdeimage;
}
