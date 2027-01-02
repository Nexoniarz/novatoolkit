//
// ntk-port: turns a program written for FLTK into one for NTK, by changing the names.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//
// NTK itself was made from FLTK 1.4.5 with these rules. Text is handled as bytes:
// all names are ASCII, so UTF-8 and Latin-1 stay as they are.
//

#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <regex>
#include <set>
#include <string>
#include <vector>

namespace fs = std::filesystem;
typedef std::string str;

static bool is_space(char c) { return c == ' ' || (c >= '\t' && c <= '\r'); }
static bool is_word(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }
static bool edge(const str &s, size_t i) {        // of a word
  return (i > 0 && is_word(s[i - 1])) != (i < s.size() && is_word(s[i]));
}
static bool starts(const str &s, size_t i, const char *what) { return s.compare(i, strlen(what), what) == 0; }

// ------------------------------------------------------------------ names

struct Rule { const char *from, *to; bool begins, ends; };        // a word begins before it, ends after it
// The order matters: longer ones first
static const Rule rules[] = {
  { "the Fast Light Tool Kit (FLTK)", "NovaToolkit (NTK)", false, false },
  { "the Fast Light Toolkit (FLTK)", "NovaToolkit (NTK)", false, false },
  { "Fast Light Tool Kit", "NovaToolkit", false, false },
  { "Fast Light Toolkit", "NovaToolkit", false, false },
  { "fltk_run_fluid", "ntk_run_nuid", true, true },
  { "FLTK_BUILD_FLUID", "NTK_BUILD_NUID", false, false },
  { "FLTK_FLUID_", "NTK_NUID_", false, false },
  { "fltk::fluid", "ntk::nuid", false, true },
  { "FL/", "NTK/", true, false },
  { "Fl_", "N_", true, false },
  { "FL_", "NTK_", true, false },
  { "fl_", "n_", true, false },
  { "Fl", "Ntk", true, true },
  { "FL", "NTK", true, true },
  { "FLTK", "NTK", false, false },
  { "Fltk", "Ntk", false, false },
  { "fltk", "ntk", false, false }
};

// Glued to an escape or a format in a string, as in "\nFl_Menu_Item" and "%sFl_Group"
static bool after_escape(const str &s, size_t i) {
  if (i < 2) return false;
  char c = s[i - 1];
  if ((c == 'n' || c == 't' || c == 'r') && s[i - 2] == '\\') return true;
  if (c != 's' && c != 'd') return false;
  size_t k = i - 1;
  while (k > 0 && (s[k - 1] == '-' || s[k - 1] == '.' || (s[k - 1] >= '0' && s[k - 1] <= '9'))) k--;
  return k > 0 && s[k - 1] == '%';
}

static void apply(str &s, const Rule &r) {
  size_t n = strlen(r.from);
  bool prefix = r.from[n - 1] == '_';
  str out;
  size_t from = 0;
  for (size_t i = 0; (i = s.find(r.from, i)) != str::npos;) {
    if ((r.begins && !edge(s, i) && !(prefix && after_escape(s, i))) || (r.ends && !edge(s, i + n))) { i++; continue; }
    out.append(s, from, i - from).append(r.to);
    from = i += n;
  }
  if (from) s = out.append(s, from, str::npos);
}

// Links to FLTK must go on leading there: where one that begins at or after i is
static bool link(const str &s, size_t i, size_t &begin, size_t &end) {
  begin = str::npos;
  auto found = [&](size_t b, size_t e) { if (b >= i && (b < begin || (b == begin && e > end))) { begin = b; end = e; } };
  auto rest = [&](size_t e) { while (e < s.size() && !is_space(s[e])) e++; return e; };
  for (const char *p : { "http://", "https://" }) {
    size_t b = s.find(p, i);
    if (b != str::npos && rest(b) > b + strlen(p)) found(b, rest(b));
  }
  for (size_t b = i; (b = s.find("fltk.org", b)) != str::npos; b++) {
    size_t left = b;
    while (left > i && (is_word(s[left - 1]) || s[left - 1] == '.' || s[left - 1] == '-')) left--;
    while (left < b && !edge(s, left)) left++;
    if (edge(s, left) && edge(s, b + 8)) { found(left, rest(b + 8)); break; }
  }
  size_t b = s.find("github.com/fltk", i);
  if (b != str::npos) found(b, rest(b));
  b = s.find("groups.google.com/", i);
  if (b != str::npos && s.substr(b, rest(b) - b).find("fltk") != str::npos) found(b, rest(b));
  for (const char *p : { "fltk.general", "fltk.coredev" })
    for (size_t k = i; (k = s.find(p, k)) != str::npos; k++)
      if (edge(s, k) && edge(s, k + strlen(p))) { found(k, k + strlen(p)); break; }
  return begin != str::npos;
}

// "Copyright 1998-2025 by ...": legal notices stay exactly as they are
static bool notice(const str &line) {
  static const char word[] = "copyright";
  for (size_t i = 0; i + 9 < line.size(); i++) {
    size_t k = 0;
    while (k < 9 && (line[i + k] | 32) == word[k]) k++;
    if (k < 9 || !is_space(line[i + 9])) continue;
    k = i + 9;
    auto spaces = [&] { while (k < line.size() && is_space(line[k])) k++; };
    spaces();
    if (starts(line, k, "(c)") || starts(line, k, "(C)")) k += 3;
    else if (starts(line, k, "\xc2\xa9")) k += 2;
    else if (starts(line, k, "\xa9")) k++;
    spaces();
    int digits = 0;
    while (k < line.size() && line[k] >= '0' && line[k] <= '9') { k++; digits++; }
    if (digits >= 4) return true;
  }
  return false;
}

// NTK has themes in place of FLTK's schemes: the boxes of a scheme become plain ones, which the theme draws
static str without_schemes(const str &line) {
  static const std::regex box("\\b(FL_|NTK_)?(?:PLASTIC|GTK|GLEAM|OXY)_(?:BUTTON_)?((?:THIN_|ROUND_)?(?:UP|DOWN)_(?:BOX|FRAME))\\b"),
    menu("\\bFl_Scheme_Choice\\b");
  return std::regex_replace(std::regex_replace(line, box, "$1$2"), menu, "Fl_Theme_Choice");
}

static str renamed(const str &was) {
  if (notice(was)) return was;
  const str line = without_schemes(was);
  str s;
  std::vector<str> links;
  size_t i = 0, b = 0, e = 0;
  while (link(line, i, b, e)) {                   // a mark where it was
    links.push_back(line.substr(b, e - b));
    s.append(line, i, b - i).append(1, '\0');
    i = e;
  }
  s.append(line, i, str::npos);
  for (const Rule &r : rules) apply(s, r);
  str out;
  size_t n = 0;
  for (char c : s) if (c || n >= links.size()) out += c; else out += links[n++];
  return out;
}

// ------------------------------------------------------------------ files

static bool wanted(const fs::path &p) {
  static const std::set<str> endings = { ".c", ".cc", ".cpp", ".cxx", ".c++", ".h", ".hh", ".hpp", ".hxx", ".mm", ".m", ".fl", ".i",
    ".cmake", ".mk", ".am", ".ac", ".in", ".pro", ".nix", ".sh" };
  static const std::set<str> names = { "CMakeLists.txt", "Makefile", "makefile", "GNUmakefile", "meson.build", "configure.ac" };
  str e = p.extension().string();
  for (char &c : e) if (c >= 'A' && c <= 'Z') c |= 32;
  return endings.count(e) || names.count(p.filename().string());
}

// There the names aren't all there is to it
static const struct { const char *what; std::regex pattern; } look[] = {
  { "a CMake function of FLTK: see docs/building-apps.md",
    std::regex("\\bfltk_add_executable\\b|\\bfltk_wrap_ui\\b", std::regex::icase) },
  { "a scheme of FLTK's: NTK has themes, see docs/themes.md", std::regex("\\bscheme\\s*\\(\\s*\"(?:gtk\\+|plastic|gleam|oxy)", std::regex::icase) },
  { "XForms isn't in NTK: use its own widgets", std::regex("\\bFL/forms\\.H\\b|#\\s*include\\s*[<\"]forms\\.h\\b|\\bfltk::forms\\b") },
  { "GLUT isn't in NTK: use N_Gl_Window", std::regex("\\bFL/glut\\.H\\b|\\bGL/glut\\.h\\b") },
  { "a cast of a function pointer: check the type", std::regex("\\bFl_(?:Widget|Window|Group)_?\\s*\\*?\\s*\\(\\s*\\*") },
  { "compares a name of FLTK's: the lengths are different now", std::regex("strn?cmp\\([^;]*\"(?:Fl_|FL_|fl_)") },
  { "a version of FLTK: NTK counts its own", std::regex("\\bFL_(?:MAJOR_|MINOR_|PATCH_|API_|ABI_)?VERSION\\b") }
};

int main(int argc, char **argv) {
  bool write = false;
  std::vector<str> paths;
  for (int i = 1; i < argc; i++) if (str(argv[i]) == "--write") write = true; else paths.push_back(argv[i]);
  if (paths.size() != 1 || paths[0][0] == '-') {
    std::cerr << "Turns a program written for FLTK into one for NTK, by changing the names.\n\n"
                 "    ntk-port FOLDER            shows what would change\n"
                 "    ntk-port FOLDER --write    changes the files\n\n"
                 "Names follow fixed rules (Fl_Window -> N_Window, Fl::run -> Ntk::run, fl_draw ->\n"
                 "n_draw, FL_RED -> NTK_RED, <FL/..> -> <NTK/..>, fltk-config -> ntk-config). Links,\n"
                 "copyright lines and files that aren't code or build files stay as they are.\n";
    return 2;
  }
  std::error_code bad;
  fs::path root = paths[0];
  std::vector<fs::path> files;
  if (fs::is_regular_file(root, bad)) files.push_back(root);
  else if (fs::is_directory(root, bad)) {
    static const std::set<str> skip = { ".git", ".hg", ".svn", "build", "node_modules", ".cache" };
    for (fs::recursive_directory_iterator i(root, fs::directory_options::skip_permission_denied, bad), end; i != end; i.increment(bad)) {
      if (i->is_directory(bad) && skip.count(i->path().filename().string())) i.disable_recursion_pending();
      else if (!i->is_symlink(bad) && i->is_regular_file(bad) && wanted(i->path())) files.push_back(i->path());
    }
    std::sort(files.begin(), files.end());
  } else {
    std::cerr << "ntk-port: no such file or folder: " << paths[0] << "\n";
    return 1;
  }

  int changed = 0;
  std::vector<str> notes;
  for (const fs::path &p : files) {
    std::ifstream in(p, std::ios::binary);
    str text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()), out;
    in.close();
    if (text.substr(0, 8192).find('\0') != str::npos) continue;    // not text
    int lines = 0, n = 0;
    std::vector<str> here;
    for (size_t i = 0; i < text.size();) {
      size_t e = text.find('\n', i);
      e = e == str::npos ? text.size() : e + 1;
      str line = text.substr(i, e - i), now = renamed(line);
      n++;
      if (now != line) lines++;
      if (line.size() < 2000)
        for (auto &l : look) if (std::regex_search(line, l.pattern)) here.push_back(p.string() + ":" + std::to_string(n) + ": " + l.what);
      out += now;
      i = e;
    }
    if (!lines) continue;
    changed++;
    notes.insert(notes.end(), here.begin(), here.end());
    std::cout << p.string() << ": " << lines << (lines == 1 ? " line\n" : " lines\n");
    if (write) {
      std::ofstream f(p, std::ios::binary | std::ios::trunc);
      f << out;
      f.close();
      if (!f) { std::cerr << "ntk-port: can't write " << p.string() << "\n"; return 1; }
    }
  }
  if (!changed) { std::cout << "nothing to change\n"; return 0; }
  std::cout << "\n" << changed << (changed == 1 ? " file" : " files") << (write ? " changed\n" : " would change; add --write to do it\n");
  if (!notes.empty()) {
    std::cout << "\nLook at these yourself:\n";
    for (const str &s : notes) std::cout << "  " << s << "\n";
  }
  return 0;
}
