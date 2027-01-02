//
// Fingers and pens on Windows: WM_POINTER, which came with Windows 8.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifndef n_win32_pointer_h
#define n_win32_pointer_h

#include <winsock2.h>
#include <windows.h>

bool n_win32_pointer(HWND hwnd, UINT message, WPARAM wParam);    // true: that was all of it

#endif
