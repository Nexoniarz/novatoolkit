//
// Tests for what only Android has: its clipboard and its notifications.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
#ifdef __ANDROID__

#include "test.h"
#include <NTK/N_Input.H>
#include <NTK/N_Notify.H>
#include <NTK/N_Window.H>
#include <NTK/Ntk.H>
#include <NTK/platform.H>
#include <string.h>

TEST(android_clipboard) {
  N_Window w(200, 100);
  N_Input in(10, 10, 180, 30);
  w.end();
  w.show();
  Ntk::wait(0.1);
  const char *text = "za\xc5\xbc\xc3\xb3\xc5\x82\xc4\x87 \xf0\x9f\x98\x80";        // Polish, and an emoji
  Ntk::copy(text, (int)strlen(text), 1);
  CHECK(Ntk::clipboard_contains(Ntk::clipboard_plain_text));
  Ntk::paste(in, 1);
  CHECK_EQ(std::string(in.value()), text);
}

TEST(android_notification) {
  CHECK(N_Notify::available());
  unsigned id = N_Notify::send("NTK", "A test", "Yes|No");
  CHECK(id != 0);
  CHECK_EQ(N_Notify::replace(id, "NTK", "The same one"), id);
  N_Notify::close(id);
}

TEST(android_activity) {
  CHECK(n_android_env() != 0);
  CHECK(n_android_activity() != 0);
}

#endif
