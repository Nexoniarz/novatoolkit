//
// Windows keyboard state routines for NovaToolkit (NTK).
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

// Note: this file contains platform specific code and will therefore
// not be processed by doxygen (see Doxyfile.in).

// Return the current state of a key.  Keys are named by ntk symbols,
// which are actually X keysyms.  So this has to translate to Windows
// VK_x symbols.

#include "drivers/WinAPI/N_WinAPI_Screen_Driver.H"
#include <NTK/platform.H>

// Convert an NTK (X) keysym to a Windows VK symbol:
// See also the inverse converter in N_win32.cxx
// This table is in numeric order by NTK symbol order for binary search:

static const struct {unsigned short vk, ntk;} vktab[] = {
  {VK_SPACE,    ' '},
  {'1',         '!'},
  {0xde,        '\"'},
  {'3',         '#'},
  {'4',         '$'},
  {'5',         '%'},
  {'7',         '&'},
  {0xde,        '\''},
  {'9',         '('},
  {'0',         ')'},
  {'8',         '*'},
  {0xbb,        '+'},
  {0xbc,        ','},
  {0xbd,        '-'},
  {0xbe,        '.'},
  {0xbf,        '/'},
  {0xba,        ':'},
  {0xba,        ';'},
  {0xbc,        '<'},
  {0xbb,        '='},
  {0xbe,        '>'},
  {0xbf,        '?'},
  {'2',         '@'},
  {0xdb,        '['},
  {0xdc,        '\\'},
  {0xdd,        ']'},
  {'6',         '^'},
  {0xbd,        '_'},
  {0xc0,        '`'},
  {0xdb,        '{'},
  {0xdc,        '|'},
  {0xdd,        '}'},
  {0xc0,        '~'},
  {VK_BACK,     NTK_BackSpace},
  {VK_TAB,      NTK_Tab},
  {VK_CLEAR,    0xff0b/*XK_Clear*/},
  {0xe2 /*VK_OEM_102*/, NTK_Iso_Key},
  {VK_RETURN,   NTK_Enter},
  {VK_PAUSE,    NTK_Pause},
  {VK_SCROLL,   NTK_Scroll_Lock},
  {VK_ESCAPE,   NTK_Escape},
  {VK_HOME,     NTK_Home},
  {VK_LEFT,     NTK_Left},
  {VK_UP,       NTK_Up},
  {VK_RIGHT,    NTK_Right},
  {VK_DOWN,     NTK_Down},
  {VK_PRIOR,    NTK_Page_Up},
  {VK_NEXT,     NTK_Page_Down},
  {VK_END,      NTK_End},
  {VK_SNAPSHOT, NTK_Print},
  {VK_INSERT,   NTK_Insert},
  {VK_APPS,     NTK_Menu},
  {VK_NUMLOCK,  NTK_Num_Lock},
//{VK_???,      NTK_KP_Enter},
  {VK_MULTIPLY, NTK_KP+'*'},
  {VK_ADD,      NTK_KP+'+'},
  {VK_SUBTRACT, NTK_KP+'-'},
  {VK_DECIMAL,  NTK_KP+'.'},
  {VK_DIVIDE,   NTK_KP+'/'},
  {VK_LSHIFT,   NTK_Shift_L},
  {VK_RSHIFT,   NTK_Shift_R},
  {VK_LCONTROL, NTK_Control_L},
  {VK_RCONTROL, NTK_Control_R},
  {VK_CAPITAL,  NTK_Caps_Lock},
  {VK_LWIN,     NTK_Meta_L},
  {VK_RWIN,     NTK_Meta_R},
  {VK_LMENU,    NTK_Alt_L},
  {VK_RMENU,    NTK_Alt_R},
  {VK_DELETE,   NTK_Delete}
};

static int ntk2ms(int ntk) {
  if (ntk >= '0' && ntk <= '9') return ntk;
  if (ntk >= 'A' && ntk <= 'Z') return ntk;
  if (ntk >= 'a' && ntk <= 'z') return ntk-('a'-'A');
  if (ntk > NTK_F && ntk <= NTK_F+16) return ntk-(NTK_F-(VK_F1-1));
  if (ntk >= NTK_KP+'0' && ntk<=NTK_KP+'9') return ntk-(NTK_KP+'0'-VK_NUMPAD0);
  int a = 0;
  int b = sizeof(vktab)/sizeof(*vktab);
  while (a < b) {
    int c = (a+b)/2;
    if (vktab[c].ntk == ntk) return vktab[c].vk;
    if (vktab[c].ntk < ntk) a = c+1; else b = c;
  }
  return 0;
}

int N_WinAPI_Screen_Driver::event_key(int k) {
  return GetKeyState(ntk2ms(k))&~1;
}

int N_WinAPI_Screen_Driver::get_key(int k) {
  uchar foo[256];
  GetKeyboardState(foo);
  return foo[ntk2ms(k)]&~1;
}
