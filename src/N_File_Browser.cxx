//
// N_File_Browser routines.
//
// Copyright 1999-2010 by Michael Sweet.
// Copyright 2016 by Bill Spitzak and others.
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
// Contents:
//
//   N_File_Browser::full_height()     - Return the height of the list.
//   N_File_Browser::item_height()     - Return the height of a list item.
//   N_File_Browser::item_width()      - Return the width of a list item.
//   N_File_Browser::item_draw()       - Draw a list item.
//   N_File_Browser::N_File_Browser() - Create a N_File_Browser widget.
//   N_File_Browser::load()            - Load a directory into the browser.
//   N_File_Browser::filter()          - Set the filename filter.
//

//
// Include necessary header files...
//

#include <NTK/N_File_Browser.H>
#include <NTK/N_Relief.H>
#include <NTK/Ntk.H>
#include "N_System_Driver.H"
#include <NTK/n_draw.H>
#include <NTK/N_Relief.H>
#include "n_relief.h"
#include <NTK/filename.H>
#include <NTK/n_string_functions.h>
#include <NTK/N_Image.H>        // icon
#include <stdio.h>
#include <stdlib.h>
#include "flstring.h"

//
// NTK_BLINE definition from "N_Browser.cxx"...
//

#define SELECTED 1
#define NOTDISPLAYED 2

// TODO -- Warning: The definition of NTK_BLINE here is a hack.
//    N_File_Browser should not do this. PLEASE FIX.
//    NTK_BLINE should be private to N_Browser, and not re-defined here.
//    For now, make sure this struct is precisely consistent with N_Browser.cxx.
//
struct NTK_BLINE                 // data is in a linked list of these
{
  NTK_BLINE      *prev;          // Previous item in list
  NTK_BLINE      *next;          // Next item in list
  void          *data;          // Pointer to data (function)
  N_Image      *icon;          // Pointer to optional icon
  short         length;         // sizeof(txt)-1, may be longer than string
  char          flags;          // selected, displayed
  char          txt[1];         // start of allocated array
};


//
// 'N_File_Browser::full_height()' - Return the height of the list.
//

int                                     // O - Height in pixels
N_File_Browser::full_height() const
{
  int   i,                              // Looping var
        th;                             // Total height of list.


  for (i = 0, th = 0; i < size(); i ++)
    th += item_height(find_line(i)) + linespacing();

  return (th);
}


//
// 'N_File_Browser::item_height()' - Return the height of a list item.
//

int                                     // O - Height in pixels
N_File_Browser::item_height(void *p) const     // I - List item data
{
  NTK_BLINE      *line;                  // Pointer to line
  char          *t;                     // Pointer into text
  int           height;                 // Width of line
  int           textheight;             // Height of text


  // Figure out the standard text height...
  n_font(textfont(), textsize());
  textheight = n_height();

  // We always have at least 1 line...
  height = textheight;

  // Scan for newlines...
  line = (NTK_BLINE *)p;

  if (line != NULL)
    for (t = line->txt; *t != '\0'; t ++)
      if (*t == '\n')
        height += textheight;

  // If we have enabled icons then add space for them...
  if (N_File_Icon::first() != NULL && height < iconsize_)
    height = iconsize_;

  // Add space for the selection border..
  height += 2;

  // Return the height
  return (height);
}


//
// 'N_File_Browser::item_width()' - Return the width of a list item.
//

int                                     // O - Width in pixels
N_File_Browser::item_width(void *p) const      // I - List item data
{
  int           i;                      // Looping var
  NTK_BLINE      *line;                  // Pointer to line
  char          *t,                     // Pointer into text
                *ptr,                   // Pointer into fragment
                fragment[10240];        // Fragment of text
  int           width,                  // Width of line
                tempwidth;              // Width of fragment
  int           column;                 // Current column
  const int     *columns;               // Columns


  // Scan for newlines...
  line    = (NTK_BLINE *)p;
  columns = column_widths();

  // Set the font and size...
  if (line->txt[strlen(line->txt) - 1] == '/')
    n_font(textfont() | NTK_BOLD, textsize());
  else
    n_font(textfont(), textsize());

  if (strchr(line->txt, '\n') == NULL &&
      strchr(line->txt, column_char()) == NULL)
  {
    // Do a fast width calculation...
    width = (int)n_width(line->txt);
  }
  else
  {
    // More than 1 line or have columns; find the maximum width...
    width     = 0;
    tempwidth = 0;
    column    = 0;

    for (t = line->txt, ptr = fragment; *t != '\0'; t ++)
      if (*t == '\n')
      {
        // Newline - nul terminate this fragment and get the width...
        *ptr = '\0';

        tempwidth += (int)n_width(fragment);

        // Update the max width as needed...
        if (tempwidth > width)
          width = tempwidth;

        // Point back to the start of the fragment...
        ptr       = fragment;
        tempwidth = 0;
        column    = 0;
      }
      else if (*t == column_char())
      {
        // Advance to the next column...
        column ++;
        if (columns)
        {
          for (i = 0, tempwidth = 0; i < column && columns[i]; i ++)
            tempwidth += columns[i];
        }
        else
          tempwidth = column * (int)(n_height() * 0.6 * 8.0);

        if (tempwidth > width)
          width = tempwidth;

        ptr = fragment;
      }
      else
        *ptr++ = *t;

    if (ptr > fragment)
    {
      // Nul terminate this fragment and get the width...
      *ptr = '\0';

      tempwidth += (int)n_width(fragment);

      // Update the max width as needed...
      if (tempwidth > width)
        width = tempwidth;
    }
  }

  // If we have enabled icons then add space for them...
  if (N_File_Icon::first() != NULL)
    width += iconsize_ + 8;
  else if (N_Relief::active())
    width += 26;

  // Add space for the selection border..
  width += 2;

  // Return the width
  return (width);
}


//
// 'N_File_Browser::item_draw()' - Draw a list item.
//

void
N_File_Browser::item_draw(void *p,     // I - List item data
                           int  X,      // I - Upper-lefthand X coordinate
                           int  Y,      // I - Upper-lefthand Y coordinate
                           int  W,      // I - Width of item
                           int  H) const// I - Height of item
{
  int           i;                      // Looping var
  NTK_BLINE      *line;                  // Pointer to line
  N_Color      c;                      // Text color
  char          *t,                     // Pointer into text
                *ptr,                   // Pointer into fragment
                fragment[10240];        // Fragment of text
  int           width,                  // Width of line
                height;                 // Height of line
  int           column;                 // Current column
  const int     *columns;               // Columns


  // Draw the list item text...
  line = (NTK_BLINE *)p;

  if (line->txt[strlen(line->txt) - 1] == '/')
    n_font(textfont() | NTK_BOLD, textsize());
  else
    n_font(textfont(), textsize());

  if (line->flags & SELECTED)
    c = n_contrast(textcolor(), N_Relief::active() ? n_relief_chosen(selection_color()) : selection_color());
  else
    c = textcolor();

  if (N_File_Icon::first() == NULL)
  {
    // No icons, just draw the text...
    X ++;
    W -= 2;
    if (N_Relief::active() && (H >= 16)) {        // a folder or a sheet of paper, in lines
      bool dir = line->txt[strlen(line->txt) - 1] == '/';
      int x0 = X + 3, y0 = Y + H / 2 - 6;
      n_color(active_r() ? (line->flags & SELECTED) ? c : N_Relief::color(dir ? RELIEF_ACCENT : RELIEF_TEXT_MUTED) : n_inactive(c));
      n_line_style(NTK_SOLID, 1);
      n_begin_loop();
      if (dir) {
        n_vertex(x0, y0 + 1); n_vertex(x0 + 5, y0 + 1); n_vertex(x0 + 7, y0 + 3);
        n_vertex(x0 + 14, y0 + 3); n_vertex(x0 + 14, y0 + 12); n_vertex(x0, y0 + 12);
      } else {
        n_vertex(x0 + 2, y0); n_vertex(x0 + 8, y0); n_vertex(x0 + 12, y0 + 4);
        n_vertex(x0 + 12, y0 + 13); n_vertex(x0 + 2, y0 + 13);
      }
      n_end_loop();
      if (!dir) { n_begin_line(); n_vertex(x0 + 8, y0); n_vertex(x0 + 8, y0 + 4); n_vertex(x0 + 12, y0 + 4); n_end_line(); }
      n_line_style(0);
      X += 24;
      W -= 24;
    }
  }
  else
  {
    // Draw the icon if it is set...
    if (line->data)
      ((N_File_Icon *)line->data)->draw(X, Y + (H - iconsize_) / 2,
                                         iconsize_, iconsize_,
                                         (line->flags & SELECTED) ? NTK_YELLOW :
                                                                   NTK_LIGHT2,
                                         active_r());

    // Draw the text offset to the right...
    X += iconsize_ + 9;
    W -= iconsize_ - 10;
  }
  // Center the text vertically...
  height = n_height();

  for (t = line->txt; *t != '\0'; t ++)
    if (*t == '\n')
      height += n_height();
  Y += (H - height) / 2;

  // Draw the text...
  line    = (NTK_BLINE *)p;
  columns = column_widths();
  width   = 0;
  column  = 0;

  if (active_r())
    n_color(c);
  else
    n_color(n_inactive(c));

  for (t = line->txt, ptr = fragment; *t != '\0'; t ++) {
    if (*t == '\n') {
      // Newline - nul terminate this fragment and draw it...
      *ptr = '\0';

      n_draw(fragment, X + width, Y, W - width, n_height(),
              (N_Align)(NTK_ALIGN_LEFT | NTK_ALIGN_CLIP), 0, 0);

      // Point back to the start of the fragment...
      ptr    = fragment;
      width  = 0;
      Y      += n_height();
      column = 0;
    } else if (*t == column_char()) {
      // Tab - nul terminate this fragment and draw it...
      *ptr = '\0';

      int cW = W - width; // Clip width...

      if (columns) {
        // Try clipping inside this column...
        for (i = 0; i < column && columns[i]; i ++) { ; }

        if (columns[i])
          cW = columns[i];
      }

      n_draw(fragment, X + width, Y, cW, n_height(),
              (N_Align)(NTK_ALIGN_LEFT | NTK_ALIGN_CLIP), 0, 0);

      // Advance to the next column...
      column ++;
      if (columns) {
        for (i = 0, width = 0; i < column && columns[i]; i ++)
          width += columns[i];
      }
      else
        width = column * (int)(n_height() * 0.6 * 8.0);
      ptr = fragment;
    }
    else
      *ptr++ = *t;
  }
  if (ptr > fragment) {
    // Nul terminate this fragment and draw it...
    *ptr = '\0';

    n_draw(fragment, X + width, Y, W - width, n_height(),
            (N_Align)(NTK_ALIGN_LEFT | NTK_ALIGN_CLIP), 0, 0);
  }
}


/**
  The constructor creates the N_File_Browser widget at the specified position and size.
  The destructor destroys the widget and frees all memory that has been allocated.
*/
N_File_Browser::N_File_Browser(int        X,  // I - Upper-lefthand X coordinate
                                 int        Y,  // I - Upper-lefthand Y coordinate
                                 int        W,  // I - Width in pixels
                                 int        H,  // I - Height in pixels
                                 const char *l) // I - Label text
    : N_Browser(X, Y, W, H, l)
{
  // Initialize the filter pattern, current directory, and icon size...
  pattern_   = "*";
  directory_ = "";
  iconsize_  = (uchar)(3 * textsize() / 2);
  filetype_  = FILES;
  errmsg_    = NULL;
}


// DTOR
N_File_Browser::~N_File_Browser() {
  errmsg(NULL);       // free()s prev errmsg, if any
}


/**
  Sets OS error message to a string, which can be NULL.
  Frees previous if any.
  void errmsg(const char *emsg);
 */
void N_File_Browser::errmsg(const char* emsg) {
  if ( errmsg_ ) { free((void*)errmsg_); errmsg_ = NULL; }
  errmsg_ = emsg ? n_strdup(emsg) : NULL;
}


/**
  Loads the specified directory into the browser. If icons have been
  loaded then the correct icon is associated with each file in the list.

  If directory is "", all mount points (unix) or drive letters (Windows)
  are listed.

  The sort argument specifies a sort function to be used with
  n_filename_list().

  Return value is the number of filename entries, or 0 if none.
  On error, 0 is returned, and errmsg() has OS error string if non-NULL.
*/
int                                             // O - Number of files loaded
N_File_Browser::load(const char     *directory,// I - Directory to load
                      N_File_Sort_F *sort)     // I - Sort function to use
{
  int           i;                              // Looping var
  int           num_files;                      // Number of files in directory
  int           num_dirs;                       // Number of directories in list
  char          filename[4096];                 // Current file
  N_File_Icon  *icon;                          // Icon to use

  errmsg(NULL); // clear errors first

//  printf("N_File_Browser::load(\"%s\")\n", directory);

  clear();

  directory_ = directory;

  if (!directory) {
    errmsg("NULL directory specified");
    return 0;
  }

  if (directory_[0] == '\0') {
    //
    // No directory specified; for UNIX list all mount points.  For DOS
    // list all valid drive letters...
    //
    if ((icon = N_File_Icon::find("any", N_File_Icon::DEVICE)) == NULL)
      icon = N_File_Icon::find("any", N_File_Icon::DIRECTORY);
    num_files = Ntk::system_driver()->file_browser_load_filesystem(this, filename, (int)sizeof(filename), icon);
  } else {
    dirent **files;        // Files in in directory
    char emsg[1024] = "";

    // Build the file list, check for errors
    num_files = Ntk::system_driver()->file_browser_load_directory(directory_,
                                                                 filename, sizeof(filename),
                                                                 &files, sort,
                                                                 emsg, sizeof(emsg));
    // printf("N_File_Browser::load(dir='%s',filename='%s'): failed, emsg='%s'\n", directory_, filename, emsg);

    if (num_files <= 0) {
      errmsg(emsg);
      return 0;
    }

    for (i = 0, num_dirs = 0; i < num_files; i ++) {
      if (strcmp(files[i]->d_name, "./")) {
        n_snprintf(filename, sizeof(filename), "%s/%s", directory_, files[i]->d_name);

        icon = N_File_Icon::find(filename);
        if ((icon && icon->type() == N_File_Icon::DIRECTORY) ||
            Ntk::system_driver()->filename_isdir_quick(filename)) {
          num_dirs ++;
          insert(num_dirs, files[i]->d_name, icon);
        } else if (filetype_ == FILES &&
                   n_filename_match(files[i]->d_name, pattern_)) {
          add(files[i]->d_name, icon);
        }
      }

      free(files[i]);
    }

    free(files);
  }

  return (num_files);
}


//
// 'N_File_Browser::filter()' - Set the filename filter.
//

void
N_File_Browser::filter(const char *pattern)    // I - Pattern string
{
  // If pattern is NULL set the pattern to "*"...
  if (pattern)
    pattern_ = pattern;
  else
    pattern_ = "*";
}
