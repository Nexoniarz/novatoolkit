//
// Android header file for NTK. Include <NTK/platform.H> instead.
//
// Copyright 2026 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#if !defined(NTK_PLATFORM_H)
#  error "Never use <NTK/android.H> directly; include <NTK/platform.H> instead."
#endif

// What a window or an offscreen is drawn on
typedef struct n_android_canvas *Window;

/** Whether windows with a title bar that can be resized fill the screen, as
  apps do on a phone (the default). Without it they keep the size the app
  gave them. */
extern NTK_EXPORT void n_android_fill_screen(bool on);

struct _JNIEnv;
/** The JNIEnv of this thread. */
extern NTK_EXPORT struct _JNIEnv *n_android_env();
/** The app's activity (a local reference; delete it), or 0 while there is none. */
extern NTK_EXPORT class _jobject *n_android_activity();
