/*
 * Filename header file for NovaToolkit (NTK).
 *
 * Copyright 1998-2023 by Bill Spitzak and others.
 *
 * This library is free software. Distribution and use rights are outlined in
 * the file "COPYING" which should have been included with this file.  If this
 * file is missing or damaged, see the license at:
 *
 *     https://www.fltk.org/COPYING.php
 *
 * Please see the following page on how to report bugs and issues:
 *
 *     https://www.fltk.org/bugs.php
 */

/*
 * Note to devs:
 * Under Windows, we include filename.H from numericsort.c; this should probably change.
 * This implies that we need C-style comments and '#ifdef __cplusplus ... #endif'
 */

/** \file
  File names and URI utility functions.
*/

#ifndef NTK_FILENAME_H
#  define NTK_FILENAME_H

#include "N_Export.H"
#include <NTK/platform_types.h>

#ifdef __cplusplus

// The following include is not (yet) used in NTK 1.4
// In NTK 1.5 or 4.0 using std::string would be default.
// #include <string>

#endif /* __cplusplus */

/** \addtogroup filenames File names and URI utility functions
 File names and URI functions defined in <NTK/filename.H>
    @{ */

#  define NTK_PATH_MAX 2048 /**< all path buffers should use this length */
/** Gets the file name from a path.
    Similar to basename(3), exceptions shown below.
    \code
    #include <NTK/filename.H>
    [..]
    const char *out;
    out = n_filename_name("/usr/lib");     // out="lib"
    out = n_filename_name("/usr/");        // out=""      (basename(3) returns "usr" instead)
    out = n_filename_name("/usr");         // out="usr"
    out = n_filename_name("/");            // out=""      (basename(3) returns "/" instead)
    out = n_filename_name(".");            // out="."
    out = n_filename_name("..");           // out=".."
    \endcode
    \return a pointer to the char after the last slash, or to \p filename if there is none.
 */
NTK_EXPORT const char *n_filename_name(const char * filename);
NTK_EXPORT const char *n_filename_ext(const char *buf);
NTK_EXPORT char *n_filename_setext(char *to, int tolen, const char *ext);
NTK_EXPORT int n_filename_expand(char *to, int tolen, const char *from);
NTK_EXPORT int n_filename_absolute(char *to, int tolen, const char *from);
NTK_EXPORT int n_filename_relative(char *to, int tolen, const char *from);
NTK_EXPORT int n_filename_match(const char *name, const char *pattern);
NTK_EXPORT int n_filename_isdir(const char *name);

#  if defined(__cplusplus)

NTK_EXPORT int n_filename_absolute(char *to, int tolen, const char *from, const char *cwd);
NTK_EXPORT int n_filename_relative(char *to, int tolen, const char *from, const char *cwd);


// FIXME: We can't do this in 1.4.x - enable this block in 1.5 or higher.
// See fluid/fluid_filename.{h|cxx} for an implementation using N_String.

// NTK_EXPORT std::string n_filename_name(const std::string &filename);
// NTK_EXPORT std::string n_filename_path(const std::string &filename);
// NTK_EXPORT std::string n_filename_ext(const std::string &filename);
// NTK_EXPORT std::string n_filename_setext(const std::string &filename, const std::string &new_extension);
// NTK_EXPORT std::string n_filename_expand(const std::string &from);
// NTK_EXPORT std::string n_filename_absolute(const std::string &from);
// NTK_EXPORT std::string n_filename_absolute(const std::string &from, const std::string &base);
// NTK_EXPORT std::string n_filename_relative(const std::string &from);
// NTK_EXPORT std::string n_filename_relative(const std::string &from, const std::string &base);
// NTK_EXPORT std::string n_getcwd();

#  endif /* defined(__cplusplus) */

#  if defined(__cplusplus) && !defined(NTK_DOXYGEN)
/*
 * Under Windows, we include filename.H from numericsort.c; this should probably change...
 */

inline char *n_filename_setext(char *to, const char *ext) { return n_filename_setext(to, NTK_PATH_MAX, ext); }
inline int n_filename_expand(char *to, const char *from) { return n_filename_expand(to, NTK_PATH_MAX, from); }
inline int n_filename_absolute(char *to, const char *from) { return n_filename_absolute(to, NTK_PATH_MAX, from); }
inline int n_filename_relative(char *to, const char *from) { return n_filename_relative(to, NTK_PATH_MAX, from); }
#  endif /* __cplusplus */

#  if defined (__cplusplus)
extern "C" {
#  endif /* __cplusplus */

#  if !defined(NTK_DOXYGEN)
NTK_EXPORT int n_alphasort(struct dirent **, struct dirent **);
NTK_EXPORT int n_casealphasort(struct dirent **, struct dirent **);
NTK_EXPORT int n_casenumericsort(struct dirent **, struct dirent **);
NTK_EXPORT int n_numericsort(struct dirent **, struct dirent **);
#  endif

typedef int (N_File_Sort_F)(struct dirent **, struct dirent **); /**< File sorting function. \see n_filename_list() */

#  if defined(__cplusplus)
}

/*
 * Portable "scandir" function.  Ugly but necessary...
 */

NTK_EXPORT int n_filename_list(const char *d, struct dirent ***l,
                               N_File_Sort_F *s = n_numericsort);
NTK_EXPORT void n_filename_free_list(struct dirent ***l, int n);

/*
 * Generic function to open a Uniform Resource Identifier (URI) using a
 * system-defined program (added in NTK 1.1.8)
 */

NTK_EXPORT int   n_open_uri(const char *uri, char *msg = (char *)0,
                            int msglen = 0);

NTK_EXPORT void n_decode_uri(char *uri);

#  endif /* __cplusplus */

/*
 * Note: NTK 1.0.x compatibility definitions (NTK_1_0_COMPAT) dropped in 1.4.0
 */

#endif /* NTK_FILENAME_H */

/** @} */
