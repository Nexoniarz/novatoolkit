//
// NTK native file chooser widget wrapper for GTK's GtkFileChooserDialog
//
// Copyright 1998-2014 by Bill Spitzak and others.
// Copyright 2012 IMM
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

/**
 \cond DriverDev
 \addtogroup DriverDeveloper
 \{
 */

#include <NTK/N_Native_File_Chooser.H>
#include <NTK/N_File_Chooser.H>
#include <NTK/N_File_Icon.H>
#include <string.h>
#include <sys/stat.h>



N_Native_File_Chooser_NTK_Driver::N_Native_File_Chooser_NTK_Driver(int val) :
  N_Native_File_Chooser_Driver(val) {
  _btype       = 0;
  _options     = 0;
  _filter      = NULL;
  _filtvalue   = 0;
  _parsedfilt  = NULL;
  _preset_file = NULL;
  _prevvalue   = NULL;
  _directory   = NULL;
  _errmsg      = NULL;
  _file_chooser= NULL;
  if (val >= 0) {
    _file_chooser = new N_File_Chooser(NULL, NULL, 0, NULL);
    type(val);                  // do this after _file_chooser created
    }
  _nfilters    = 0;
}

N_Native_File_Chooser_NTK_Driver::~N_Native_File_Chooser_NTK_Driver() {
  delete _file_chooser;
  _file_chooser = NULL;
  _filter      = strfree(_filter);
  _parsedfilt  = strfree(_parsedfilt);
  _preset_file = strfree(_preset_file);
  _prevvalue   = strfree(_prevvalue);
  _directory   = strfree(_directory);
  _errmsg      = strfree(_errmsg);
}


// PRIVATE: SET ERROR MESSAGE
void N_Native_File_Chooser_NTK_Driver::errmsg(const char *msg) {
  _errmsg = strfree(_errmsg);
  _errmsg = strnew(msg);
}

// PRIVATE: translate Native types to N_File_Chooser types
int N_Native_File_Chooser_NTK_Driver::type_fl_file(int val) {
  switch (val) {
    case N_Native_File_Chooser::BROWSE_FILE:
      return(N_File_Chooser::SINGLE);
    case N_Native_File_Chooser::BROWSE_DIRECTORY:
      return(N_File_Chooser::SINGLE | N_File_Chooser::DIRECTORY);
    case N_Native_File_Chooser::BROWSE_MULTI_FILE:
      return(N_File_Chooser::MULTI);
    case N_Native_File_Chooser::BROWSE_MULTI_DIRECTORY:
      return(N_File_Chooser::DIRECTORY | N_File_Chooser::MULTI);
    case N_Native_File_Chooser::BROWSE_SAVE_FILE:
      return(N_File_Chooser::SINGLE | N_File_Chooser::CREATE);
    case N_Native_File_Chooser::BROWSE_SAVE_DIRECTORY:
      return(N_File_Chooser::DIRECTORY | N_File_Chooser::MULTI | N_File_Chooser::CREATE);
    default:
      return(N_File_Chooser::SINGLE);
  }
}

void N_Native_File_Chooser_NTK_Driver::type(int val) {
  _btype = val;
  _file_chooser->type(type_fl_file(val));
}

int N_Native_File_Chooser_NTK_Driver::type() const {
  return(_btype);
}

void N_Native_File_Chooser_NTK_Driver::options(int val) {
  _options = val;
}

int N_Native_File_Chooser_NTK_Driver::options() const {
  return(_options);
}

int N_Native_File_Chooser_NTK_Driver::show() {

  // FILTER
  if ( _parsedfilt ) {
    _file_chooser->filter(_parsedfilt);
  }

  // FILTER VALUE
  //     Set this /after/ setting the filter
  //
  _file_chooser->filter_value(_filtvalue);

  // DIRECTORY
  if ( _directory && _directory[0] ) {
    _file_chooser->directory(_directory);
  } else {
    _file_chooser->directory(_prevvalue);
  }

  // PRESET FILE
  if ( _preset_file ) {
    _file_chooser->value(_preset_file);
  }

  // OPTIONS: PREVIEW
  _file_chooser->preview( (options() & N_Native_File_Chooser::PREVIEW) ? 1 : 0);

  // OPTIONS: NEW FOLDER
  if ( options() & N_Native_File_Chooser::NEW_FOLDER )
    _file_chooser->type(_file_chooser->type() | N_File_Chooser::CREATE);       // on

  // SHOW
  _file_chooser->show();

  // BLOCK WHILE BROWSER SHOWN
  while ( _file_chooser->shown() ) {
    Ntk::wait();
  }

  if ( _file_chooser->value() && _file_chooser->value()[0] ) {
    _prevvalue = strfree(_prevvalue);
    _prevvalue = strnew(_file_chooser->value());
    _filtvalue = _file_chooser->filter_value(); // update filter value

    // HANDLE SHOWING 'SaveAs' CONFIRM
    if ( options() & N_Native_File_Chooser::SAVEAS_CONFIRM && type() == N_Native_File_Chooser::BROWSE_SAVE_FILE ) {
      struct stat buf;
      if ( n_stat(_file_chooser->value(), &buf) != -1 ) {
        if ( buf.st_mode & S_IFREG ) {    // Regular file + exists?
          if ( exist_dialog() == 0 ) {
            return(1);
          }
        }
      }
    }
  }

  if ( _file_chooser->count() ) return(0);
  else return(1);
}

const char *N_Native_File_Chooser_NTK_Driver::errmsg() const {
  return(_errmsg ? _errmsg : "No error");
}

const char* N_Native_File_Chooser_NTK_Driver::filename() const {
  if ( _file_chooser->count() > 0 ) {
    return(_file_chooser->value());
  }
  return("");
}

const char* N_Native_File_Chooser_NTK_Driver::filename(int i) const {
  if ( i < _file_chooser->count() )
    return(_file_chooser->value(i+1));  // convert ntk 1 based to our 0 based
  return("");
}

void N_Native_File_Chooser_NTK_Driver::title(const char *val) {
  _file_chooser->label(val);
}

const char *N_Native_File_Chooser_NTK_Driver::title() const {
  return(_file_chooser->label());
}

void N_Native_File_Chooser_NTK_Driver::filter(const char *val) {
  _filter = strfree(_filter);
  _filter = strnew(val);
  parse_filter();
}

const char *N_Native_File_Chooser_NTK_Driver::filter() const {
  return(_filter);
}

int N_Native_File_Chooser_NTK_Driver::filters() const {
  return(_nfilters);
}

void N_Native_File_Chooser_NTK_Driver::filter_value(int val) {
  _filtvalue = val;
}

int N_Native_File_Chooser_NTK_Driver::filter_value() const {
  return _filtvalue;
}

int N_Native_File_Chooser_NTK_Driver::count() const {
  return _file_chooser->count();
}

void N_Native_File_Chooser_NTK_Driver::directory(const char *val) {
  _directory = strfree(_directory);
  _directory = strnew(val);
}

const char *N_Native_File_Chooser_NTK_Driver::directory() const {
  return _directory;
}

// PRIVATE: Convert our filter format to ntk's chooser format
//     FROM                                     TO (NTK)
//     -------------------------                --------------------------
//     "*.cxx"                                  "*.cxx Files(*.cxx)"
//     "C Files\t*.{cxx,h}"                     "C Files(*.{cxx,h})"
//     "C Files\t*.{cxx,h}\nText Files\t*.txt"  "C Files(*.{cxx,h})\tText Files(*.txt)"
//
//     Returns a modified version of the filter that the caller is responsible
//     for freeing with strfree().
//
void N_Native_File_Chooser_NTK_Driver::parse_filter() {
  _parsedfilt = strfree(_parsedfilt);   // clear previous parsed filter (if any)
  _nfilters = 0;
  char *in = _filter;
  if ( !in ) return;

  int has_name = strchr(in, '\t') ? 1 : 0;

  char mode = has_name ? 'n' : 'w';     // parse mode: n=title, w=wildcard
  char wildcard[1024] = "";             // parsed wildcard
  char name[1024] = "";

  // Parse filter user specified
  for ( ; 1; in++ ) {
    /*** DEBUG
    printf("WORKING ON '%c': mode=<%c> name=<%s> wildcard=<%s>\n",
                        *in, mode,     name,     wildcard);
    ***/

    switch (*in) {
      // FINISHED PARSING NAME?
      case '\t':
        if ( mode != 'n' ) goto regchar;
        mode = 'w';
        break;
      // ESCAPE NEXT CHAR
      case '\\':
        ++in;
        goto regchar;
      // FINISHED PARSING ONE OF POSSIBLY SEVERAL FILTERS?
      case '\r':
      case '\n':
      case '\0':
        // APPEND NEW FILTER TO LIST
        if ( wildcard[0] ) {
          // OUT: "name(wild)\tname(wild)"
          char comp[2048];
          snprintf(comp, 2048, "%s%.511s(%.511s)", ((_parsedfilt)?"\t":""),
                                            name, wildcard);
          _parsedfilt = strapp(_parsedfilt, comp);
          _nfilters++;
          //DEBUG printf("DEBUG: PARSED FILT NOW <%s>\n", _parsedfilt);
        }
        // RESET
        wildcard[0] = name[0] = '\0';
        mode = strchr(in, '\t') ? 'n' : 'w';
        // DONE?
        if ( *in == '\0' ) return;      // done
        else continue;                  // not done yet, more filters

      // Parse all other chars
      default:                          // handle all non-special chars
      regchar:                          // handle regular char
        switch ( mode ) {
          case 'n': chrcat(name, *in);     continue;
          case 'w': chrcat(wildcard, *in); continue;
        }
        break;
    }
  }
  //NOTREACHED
}

void N_Native_File_Chooser_NTK_Driver::preset_file(const char* val) {
  _preset_file = strfree(_preset_file);
  _preset_file = strnew(val);
}

const char* N_Native_File_Chooser_NTK_Driver::preset_file() const {
  return _preset_file;
}

int N_Native_File_Chooser_NTK_Driver::exist_dialog() {
  return n_choice("%s", n_cancel, n_ok, NULL, N_Native_File_Chooser::file_exists_message);
}

/**
 \}
 \endcond
 */
