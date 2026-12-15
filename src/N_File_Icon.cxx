//
// N_File_Icon routines.
//
// KDE icon code donated by Maarten De Boer.
//
// Copyright 1999-2010 by Michael Sweet.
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
//   N_File_Icon::N_File_Icon()       - Create a new file icon.
//   N_File_Icon::~N_File_Icon()      - Remove a file icon.
//   N_File_Icon::add()               - Add data to an icon.
//   N_File_Icon::find()              - Find an icon based upon a given file.
//   N_File_Icon::draw()              - Draw an icon.
//   N_File_Icon::label()             - Set the widgets label to an icon.
//   N_File_Icon::labeltype()         - Draw the icon label.
//

//
// Include necessary header files...
//

#include <stdio.h>
#include <stdlib.h>
#include <NTK/n_utf8.h>
#include "flstring.h"
#include <NTK/Ntk.H>
#include "N_System_Driver.H"
#include <NTK/N_File_Icon.H>
#include <NTK/N_Widget.H>
#include <NTK/n_draw.H>
#include <NTK/filename.H>

//
// Icon cache...
//

N_File_Icon    *N_File_Icon::first_ = (N_File_Icon *)0;


// Registers the NTK_ICON_LABEL drawing function
N_Labeltype n_define_FL_ICON_LABEL() {
  Ntk::set_labeltype(_FL_ICON_LABEL, N_File_Icon::labeltype, 0);
  return _FL_ICON_LABEL;
}


/**
  Creates a new N_File_Icon with the specified information.
  \param[in] p filename pattern
  \param[in] t file type
  \param[in] nd number of data values
  \param[in] d data values
*/
N_File_Icon::N_File_Icon(const char *p,       /* I - Filename pattern */
                           int        t,        /* I - File type */
                           int        nd,       /* I - Number of data values */
                           short      *d)       /* I - Data values */
{
  // Initialize the pattern and type...
  pattern_ = p;
  type_    = t;

  // Copy icon data as needed...
  if (nd)
  {
    num_data_   = nd;
    alloc_data_ = nd + 1;
    data_       = (short *)calloc(sizeof(short), nd + 1);
    memcpy(data_, d, nd * sizeof(short));
  }
  else
  {
    num_data_   = 0;
    alloc_data_ = 0;
  }

  // And add the icon to the list of icons...
  next_  = first_;
  first_ = this;
}


/**
  The destructor destroys the icon and frees all memory that has been
  allocated for it.
*/
N_File_Icon::~N_File_Icon() {
  N_File_Icon  *current,       // Current icon in list
                *prev;          // Previous icon in list


  // Find the icon in the list...
  for (current = first_, prev = (N_File_Icon *)0;
       current != this && current != (N_File_Icon *)0;
       prev = current, current = current->next_) {/*empty*/}

  // Remove the icon from the list as needed...
  if (current)
  {
    if (prev)
      prev->next_ = current->next_;
    else
      first_ = current->next_;
  }

  // Free any memory used...
  if (alloc_data_)
    free(data_);
}


/**
  Adds a keyword value to the icon array, returning a pointer to it.
  \param[in] d data value
*/
short *                         // O - Pointer to new data value
N_File_Icon::add(short d)      // I - Data to add
{
  short *dptr;                  // Pointer to new data value


  // Allocate/reallocate memory as needed
  if ((num_data_ + 1) >= alloc_data_)
  {
    alloc_data_ += 128;

    if (alloc_data_ == 128)
      dptr = (short *)malloc(sizeof(short) * alloc_data_);
    else
      dptr = (short *)realloc(data_, sizeof(short) * alloc_data_);

    if (dptr == NULL)
      return (NULL);

    data_ = dptr;
  }

  // Store the new data value and return
  data_[num_data_++] = d;
  data_[num_data_]   = END;

  return (data_ + num_data_ - 1);
}


/**
  Finds an icon that matches the given filename and file type.
  \param[in] filename name of file
  \param[in] filetype enumerated file type
  \return matching file icon or NULL
*/
N_File_Icon *                          // O - Matching file icon or NULL
N_File_Icon::find(const char *filename,// I - Name of file */
                   int        filetype) // I - Enumerated file type
{
  N_File_Icon  *current;               // Current file in list
  const char    *name;                  // Base name of filename


  // Get file information if needed...
  if (filetype == ANY) {
    filetype = Ntk::system_driver()->file_type(filename);
  }

  // Look at the base name in the filename
  name = n_filename_name(filename);

  // Loop through the available file types and return any match that
  // is found...
  for (current = first_; current != (N_File_Icon *)0; current = current->next_)
    if ((current->type_ == filetype || current->type_ == ANY) &&
        (n_filename_match(filename, current->pattern_) ||
         n_filename_match(name, current->pattern_)))
      break;

  // Return the match (if any)...
  return (current);
}

/**
  Draws an icon in the indicated area.
  \param[in] x, y, w, h position and size
  \param[in] ic icon color
  \param[in] active status, default is active [non-zero]
*/
void
N_File_Icon::draw(int      x,          // I - Upper-lefthand X
                   int      y,          // I - Upper-lefthand Y
                   int      w,          // I - Width of bounding box
                   int      h,          // I - Height of bounding box
                   N_Color ic,         // I - Icon color...
                   int      active)     // I - Active or inactive?
{
  N_Color      c,              // Current color
                oc;             // Outline color
  short         *d,             // Pointer to data
                *dend;          // End of data...
  short         *prim;          // Pointer to start of primitive...
  double        scale;          // Scale of icon


  // Don't try to draw a NULL array!
  if (num_data_ == 0)
    return;

  // Setup the transform matrix as needed...
  scale = w < h ? w : h;

  n_push_matrix();
  n_translate((float)x + 0.5 * ((float)w - scale),
               (float)y + 0.5 * ((float)h + scale));
  n_scale(scale, -scale);

  // Loop through the array until we see an unmatched END...
  d    = data_;
  dend = data_ + num_data_;
  prim = NULL;
  c    = ic;

  if (active)
    n_color(c);
  else
    n_color(n_inactive(c));

  while (d < dend)
    switch (*d)
    {
      case END :
          if (prim)
            switch (*prim)
            {
              case LINE :
                  n_end_line();
                  break;

              case CLOSEDLINE :
                  n_end_loop();
                  break;

              case POLYGON :
                  n_end_complex_polygon();
                  break;

              case OUTLINEPOLYGON :
                  n_end_complex_polygon();

                  oc = (N_Color)((((unsigned short *)prim)[1] << 16) |
                                  ((unsigned short *)prim)[2]);
                  if (active)
                  {
                    if (oc == NTK_ICON_COLOR)
                      n_color(ic);
                    else
                      n_color(oc);
                  }
                  else
                  {
                    if (oc == NTK_ICON_COLOR)
                      n_color(n_inactive(ic));
                    else
                      n_color(n_inactive(oc));
                  }

                  n_begin_loop();

                  prim += 3;
                  while (*prim == VERTEX)
                  {
                    n_vertex(prim[1] * 0.0001, prim[2] * 0.0001);
                    prim += 3;
                  }

                  n_end_loop();
                  n_color(c);
                  break;
            }

          prim = NULL;
          d ++;
          break;

      case COLOR :
          c = (N_Color)((((unsigned short *)d)[1] << 16) |
                           ((unsigned short *)d)[2]);

          if (c == NTK_ICON_COLOR)
            c = ic;

          if (!active)
            c = n_inactive(c);

          n_color(c);
          d += 3;
          break;

      case LINE :
          prim = d;
          d ++;
          n_begin_line();
          break;

      case CLOSEDLINE :
          prim = d;
          d ++;
          n_begin_loop();
          break;

      case POLYGON :
          prim = d;
          d ++;
          n_begin_complex_polygon();
          break;

      case OUTLINEPOLYGON :
          prim = d;
          d += 3;
          n_begin_complex_polygon();
          break;

      case VERTEX :
          if (prim)
            n_vertex(d[1] * 0.0001, d[2] * 0.0001);
          d += 3;
          break;

      default : // Ignore invalid data...
          d ++;
    }

  // If we still have an open primitive, close it...
  if (prim)
    switch (*prim)
    {
      case LINE :
          n_end_line();
          break;

      case CLOSEDLINE :
          n_end_loop();
          break;

      case POLYGON :
          n_end_polygon();
          break;

      case OUTLINEPOLYGON :
          n_end_polygon();

          oc = (N_Color)((((unsigned short *)prim)[1] << 16) |
                          ((unsigned short *)prim)[2]);
          if (active)
          {
            if (oc == NTK_ICON_COLOR)
              n_color(ic);
            else
              n_color(oc);
          }
          else
          {
            if (oc == NTK_ICON_COLOR)
              n_color(n_inactive(ic));
            else
              n_color(n_inactive(oc));
          }

          n_begin_loop();

          prim += 3;
          while (*prim == VERTEX)
          {
            n_vertex(prim[1] * 0.0001, prim[2] * 0.0001);
            prim += 3;
          }

          n_end_loop();
          n_color(c);
          break;
    }

  // Restore the transform matrix
  n_pop_matrix();
}

/**
  Applies the icon to the widget, registering the N_File_Icon
  label type as needed.
  \param[in] w widget for which this icon will become the label
*/
void N_File_Icon::label(N_Widget *w)  // I - Widget to label
{
  w->label(NTK_ICON_LABEL, (const char*)this);
}


/**
  Draw the icon label.
  \param[in] o label data
  \param[in] x, y, w, h position and size of label
  \param[in] a label alignment [not used]
*/
void
N_File_Icon::labeltype(const N_Label *o,      // I - Label data
                        int            x,       // I - X position of label
                        int            y,       // I - Y position of label
                        int            w,       // I - Width of label
                        int            h,       // I - Height of label
                        N_Align       a)       // I - Label alignment (not used)
{
  N_File_Icon *icon;                   // Pointer to icon data


  (void)a;

  icon = (N_File_Icon *)(o->value);
  if (icon) icon->draw(x, y, w, h, (N_Color)(o->color));
}
