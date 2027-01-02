//
// NUID's icons, and the kinds of things it can add to a design.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// An icon is an SVG path of 16 x 16, drawn as lines, with two short forms:
//   [x y w h r]   a rectangle with round corners
//   (x y r)       a circle
// What follows a | is filled.
//

#include "icons.h"
#include "N_Type.h"

#include <NTK/Ntk.H>
#include <NTK/N_SVG_Image.H>
#include <stdio.h>
#include <string.h>
#include <map>
#include <string>
#include <utility>

const Nuid_Kind nuid_kinds[] = {
  { 0, "Containers", 0, 0, 0 },
  { "N_Window", "Window", "a window or dialog", ID_Window, "[1.5 2.5 13 11 2]M1.5 5.5h13" },
  { "N_Shell_Window", "Shell window", "a panel, dock, launcher or overlay of a desktop", ID_Shell_Window, "[1.5 2.5 13 11 2]|[3.5 9.5 9 2.2 .8]" },
  { "N_Group", "Group", "holds widgets", ID_Group, "M4.5 2.5h-1a1 1 0 0 0-1 1v1M11.5 2.5h1a1 1 0 0 1 1 1v1M4.5 13.5h-1a1 1 0 0 1-1-1v-1M11.5 13.5h1a1 1 0 0 0 1-1v-1M7 2.5h2M7 13.5h2M2.5 7v2M13.5 7v2" },
  { "N_Card", "Card", "a plane, well or floating card around related things", ID_Card, "[2 3 12 10 2]M4.5 6h4M4.5 8.5h7" },
  { "N_Split_View", "Split view", "a sidebar beside a page; on narrow screens one at a time", ID_Split_View, "[2 3 12 10 1.5]M6 3v10M8.5 8h3M10 6.5L11.5 8 10 9.5" },
  { "N_Flex", "Flex", "a row or column that stretches its widgets", ID_Flex, "[1.5 3 3 10 1][6.5 3 3 10 1][11.5 3 3 10 1]" },
  { "N_Grid", "Grid", "rows and columns", ID_Grid, "[2 2 12 12 1.5]M2 6h12M2 10h12M6 2v12M10 2v12" },
  { "N_Tabs", "Tabs", "pages with tabs", ID_Tabs, "M2 6.5h12v6a1 1 0 0 1-1 1h-10a1 1 0 0 1-1-1zM2 6.5v-3h5v3" },
  { "N_Scroll", "Scroll", "scrolls what is too large", ID_Scroll, "[2 2.5 12 11 1.5]M11 2.5v11|[11.7 4.5 1.4 3.5 .7]" },
  { "N_Tile", "Tile", "panes with edges to drag", ID_Tile, "[2 2.5 12 11 1.5]M8 2.5v11M8 8h6" },
  { "N_Pack", "Pack", "puts widgets close together", ID_Pack, "[2.5 2 11 3 1][2.5 6.5 11 3 1][2.5 11 11 3 1]" },
  { "N_Wizard", "Wizard", "one page after the other", ID_Wizard, "[1.5 3.5 9 9 1.5]M12.5 5v6M14.5 6.5v3" },

  { 0, "Buttons", 0, 0, 0 },
  { "N_Button", "Button", "does something when pressed", ID_Button, "[1.5 4.5 13 7 2]M5 8h6" },
  { "N_Return_Button", "Return button", "the main button: Enter presses it", ID_Return_Button, "[1.5 4.5 13 7 2]M10.5 6.5v1.7h-5M7 6.7l-1.5 1.5L7 9.7" },
  { "N_Switch", "Switch", "one setting, on or off at once", ID_Switch, "[1.5 4.5 13 7 3.5]|(11 8 2)" },
  { "N_Check_Button", "Check button", "on or off", ID_Check_Button, "[2.5 2.5 11 11 2]M5.2 8.2l2 2 3.8-4.2" },
  { "N_Round_Button", "Radio button", "one of several", ID_Round_Button, "(8 8 5.5)|(8 8 2.5)" },
  { "N_Light_Button", "Light button", "a switch with the text in it", ID_Light_Button, "[1.5 4.5 13 7 2]M8 8h4|(5 8 1.4)" },
  { "N_Repeat_Button", "Repeat button", "repeats while it is held", ID_Repeat_Button, "M12.5 6a5 5 0 1 0 .5 3M13 2.8V6h-3.2" },
  { "N_Chip", "Chip", "a filter or small choice", ID_Chip, "[1.5 5 13 6 3]M7 8h4|(4.5 8 1)" },

  { 0, "Text and fields", 0, 0, 0 },
  { "N_Input", "Input", "a line of text", ID_Input, "[1.5 4.5 13 7 1.5]M4.5 6.5v3" },
  { "N_Search_Input", "Search field", "with a hint and a button to clear it", ID_Search_Input, "(7 7 4)M10 10l3.5 3.5" },
  { "N_Output", "Output", "text to read and copy", ID_Output, "[1.5 4.5 13 7 1.5]M4 8h6" },
  { "N_Text_Editor", "Text editor", "many lines of text", ID_Text_Editor, "[2 2 12 12 1.5]M4.5 5h7M4.5 8h7M4.5 11h3" },
  { "N_Rich_Editor", "Rich text editor", "formats, pictures, tables, Markdown", ID_Rich_Editor, "[2 2 12 12 1.5]M6 5v6M6 5h2.3a1.4 1.4 0 0 1 0 3H6h2.8a1.5 1.5 0 0 1 0 3H6" },
  { "N_Text_Display", "Text display", "many lines, only to read", ID_Text_Display, "M3 3.5h10M3 6.5h10M3 9.5h10M3 12.5h6" },
  { "N_File_Input", "File input", "the path of a file", ID_File_Input, "M2 12.5v-9h4l1.5 2H14v7z" },
  { "N_Date_Input", "Date input", "a date, typed or from a calendar", ID_Date_Input, "[2.5 3.5 11 10 1.5]M2.5 6.5h11M5.5 2v3M10.5 2v3|(8 10 1.2)" },
  { "N_Terminal", "Terminal", "output of programs, with colours", ID_Terminal, "[1.5 2.5 13 11 1.5]M4 6l2 2-2 2M8 10.5h4" },

  { 0, "Values", 0, 0, 0 },
  { "N_Slider", "Slider", "a value to drag", ID_Slider, "M1.5 8h13|[6.5 4.5 3.5 7 1.2]" },
  { "N_Value_Slider", "Value slider", "a slider with its number", ID_Value_Slider, "[1.5 5 4 6 1]M7 8h7.5|[10 5 2.6 6 1]" },
  { "N_Spinner", "Spinner", "a number with arrows", ID_Spinner, "[1.5 4.5 13 7 1.5]M10.5 4.5v7M4 6.5v3M11.6 7l.9-1 .9 1M11.6 9l.9 1 .9-1" },
  { "N_Counter", "Counter", "a number between two buttons", ID_Counter, "[4.5 5 7 6 1]M2.7 6.2L1 8l1.7 1.8M13.3 6.2L15 8l-1.7 1.8" },
  { "N_Dial", "Dial", "a knob", ID_Dial, "(8 8 5.5)M8 8V4" },
  { "N_Roller", "Roller", "a wheel to roll", ID_Roller, "[1.5 5 13 6 2]M5 5v6M7 5v6M9 5v6M11 5v6" },
  { "N_Adjuster", "Adjuster", "coarse and fine steps", ID_Adjuster, "[1.5 5 13 6 1.5]M6 5v6M10 5v6" },
  { "N_Value_Input", "Value input", "a number to type or drag", ID_Value_Input, "[1.5 4.5 13 7 1.5]M4.5 7l1.2-.8V10M8 10h3L8.2 10l2.5-2.4a.9.9 0 0 0-2.4-.8" },
  { "N_Value_Output", "Value output", "shows a number", ID_Value_Output, "M4 6.2L5.4 5v6M8.5 11h3.6L8.8 11l3-3.6a1.5 1.5 0 0 0-2.9-1" },
  { "N_Scrollbar", "Scrollbar", "by itself", ID_Scrollbar, "[1.5 5.5 13 5 2.5]|[4.5 6.8 5 2.4 1.2]" },
  { "N_Progress", "Progress", "how far something is", ID_Progress, "[1.5 6 13 4 2]|[1.5 6 7 4 2]" },

  { 0, "Lists and data", 0, 0, 0 },
  { "N_Data_View", "Data view", "lists, tables and trees from a model, any size", ID_Data_View, "[1.5 2.5 13 11 1.5]M1.5 6h13M6 6v7.5M8 8.5h4M8 11h4" },
  { "N_Nav", "Navigation", "the entries of a sidebar", ID_Nav, "[2 2 5 12 1.5]M9.5 4h4.5M9.5 8h4.5M9.5 12h4.5" },
  { "N_Browser", "Browser", "a simple list", ID_Browser, "[2 2 12 12 1.5]M4.5 5h5M4.5 8h7M4.5 11h4" },
  { "N_Check_Browser", "Check browser", "a list with check boxes", ID_Check_Browser, "M7 4.5h7M7 11.5h7[2 3 3 3 .5][2 10 3 3 .5]" },
  { "N_File_Browser", "File browser", "the files of a folder", ID_File_Browser, "M2 12.5v-9h4l1.5 2H14v7zM5 9h6" },
  { "N_Tree", "Tree", "items within items", ID_Tree, "M4 3.5v8.5h3M4 7.5h3|(4 3 1.4)(9 7.5 1.4)(9 12 1.4)" },
  { "N_Table", "Table", "cells you draw yourself", ID_Table, "[1.5 2.5 13 11 1]M1.5 6h13M1.5 9.7h13M6 2.5v11M10.5 2.5v11" },
  { "N_Calendar", "Calendar", "a month", ID_Calendar, "[2.5 3.5 11 10 1.5]M2.5 6.5h11M5.5 2v3M10.5 2v3" },
  { "N_Help_View", "Help view", "simple HTML", ID_Help_View, "(8 8 6)M6.3 6.4a1.8 1.8 0 1 1 2.6 1.7c-.6.3-.9.6-.9 1.2|(8 11.3 .8)" },

  { 0, "Menus", 0, 0, 0 },
  { "N_Menu_Bar", "Menu bar", "File, Edit...", ID_Menu_Bar, "[1.5 2.5 13 11 1.5]M1.5 6h13M4 4.3h2M8 4.3h2" },
  { "N_Choice", "Choice", "one of a list", ID_Choice, "[1.5 4.5 13 7 1.5]M9.5 7l1.5 1.7L12.5 7M4 8h3" },
  { "N_Input_Choice", "Input choice", "type, or choose", ID_Input_Choice, "[1.5 4.5 13 7 1.5]M10 4.5v7M11.4 7.3l.9 1 .9-1M4 6.5v3" },
  { "N_Menu_Button", "Menu button", "opens a menu", ID_Menu_Button, "[1.5 4.5 13 7 2]M6 7l2 2 2-2" },
  { "submenu", "Submenu", "a menu in a menu", ID_Submenu, "M2.5 4h6M2.5 8h6M2.5 12h6M11 5.5L13.5 8 11 10.5" },
  { "menuitem", "Menu item", "an entry of a menu", ID_Menu_Item, "M2.5 4h11M2.5 12h11|[2 6.5 12 3 1]" },
  { "checkmenuitem", "Check item", "an entry that is on or off", ID_Checkbox_Menu_Item, "M2 8l1.7 1.8L6.5 6.3M9 8h5M9 4h5M9 12h5" },
  { "radiomenuitem", "Radio item", "one entry of several", ID_Radio_Menu_Item, "(4 8 2)M9 8h5M9 4h5M9 12h5|(4 8 .8)" },

  { 0, "Labels and pictures", 0, 0, 0 },
  { "N_Box", "Box", "a label or a picture", ID_Box, "[2 3.5 12 9 1.5]M6 6.3h4M8 6.3v3.7" },
  { "N_Badge", "Badge", "New, Beta, 3", ID_Badge, "[2 5 12 6 2]|(8 8 1.3)" },
  { "N_Avatar", "Avatar", "a person: a picture or initials", ID_Avatar, "(8 5.8 2.6)M3 13.2a5 5 0 0 1 10 0" },
  { "N_Clock", "Clock", "the time", ID_Clock, "(8 8 6)M8 4.5V8l2.3 1.5" },

  { 0, "Code", 0, 0, 0 },
  { "Function", "Function", "a function or method; windows are made in one", ID_Function, "M10.8 2.7c-2-.6-2.8.5-3 2L6.6 11.500c-.3 1.600-1.100 2.300-2.700 1.800M5 6.500h5" },
  { "Class", "Class", "a C++ class", ID_Class, "[2 2.500 12 11 2]M10 6.300a2.300 2.300 0 1 0 0 3.400" },
  { "widget_class", "Widget class", "a widget of your own, with a design", ID_Widget_Class, "[2 2.500 12 11 2]M2 5.500h12M9.700 8.200a1.700 1.700 0 1 0 0 2.600" },
  { "Code", "Code", "lines of C++", ID_Code, "M5.500 4.500L2 8l3.500 3.500M10.500 4.500L14 8l-3.500 3.500" },
  { "CodeBlock", "Code block", "if (...) { }", ID_CodeBlock, "M6 2.500c-2 0-2 .8-2 2.500S3.700 8 2.500 8C3.700 8 4 9.300 4 11s0 2.500 2 2.500M10 2.500c2 0 2 .8 2 2.500s.3 3 1.500 3c-1.200 0-1.500 1.300-1.500 3s0 2.500-2 2.500" },
  { "decl", "Declaration", "a variable or #include", ID_Decl, "M3 5.500h10M3 10.500h10M6.500 2.500l-1.500 11M11 2.500l-1.500 11" },
  { "declblock", "Declaration block", "#if ... #endif", ID_DeclBlock, "M5 2.500H2.500v11H5M11 2.500h2.500v11H11M6 8h4" },
  { "comment", "Comment", "a note in the code", ID_Comment, "M2 3h12v8H8l-3 2.700V11H2z" },
  { "data", "Inline data", "a file put into the program", ID_Data, "M3.500 2.500h6l3 3v8h-9zM9.500 2.500v3h3" }
};
const int nuid_kind_count = sizeof(nuid_kinds) / sizeof(*nuid_kinds);

static const struct { const char *name, *icon; } tools[] = {
  { "new", "M3.5 1.500h6l3 3v10h-9zM8 7v5M5.500 9.500h5" },
  { "open", "M1.500 13v-10h4.500l1.500 2h5.500v2.500M1.500 13l2.500-5.500h11L12.700 13z" },
  { "save", "M2.500 2.500h8.500l2.500 2.500v8.500h-11zM5 2.500v3.500h5v-3.500M5 13.500V9.500h6v4" },
  { "undo", "M5.500 3L2.500 6l3 3M2.500 6h7a3.700 3.700 0 0 1 0 7.400H6" },
  { "redo", "M10.500 3l3 3-3 3M13.500 6h-7a3.700 3.700 0 0 0 0 7.400H10" },
  { "align", "M2.500 2v12[5 3.500 8.500 3.500 .8][5 9 5.500 3.500 .8]" },
  { "play", "M4.500 2.800l8 5.200-8 5.200z" },
  { "devices", "[1.500 3 9.500 7 1]M4 12.500h4[9.500 6.500 5 8 1]" },
  { "code", "M5.500 4.500L2 8l3.500 3.500M10.500 4.500L14 8l-3.500 3.500M9 3l-2 10" },
  { "write", "M8 1.500v8M4.800 6.500L8 9.700l3.200-3.200M2.500 11v2.500h11V11" },
  { "settings", "M2 4.500h6M12 4.500h2M2 11.500h2M8 11.500h6(10 4.500 1.800)(6 11.500 1.800)" },
  { "theme", "(8 8 5.500)|M8 2.500a5.500 5.500 0 0 1 0 11z" },
  { "guides", "M1.500 5h13M1.500 11h13M5 1.500v13M11 1.500v13" },
  { "close", "M4 4l8 8M12 4l-8 8" },
  { "size", "M9.500 2.500h4v4M6.500 13.500h-4v-4M13.500 2.500L9 7M2.500 13.500L7 9" },
  { "lock", "[3.500 7 9 6.500 1.200]M5.500 7V5a2.500 2.500 0 0 1 5 0v2" },
  { "search", "(7 7 4)M10 10l3.500 3.500" }
};

// The short forms, spelled out as SVG
static std::string path(const char *p, const char *end) {
  std::string out;
  char b[300];
  while (p < end) {
    float x, y, w, h, r;
    int n = 0;
    if (*p == '[' && sscanf(p, "[%f %f %f %f %f]%n", &x, &y, &w, &h, &r, &n) == 5 && n) {
      snprintf(b, sizeof(b), "M%g %gh%ga%g %g 0 0 1 %g %gv%ga%g %g 0 0 1 %g %gh%ga%g %g 0 0 1 %g %gv%ga%g %g 0 0 1 %g %gz",
        x + r, y, w - 2 * r, r, r, r, r, h - 2 * r, r, r, -r, r, 2 * r - w, r, r, -r, -r, 2 * r - h, r, r, r, -r);
    } else if (*p == '(' && sscanf(p, "(%f %f %f)%n", &x, &y, &r, &n) == 3 && n) {
      snprintf(b, sizeof(b), "M%g %ga%g %g 0 1 1 %g 0a%g %g 0 1 1 %g 0z", x - r, y, r, r, 2 * r, r, r, -2 * r);
    } else { out += *p++; continue; }
    out += b;
    p += n;
  }
  return out;
}

static N_Image *make(const char *icon, N_Color c) {
  static std::map<std::pair<const char *, unsigned>, N_Image *> made;
  uchar r, g, b;
  Ntk::get_color(c, r, g, b);
  N_Image *&img = made[std::make_pair(icon, (unsigned)(r << 16 | g << 8 | b))];
  if (!img) {
    const char *end = icon + strlen(icon), *bar = strchr(icon, '|');
    char color[8];
    snprintf(color, sizeof(color), "#%02x%02x%02x", r, g, b);
    std::string svg = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"16\" height=\"16\" viewBox=\"0 0 16 16\"><path d=\"" +
      path(icon, bar ? bar : end) + "\" fill=\"none\" stroke=\"" + color +
      "\" stroke-width=\"1.3\" stroke-linecap=\"round\" stroke-linejoin=\"round\"/>";
    if (bar) svg += "<path d=\"" + path(bar + 1, end) + "\" fill=\"" + color + "\"/>";
    svg += "</svg>";
    img = new N_SVG_Image(0, svg.c_str());
  }
  return img;
}

N_Image *nuid_type_icon(int id, N_Color c) {
  for (int i = 0; i < nuid_kind_count; i++)
    if (nuid_kinds[i].type && nuid_kinds[i].id == id) return make(nuid_kinds[i].icon, c);
  return make("(8 8 5.5)", c);
}

N_Image *nuid_icon(const char *name, N_Color c) {
  for (unsigned i = 0; i < sizeof(tools) / sizeof(*tools); i++)
    if (!strcmp(tools[i].name, name)) return make(tools[i].icon, c);
  return NULL;
}
