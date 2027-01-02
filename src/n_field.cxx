//
// The text field that has the keyboard. See n_field.h.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include "n_field.h"
#include <NTK/N_Input_.H>
#include <NTK/N_Text_Buffer.H>
#include <NTK/N_Text_Editor.H>
#include <algorithm>
#include <stdlib.h>

static const int AROUND = 1000;                   // bytes, each way

static bool in_letter(char c) { return (c & 0xc0) == 0x80; }

static int start(const char *s, int i) { while (i > 0 && in_letter(s[i])) i--; return i; }       // of the letter there

static bool editor_selection(N_Text_Editor *e, int &a, int &b) {
  if (!e || !e->active_r() || !e->buffer()) return false;
  if (!e->buffer()->selection_position(&a, &b)) a = b = e->insert_position();
  return true;
}

N_Field_Kind n_field(N_Widget *w, std::string &before, std::string &selected, std::string &after) {
  before.clear(); selected.clear(); after.clear();
  int a, b;
  if (N_Input_ *in = dynamic_cast<N_Input_ *>(w)) {
    int t = in->input_type();
    if (in->readonly() || !in->active_r()) return N_FIELD_NONE;
    if (t == NTK_SECRET_INPUT) return N_FIELD_PASSWORD;
    a = std::min(in->insert_position(), in->mark());
    b = std::max(in->insert_position(), in->mark());
    const char *s = in->value();
    int n = in->size(), from = start(s, std::max(0, a - AROUND)), to = start(s, std::min(n, b + AROUND));
    before.assign(s + from, a - from);
    selected.assign(s + a, start(s, std::min(b, a + AROUND)) - a);
    after.assign(s + b, to - b);
    return t == NTK_INT_INPUT ? N_FIELD_INT : t == NTK_FLOAT_INPUT ? N_FIELD_FLOAT :
           (t & NTK_MULTILINE_INPUT) == NTK_MULTILINE_INPUT ? N_FIELD_LINES : N_FIELD_LINE;
  }
  N_Text_Editor *e = dynamic_cast<N_Text_Editor *>(w);
  if (!editor_selection(e, a, b)) return N_FIELD_NONE;
  N_Text_Buffer *buf = e->buffer();
  char *p = buf->text_range(buf->utf8_align(std::max(0, a - AROUND)), a), *q = buf->text_range(a, buf->utf8_align(std::min(b, a + AROUND))),
       *r = buf->text_range(b, buf->utf8_align(std::min(buf->length(), b + AROUND)));
  before = p; selected = q; after = r;
  free(p); free(q); free(r);
  return N_FIELD_LINES;
}

bool n_field_delete(N_Widget *w, int before, int after) {
  if (before <= 0 && after <= 0) return false;
  before = std::max(before, 0);
  after = std::max(after, 0);
  int a, b;
  if (N_Input_ *in = dynamic_cast<N_Input_ *>(w)) {
    if (in->readonly() || !in->active_r()) return false;
    a = std::min(in->insert_position(), in->mark());
    b = std::max(in->insert_position(), in->mark());
    const char *s = in->value();
    int from = start(s, std::max(0, a - before)), to = std::min(in->size(), b + std::min(after, in->size()));
    while (to < in->size() && in_letter(s[to])) to++;
    std::string kept(s + a, b - a);
    in->replace(from, to, kept.c_str(), (int)kept.size());
    in->insert_position(from + (int)kept.size(), from);
    return true;
  }
  N_Text_Editor *e = dynamic_cast<N_Text_Editor *>(w);
  if (!editor_selection(e, a, b)) return false;
  N_Text_Buffer *buf = e->buffer();
  int to = std::min(buf->length(), b + std::min(after, buf->length()));
  if (to < buf->length() && buf->utf8_align(to) != to) to = buf->next_char(buf->utf8_align(to));
  if (to > b) buf->remove(b, to);
  int from = buf->utf8_align(std::max(0, a - before));
  if (from < a) buf->remove(from, a);
  if (a == b) e->insert_position(from);
  e->show_insert_position();
  e->set_changed();
  if (e->when() & NTK_WHEN_CHANGED) e->do_callback(NTK_REASON_CHANGED);
  return true;
}
