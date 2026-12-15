//
// A Plugin system for NTK, implemented in N_Preferences.cxx.
//
// Copyright 2002-2023 by Matthias Melcher.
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

/* \file
   N_Plugin class . */

#ifndef N_Plugin_H
#  define N_Plugin_H

#  include "N_Preferences.H"


/**
 \brief N_Plugin allows link-time and run-time integration of binary modules.

 N_Plugin and N_Plugin_Manager provide a small and simple solution for
 linking C++ classes at run-time, or optionally linking modules at compile
 time without the need to change the main application.

 N_Plugin_Manager uses static initialization to create the plugin interface
 early during startup. Plugins are stored in a temporary database, organized
 in classes.

 Plugins should derive a new class from N_Plugin as a base:
 \code
 class My_Plugin : public N_Plugin {
 public:
   My_Plugin() : N_Plugin("effects", "blur") { }
   void do_something(...);
 };
 My_Plugin blur_plugin();
 \endcode

 Plugins can be put into modules and either linked before distribution, or loaded
 from dynamically linkable files. An N_Plugin_Manager is used to list and
 access all currently loaded plugins.
 \code
 N_Plugin_Manager mgr("effects");
 int i, n = mgr.plugins();
 for (i=0; i<n; i++) {
   My_Plugin *pin = (My_Plugin*)mgr.plugin(i);
   pin->do_something();
 }
 \endcode
 */
class NTK_EXPORT N_Plugin  {
  N_Preferences::ID id;
public:
  N_Plugin(const char *klass, const char *name);
  virtual ~N_Plugin();
};


/**
 \brief N_Plugin_Manager manages link-time and run-time plugin binaries.
 \see N_Plugin
 */
class NTK_EXPORT N_Plugin_Manager : public N_Preferences {
public:
  N_Plugin_Manager(const char *klass);
  ~N_Plugin_Manager();

  /** \brief Return the number of plugins in the klass.
   */
  int plugins() { return groups(); }
  N_Plugin *plugin(int index);
  N_Plugin *plugin(const char *name);
  N_Preferences::ID addPlugin(const char *name, N_Plugin *plugin);

  static void removePlugin(N_Preferences::ID id);
  static int load(const char *filename);
  static int loadAll(const char *dirpath, const char *pattern=0);
};


#endif // !N_Preferences_H
