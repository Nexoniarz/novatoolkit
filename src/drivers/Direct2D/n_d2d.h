// What the rest of NTK for Windows calls of the Direct2D driver (N_D2D_Graphics_Driver.cxx).
#ifndef n_d2d_h
#define n_d2d_h
#include <windows.h>

void n_d2d_flush();                              // puts what was drawn into the device context
void n_d2d_forget(HGDIOBJ bitmap);               // this bitmap is about to go
void n_d2d_add_font_file(const wchar_t *path);   // DirectWrite doesn't see AddFontResourceEx()'s private fonts

#endif
