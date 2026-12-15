//
// Fluid Image management for NovaToolkit (NTK).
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

#include "pixmaps.h"

#include "N_Type.h"

#include <NTK/N_Pixmap.H>

#include "pixmaps/bind.xpm"
#include "pixmaps/lock.xpm"
#include "pixmaps/protected.xpm"
#include "pixmaps/invisible.xpm"
#include "pixmaps/compressed.xpm"

#include "pixmaps/flWindow.xpm"
#include "pixmaps/flButton.xpm"
#include "pixmaps/flCheckButton.xpm"
#include "pixmaps/flRoundButton.xpm"
#include "pixmaps/flBox.xpm"
#include "pixmaps/flGroup.xpm"
#include "pixmaps/flFunction.xpm"
#include "pixmaps/flCode.xpm"
#include "pixmaps/flCodeBlock.xpm"
#include "pixmaps/flComment.xpm"
#include "pixmaps/flData.xpm"
#include "pixmaps/flDeclaration.xpm"
#include "pixmaps/flDeclarationBlock.xpm"
#include "pixmaps/flClass.xpm"
#include "pixmaps/flTabs.xpm"
#include "pixmaps/flInput.xpm"
#include "pixmaps/flChoice.xpm"
#include "pixmaps/flMenuitem.xpm"
#include "pixmaps/flMenubar.xpm"
#include "pixmaps/flSubmenu.xpm"
#include "pixmaps/flScroll.xpm"
#include "pixmaps/flTile.xpm"
#include "pixmaps/flWizard.xpm"
#include "pixmaps/flPack.xpm"
#include "pixmaps/flReturnButton.xpm"
#include "pixmaps/flLightButton.xpm"
#include "pixmaps/flRepeatButton.xpm"
#include "pixmaps/flMenuButton.xpm"
#include "pixmaps/flOutput.xpm"
#include "pixmaps/flTextDisplay.xpm"
#include "pixmaps/flTextEdit.xpm"
#include "pixmaps/flFileInput.xpm"
#include "pixmaps/flBrowser.xpm"
#include "pixmaps/flCheckBrowser.xpm"
#include "pixmaps/flFileBrowser.xpm"
#include "pixmaps/flClock.xpm"
#include "pixmaps/flHelp.xpm"
#include "pixmaps/flProgress.xpm"
#include "pixmaps/flSlider.xpm"
#include "pixmaps/flScrollBar.xpm"
#include "pixmaps/flValueSlider.xpm"
#include "pixmaps/flAdjuster.xpm"
#include "pixmaps/flCounter.xpm"
#include "pixmaps/flDial.xpm"
#include "pixmaps/flRoller.xpm"
#include "pixmaps/flValueInput.xpm"
#include "pixmaps/flValueOutput.xpm"
#include "pixmaps/flSpinner.xpm"
#include "pixmaps/flWidgetClass.xpm"
#include "pixmaps/flTree.xpm"
#include "pixmaps/flTable.xpm"
#include "pixmaps/flSimpleTerminal.xpm"
#include "pixmaps/flInputChoice.xpm"
#include "pixmaps/flCheckMenuitem.xpm"
#include "pixmaps/flRadioMenuitem.xpm"
#include "pixmaps/flFlex.xpm"
#include "pixmaps/flGrid.xpm"

N_Pixmap *bind_pixmap;
N_Pixmap *lock_pixmap;
N_Pixmap *protected_pixmap;
N_Pixmap *invisible_pixmap;
N_Pixmap *compressed_pixmap;

N_Pixmap *pixmap[ID_Max_] = { NULL };

/**
 Draw a zoom cross pointing in all four diagonal directions
 */
void fd_zoom(N_Color c) {
  const double al = 0.45, sl = 0.3;

  n_color(c);

  n_begin_line();
  n_vertex(-1.0, -al);
  n_vertex(-1.0, -1.0);
  n_vertex(-al, -1.0);
  n_end_line();
  n_begin_line();
  n_vertex(-1.0, -1.0);
  n_vertex(-sl, -sl);
  n_end_line();

  n_begin_line();
  n_vertex(1.0, -al);
  n_vertex(1.0, -1.0);
  n_vertex(al, -1.0);
  n_end_line();
  n_begin_line();
  n_vertex(1.0, -1.0);
  n_vertex(sl, -sl);
  n_end_line();

  n_begin_line();
  n_vertex(-1.0, al);
  n_vertex(-1.0, 1.0);
  n_vertex(-al, 1.0);
  n_end_line();
  n_begin_line();
  n_vertex(-1.0, 1.0);
  n_vertex(-sl, sl);
  n_end_line();

  n_begin_line();
  n_vertex(1.0, al);
  n_vertex(1.0, 1.0);
  n_vertex(al, 1.0);
  n_end_line();
  n_begin_line();
  n_vertex(1.0, 1.0);
  n_vertex(sl, sl);
  n_end_line();
}


void loadPixmaps()
{
  N_Pixmap *tmp;

  bind_pixmap = new N_Pixmap(bind_xpm); bind_pixmap->scale(16, 16);
  lock_pixmap = new N_Pixmap(lock_xpm); lock_pixmap->scale(16, 16);
  protected_pixmap = new N_Pixmap(protected_xpm); protected_pixmap->scale(16, 16);
  invisible_pixmap = new N_Pixmap(invisible_xpm); invisible_pixmap->scale(16, 16);
  compressed_pixmap = new N_Pixmap(compressed_xpm); compressed_pixmap->scale(16, 16);

  pixmap[ID_Window] = tmp = new N_Pixmap(flWindow_xpm); tmp->scale(16, 16);
  pixmap[ID_Button] = tmp = new N_Pixmap(flButton_xpm); tmp->scale(16, 16);
  pixmap[ID_Check_Button] = tmp = new N_Pixmap(flCheckButton_xpm); tmp->scale(16, 16);
  pixmap[ID_Round_Button] = tmp = new N_Pixmap(flRoundButton_xpm); tmp->scale(16, 16);

  pixmap[ID_Box] = tmp = new N_Pixmap(flBox_xpm); tmp->scale(16, 16);
  pixmap[ID_Group] = tmp = new N_Pixmap(flGroup_xpm); tmp->scale(16, 16);
  pixmap[ID_Function] = tmp = new N_Pixmap(flFunction_xpm); tmp->scale(16, 16);
  pixmap[ID_Code] = tmp = new N_Pixmap(flCode_xpm); tmp->scale(16, 16);
  pixmap[ID_CodeBlock] = tmp = new N_Pixmap(flCodeBlock_xpm); tmp->scale(16, 16);
  pixmap[ID_Decl] = tmp = new N_Pixmap(flDeclaration_xpm); tmp->scale(16, 16);

  pixmap[ID_DeclBlock] = tmp = new N_Pixmap(flDeclarationBlock_xpm); tmp->scale(16, 16);
  pixmap[ID_Class] = tmp = new N_Pixmap(flClass_xpm); tmp->scale(16, 16);
  pixmap[ID_Tabs] = tmp = new N_Pixmap(flTabs_xpm); tmp->scale(16, 16);
  pixmap[ID_Input] = tmp = new N_Pixmap(flInput_xpm); tmp->scale(16, 16);
  pixmap[ID_Choice] = tmp = new N_Pixmap(flChoice_xpm); tmp->scale(16, 16);

  pixmap[ID_Menu_Item] = tmp = new N_Pixmap(flMenuitem_xpm); tmp->scale(16, 16);
  pixmap[ID_Menu_Bar] = tmp = new N_Pixmap(flMenubar_xpm); tmp->scale(16, 16);
  pixmap[ID_Submenu] = tmp = new N_Pixmap(flSubmenu_xpm); tmp->scale(16, 16);
  pixmap[ID_Scroll] = tmp = new N_Pixmap(flScroll_xpm); tmp->scale(16, 16);
  pixmap[ID_Tile] = tmp = new N_Pixmap(flTile_xpm); tmp->scale(16, 16);
  pixmap[ID_Wizard] = tmp = new N_Pixmap(flWizard_xpm); tmp->scale(16, 16);

  pixmap[ID_Pack] = tmp = new N_Pixmap(flPack_xpm); tmp->scale(16, 16);
  pixmap[ID_Return_Button] = tmp = new N_Pixmap(flReturnButton_xpm); tmp->scale(16, 16);
  pixmap[ID_Light_Button] = tmp = new N_Pixmap(flLightButton_xpm); tmp->scale(16, 16);
  pixmap[ID_Repeat_Button] = tmp = new N_Pixmap(flRepeatButton_xpm); tmp->scale(16, 16);
  pixmap[ID_Menu_Button] = tmp = new N_Pixmap(flMenuButton_xpm); tmp->scale(16, 16);

  pixmap[ID_Output] = tmp = new N_Pixmap(flOutput_xpm); tmp->scale(16, 16);
  pixmap[ID_Text_Display] = tmp = new N_Pixmap(flTextDisplay_xpm); tmp->scale(16, 16);
  pixmap[ID_Text_Editor] = tmp = new N_Pixmap(flTextEdit_xpm); tmp->scale(16, 16);
  pixmap[ID_File_Input] = tmp = new N_Pixmap(flFileInput_xpm); tmp->scale(16, 16);
  pixmap[ID_Browser] = tmp = new N_Pixmap(flBrowser_xpm); tmp->scale(16, 16);

  pixmap[ID_Check_Browser] = tmp = new N_Pixmap(flCheckBrowser_xpm); tmp->scale(16, 16);
  pixmap[ID_File_Browser] = tmp = new N_Pixmap(flFileBrowser_xpm); tmp->scale(16, 16);
  pixmap[ID_Clock] = tmp = new N_Pixmap(flClock_xpm); tmp->scale(16, 16);
  pixmap[ID_Help_View] = tmp = new N_Pixmap(flHelp_xpm); tmp->scale(16, 16);
  pixmap[ID_Progress] = tmp = new N_Pixmap(flProgress_xpm); tmp->scale(16, 16);

  pixmap[ID_Slider] = tmp = new N_Pixmap(flSlider_xpm); tmp->scale(16, 16);
  pixmap[ID_Scrollbar] = tmp = new N_Pixmap(flScrollBar_xpm); tmp->scale(16, 16);
  pixmap[ID_Value_Slider] = tmp = new N_Pixmap(flValueSlider_xpm); tmp->scale(16, 16);
  pixmap[ID_Adjuster] = tmp = new N_Pixmap(flAdjuster_xpm); tmp->scale(16, 16);
  pixmap[ID_Counter] = tmp = new N_Pixmap(flCounter_xpm); tmp->scale(16, 16);

  pixmap[ID_Dial] = tmp = new N_Pixmap(flDial_xpm); tmp->scale(16, 16);
  pixmap[ID_Roller] = tmp = new N_Pixmap(flRoller_xpm); tmp->scale(16, 16);
  pixmap[ID_Value_Input] = tmp = new N_Pixmap(flValueInput_xpm); tmp->scale(16, 16);
  pixmap[ID_Value_Output] = tmp = new N_Pixmap(flValueOutput_xpm); tmp->scale(16, 16);
  pixmap[ID_Comment] = tmp = new N_Pixmap(flComment_xpm); tmp->scale(16, 16);

  pixmap[ID_Spinner] = tmp = new N_Pixmap(flSpinner_xpm); tmp->scale(16, 16);
  pixmap[ID_Widget_Class] = tmp = new N_Pixmap(flWidgetClass_xpm); tmp->scale(16, 16);
  pixmap[ID_Data] = tmp = new N_Pixmap(flData_xpm); tmp->scale(16, 16);
  pixmap[ID_Tree] = tmp = new N_Pixmap(flTree_xpm); tmp->scale(16, 16);
  pixmap[ID_Table] = tmp = new N_Pixmap(flTable_xpm); tmp->scale(16, 16);

  pixmap[ID_Terminal] = tmp = new N_Pixmap(flSimpleTerminal_xpm); tmp->scale(16, 16);
  pixmap[ID_Input_Choice] = tmp = new N_Pixmap(flInputChoice_xpm); tmp->scale(16, 16);
  pixmap[ID_Checkbox_Menu_Item] = tmp = new N_Pixmap(flCheckMenuitem_xpm); tmp->scale(16, 16);
  pixmap[ID_Radio_Menu_Item] = tmp = new N_Pixmap(flRadioMenuitem_xpm); tmp->scale(16, 16);

  pixmap[ID_Flex] = tmp = new N_Pixmap(flFlex_xpm); tmp->scale(16, 16);
  pixmap[ID_Grid] = tmp = new N_Pixmap(flGrid_xpm); tmp->scale(16, 16);

  n_add_symbol("fd_zoom", fd_zoom, 1);
}

