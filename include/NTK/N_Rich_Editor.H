//
// N_Rich_Editor: a text editor with bold text, headings, lists and links.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file N_Rich_Editor.H
  \code
  N_Rich_Editor *e = new N_Rich_Editor(10, 10, 400, 300);
  e->markdown("# Notes\n\nSome **bold** text.");
  bold->on([=] { e->toggle(N_Rich_Editor::BOLD); });
  save(e->markdown());      // or e->html()
  \endcode

  Keys: Ctrl+B, Ctrl+I, Ctrl+U; Ctrl+Z and Ctrl+Y undo and redo formatting, too.

  A line of text is a paragraph. Lists are lines that start with a bullet or a
  number; Enter continues them. Pictures are characters that show an image.
  Rows of a table are lines, too: their cells are separated by tabs, and Tab
  goes from one to the next. Long text wraps inside its cell.

  Copied text keeps its formats in other programs, and pasted text brings its own
  (as HTML; Linux/BSD and Windows).
*/

#ifndef N_Rich_Editor_H
#define N_Rich_Editor_H

#include "N_Signal.H"
#include "N_Text_Buffer.H"
#include "N_Text_Editor.H"
#include "N_Image.H"
#include <functional>
#include <string>
#include <map>
#include <vector>

/** How a piece of text looks. */
struct NTK_EXPORT N_Text_Format {
  unsigned marks;         ///< N_Rich_Editor::BOLD and so on, added together
  int heading;            ///< 1 to 3, 0: normal text. The same for a whole line.
  N_Color color;          ///< NTK_FOREGROUND_COLOR: the usual colour
  std::string link;       ///< where a link leads; empty: no link
  bool row;               ///< a row of a table. The same for a whole line.
  std::string image;      ///< the character U+FFFC in this format shows this picture
  std::string alt;        ///< ...and what it shows, for those who can't see it
  N_Text_Format() : marks(0), heading(0), color(NTK_FOREGROUND_COLOR), row(false) {}
  bool operator==(const N_Text_Format &o) const {
    return marks == o.marks && heading == o.heading && color == o.color && link == o.link &&
           row == o.row && image == o.image && alt == o.alt;
  }
};

class NTK_EXPORT N_Rich_Editor : public N_Text_Editor {
public:
  enum Mark { BOLD = 1, ITALIC = 2, UNDERLINE = 4, STRIKE = 8, CODE = 16 };
  /** A piece of text in one format. */
  struct Run { std::string text; N_Text_Format format; };

  N_Rich_Editor(int X, int Y, int W, int H, const char *L = 0);
  ~N_Rich_Editor();
  int handle(int event) NTK_OVERRIDE;

  /** The format of the selection's start, or of what would be typed now. */
  N_Text_Format format() const;
  /** The format of the character at a position in buffer(). */
  N_Text_Format format_at(int pos) const;
  bool has(Mark m) const { return (format().marks & m) != 0; }

  // These change the selection; without one, what is typed next.
  void toggle(Mark m);
  void text_color(N_Color c);
  /** Makes the selection a link; 0 or "" removes it. */
  void link(const char *url);
  /** Removes marks, colour and link. */
  void plain();
  // These change whole lines: the selected ones, or the cursor's.
  void heading(int level);
  int heading() const { return format().heading; }
  /** Turns lines into list items, or back. */
  void list(bool on, bool numbered = false);
  bool in_list() const;

  /** Puts a picture at the cursor: a file name, or whatever load_image understands.
    \p alt says what it shows. Wide pictures are made to fit. */
  void picture(const char *src, const char *alt = 0);
  /** Gets pictures by their name (the HTML's src); return 0 if there is none. The
    image then belongs to the editor. Without it, files are read with N_Shared_Image:
    call n_register_images() first. */
  std::function<N_Image *(const std::string &src)> load_image;
  /** Puts an empty table at the cursor, on lines of its own. */
  void table(int columns, int rows);
  bool in_table() const { return format().row; }

  /** Puts formatted text in the place of the selection or at the cursor. */
  void insert_html(const char *text);
  /** Copies the selection to the clipboard, with its formats. */
  void copy();

  bool undo();
  bool redo();
  bool can_undo() const { return !undo_.empty(); }
  bool can_redo() const { return !redo_.empty(); }

  /** Replaces everything. This can't be undone. Unknown tags are skipped. */
  void html(const char *text);
  std::string html() const { return html(runs()); }
  static std::string html(const std::vector<Run> &r);
  void markdown(const char *text);
  std::string markdown() const;
  /** The text as pieces, each in one format; and back. */
  std::vector<Run> runs() const { return runs(0, buffer()->length()); }
  std::vector<Run> runs(int from, int to) const;
  void runs(const std::vector<Run> &r);

  /** The cursor moved or the format there changed: update the toolbar. */
  N_Signal<> format_changed;
  /** A link was clicked with Ctrl held. */
  N_Signal<const std::string &> link_clicked;

protected:
  void draw() NTK_OVERRIDE;
  int line_height(int start, int end, int &below) const NTK_OVERRIDE;
  N_Image *style_image(int style) const NTK_OVERRIDE;
  double tab_stop(int pos, double x) const NTK_OVERRIDE;
  bool line_wraps(int pos) const NTK_OVERRIDE;
  const std::vector<Piece> *line_pieces(int start) const NTK_OVERRIDE;

private:
  struct Change { int pos; std::string cut, cut_style, put, put_style; };
  typedef std::vector<Change> Step;
  N_Text_Buffer text_, style_;
  std::vector<N_Text_Format> formats_;          // the style byte 'A' + i means formats_[i]
  std::vector<Style_Table_Entry> table_;
  std::vector<int> heights_;                    // of each format's font
  struct Picture { std::string src; N_Image *image; int w, h; };
  mutable std::vector<Picture> pictures_;
  mutable std::vector<int> stops_;              // the columns of the table measured last...
  mutable int stops_from_, stops_to_;           // ...and where it is; -1: none
  mutable std::map<int, std::vector<Piece> > rows_;   // the rows measured so far, by position
  mutable int rows_width_;                      // the space they were measured for
  void forget_tables() const { stops_from_ = -1; rows_.clear(); }
  int table_width() const;
  void measure_table(int pos) const;
  int rows_used_;                               // bytes in tables
  std::vector<int> used_;                       // bytes in each format
  std::vector<Step> undo_, redo_;
  Step step_;
  int depth_;                                   // > 0: changes are collected in step_
  bool replaying_, size_changed_;
  int dirty_from_, dirty_to_;                   // where lines may have mixed headings
  std::string incoming_;                        // styles of the text inserted next
  N_Text_Format pending_;                       // set without a selection...
  int pending_at_;                              // ...for text typed here
  int seen_pos_, seen_size_;
  N_Text_Format seen_;

  using N_Text_Editor::buffer;
  void buffer(N_Text_Buffer *);                 // it has its own
  static void modified_cb(int, int, int, int, const char *, void *);
  static int kf_rich_undo(int, N_Text_Editor *);
  static int kf_rich_redo(int, N_Text_Editor *);
  void modified(int pos, int put, int cut, const char *cut_text);
  char style_for(const N_Text_Format &f);
  void count(const std::string &styles, int by);
  void refresh_table();
  std::string styles(int from, int to) const;
  void restyle(int from, int to, const std::string &s);
  void restyle(int from, int to, const std::function<void(N_Text_Format &)> &f);
  void rewrap();
  void change(const std::function<void(N_Text_Format &)> &f);
  void begin() { depth_++; }
  void end();
  void unmix();
  void play(const Change &c, bool back);
  void lines(int &from, int &to) const;
  bool enter();
  bool cell_key(int key);
  void insert_runs(const std::vector<Run> &r);
  static int kf_rich_copy(int, N_Text_Editor *);
  static int kf_rich_cut(int, N_Text_Editor *);
  static int kf_rich_paste(int, N_Text_Editor *);
  static int kf_rich_paste_plain(int, N_Text_Editor *);
  void tell();
  void edited();
public:
  N_Text_Buffer *buffer() const { return N_Text_Display::buffer(); }
};

#endif // N_Rich_Editor_H
