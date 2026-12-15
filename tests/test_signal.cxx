// N_Signal and N_Widget::on()
#include "test.h"
#include <NTK/N_Button.H>
#include <NTK/N_Box.H>
#include <NTK/N_Signal.H>

TEST(signal_calls_everyone_in_order) {
  N_Signal<int> s;
  std::string log;
  s.connect([&](int v) { log += "a" + std::to_string(v); });
  int b = s.connect([&](int v) { log += "b" + std::to_string(v); });
  s.emit(1);
  s.disconnect(b);
  s.emit(2);
  CHECK_EQ(log, "a1b1a2");
}

TEST(signal_ends_with_its_owner) {
  N_Signal<> s;
  int n = 0;
  N_Box *box = new N_Box(0, 0, 10, 10);
  s.connect(box, [&] { n++; });
  s.emit();
  delete box;
  s.emit();
  CHECK_EQ(n, 1);
  CHECK(s.empty());
}

TEST(signal_can_change_while_emitting) {
  N_Signal<> *s = new N_Signal<>;
  int late = 0, second = 0, id = 0;
  s->connect([&] { s->disconnect(id); s->connect([&] { late++; }); });
  id = s->connect([&] { second++; });
  s->emit();
  CHECK_EQ(second, 0);          // disconnected before its turn
  CHECK_EQ(late, 0);            // connected during the emit: next time
  s->clear();
  s->connect([&] { delete s; s = 0; });
  s->connect([&] { second++; });
  s->emit();
  CHECK(!s);
  CHECK_EQ(second, 0);
}

TEST(on_takes_a_lambda) {
  N_Window win(100, 100);
  N_Button *b = new N_Button(0, 0, 100, 40, "Go");
  win.end();
  int n = 0;
  b->on([&n] { n++; });
  show(&win);
  click(b);
  CHECK_EQ(n, 1);
  b->on([&n] { n += 10; });     // replaces the first
  click(b);
  CHECK_EQ(n, 11);
}

TEST(on_frees_the_lambda) {
  std::shared_ptr<int> p = std::make_shared<int>(0);
  N_Box *a = new N_Box(0, 0, 1, 1);
  a->on([p] { ++*p; });
  CHECK_EQ(p.use_count(), 2);
  // deletes its own widget, then still uses what it captured
  a->on([p, a] { delete a; *p = (int)p.use_count(); });
  CHECK_EQ(p.use_count(), 2);
  a->do_callback();
  CHECK_EQ(*p, 2);
  CHECK_EQ(p.use_count(), 1);
}
