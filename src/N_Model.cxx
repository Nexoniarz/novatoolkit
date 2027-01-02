//
// N_Model: rows of data, apart from the widget that shows them.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <NTK/N_Model.H>
#include <NTK/n_utf8.h>
#include <algorithm>
#include <string.h>

// ------------------------------------------------------------------ N_Model

N_Model::~N_Model() {}
int N_Model::columns() const { return 1; }
N_Image *N_Model::image(int, int) const { return 0; }
bool N_Model::draggable(int) const { return false; }
bool N_Model::can_drop(const std::vector<int> &, int, N_Drop_Place) const { return false; }
bool N_Model::drop(const std::vector<int> &, int, N_Drop_Place) { return false; }
bool N_Model::editable(int, int) const { return false; }
bool N_Model::set_text(int, int, const std::string &) { return false; }
bool N_Model::can_sort() const { return false; }
void N_Model::sort(int, bool) {}
int N_Model::sort_column() const { return -1; }
bool N_Model::sort_descending() const { return false; }
bool N_Model::is_tree() const { return false; }
int N_Model::depth(int) const { return 0; }
bool N_Model::expandable(int) const { return false; }
bool N_Model::expanded(int) const { return false; }
void N_Model::expand(int, bool) {}

// Which columns can be edited, for the models that keep their own data.
static void allow(std::vector<char> &e, int columns, int column, bool on) {
  e.resize(columns, 0);
  for (int c = 0; c < columns; c++) if (column < 0 || c == column) e[c] = on;
}
static bool allowed(const std::vector<char> &e, int column) {
  return column >= 0 && column < (int)e.size() && e[column];
}

int N_Model::compare(int a, int b, int column) const {
  const char *x = text_ref(a, column), *y = text_ref(b, column);   // (no copies, if it can)
  if (x && y) return compare_text(x, y);
  return compare_text(text(a, column).c_str(), text(b, column).c_str());
}

// The next character of s, lower case; moves s on.
static unsigned next_lower(const char *&s, const char *end) {
  unsigned char c = (unsigned char)*s;
  if (c < 0x80) { s++; return c >= 'A' && c <= 'Z' ? c + 32 : c; }
  int len = 1;
  unsigned u = n_utf8decode(s, end, &len);
  s += len > 0 ? len : 1;
  return (unsigned)n_tolower(u);
}

static bool digit(char c) { return c >= '0' && c <= '9'; }

int N_Model::compare_text(const char *a, const char *b) {
  const char *a0 = a, *b0 = b, *ae = a + strlen(a), *be = b + strlen(b);
  while (a < ae && b < be) {
    if (digit(*a) && digit(*b)) {              // numbers compare by value, any length
      while (a < ae && *a == '0') a++;
      while (b < be && *b == '0') b++;
      const char *as = a, *bs = b;
      while (a < ae && digit(*a)) a++;
      while (b < be && digit(*b)) b++;
      if (a - as != b - bs) return a - as < b - bs ? -1 : 1;
      int d = memcmp(as, bs, a - as);
      if (d) return d < 0 ? -1 : 1;
      continue;
    }
    unsigned ca = next_lower(a, ae), cb = next_lower(b, be);
    if (ca != cb) return ca < cb ? -1 : 1;
  }
  if (a < ae) return 1;
  if (b < be) return -1;
  int d = strcmp(a0, b0);                      // only case or zeros differ: still a fixed order
  return d < 0 ? -1 : d > 0;
}

bool N_Model::contains_text(const char *text, const char *part) {
  const char *te = text + strlen(text), *pe = part + strlen(part);
  if (part == pe) return true;
  for (const char *s = text; s < te; ) {
    const char *t = s, *p = part;
    while (p < pe && t < te) {
      const char *t2 = t, *p2 = p;
      if (next_lower(t2, te) != next_lower(p2, pe)) break;
      t = t2; p = p2;
    }
    if (p == pe) return true;
    next_lower(s, te);
  }
  return false;
}

static void tell(N_Model *m, N_Model_Change::Kind kind, int first, int count) {
  N_Model_Change c = { kind, first, count, 0 };
  m->changed.emit(c);
}

void N_Model::reset() { tell(this, N_Model_Change::RESET, 0, rows()); }
void N_Model::inserted(int first, int count) { if (count > 0) tell(this, N_Model_Change::INSERTED, first, count); }
void N_Model::removed(int first, int count) { if (count > 0) tell(this, N_Model_Change::REMOVED, first, count); }
void N_Model::updated(int first, int count) { if (count > 0) tell(this, N_Model_Change::UPDATED, first, count); }

// ------------------------------------------------------------------ N_Text_Model

const char *N_Text_Model::text_ref(int r, int c) const {
  if (r < 0 || r >= rows() || c < 0 || c >= (int)rows_[r].size()) return "";
  return rows_[r][c].c_str();
}

std::string N_Text_Model::text(int r, int c) const {
  if (r < 0 || r >= rows() || c < 0 || c >= (int)rows_[r].size()) return std::string();
  return rows_[r][c];
}

void N_Text_Model::allow_edit(int c, bool on) { allow(editable_, columns_, c, on); }
bool N_Text_Model::editable(int r, int c) const { return r >= 0 && r < rows() && allowed(editable_, c); }

bool N_Text_Model::set_text(int r, int c, const std::string &t) {
  if (!editable(r, c)) return false;
  set(r, c, t);
  return true;
}

int N_Text_Model::add(const std::vector<std::string> &cells) {
  insert(rows(), cells);
  return rows() - 1;
}

void N_Text_Model::insert(int r, const std::vector<std::string> &cells) {
  if (r < 0) r = 0;
  if (r > rows()) r = rows();
  rows_.insert(rows_.begin() + r, cells);
  inserted(r);
}

void N_Text_Model::set(int r, int c, const std::string &t) {
  if (r < 0 || r >= rows() || c < 0 || c >= columns_) return;
  if ((int)rows_[r].size() <= c) rows_[r].resize(c + 1);
  if (rows_[r][c] == t) return;
  rows_[r][c] = t;
  updated(r);
}

void N_Text_Model::remove(int first, int count) {
  if (first < 0) { count += first; first = 0; }
  if (count > rows() - first) count = rows() - first;
  if (count <= 0) return;
  rows_.erase(rows_.begin() + first, rows_.begin() + first + count);
  removed(first, count);
}

// Between two rows; not where they are already.
bool N_Text_Model::can_drop(const std::vector<int> &r, int target, N_Drop_Place place) const {
  if (!drag_ || r.empty() || place == N_DROP_INTO || target < 0 || target >= rows()) return false;
  int at = target + (place == N_DROP_AFTER);
  return !(r.back() - r.front() + 1 == (int)r.size() && at >= r.front() && at <= r.back() + 1);
}

bool N_Text_Model::drop(const std::vector<int> &r, int target, N_Drop_Place place) {
  if (!can_drop(r, target, place)) return false;
  int at = target + (place == N_DROP_AFTER), n = rows();
  std::vector<char> in(n, 0);
  for (size_t i = 0; i < r.size(); i++) in[r[i]] = 1;
  std::vector<int> order;                        // new row -> old row
  for (int i = 0; i <= n; i++) {
    if (i == at) order.insert(order.end(), r.begin(), r.end());
    if (i < n && !in[i]) order.push_back(i);
  }
  std::vector<std::vector<std::string> > now(n);
  std::vector<int> moved(n);
  for (int i = 0; i < n; i++) { now[i].swap(rows_[order[i]]); moved[order[i]] = i; }
  rows_.swap(now);
  N_Model_Change c = { N_Model_Change::MOVED, 0, n, &moved };
  changed.emit(c);
  return true;
}

void N_Text_Model::clear() { rows_.clear(); reset(); }

void N_Text_Model::assign(std::vector<std::vector<std::string> > r) {
  rows_.swap(r);
  reset();
}

// ------------------------------------------------------------------ N_Sort_Filter_Model

N_Sort_Filter_Model::N_Sort_Filter_Model(N_Model *source)
: source_(source), column_(-1), descending_(false) {
  slot_ = source_->changed.connect([this](const N_Model_Change &c) { source_changed(c); });
  rebuild();
}

N_Sort_Filter_Model::~N_Sort_Filter_Model() { source_->changed.disconnect(slot_); }

std::string N_Sort_Filter_Model::text(int r, int c) const {
  int s = source_row(r);
  return s < 0 ? std::string() : source_->text(s, c);
}

N_Image *N_Sort_Filter_Model::image(int r, int c) const {
  int s = source_row(r);
  return s < 0 ? 0 : source_->image(s, c);
}

int N_Sort_Filter_Model::compare(int a, int b, int c) const {
  return source_->compare(source_row(a), source_row(b), c);
}

bool N_Sort_Filter_Model::editable(int r, int c) const {
  int s = source_row(r);
  return s >= 0 && source_->editable(s, c);
}

bool N_Sort_Filter_Model::set_text(int r, int c, const std::string &t) {
  int s = source_row(r);
  return s >= 0 && source_->set_text(s, c, t);
}

static std::vector<int> source_rows(const N_Sort_Filter_Model *m, const std::vector<int> &rows) {
  std::vector<int> s;
  for (size_t i = 0; i < rows.size(); i++) s.push_back(m->source_row(rows[i]));
  std::sort(s.begin(), s.end());
  return s;
}

bool N_Sort_Filter_Model::draggable(int r) const {
  int s = source_row(r);
  return s >= 0 && source_->draggable(s);
}

bool N_Sort_Filter_Model::can_drop(const std::vector<int> &r, int target, N_Drop_Place p) const {
  if (source_row(target) < 0 || (column_ >= 0 && p != N_DROP_INTO)) return false;
  return source_->can_drop(source_rows(this, r), source_row(target), p);
}

bool N_Sort_Filter_Model::drop(const std::vector<int> &r, int target, N_Drop_Place p) {
  return can_drop(r, target, p) && source_->drop(source_rows(this, r), source_row(target), p);
}

int N_Sort_Filter_Model::row_of(int s) const {
  for (size_t i = 0; i < map_.size(); i++) if (map_[i] == s) return (int)i;
  return -1;
}

// Works out map_ from the source, the filter and the order.
void N_Sort_Filter_Model::rebuild() {
  std::vector<std::string> words;
  for (size_t i = 0; i < search_.size(); ) {
    size_t e = search_.find(' ', i);
    if (e == std::string::npos) e = search_.size();
    if (e > i) words.push_back(search_.substr(i, e - i));
    i = e + 1;
  }
  int n = source_->rows(), nc = source_->columns();
  map_.clear();
  std::string all;                             // (one buffer for every row)
  for (int r = 0; r < n; r++) {
    if (filter_ && !filter_(r)) continue;
    bool keep = true;
    if (!words.empty()) {
      all.clear();
      for (int c = 0; c < nc; c++) {
        const char *ref = source_->text_ref(r, c);
        if (ref) all += ref; else all += source_->text(r, c);
        all += '\n';
      }
      for (size_t w = 0; keep && w < words.size(); w++)
        keep = contains_text(all.c_str(), words[w].c_str());
    }
    if (keep) map_.push_back(r);
  }
  if (column_ >= 0 && column_ < nc) {
    const N_Model *s = source_;
    int c = column_;
    if (descending_) std::stable_sort(map_.begin(), map_.end(), [s, c](int a, int b) { return s->compare(a, b, c) > 0; });
    else             std::stable_sort(map_.begin(), map_.end(), [s, c](int a, int b) { return s->compare(a, b, c) < 0; });
  }
}

// Rebuilds and tells the views where each row went. before: the source row
// (in today's numbers, -1: gone) that each of our rows showed until now.
void N_Sort_Filter_Model::refresh(const std::vector<int> &before) {
  rebuild();
  if (map_ == before) return;
  std::vector<int> where(source_->rows(), -1), moved(before.size(), -1);
  for (size_t i = 0; i < map_.size(); i++) where[map_[i]] = (int)i;
  for (size_t i = 0; i < before.size(); i++)
    if (before[i] >= 0 && before[i] < (int)where.size()) moved[i] = where[before[i]];
  N_Model_Change c = { N_Model_Change::MOVED, 0, (int)map_.size(), &moved };
  changed.emit(c);
}

void N_Sort_Filter_Model::source_changed(const N_Model_Change &c) {
  std::vector<int> before(map_);
  switch (c.kind) {
    case N_Model_Change::RESET:
      rebuild();
      reset();
      return;
    case N_Model_Change::INSERTED:
      for (size_t i = 0; i < before.size(); i++) if (before[i] >= c.first) before[i] += c.count;
      break;
    case N_Model_Change::REMOVED:
      for (size_t i = 0; i < before.size(); i++)
        if (before[i] >= c.first + c.count) before[i] -= c.count;
        else if (before[i] >= c.first) before[i] = -1;
      break;
    case N_Model_Change::MOVED:
      for (size_t i = 0; i < before.size(); i++)
        before[i] = before[i] < (int)c.moved->size() ? (*c.moved)[before[i]] : -1;
      break;
    case N_Model_Change::UPDATED:
      break;
  }
  refresh(before);
  if (c.kind == N_Model_Change::UPDATED)
    for (int i = 0; i < rows(); i++)
      if (map_[i] >= c.first && map_[i] < c.first + c.count) updated(i);
}

void N_Sort_Filter_Model::refilter() { std::vector<int> before(map_); refresh(before); }

void N_Sort_Filter_Model::filter(std::function<bool(int)> keep) { filter_ = std::move(keep); refilter(); }

void N_Sort_Filter_Model::search(const char *words) {
  std::string w(words ? words : "");
  if (w == search_) return;
  search_ = w;
  refilter();
}

void N_Sort_Filter_Model::sort(int column, bool descending) {
  if (column == column_ && descending == descending_) return;
  column_ = column;
  descending_ = descending;
  refilter();
}

// ------------------------------------------------------------------ N_Tree_Model
// shown_ lists the items that have a row, in order. Every change works out
// the rows it touches, so views keep their place and selection.

N_Tree_Model::N_Tree_Model(int columns) : columns_(columns < 1 ? 1 : columns), column_(-1), descending_(false), drag_(false) {
  root_.open_ = root_.loaded_ = true;
}

N_Tree_Model::~N_Tree_Model() { free_children(&root_); }

void N_Tree_Model::free_children(Item *i) {
  for (size_t k = 0; k < i->children.size(); k++) { free_children(i->children[k]); delete i->children[k]; }
  i->children.clear();
}

// The rows an item's children have while it is open.
void N_Tree_Model::collect(Item *i, std::vector<Item *> &out) const {
  if (!i->open_) return;
  for (size_t k = 0; k < i->children.size(); k++) { out.push_back(i->children[k]); collect(i->children[k], out); }
}

bool N_Tree_Model::in_view(const Item *i) const {
  for (const Item *p = i->parent; p; p = p->parent) if (!p->open_) return false;
  return true;
}

int N_Tree_Model::row_of(const Item *i) const {
  if (!i || !in_view(i)) return -1;
  // It is near where it was last time: look from there to both sides.
  int n = (int)shown_.size(), h = i->hint_ < n ? i->hint_ : n - 1;
  for (int d = 0; d < n; d++) {
    if (h - d >= 0 && shown_[h - d] == i) { const_cast<Item *>(i)->hint_ = h - d; return h - d; }
    if (h + d < n && shown_[h + d] == i)  { const_cast<Item *>(i)->hint_ = h + d; return h + d; }
  }
  return -1;
}

bool N_Tree_Model::before(const Item *a, const Item *b) const {
  int d = order ? order(a, b, column_) : compare_text(a->cells[column_].c_str(), b->cells[column_].c_str());
  return descending_ ? d > 0 : d < 0;
}

N_Tree_Item_Data *N_Tree_Model::add(Item *parent, const std::vector<std::string> &cells) {
  return insert(parent, -1, cells);
}

N_Tree_Item_Data *N_Tree_Model::insert(Item *parent, int index, const std::vector<std::string> &cells) {
  Item *p = parent ? parent : &root_, *i = new Item;
  i->cells = cells;
  i->cells.resize(columns_);
  i->parent = parent;
  std::vector<Item *> &c = p->children;
  if (index < 0 && column_ >= 0) {
    auto less = [this](const Item *a, const Item *b) { return before(a, b); };
    index = (int)(std::upper_bound(c.begin(), c.end(), i, less) - c.begin());
  }
  if (index < 0 || index > (int)c.size()) index = (int)c.size();
  c.insert(c.begin() + index, i);
  int r = -1;
  if (in_view(i)) {
    if (index == 0) r = parent ? row_of(parent) + 1 : 0;
    else if (!parent && index + 1 == (int)c.size()) r = (int)shown_.size();
    else {                                       // after the last row inside the one before
      Item *b = c[index - 1];
      while (b->open_ && !b->children.empty()) b = b->children.back();
      r = row_of(b) + 1;
    }
    i->hint_ = r;
    shown_.insert(shown_.begin() + r, i);
    inserted(r);
  }
  if (parent && c.size() == 1 && !parent->may_have_children) {   // it got its arrow
    int pr = row_of(parent);
    if (pr >= 0) updated(pr);
  }
  return i;
}

void N_Tree_Model::remove(Item *i) {
  if (!i) return;
  Item *parent = i->parent;
  std::vector<Item *> &c = (parent ? parent : &root_)->children;
  int r = row_of(i), n = 0;
  if (r >= 0) {
    std::vector<Item *> inside;
    collect(i, inside);
    n = (int)inside.size() + 1;
    shown_.erase(shown_.begin() + r, shown_.begin() + r + n);
  }
  c.erase(std::find(c.begin(), c.end(), i));
  free_children(i);
  delete i;
  bool last = parent && c.empty();
  if (last) parent->open_ = false;
  if (r >= 0) removed(r, n);
  if (last) { int pr = row_of(parent); if (pr >= 0) updated(pr); }
}

void N_Tree_Model::clear() {
  shown_.clear();
  free_children(&root_);
  reset();
}

std::string N_Tree_Model::text(int r, int c) const {
  Item *i = item(r);
  return i && c >= 0 && c < columns_ ? i->cells[c] : std::string();
}

void N_Tree_Model::set(Item *i, int c, const std::string &t) {
  if (!i || c < 0 || c >= columns_ || i->cells[c] == t) return;
  i->cells[c] = t;
  int r = row_of(i);
  if (r >= 0) updated(r);
}

void N_Tree_Model::allow_edit(int c, bool on) { allow(editable_, columns_, c, on); }
bool N_Tree_Model::editable(int r, int c) const { return item(r) && allowed(editable_, c); }

bool N_Tree_Model::set_text(int r, int c, const std::string &t) {
  if (!editable(r, c)) return false;
  set(item(r), c, t);
  return true;
}

int N_Tree_Model::depth(int r) const {
  int d = 0;
  if (Item *i = item(r)) while ((i = i->parent)) d++;
  return d;
}

bool N_Tree_Model::expandable(int r) const {
  Item *i = item(r);
  return i && (!i->children.empty() || (i->may_have_children && !i->loaded_));
}

bool N_Tree_Model::expanded(int r) const { Item *i = item(r); return i && i->open_; }

void N_Tree_Model::expand(Item *i, bool open) {
  if (!i || i->open_ == open) return;
  if (open && !i->loaded_) {
    i->loaded_ = true;
    if (load && i->may_have_children) load(i);   // still closed: adding shows nothing yet
  }
  int r = row_of(i);
  if (open && i->children.empty()) { if (r >= 0) updated(r); return; }   // nothing in it: the arrow goes
  std::vector<Item *> inside;
  if (!open) collect(i, inside);
  i->open_ = open;
  if (open) collect(i, inside);
  if (r < 0) return;
  if (open) {
    for (size_t k = 0; k < inside.size(); k++) inside[k]->hint_ = r + 1 + (int)k;
    shown_.insert(shown_.begin() + r + 1, inside.begin(), inside.end());
    inserted(r + 1, (int)inside.size());
  } else {
    shown_.erase(shown_.begin() + r + 1, shown_.begin() + r + 1 + inside.size());
    removed(r + 1, (int)inside.size());
  }
  updated(r);
}

int N_Tree_Model::reveal(Item *i) {
  std::vector<Item *> around;
  for (Item *p = i ? i->parent : 0; p; p = p->parent) around.push_back(p);
  for (size_t k = around.size(); k--; ) expand(around[k], true);
  return row_of(i);
}

void N_Tree_Model::expand_all() {                // also finds items that load() adds
  for (int r = 0; r < rows(); r++) if (expandable(r)) expand(shown_[r], true);
}

void N_Tree_Model::collapse_all() {
  for (int r = rows(); r--; ) if (r < rows()) expand(shown_[r], false);
}

void N_Tree_Model::sort_items(Item *i, bool deep) {
  std::stable_sort(i->children.begin(), i->children.end(), [this](const Item *a, const Item *b) { return before(a, b); });
  if (deep) for (size_t k = 0; k < i->children.size(); k++) sort_items(i->children[k], true);
}

void N_Tree_Model::sort(int column, bool descending) {
  if (column >= columns_) column = -1;
  if (column == column_ && descending == descending_) return;
  column_ = column;
  descending_ = descending;
  if (column_ < 0) return;                       // items stay as they are
  sort_items(&root_, true);
  relist();
}

static bool inside(const N_Tree_Item_Data *i, const N_Tree_Item_Data *of) {
  for (; i; i = i->parent) if (i == of) return true;
  return false;
}

bool N_Tree_Model::move(Item *i, Item *parent, int index) {
  if (!i || inside(parent, i)) return false;
  Item *from = i->parent;
  std::vector<Item *> &a = (from ? from : &root_)->children, &b = (parent ? parent : &root_)->children;
  int at = (int)(std::find(a.begin(), a.end(), i) - a.begin());
  if (column_ >= 0) index = -1;                  // the order decides
  if (index < 0 || index > (int)b.size()) index = (int)b.size();
  if (from == parent && index > at) index--;
  a.erase(a.begin() + at);
  if (column_ >= 0) {
    auto less = [this](const Item *x, const Item *y) { return before(x, y); };
    index = (int)(std::upper_bound(b.begin(), b.end(), i, less) - b.begin());
  }
  b.insert(b.begin() + index, i);
  i->parent = parent;
  if (from && from->children.empty()) from->open_ = false;
  relist();
  int r = from ? row_of(from) : -1;              // their arrows may come or go
  if (r >= 0) updated(r);
  r = parent && parent != from ? row_of(parent) : -1;
  if (r >= 0) updated(r);
  return true;
}

// Where a drop puts things: the parent and the index in it.
static N_Tree_Item_Data *drop_parent(const N_Tree_Model *m, int target, N_Drop_Place p) {
  N_Tree_Item_Data *t = m->item(target);
  return p == N_DROP_INTO ? t : t->parent;
}

bool N_Tree_Model::can_drop(const std::vector<int> &r, int target, N_Drop_Place p) const {
  if (!drag_ || r.empty() || !item(target)) return false;
  Item *into = drop_parent(this, target, p);
  bool changes = false;
  for (size_t k = 0; k < r.size(); k++) {
    Item *i = item(r[k]);
    if (!i || inside(into, i) || (accepts && !accepts(i, into))) return false;
    if (i->parent != into || (p != N_DROP_INTO && column_ < 0 && r[k] != target)) changes = true;
  }
  return changes;
}

bool N_Tree_Model::drop(const std::vector<int> &r, int target, N_Drop_Place p) {
  if (!can_drop(r, target, p)) return false;
  Item *t = item(target), *into = drop_parent(this, target, p);
  std::vector<Item *> items;
  for (size_t k = 0; k < r.size(); k++) {        // what is in a dragged item goes with it
    Item *i = item(r[k]);
    bool with = false;
    for (size_t q = 0; q < items.size(); q++) if (inside(i, items[q])) with = true;
    if (!with) items.push_back(i);
  }
  const std::vector<Item *> &c = (into ? into : &root_)->children;
  Item *next = 0;                                // they go before this one; 0: at the end
  if (p != N_DROP_INTO) {
    size_t at = std::find(c.begin(), c.end(), t) - c.begin() + (p == N_DROP_AFTER);
    while (at < c.size() && std::find(items.begin(), items.end(), c[at]) != items.end()) at++;
    if (at < c.size()) next = c[at];
  }
  for (size_t k = 0; k < items.size(); k++)
    move(items[k], into, next ? (int)(std::find(c.begin(), c.end(), next) - c.begin()) : -1);
  if (p == N_DROP_INTO) expand(into, true);
  return true;
}

// Lists the rows anew after items changed places, and tells where they went.
void N_Tree_Model::relist() {
  std::vector<Item *> old;
  old.swap(shown_);
  collect(&root_, shown_);
  for (size_t r = 0; r < shown_.size(); r++) shown_[r]->hint_ = (int)r;
  std::vector<int> moved(old.size());
  for (size_t r = 0; r < old.size(); r++) moved[r] = in_view(old[r]) ? old[r]->hint_ : -1;
  N_Model_Change c = { N_Model_Change::MOVED, 0, (int)shown_.size(), &moved };
  changed.emit(c);
}
