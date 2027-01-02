/*
 * The app's main() on iOS, for n_uikit_app.mm: C++ may not call it.
 *
 * Copyright 2026-2027 by the NovaToolkit authors.
 *
 * This library is free software. Distribution and use rights are outlined in
 * the file "COPYING" which should have been included with this file.
 */

extern int main(int argc, char **argv);
int n_uikit_call_main(int argc, char **argv) { return main(argc, argv); }
