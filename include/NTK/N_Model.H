//
// N_Model: rows of data, apart from the widget that shows them.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Model.H
  A model holds data in rows and columns. An N_Data_View shows it, and asks
  only for the rows on screen, so a model can have millions of them.

  - N_Text_Model keeps text in memory: enough for most lists.
  - N_Sort_Filter_Model shows another model sorted and filtered.
  - N_Tree_Model keeps items that contain items.
  - Derive from N_Model to show data where it already is:

  \code
  class Files : public N_Model {
    std::vector<File> files;
  public:
    int rows() const override { return (int)files.size(); }
    int columns() const override { return 2; }
    std::string text(int r, int c) const override { return c ? files[r].date : files[r].name; }
    void add(const File &f) {
      files.push_back(f);
      inserted((int)files.size() - 1);     // tell the views
    }
  };
  \endcode

  Change the data first, then say so with inserted(), removed(), updated()
  or reset(). Rows and columns count from 0.
*/

#ifndef N_Model_H
#define N_Model_H

#include "N_Signal.H"
#include <initializer_list>
#include <string>

class N_Image;

/** What happened to a model. */
struct N_Model_Change {
  enum Kind {
    RESET,      ///< everything may be different
    INSERTED,   ///< \c count new rows, the first is now row \c first
    REMOVED,    ///< \c count rows are gone, the first was row \c first
    UPDATED,    ///< \c count rows from \c first on have new contents
    MOVED       ///< rows changed place, came or went: see \c moved
  };
  Kind kind;
  int first, count;
  /** MOVED only: moved[old row] is the new row, or -1 if it is gone. */
  const std::vector<int> *moved;
};

/** Where dragged rows are dropped: before or after a row, or inside it (trees). */
enum N_Drop_Place { N_DROP_BEFORE, N_DROP_AFTER, N_DROP_INTO };

class NTK_EXPORT N_Model {
public:
  N_Model() {}
  virtual ~N_Model();

  /** Number of rows. */
  virtual int rows() const = 0;
  /** Number of columns (default 1). */
  virtual int columns() const;
  /** What a cell says, UTF-8. */
  virtual std::string text(int row, int column) const = 0;
  /** A picture before the cell's text, or 0. */
  virtual N_Image *image(int row, int column) const;
  /** Order of two rows by a column: below 0, 0 or above 0. By default
    compare_text() of the two cells; override it for dates, sizes... */
  virtual int compare(int row_a, int row_b, int column) const;
  /** A cell's text where the model keeps it, or 0 if it makes it when asked
    (text() is used then). Sorting and searching read it without copying:
    a model of stored strings that gives it sorts many times faster. */
  virtual const char *text_ref(int row, int column) const { (void)row; (void)column; return 0; }

  // Editing in the view. Nothing can be edited unless a model says so.
  /** True if the user may change this cell. */
  virtual bool editable(int row, int column) const;
  /** The user typed a new text. Store it and call updated(), or return false to refuse it. */
  virtual bool set_text(int row, int column, const std::string &text);

  // Sorting by a click on the view's header. Override all four, or use N_Sort_Filter_Model.
  virtual bool can_sort() const;
  virtual void sort(int column, bool descending = false);
  virtual int sort_column() const;          ///< -1: not sorted
  virtual bool sort_descending() const;

  // Dragging rows in the view. Nothing can be dragged unless a model says so.
  /** True if the user may drag this row somewhere else. */
  virtual bool draggable(int row) const;
  /** True if these rows (in order) may be dropped there. */
  virtual bool can_drop(const std::vector<int> &rows, int target, N_Drop_Place place) const;
  /** Moves the rows and says so with a MOVED change, or returns false. */
  virtual bool drop(const std::vector<int> &rows, int target, N_Drop_Place place);

  // Trees: rows() counts only rows that are open to view. See N_Tree_Model.
  /** True if rows contain rows: the view then draws them indented. */
  virtual bool is_tree() const;
  /** How deep a row lies; 0 at the top. */
  virtual int depth(int row) const;
  /** True if the row has, or may have, rows inside. */
  virtual bool expandable(int row) const;
  virtual bool expanded(int row) const;
  /** Opens or closes a row; tells the views with inserted() or removed(). */
  virtual void expand(int row, bool open);

  /** Emitted after every change. */
  N_Signal<const N_Model_Change &> changed;

  /** Compares as people sort: ignoring case, and "file 9" before "file 10". */
  static int compare_text(const char *a, const char *b);
  /** True if \p text contains \p part, ignoring case. */
  static bool contains_text(const char *text, const char *part);

  /** Says that everything may have changed. */
  void reset();
  /** Says that rows were added; the first new one is row \p first. */
  void inserted(int first, int count = 1);
  /** Says that rows were removed; the first was row \p first. */
  void removed(int first, int count = 1);
  /** Says that rows have new contents. */
  void updated(int first, int count = 1);

private:
  N_Model(const N_Model &);
  N_Model &operator=(const N_Model &);
};

/** Rows of text, kept in memory. */
class NTK_EXPORT N_Text_Model : public N_Model {
  std::vector<std::vector<std::string> > rows_;
  int columns_;
  std::vector<char> editable_;
  bool drag_;
public:
  explicit N_Text_Model(int columns = 1) : columns_(columns < 1 ? 1 : columns), drag_(false) {}
  int rows() const NTK_OVERRIDE { return (int)rows_.size(); }
  int columns() const NTK_OVERRIDE { return columns_; }
  std::string text(int row, int column) const NTK_OVERRIDE;
  const char *text_ref(int row, int column) const NTK_OVERRIDE;

  /** Lets the user change the cells of a column (-1: of every column). */
  void allow_edit(int column, bool on = true);
  bool editable(int row, int column) const NTK_OVERRIDE;
  bool set_text(int row, int column, const std::string &text) NTK_OVERRIDE;

  /** Lets the user drag rows to another place. */
  void allow_drag(bool on = true) { drag_ = on; }
  bool draggable(int) const NTK_OVERRIDE { return drag_; }
  bool can_drop(const std::vector<int> &rows, int target, N_Drop_Place place) const NTK_OVERRIDE;
  bool drop(const std::vector<int> &rows, int target, N_Drop_Place place) NTK_OVERRIDE;

  /** Adds a row at the end; returns its number. Missing cells are empty. */
  int add(const std::vector<std::string> &cells);
  int add(const std::string &text) { return add(std::vector<std::string>(1, text)); }
  int add(std::initializer_list<std::string> cells) { return add(std::vector<std::string>(cells)); }
  /** Adds a row before row \p row. */
  void insert(int row, const std::vector<std::string> &cells);
  /** Changes one cell. */
  void set(int row, int column, const std::string &text);
  /** Removes rows. */
  void remove(int first, int count = 1);
  /** Removes every row. */
  void clear();
  /** Replaces all rows at once (quicker than many add()). */
  void assign(std::vector<std::vector<std::string> > rows);
};

/** Another model's rows, sorted and filtered. Follows the source's changes;
  views keep their selection when the order changes.
  \code
  N_Sort_Filter_Model *shown = new N_Sort_Filter_Model(files);
  shown->search("report");       // rows with "report" in any column
  shown->sort(1, true);          // by column 1, biggest first
  view->model(shown);            // clicking the view's header sorts, too
  \endcode
  The source must outlive this model. */
class NTK_EXPORT N_Sort_Filter_Model : public N_Model {
  N_Model *source_;
  int slot_;
  std::vector<int> map_;                     // our row -> source row
  std::function<bool(int)> filter_;
  std::string search_;
  int column_;
  bool descending_;
  void source_changed(const N_Model_Change &c);
  void rebuild();
  void refresh(const std::vector<int> &before);
public:
  explicit N_Sort_Filter_Model(N_Model *source);
  ~N_Sort_Filter_Model();
  N_Model *source() const { return source_; }

  /** Shows only rows for which \p keep(source row) is true; an empty function shows all. */
  void filter(std::function<bool(int)> keep);
  /** Shows only rows that contain every word of \p words, in any column. */
  void search(const char *words);
  const char *search() const { return search_.c_str(); }
  /** Applies the filter again, when what it looks at has changed. */
  void refilter();

  /** Sorts by a column (-1: the source's order). Equal rows keep their order. */
  void sort(int column, bool descending = false) NTK_OVERRIDE;
  bool can_sort() const NTK_OVERRIDE { return true; }
  int sort_column() const NTK_OVERRIDE { return column_; }
  bool sort_descending() const NTK_OVERRIDE { return descending_; }

  bool editable(int row, int column) const NTK_OVERRIDE;
  bool set_text(int row, int column, const std::string &text) NTK_OVERRIDE;

  // Rows can be dragged if the source's can; between others only while nothing is sorted.
  bool draggable(int row) const NTK_OVERRIDE;
  bool can_drop(const std::vector<int> &rows, int target, N_Drop_Place place) const NTK_OVERRIDE;
  bool drop(const std::vector<int> &rows, int target, N_Drop_Place place) NTK_OVERRIDE;

  /** The source's row shown as our row \p row. */
  int source_row(int row) const { return row >= 0 && row < (int)map_.size() ? map_[row] : -1; }
  /** Where the source's row is shown, or -1 if it is filtered out. */
  int row_of(int source_row) const;

  int rows() const NTK_OVERRIDE { return (int)map_.size(); }
  int columns() const NTK_OVERRIDE { return source_->columns(); }
  std::string text(int row, int column) const NTK_OVERRIDE;
  N_Image *image(int row, int column) const NTK_OVERRIDE;
  int compare(int a, int b, int column) const NTK_OVERRIDE;
};

/** Items that contain items, kept in memory. An N_Data_View shows them as a
  tree; its header sorts the items inside each item.
  \code
  N_Tree_Model *files = new N_Tree_Model(2);              // two columns
  N_Tree_Item_Data *src = files->add(0, {"src", ""});     // 0: at the top
  files->add(src, {"main.cxx", "4 KB"});
  files->expand(src, true);
  view->model(files);
  \endcode

  To fill items only when they are first opened:
  \code
  files->add(0, {"home", ""})->may_have_children = true;
  files->load = [=](N_Tree_Item_Data *item) { ... files->add(item, {...}); };
  \endcode */
struct N_Tree_Item_Data {
  std::vector<std::string> cells;
  N_Tree_Item_Data *parent;                        ///< 0 for items at the top
  std::vector<N_Tree_Item_Data *> children;        ///< look, but change them through the model
  bool may_have_children;                          ///< shows the arrow before load() was called
  void *user_data;                                 ///< yours
private:
  friend class N_Tree_Model;
  bool open_, loaded_;
  int hint_;                                       // the row it was last seen in
  N_Tree_Item_Data() : parent(0), may_have_children(false), user_data(0), open_(false), loaded_(false), hint_(0) {}
};

class NTK_EXPORT N_Tree_Model : public N_Model {
  typedef N_Tree_Item_Data Item;
  Item root_;
  std::vector<Item *> shown_;                      // the rows
  std::vector<char> editable_;
  int columns_, column_;
  bool descending_, drag_;
  void relist();
  static void free_children(Item *i);
  void collect(Item *i, std::vector<Item *> &out) const;
  bool in_view(const Item *i) const;
  void sort_items(Item *i, bool deep);
  bool before(const Item *a, const Item *b) const;
public:
  explicit N_Tree_Model(int columns = 1);
  ~N_Tree_Model();

  /** Adds an item inside \p parent (0: at the top), at the end, or in its
    sorted place when the model is sorted. The model owns it. */
  Item *add(Item *parent, const std::vector<std::string> &cells);
  Item *add(Item *parent, const std::string &text) { return add(parent, std::vector<std::string>(1, text)); }
  /** Adds an item before the child number \p index. */
  Item *insert(Item *parent, int index, const std::vector<std::string> &cells);
  /** Deletes an item and everything in it. */
  void remove(Item *item);
  /** Deletes everything. */
  void clear();
  /** Changes one cell. */
  void set(Item *item, int column, const std::string &text);

  /** The item shown in a row, or 0. */
  Item *item(int row) const { return row >= 0 && row < (int)shown_.size() ? shown_[row] : 0; }
  /** The row of an item, or -1 if an item around it is closed. */
  int row_of(const Item *item) const;
  /** The items at the top. */
  const std::vector<Item *> &top() const { return root_.children; }

  /** Opens or closes an item. */
  void expand(Item *item, bool open);
  /** Opens every item around this one, so that it has a row; returns the row. */
  int reveal(Item *item);
  void expand_all();
  void collapse_all();
  /** Called before an item is opened for the first time: add its children here. */
  std::function<void(Item *)> load;

  /** Compares two items by a column. By default compare_text() of the cells. */
  std::function<int(const Item *a, const Item *b, int column)> order;

  /** Moves an item, with all in it, into \p parent (0: the top) before the child
    number \p index (-1: at the end). Returns false if that is inside itself. */
  bool move(Item *item, Item *parent, int index = -1);

  /** Lets the user change the cells of a column (-1: of every column). */
  void allow_edit(int column, bool on = true);
  /** Lets the user drag items to another place and into each other. */
  void allow_drag(bool on = true) { drag_ = on; }
  /** Asked before an item is dropped into \p into (0: the top); 0 allows every place. */
  std::function<bool(const Item *item, const Item *into)> accepts;
  bool draggable(int) const NTK_OVERRIDE { return drag_; }
  bool can_drop(const std::vector<int> &rows, int target, N_Drop_Place place) const NTK_OVERRIDE;
  bool drop(const std::vector<int> &rows, int target, N_Drop_Place place) NTK_OVERRIDE;

  int rows() const NTK_OVERRIDE { return (int)shown_.size(); }
  int columns() const NTK_OVERRIDE { return columns_; }
  std::string text(int row, int column) const NTK_OVERRIDE;
  bool editable(int row, int column) const NTK_OVERRIDE;
  bool set_text(int row, int column, const std::string &text) NTK_OVERRIDE;
  bool can_sort() const NTK_OVERRIDE { return true; }
  void sort(int column, bool descending = false) NTK_OVERRIDE;
  int sort_column() const NTK_OVERRIDE { return column_; }
  bool sort_descending() const NTK_OVERRIDE { return descending_; }
  bool is_tree() const NTK_OVERRIDE { return true; }
  int depth(int row) const NTK_OVERRIDE;
  bool expandable(int row) const NTK_OVERRIDE;
  bool expanded(int row) const NTK_OVERRIDE;
  void expand(int row, bool open) NTK_OVERRIDE { if (Item *i = item(row)) expand(i, open); }
};

#endif // N_Model_H
