//
// Forms file selection routines for NovaToolkit (NTK).
//
// Copyright 1998-2010 by Bill Spitzak and others.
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

// Emulate the Forms file chooser using the ntk file chooser.

#include <NTK/forms.H>
#include "flstring.h"

static char n_directory[NTK_PATH_MAX];
static const char *n_pattern;  // assumed passed value is static
static char n_filename[NTK_PATH_MAX];

char* n_show_file_selector(const char *message,const char *dir,
                            const char *pat,const char *fname) {
  if (dir && dir[0]) strlcpy(n_directory,dir,sizeof(n_directory));
  if (pat && pat[0]) n_pattern = pat;
  if (fname && fname[0]) strlcpy(n_filename,fname,sizeof(n_filename));
  char *p = n_directory+strlen(n_directory);
  if (p > n_directory && *(p-1)!='/'
#ifdef _WIN32
      && *(p-1)!='\\' && *(p-1)!=':'
#endif
      ) *p++ = '/';
  strlcpy(p,n_filename,sizeof(n_directory) - (p - n_directory));
  const char *q = n_file_chooser(message,n_pattern,n_directory);
  if (!q) return 0;
  strlcpy(n_directory, q, sizeof(n_directory));
  p = (char *)n_filename_name(n_directory);
  strlcpy(n_filename, p, sizeof(n_filename));
  if (p > n_directory+1) p--;
  *p = 0;
  return (char *)q;
}

char*   n_get_directory() {return n_directory;}

char*   n_get_pattern() {return (char *)n_pattern;}

char*   n_get_filename() {return n_filename;}
