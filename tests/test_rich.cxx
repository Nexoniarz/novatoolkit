// N_Rich_Editor
#include "test.h"
#include <NTK/N_Double_Window.H>
#include <NTK/N_Rich_Editor.H>
#include <NTK/N_RGB_Image.H>
#include <stdio.h>
#include <stdlib.h>

typedef N_Rich_Editor R;

static std::string text(const R &e) { char *t = e.buffer()->text(); std::string s(t); free(t); return s; }

static std::string show_runs(const R &e) {       // "marks/heading:text|..."
  std::ostringstream s;
  for (const R::Run &r : e.runs()) s << r.format.marks << "/" << r.format.heading << ":" << r.text << "|";
  return s.str();
}

TEST(rich_reads_html) {
  R e(0, 0, 300, 200);
  e.html("<h1>Title</h1>\n<p>Some <b>bold <i>both</i></b> text &amp; more&nbsp;x</p>\n"
         "<ul><li>one</li><li>two<ol><li>in</li></ol></li></ul><script>no</script><p>a<br>b</p>");
  CHECK_EQ(text(e), "Title\nSome bold both text & more x\n\xe2\x80\xa2 one\n\xe2\x80\xa2 two\n  1. in\na\nb");
  CHECK_EQ(e.format_at(0).heading, 1);
  CHECK_EQ(e.format_at(6).heading, 0);
  CHECK_EQ(e.format_at(11).marks, (unsigned)R::BOLD);
  CHECK_EQ(e.format_at(16).marks, (unsigned)(R::BOLD | R::ITALIC));
  e.html("<a href=\"http://x/?a=1&amp;b=2\">l</a><span style=\"color: #102030; font-weight:bold\">c</span>");
  CHECK_EQ(e.format_at(0).link, "http://x/?a=1&b=2");
  CHECK_EQ(e.format_at(1).color, n_rgb_color(0x10, 0x20, 0x30));
  CHECK_EQ(e.format_at(1).marks, (unsigned)R::BOLD);
}

TEST(rich_reads_markdown) {
  R e(0, 0, 300, 200);
  e.markdown("# Title\n\nSome **bold** and *it* and `a*b`, ***both***, snake_case_name, 2 * 3 * 4\nsame [link](http://x) line\n\n- one\n- two\n  1. in\n\nend\n");
  CHECK_EQ(text(e), "Title\nSome bold and it and a*b, both, snake_case_name, 2 * 3 * 4 same link line\n"
                    "\xe2\x80\xa2 one\n\xe2\x80\xa2 two\n  1. in\nend");
  CHECK_EQ(e.format_at(11).marks, (unsigned)R::BOLD);
  CHECK_EQ(e.markdown(), "# Title\n\nSome **bold** and *it* and `a*b`, ***both***, snake\\_case\\_name, 2 \\* 3 \\* 4 same [link](http://x) line\n\n- one\n- two\n  1. in\n\nend\n");
}

// What is written can be read again, whatever the text is.
TEST(rich_round_trips) {
  R e(0, 0, 300, 200), f(0, 0, 300, 200), g(0, 0, 300, 200);
  static const char *WORDS[] = { "a", "word", " ", "  ", "*", "**", "_", "`", "<b>", "&amp;", "&", "#", "- ", "1. ", "[x](y)", "\\", "~~",
                                 "\xc5\xbc\xc3\xb3\xc5\x82w", "\n", "\n", "\n\n", ".", "+", ">", "\xe2\x80\xa2 ", "\"" };
  srand(7);
  for (int round = 0; round < 3000; round++) {
    std::vector<R::Run> in;
    int level = 0;
    for (int n = rand() % 9; n >= 0; n--) {
      R::Run r;
      r.text = WORDS[rand() % (sizeof(WORDS) / sizeof(*WORDS))];
      if (rand() % 2) r.format.marks = rand() % 32;
      if (rand() % 8 == 0) r.format.link = "http://x/?a&b=\"1\"";
      if (rand() % 8 == 0) r.format.color = n_rgb_color(1, 2, 3);
      if (!in.empty() && in.back().text[in.back().text.size() - 1] == '\n') level = rand() % 4;
      r.format.heading = level;
      if (r.text[0] == '\n') { int h = level; r.format = N_Text_Format(); r.format.heading = h; }
      in.push_back(r);
    }
    e.runs(in);
    // Lists are put in order on the way (numbers, odd indents): then only the
    // second time has to be exact.
    bool lists = text(e).find("\xe2\x80\xa2") != std::string::npos || text(e).find("1.") != std::string::npos;
    for (int md = 0; md < 2; md++) {
      auto again = [md](R &from, R &to) {
        if (md) to.markdown(from.markdown().c_str()); else to.html(from.html().c_str());
      };
      R *a = &e, *b = &f;
      if (lists) { again(e, g); a = &g; }
      again(*a, *b);
      if (text(*a) != text(*b) || a->html() != b->html()) {
        check_failed(__FILE__, __LINE__, (md ? "markdown: " : "html: ") + show_runs(*a) + "\n  as " + show_runs(*b) +
                     "\n  from " + (md ? a->markdown() : a->html()));
        return;
      }
    }
  }
}

TEST(rich_survives_garbage) {
  R e(0, 0, 300, 200);
  static const char *BITS[] = { "<", ">", "</", "<b", "<li>", "<ul>", "</ul>", "&", "&#", "&#x;", ";", "\"", "='", "<!--", "-->", "<br>", "<pre>", "\n",
                                "**", "*", "_", "`", "[", "](", ")", "```", "# ", "- ", "  ", "x", "\\", "<a href=", "<span style=\"color:", "\xff", "</p>", "<h2>" };
  srand(3);
  for (int i = 0; i < 20000; i++) {
    std::string s;
    for (int n = rand() % 14; n >= 0; n--) s += BITS[rand() % (sizeof(BITS) / sizeof(*BITS))];
    e.html(s.c_str());
    e.markdown(s.c_str());
  }
  e.markdown(std::string(20000, '[').c_str());
  e.markdown(std::string(20000, '*').c_str());
  CHECK(true);
}

TEST(rich_typing_and_undo) {
  N_Double_Window win(320, 240);
  R *e = new R(10, 10, 300, 220);
  win.end();
  show(&win);
  e->take_focus();
  int calls = 0;
  e->format_changed.connect([&] { calls++; });
  type(&win, "one ");
  key(&win, 'b', NTK_COMMAND, "\2");
  CHECK(e->has(R::BOLD));
  type(&win, "two");
  key(&win, 'b', NTK_COMMAND, "\2");
  type(&win, " x");
  CHECK_EQ(show_runs(*e), "0/0:one |1/0:two|0/0: x|");
  CHECK(calls > 5);
  e->heading(1);
  CHECK_EQ(show_runs(*e), "0/1:one |1/1:two|0/1: x|");
  key(&win, NTK_Enter);
  type(&win, "p");
  CHECK_EQ(show_runs(*e), "0/1:one |1/1:two|0/1: x\n|0/0:p|");   // a heading ends with its line
  key(&win, NTK_BackSpace);
  key(&win, NTK_BackSpace);
  CHECK_EQ(show_runs(*e), "0/1:one |1/1:two|0/1: x|");
  e->buffer()->select(0, 5);
  e->toggle(R::ITALIC);
  CHECK_EQ(show_runs(*e), "2/1:one |3/1:t|1/1:wo|0/1: x|");
  std::string end = show_runs(*e);
  int steps = 0;
  while (e->can_undo() && steps < 100) { key(&win, 'z', NTK_COMMAND, "\x1a"); steps++; }
  CHECK_EQ(text(*e), "");
  CHECK(steps > 5);
  while (steps-- > 0) e->redo();
  CHECK_EQ(show_runs(*e), end);
  CHECK(!e->can_redo());
}

TEST(rich_lists) {
  N_Double_Window win(320, 240);
  R *e = new R(10, 10, 300, 220);
  win.end();
  show(&win);
  e->take_focus();
  type(&win, "a");
  e->list(true, true);
  CHECK(e->in_list());
  key(&win, NTK_Enter);
  type(&win, "b");
  CHECK_EQ(text(*e), "1. a\n2. b");
  key(&win, NTK_Enter);
  key(&win, NTK_Enter);                            // an empty item ends the list
  CHECK_EQ(text(*e), "1. a\n2. b\n");
  e->buffer()->select(0, e->buffer()->length());
  e->list(true);
  CHECK_EQ(text(*e), "\xe2\x80\xa2 a\n\xe2\x80\xa2 b\n");
  e->list(false);
  CHECK_EQ(text(*e), "a\nb\n");
  e->undo();
  e->undo();
  CHECK_EQ(text(*e), "1. a\n2. b\n");
}

// Any edits, undone, give the old text and formats; redone, the new ones.
TEST(rich_undo_random) {
  N_Double_Window win(320, 240);
  R *e = new R(10, 10, 300, 220);
  win.end();
  show(&win);
  e->take_focus();
  e->markdown("# Head\n\nsome **bold** text\n\n- item\n");
  std::string start = show_runs(*e);
  srand(11);
  for (int i = 0; i < 1500; i++) {
    int len = e->buffer()->length(), a = rand() % (len + 1), b = rand() % (len + 1);
    a = e->buffer()->utf8_align(a); b = e->buffer()->utf8_align(b);
    if (rand() % 3 == 0) e->buffer()->select(a < b ? a : b, a < b ? b : a); else e->buffer()->unselect();
    e->insert_position(a);
    switch (rand() % 13) {
      case 0: case 1: type(&win, "ab c"); break;
      case 2: key(&win, NTK_Enter); break;
      case 3: key(&win, NTK_BackSpace); break;
      case 4: e->toggle((R::Mark)(1 << rand() % 5)); type(&win, "m"); break;
      case 5: e->heading(rand() % 4); break;
      case 6: e->list(rand() % 2, rand() % 2); break;
      case 7: e->link(rand() % 2 ? "u" : ""); break;
      case 8: if (rand() % 2) e->undo(); else e->redo(); break;
      case 9: e->table(rand() % 3 + 1, rand() % 2 + 1); break;
      case 10: e->picture("none", "p"); break;
      case 11: key(&win, NTK_Tab, rand() % 2 ? NTK_SHIFT : 0, "\t"); break;
      case 12: e->insert_html(rand() % 2 ? "<table><tr><td>a</td><td>b</td></tr></table>" : "<p>x</p><h1>y</h1><p>z</p>"); break;
    }
    std::string t;
    for (const R::Run &r : e->runs()) t += r.text;
    if (t != text(*e)) { check_failed(__FILE__, __LINE__, "text and formats differ"); return; }
    for (int p = 0; p + 1 < e->buffer()->length(); p++)
      if (e->buffer()->byte_at(p) != '\n' && (e->format_at(p).heading != e->format_at(p + 1).heading || e->format_at(p).row != e->format_at(p + 1).row)) {
        check_failed(__FILE__, __LINE__, "two kinds in a line: " + std::to_string(i) + " " + show_runs(*e));
        return;
      }
  }
  std::string end = show_runs(*e);
  while (e->redo()) {}
  std::string last = show_runs(*e);
  int n = 0;
  while (e->undo()) n++;
  if (n < 1000) CHECK_EQ(show_runs(*e), start);
  while (e->redo()) {}
  CHECK_EQ(show_runs(*e), last);
}

// ------------------------------------------------------------------ pictures, tables, clipboard

static N_Image *square(const std::string &src) {   // "40x30"
  int w = 0, h = 0;
  if (sscanf(src.c_str(), "%dx%d", &w, &h) != 2) return 0;
  N_RGB_Image *i = new N_RGB_Image(new uchar[w * h * 3](), w, h, 3);
  i->alloc_array = 1;
  return i;
}

static void settle() { for (int i = 0; i < 5; i++) Ntk::wait(0.01); }

static int top_of(R *e, int pos) { int x = 0, y = -1; e->position_to_xy(pos, &x, &y); return y; }

TEST(rich_line_heights) {
  N_Double_Window win(320, 240);
  R *e = new R(10, 10, 300, 220);
  win.end();
  show(&win);
  e->html("<p>a</p><h1>b</h1><p>c</p><p>d</p>");
  settle();
  int a = top_of(e, 2) - top_of(e, 0), b = top_of(e, 4) - top_of(e, 2), c = top_of(e, 6) - top_of(e, 4);
  CHECK(a == c);
  CHECK(b > a + 4);
  for (int p = 0; p < 8; p += 2)                   // clicks find the line they are on
{ click_at(&win, 200, top_of(e, p) + 3); CHECK_EQ(e->insert_position(), p + 1); }
  // the end can be seen, however the heights are mixed, and no further
  std::string s;
  for (int i = 0; i < 80; i++) s += i % 5 ? "<p>text</p>" : "<h1>head</h1>";
  e->html(s.c_str());
  e->insert_position(e->buffer()->length());
  e->show_insert_position();
  settle();
  int y = top_of(e, e->buffer()->length());
  CHECK(y > 120 && y < 225);
  e->insert_position(0);
  e->show_insert_position();
  settle();
  CHECK(top_of(e, 0) >= 10 && top_of(e, 0) < 30);
  e->take_focus();
  int last = -1;
  for (int i = 0; i < 100 && last != e->insert_position(); i++) {
    last = e->insert_position();
    key(&win, NTK_Page_Down);
    settle();
    int at = top_of(e, e->insert_position());
    if (at < 10 || at > 225) check_failed(__FILE__, __LINE__, "the cursor is out of view");
  }
  CHECK(last > e->buffer()->length() - 8);
}

TEST(rich_scrolls_by_pixels) {
  struct P : R {
    P(int X, int Y, int W, int H) : R(X, Y, W, H) {}
    bool by(int dy) { return scroll_pixels(dy); }
  };
  N_Double_Window win(320, 240);
  P *e = new P(10, 10, 300, 220);
  win.end();
  e->load_image = square;
  show(&win);
  std::string s = "<p>a</p><p><img src=\"40x400\" alt=\"tall\"></p>";
  for (int i = 0; i < 40; i++) s += "<p>text</p>";
  e->html(s.c_str());
  settle();
  int y = top_of(e, 0);
  CHECK(!e->by(-5));                               // at the top
  CHECK(e->by(7));
  settle();
  CHECK_EQ(top_of(e, 0), y - 7);
  int pic = top_of(e, 2);
  for (int i = 0; i < 8; i++) { CHECK(e->by(20)); settle(); CHECK_EQ(top_of(e, 2), pic - 20 * (i + 1)); }
  CHECK(e->by(-167));
  settle();
  CHECK_EQ(top_of(e, 0), y);
  for (int i = 0; i < 1000 && e->by(13); i++) settle();
  int end = top_of(e, e->buffer()->length());
  CHECK(end > 120 && end < 225);                   // the last line is in view, whole
  while (e->by(-17)) {}
  settle();
  CHECK_EQ(top_of(e, 0), y);
  Ntk::e_dy = 1;                                   // the wheel, and a click where it went
  Ntk::e_x = 100; Ntk::e_y = 100;
  e->handle(NTK_MOUSEWHEEL);
  settle();
  CHECK(top_of(e, 2) < pic);
  Ntk::e_dy = 0;
  click_at(&win, 250, 100);
  CHECK_EQ(e->insert_position(), 5);
}

TEST(rich_pictures) {
  N_Double_Window win(320, 240);
  R *e = new R(10, 10, 300, 220);
  win.end();
  e->load_image = square;
  show(&win);
  e->html("<p>a<img src=\"40x60\" alt=\"A &amp; b\">b</p><p>c</p>");
  CHECK_EQ(text(*e), "a\xef\xbf\xbc" "b\nc");
  CHECK_EQ(e->format_at(1).image, "40x60");
  CHECK_EQ(e->format_at(1).alt, "A & b");
  settle();
  CHECK(top_of(e, 6) - top_of(e, 0) >= 60);
  int x0, x1, y;
  e->position_to_xy(1, &x0, &y);
  e->position_to_xy(4, &x1, &y);
  CHECK_EQ(x1 - x0, 40);
  CHECK_EQ(e->html(), "<p>a<img src=\"40x60\" alt=\"A &amp; b\">b</p>\n<p>c</p>\n");
  CHECK_EQ(e->markdown(), "a<img src=\"40x60\" alt=\"A &amp; b\">b\n\nc\n");
  e->markdown("x ![pic](2000x500) y");            // too wide: made to fit
  CHECK_EQ(e->markdown(), "x ![pic](2000x500) y\n");
  settle();
  e->position_to_xy(2, &x0, &y);
  e->position_to_xy(5, &x1, &y);
  CHECK(x1 - x0 < 300 && x1 - x0 > 200);
  e->insert_position(5);                          // typed beside it: text
  e->take_focus();
  type(&win, "z");
  CHECK_EQ(e->format_at(5).image, "");
  e->picture("nothing", "missing");               // a box in its place
  settle();
  CHECK_EQ(e->format_at(6).image, "nothing");
  e->undo();
  CHECK_EQ(text(*e), "x \xef\xbf\xbcz y");
}

TEST(rich_tables) {
  N_Double_Window win(420, 240);
  R *e = new R(10, 10, 400, 220);
  win.end();
  show(&win);
  const char *md = "before\n\n| **a** | b\\|c |\n| --- | --- |\n| longer text | |\n\nafter\n";
  e->markdown(md);
  CHECK_EQ(text(*e), "before\na\tb|c\nlonger text\t\nafter");
  CHECK(e->format_at(7).row && e->format_at(7).marks == R::BOLD && !e->format_at(0).row && !e->format_at(26).row);
  std::string out = e->markdown();
  e->markdown(out.c_str());
  CHECK_EQ(e->markdown(), out);
  CHECK_EQ(e->html(), "<p>before</p>\n<table>\n<tr><td><b>a</b></td><td><b>b|c</b></td></tr>\n"
                      "<tr><td>longer text</td><td></td></tr>\n</table>\n<p>after</p>\n");
  settle();
  int x0, x1, y;
  e->position_to_xy(9, &x0, &y);                  // the second column starts at the same place
  e->position_to_xy(25, &x1, &y);
  CHECK_EQ(x0, x1);
  // from other programs: newlines and blocks in cells
  e->html("<table>\n <tbody>\n <tr>\n <td> <p>1</p> <p>2</p> </td>\n <td>3<br>4</td>\n </tr>\n <tr><td>5</td><td>6</td></tr>\n</tbody></table>\n<p>x</p>");
  CHECK_EQ(text(*e), "1 2\t3 4\n5\t6\nx");
  // the keyboard
  e->html("<p>t</p>");
  e->take_focus();
  e->insert_position(1);
  e->table(2, 1);
  CHECK(e->in_table());
  type(&win, "a");
  key(&win, NTK_Tab);
  type(&win, "b");
  key(&win, NTK_Tab);                             // a new row
  type(&win, "c");
  CHECK_EQ(text(*e).substr(0, 8), "t\na\tb\nc\t");
  key(&win, NTK_Tab, NTK_SHIFT);
  key(&win, NTK_Tab, NTK_SHIFT);
  type(&win, "d");
  CHECK_EQ(text(*e).substr(0, 9), "t\na\tdb\nc\t");
  key(&win, NTK_Home);
  key(&win, NTK_Tab);
  key(&win, NTK_BackSpace);                       // cells aren't joined
  CHECK_EQ(text(*e).substr(0, 9), "t\na\tdb\nc\t");
  std::string end = show_runs(*e);
  int n = 0;
  while (e->undo()) n++;
  CHECK_EQ(text(*e), "t");
  while (n--) e->redo();
  CHECK_EQ(show_runs(*e), end);
}

TEST(rich_cells_wrap) {
  N_Double_Window win(320, 300);
  R *e = new R(10, 10, 300, 280);
  win.end();
  show(&win);
  e->take_focus();
  // "Z" ends a long text in the second of three cells
  e->html("<p>before</p><table><tr><td>one</td><td>many words that need a lot more room than there is in this cell Z</td><td>end</td></tr>"
          "<tr><td>a</td><td>b</td><td>c</td></tr></table><p>after</p>");
  settle();
  std::string t = text(*e);
  int first = (int)t.find("many"), z = (int)t.find("Z"), third = (int)t.find("end"), row2 = (int)t.find("a\tb");
  int x0, y0, x1, y1, x2, y2, x3, y3;
  e->position_to_xy(first, &x0, &y0);
  e->position_to_xy(z, &x1, &y1);
  e->position_to_xy(third, &x2, &y2);
  e->position_to_xy(row2, &x3, &y3);
  CHECK(y1 > y0 + 10);                            // below, in its own column
  CHECK(x1 < x2 && x1 >= x0);
  CHECK_EQ(y2, y0);                               // the cells start side by side
  CHECK(x2 + 20 < 310);                           // all of it fits
  CHECK(y3 > y1);                                 // the next row is below all of it
  // every place can be clicked, and is where the cursor then stands
  for (int p = first; p < third + 3; p = e->buffer()->next_char(p)) {
    int x, y, X, Y;
    e->position_to_xy(p, &x, &y);
    click_at(&win, x, y + 8);
    e->position_to_xy(e->insert_position(), &X, &Y);
    if (e->insert_position() != p || X != x || Y != y) {
      check_failed(__FILE__, __LINE__, "clicked " + std::to_string(p) + ", got " + std::to_string(e->insert_position()));
      break;
    }
  }
  // down through the cell, line by line, then into the next row and out; and back
  e->insert_position(first + 2);
  int steps = 0, last_y = y0;
  while (e->insert_position() < row2 && steps++ < 20) {
    key(&win, NTK_Down);
    int x, y;
    e->position_to_xy(e->insert_position(), &x, &y);
    CHECK(y > last_y);
    last_y = y;
  }
  CHECK(steps > 2 && steps < 20);
  CHECK_EQ(e->insert_position(), row2 + 2 + 1);
  while (steps--) key(&win, NTK_Up);
  CHECK_EQ(e->insert_position(), first + 2);
  key(&win, NTK_Up);
  CHECK(e->insert_position() <= 6);
  // rows aren't joined with each other or with text; empty ones go
  std::string was = text(*e);
  e->insert_position(row2);
  key(&win, NTK_BackSpace);
  e->insert_position((int)was.find("after"));
  key(&win, NTK_BackSpace);
  CHECK_EQ(text(*e), was);
  key(&win, NTK_Enter);                           // at the last row's end: a new one
  CHECK_EQ(text(*e).size(), was.size() + 3);
  key(&win, NTK_BackSpace);
  CHECK_EQ(text(*e), was);
  // narrower: it wraps more
  win.size(220, 300);
  e->size(200, 280);
  settle();
  e->position_to_xy(row2, &x3, &y1);
  CHECK(y1 > y3);
}

// Tables of any content are read as they were written.
TEST(rich_tables_round_trip) {
  static const char *WORDS[] = { "a", "word", "|", "*", "`", "\\", "<b>", "&amp;", "#", "- ", "1. ", "--", "x y", "\xc5\xbc" };
  R e(0, 0, 300, 200), f(0, 0, 300, 200);
  srand(3);
  for (int round = 0; round < 1500; round++) {
    std::vector<R::Run> in;
    R::Run r;
    r.text = "p\n";
    if (rand() % 2) in.push_back(r);
    int cols = rand() % 3 + 1;
    for (int i = rand() % 3 + 1; i > 0; i--)
      for (int c = 1; c <= cols; c++) {
        R::Run w;
        w.format.row = true;
        std::string t;
        for (int k = rand() % 3; k > 0; k--) t += WORDS[rand() % 14];
        while (!t.empty() && t[t.size() - 1] == ' ') t.erase(t.size() - 1);
        if (!t.empty()) { R::Run m = w; m.text = t; if (rand() % 3 == 0) m.format.marks = rand() % 32; in.push_back(m); }
        w.text = c < cols ? "\t" : "\n";
        in.push_back(w);
      }
    r.text = "after";
    in.push_back(r);
    e.runs(in);
    f.html(e.html().c_str());
    if (f.html() != e.html() || text(f) != text(e)) { check_failed(__FILE__, __LINE__, "html: " + e.html() + "\n" + f.html() + "[" + text(e) + "][" + text(f) + "]"); return; }
    f.markdown(e.markdown().c_str());
    if (text(f) != text(e)) { check_failed(__FILE__, __LINE__, "markdown: " + e.markdown() + "\n" + f.markdown()); return; }
  }
}

TEST(rich_clipboard) {
  N_Double_Window win(420, 240);
  R *e = new R(10, 10, 400, 220);
  win.end();
  show(&win);
  e->take_focus();
  e->html("<p>a<b>bc</b>d</p><table><tr><td>1</td><td>2</td></tr></table><p>end</p>");
  e->buffer()->select(0, 4);
  key(&win, 'c', NTK_COMMAND, "\3");
  CHECK(Ntk::clipboard_contains(Ntk::clipboard_html));
  e->buffer()->unselect();
  e->insert_position(e->buffer()->length());
  key(&win, 'v', NTK_COMMAND, "\x16");
  settle();
  CHECK_EQ(show_runs(*e), "0/0:a|1/0:bc|0/0:d\n|0/0:1\t2\n|0/0:enda|1/0:bc|0/0:d|");
  e->undo();
  key(&win, 'v', NTK_COMMAND | NTK_SHIFT, "\x16");    // without formats
  settle();
  CHECK_EQ(show_runs(*e), "0/0:a|1/0:bc|0/0:d\n|0/0:1\t2\n|0/0:endabcd|");
  e->undo();
  // a table into the middle of a line gets lines of its own
  e->buffer()->select(5, 9);
  key(&win, 'c', NTK_COMMAND, "\3");
  e->buffer()->unselect();
  e->insert_position(10);
  key(&win, 'v', NTK_COMMAND, "\x16");
  settle();
  CHECK_EQ(text(*e), "abcd\n1\t2\ne\n1\t2\nnd");
  CHECK(!e->format_at(9).row && e->format_at(11).row && !e->format_at(15).row);
  // lines into a cell become one
  e->buffer()->select(0, 4);
  Ntk::copy("x\ny", 3, 1);
  CHECK(!Ntk::clipboard_contains(Ntk::clipboard_html));
  e->buffer()->unselect();
  e->insert_position(5);
  key(&win, 'v', NTK_COMMAND, "\x16");
  settle();
  CHECK_EQ(text(*e), "abcd\nx y1\t2\ne\n1\t2\nnd");
}

// A text widget that gets another text, or none, starts over.
TEST(text_changes_its_buffer) {
  N_Double_Window win(220, 160);
  N_Text_Buffer a, b;
  N_Text_Editor e(10, 10, 200, 140);
  win.end();
  e.wrap_mode(N_Text_Display::WRAP_AT_BOUNDS, 0);
  e.buffer(&a);
  show(&win);
  std::string s;
  for (int i = 0; i < 60; i++) s += "some words to wrap \xe2\x82\xac in a line\n";
  a.text(s.c_str());
  e.insert_position(a.length());
  e.show_insert_position();
  settle();
  b.text("short");
  e.buffer(&b);
  settle();
  CHECK_EQ(e.insert_position(), 0);
  int x = 0, y = 0;
  CHECK(e.position_to_xy(5, &x, &y) && y < 30);
  a.append("not shown");
  e.buffer((N_Text_Buffer *)0);
  settle();
  e.buffer(&a);
  settle();
  CHECK(e.position_to_xy(0, &x, &y) && y < 30);
}
