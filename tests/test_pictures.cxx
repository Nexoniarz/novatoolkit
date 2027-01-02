// Picture files that are broken, or made to break the program that opens them.
#include "test.h"
#include <NTK/N_Anim_GIF_Image.H>
#include <NTK/N_BMP_Image.H>
#include <NTK/N_PNG_Image.H>
#include <NTK/N_PNM_Image.H>
#include <NTK/N_SVG_Image.H>
#include <NTK/n_utf8.h>
#include <limits.h>
#include <stdio.h>

typedef std::string Bytes;

static const unsigned char *raw(const Bytes &b) { return (const unsigned char *)b.data(); }

static Bytes little(unsigned long v, int bytes) {
  Bytes s;
  for (; bytes > 0; bytes--, v >>= 8) s += char(v & 0xff);
  return s;
}

static Bytes big(unsigned long v) {
  Bytes s;
  for (int shift = 24; shift >= 0; shift -= 8) s += char((v >> shift) & 0xff);
  return s;
}

static Bytes chunk(const char *kind, const Bytes &data) {
  Bytes body = kind + data;
  unsigned long crc = 0xffffffffUL;
  for (size_t i = 0; i < body.size(); i++) {
    crc ^= (unsigned char)body[i];
    for (int k = 0; k < 8; k++) crc = crc & 1 ? (crc >> 1) ^ 0xedb88320UL : crc >> 1;
  }
  return big((unsigned long)data.size()) + body + big(crc ^ 0xffffffffUL);
}

// An RGBA picture that only has the first rows, all of them empty, and not compressed.
static Bytes png(unsigned long w, unsigned long h, size_t rows) {
  const size_t size = rows * (w * 4 + 1), most = 65535;
  Bytes data("\x78\x01", 2);
  for (size_t at = 0; at < size; at += most) {
    const size_t n = size - at < most ? size - at : most;
    data += char(0);
    data += little((unsigned long)n, 2) + little(~(unsigned long)n & 0xffff, 2) + Bytes(n, '\0');
  }
  return Bytes("\x89PNG\r\n\x1a\n", 8) + chunk("IHDR", big(w) + big(h) + Bytes("\x08\x06\0\0\0", 5)) +
         chunk("IDAT", data);
}

TEST(picture_sizes) {
  CHECK(N_RGB_Image::size_ok(1, 1, 1));
  CHECK(N_RGB_Image::size_ok(INT_MAX, 1, 1));
  CHECK(!N_RGB_Image::size_ok(INT_MAX, 1, 2) && !N_RGB_Image::size_ok(INT_MAX, INT_MAX, INT_MAX));
  CHECK(!N_RGB_Image::size_ok(65536, 65536, 1) && !N_RGB_Image::size_ok(65536, 16385, 4));
  CHECK(!N_RGB_Image::size_ok(0, 1, 1) && !N_RGB_Image::size_ok(1, -1, 1) && !N_RGB_Image::size_ok(1, 1, 0));
  const size_t before = N_RGB_Image::max_size();
  N_RGB_Image::max_size(100);
  CHECK(N_RGB_Image::size_ok(5, 5, 4) && !N_RGB_Image::size_ok(5, 5, 5));
  N_RGB_Image::max_size(before);
}

TEST(picture_png_too_large) {
  // as 32 bits its size is 262144, which is one row
  const Bytes file = png(65536, 16385, 4);
  N_PNG_Image image(NULL, raw(file), (int)file.size());
  CHECK(image.fail());
  CHECK_EQ(image.w(), 0);
}

TEST(picture_png_cut_off) {
  const Bytes file = png(8, 8, 2);
  N_PNG_Image image(NULL, raw(file), (int)file.size());
  CHECK(image.fail());
}

static Bytes bmp(unsigned long w, unsigned long h, unsigned long colours, const Bytes &pixels) {
  return "BM" + little(0, 8) + little(54, 4) + little(40, 4) + little(w, 4) + little(h, 4) + little(1, 2) +
         little(24, 2) + little(0, 20 - 4) + little(colours, 4) + little(0, 4) + pixels;
}

TEST(picture_bmp_colours) {
  // the image is read, whatever it says about colours it doesn't use
  const unsigned long counts[] = { 0, 256, 257, 100000, 0xffffffffUL };
  for (size_t i = 0; i < sizeof(counts) / sizeof(*counts); i++) {
    const Bytes file = bmp(1, 1, counts[i], Bytes("\x01\x02\x03\0", 4) + Bytes(4 * 100000, '\x55'));
    N_BMP_Image image(NULL, raw(file), (long)file.size());
    CHECK(!image.fail());
    CHECK_EQ(image.w(), 1);
    CHECK(image.array && image.array[0] == 3 && image.array[2] == 1);
  }
}

TEST(picture_bmp_too_large) {
  const Bytes file = bmp(65536, 65536 / 3 + 1, 0, Bytes(1000000, '\x55'));
  N_BMP_Image image(NULL, raw(file), (long)file.size());
  CHECK(image.fail());
}

// One frame of one colour: each code is preceded by the one that clears the table.
static Bytes gif(int screen_w, int screen_h, int w, int h, int pixels) {
  Bytes codes;
  unsigned bits = 0;
  int n = 0;
  auto put = [&](unsigned code) {  // 3 bits: 2 for the colours, and the special codes 4 and 5
    bits |= code << n;
    for (n += 3; n >= 8; n -= 8, bits >>= 8) codes += char(bits & 0xff);
  };
  for (int i = 0; i < pixels; i++) { put(4); put(1); }
  put(5);
  codes += char(bits & 0xff);
  Bytes blocks;
  for (size_t at = 0; at < codes.size(); at += 255) {
    const Bytes part = codes.substr(at, 255);
    blocks += char(part.size());
    blocks += part;
  }
  return "GIF89a" + little(screen_w, 2) + little(screen_h, 2) + Bytes("\x81\0\0", 3) +
         Bytes("\0\0\0\xff\0\0\0\xff\0\0\0\xff", 12) + "," + little(0, 4) + little(w, 2) + little(h, 2) +
         Bytes("\0\x02", 2) + blocks + Bytes("\0;", 2);
}

TEST(picture_gif_frame_beyond_screen) {
  const Bytes file = gif(2, 2, 2, 40, 80);
  N_Anim_GIF_Image image(NULL, raw(file), file.size());
  CHECK_EQ(image.w(), 2);
  CHECK_EQ(image.h(), 2);
}

static void say_nothing(const char *, ...) {}

TEST(picture_gif_too_large) {
  const Bytes file = gif(65535, 65535, 65535, 65535, 10);
  // on Windows an error is a dialog, which waits for somebody to close it
  void (*const before)(const char *, ...) = Ntk::error;
  Ntk::error = say_nothing;
  N_GIF_Image still(NULL, raw(file), file.size());
  CHECK(still.fail());
  N_Anim_GIF_Image moving(NULL, raw(file), file.size());
  CHECK(!moving.valid());
  Ntk::error = before;
}

TEST(picture_svg_too_large) {
  const char *sizes[] = { "width='100000' height='100000'", "width='1e30' height='1'", "width='-5' height='5'" };
  for (size_t i = 0; i < sizeof(sizes) / sizeof(*sizes); i++) {
    const Bytes file = Bytes("<svg xmlns='http://www.w3.org/2000/svg' ") + sizes[i] + "><path d='M0 0h9v9z'/></svg>";
    N_SVG_Image image(NULL, file.c_str());
    CHECK(image.fail());
  }
  N_SVG_Image good(NULL, "<svg xmlns='http://www.w3.org/2000/svg' width='8' height='6'><path d='M0 0h9v9z'/></svg>");
  CHECK(!good.fail());
  CHECK_EQ(good.w(), 8);
}

#ifndef _WIN32  // a file with a name of its own is made in another way there
#include <stdlib.h>
#include <unistd.h>

// Whether this PNM file can't be read.
static bool pnm_fails(const Bytes &file) {
  const char *folder = getenv("TMPDIR");
  Bytes name = Bytes(folder && *folder ? folder : "/tmp") + "/ntk-test-XXXXXX";
  const int fd = mkstemp(&name[0]);
  CHECK(fd >= 0);
  if (fd < 0) return false;
  FILE *f = fdopen(fd, "wb");
  CHECK(f && fwrite(file.data(), 1, file.size(), f) == file.size());
  if (f) fclose(f); else close(fd);
  N_PNM_Image image(name.c_str());
  unlink(name.c_str());
  return image.fail();
}

TEST(picture_pnm_too_large) {
  // as 32 bits its size is 65536, which is one row
  CHECK(pnm_fails("P5\n65536 65537\n255\n" + Bytes(4 * 65536, '\x55')));
}

TEST(picture_pnm_largest_value) {
  CHECK(!pnm_fails("P2\n1 1\n15\n7\n"));
  CHECK(pnm_fails("P2\n1 1\n"));  // it was a division by zero
  CHECK(pnm_fails("P2\n1 1\n0\n7\n"));
  CHECK(pnm_fails("P5\n1 1\n99999999\nab"));
}
#endif

#if !defined(_WIN32) && !defined(__ANDROID__)
#include <NTK/N_Graphics_Driver.H>
#include <NTK/N_Icon.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_PNG_Image.H>
#include <NTK/n_draw.H>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

// Red, or columns of black and white by turns
static void write_icon(const std::string &file, int size, bool red) {
  std::vector<uchar> p(size * size * 3);
  for (int i = 0; i < size * size; i++)
    for (int c = 0; c < 3; c++) p[i * 3 + c] = red ? (c ? 0 : 255) : i % size % 2 ? 255 : 0;
  CHECK_EQ(n_write_png(file.c_str(), p.data(), size, size, 3), 0);
}
static void icon_color(N_Image *icon, int size, uchar *rgb) {          // in its middle, as it is on the screen
  N_Image_Surface s(size, size, 1);
  N_Surface_Device::push_current(&s);
  n_rectf(0, 0, size, size, NTK_BLUE);
  icon->draw(0, 0);
  N_Surface_Device::pop_current();
  N_RGB_Image *got = s.image();
  memcpy(rgb, got->array + got->data_h() / 2 * (got->ld() ? got->ld() : got->data_w() * got->d()) + got->data_w() / 2 * got->d(), 3);
  delete got;
}

TEST(icon_png_is_sharp_on_a_scaled_screen) {
  char dir[] = "/tmp/ntk-icons-XXXXXX";
  if (!mkdtemp(dir)) { CHECK(!"a folder"); return; }
  std::string theme = std::string(dir) + "/ntk-test-icons";
  mkdir(theme.c_str(), 0700);
  FILE *f = fopen((theme + "/index.theme").c_str(), "w");
  if (!f) { CHECK(!"a file"); return; }
  std::string many;                                                     // hicolor's list is as long as this
  for (int i = 0; i < 2000; i++) many += "none" + std::to_string(i) + ",";
  fputs(("[Icon Theme]\nName=x\nDirectories=" + many + "16,64\n").c_str(), f);
  fputs("[16]\nSize=16\nType=Fixed\n[64]\nSize=64\nType=Fixed\n", f);
  fclose(f);
  mkdir((theme + "/16").c_str(), 0700);
  mkdir((theme + "/64").c_str(), 0700);
  write_icon(theme + "/16/both.png", 16, true);
  write_icon(theme + "/64/both.png", 64, false);
  write_icon(theme + "/64/large.png", 64, false);
  // Red all over, but its middle is masked out: an icon is cut as any other drawing.
  f = fopen((theme + "/16/cut.svg").c_str(), "w");
  if (!f) { CHECK(!"a file"); return; }
  fputs("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"16\" height=\"16\"><mask id=\"m\"><rect width=\"16\" height=\"16\" fill=\"#fff\"/>"
        "<rect x=\"4\" y=\"4\" width=\"8\" height=\"8\"/></mask><rect width=\"16\" height=\"16\" fill=\"#f00\" mask=\"url(#m)\"/></svg>", f);
  fclose(f);
  N_Icon::add_folder(dir);
  N_Icon::theme("ntk-test-icons");
  N_Graphics_Driver &screen = N_Graphics_Driver::default_driver();     // what a surface takes its scale from
  float was = screen.scale();
  uchar rgb[3];
  screen.scale(1);
  icon_color(N_Icon::get("both", 16), 16, rgb);
  CHECK(rgb[0] == 255 && rgb[1] == 0);                                  // the file made for this size
  icon_color(N_Icon::get("large", 16), 16, rgb);
  CHECK(abs(rgb[0] - 127) < 3 && abs(rgb[2] - 127) < 3);                // all of its columns, not some
  icon_color(N_Icon::get("cut", 16), 16, rgb);
  CHECK(rgb[0] == 0 && rgb[2] == 255);                                  // what is below it
  screen.scale(3);
  icon_color(N_Icon::get("both", 16), 16, rgb);
  CHECK(abs(rgb[0] - rgb[1]) < 3);                                      // grey: the larger file, made smaller
  screen.scale(was);
  N_Icon::theme(0);
  for (const char *file : { "/16/both.png", "/16/cut.svg", "/64/both.png", "/64/large.png", "/index.theme" }) unlink((theme + file).c_str());
  for (const char *folder : { "/16", "/64", "" }) rmdir((theme + folder).c_str());
  rmdir(dir);
}

// ---- pictures inside SVG files

#include <NTK/N_SVG_Image.H>

static void svg_pixel(const char *svg, int x, int y, uchar *rgba) {     // of a drawing of 8x8, in 16x16 pixels
  N_SVG_Image img(NULL, svg);
  CHECK(!img.fail());
  img.resize(16, 16);
  if (!img.array) { CHECK(!"pixels"); return; }
  memcpy(rgba, img.array + (y * 16 + x) * 4, 4);
}

// One red pixel, as a PNG file
#define RED_PNG "data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAIAAACQd1Pe\n AAAADElEQVR4nGP4z8AAAAMBAQDJ/pLvAAAAAElFTkSuQmCC"

TEST(svg_embedded_pictures) {
  const char *svg = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"8\" height=\"8\">"
    "<rect width=\"8\" height=\"8\" fill=\"#0000ff\"/>"
    "<image x=\"2\" y=\"2\" xlink:href=\"" RED_PNG "\" width=\"4\" height=\"4\" preserveAspectRatio=\"none\"/>"
    "<rect x=\"4\" width=\"4\" height=\"8\" fill=\"#00ff00\"/></svg>";
  uchar p[4] = { 0, 0, 0, 0 };
  svg_pixel(svg, 1, 1, p);
  CHECK(p[0] == 0 && p[1] == 0 && p[2] == 255 && p[3] == 255);          // what is below it
  svg_pixel(svg, 6, 6, p);
  CHECK(p[0] == 255 && p[1] == 0 && p[2] == 0 && p[3] == 255);          // the picture
  svg_pixel(svg, 10, 6, p);
  CHECK(p[0] == 0 && p[1] == 255 && p[2] == 0);                         // what is over it
}

// What is cut off shows nothing, and a gradient from 0 to 1 goes through the whole shape.
TEST(svg_clip_mask_and_gradient) {
  const std::string head = "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"8\" height=\"8\">", end = "</svg>";
  uchar p[4];
  const std::string colours = head + "<defs><linearGradient id=\"g\" x1=\"0\" y1=\"0\" x2=\"1\" y2=\"0\">"
    "<stop offset=\"0\" stop-color=\"#ff0000\"/><stop offset=\"1\" stop-color=\"#0000ff\"/></linearGradient></defs>"
    "<rect width=\"8\" height=\"8\" fill=\"url(#g)\"/>" + end;
  svg_pixel(colours.c_str(), 1, 8, p);
  CHECK(p[0] > 200 && p[2] < 55);
  svg_pixel(colours.c_str(), 14, 8, p);
  CHECK(p[0] < 55 && p[2] > 200);

  // The left half, moved with the group that it cuts: from 2 to 4.
  const std::string clip = head + "<defs><g><clipPath id=\"c\"><rect width=\"2\" height=\"8\"/></clipPath></g></defs>"
    "<g transform=\"translate(2)\" clip-path=\"url(#c)\"><rect x=\"-2\" width=\"8\" height=\"8\" fill=\"#00ff00\"/></g>"
    "<rect y=\"6\" width=\"8\" height=\"2\" fill=\"#0000ff\"/>" + end;
  svg_pixel(clip.c_str(), 2, 4, p);
  CHECK(p[3] == 0);
  svg_pixel(clip.c_str(), 6, 4, p);
  CHECK(p[1] == 255 && p[3] == 255);
  svg_pixel(clip.c_str(), 10, 4, p);
  CHECK(p[3] == 0);
  svg_pixel(clip.c_str(), 12, 14, p);
  CHECK(p[2] == 255 && p[3] == 255);             // what comes after the group is whole

  // A mask: white lets through, black doesn't; in parts of the shape's size.
  const std::string mask = head + "<mask id=\"m\" maskContentUnits=\"objectBoundingBox\"><rect width=\"1\" height=\"1\" fill=\"#fff\"/>"
    "<rect width=\".5\" height=\"1\"/></mask><rect width=\"8\" height=\"8\" fill=\"#ff0000\" style=\"mask:url(#m)\"/>" + end;
  svg_pixel(mask.c_str(), 4, 8, p);
  CHECK(p[3] == 0);
  svg_pixel(mask.c_str(), 12, 8, p);
  CHECK(p[0] == 255 && p[3] == 255);

  // A gradient of one colour is that colour.
  svg_pixel((head + "<linearGradient id=\"g\"><stop offset=\"0\" stop-color=\"#00ff00\"/></linearGradient>"
             "<rect width=\"8\" height=\"8\" fill=\"url(#g)\"/>" + end).c_str(), 8, 8, p);
  CHECK(p[1] == 255 && p[3] == 255);

  // What isn't there, or is made of things that we don't know, cuts nothing.
  const char *const others[] = { "", "<clipPath id=\"c\"><use href=\"#x\"/></clipPath>", "<clipPath id=\"c\"><mask id=\"c\"><clipPath>" };
  for (const char *other : others) {
    svg_pixel((head + "<rect width=\"8\" height=\"8\" fill=\"#ff0000\" clip-path=\"url(#c)\"/>" + other + end).c_str(), 8, 8, p);
    CHECK(p[0] == 255 && p[3] == 255);
  }
  // Too many of them: no more time than an icon may take.
  std::string many = head + "<clipPath id=\"c\">";
  for (int i = 0; i < 2000; i++) many += "<rect width=\"8\" height=\"8\"/>";
  many += "</clipPath>";
  for (int i = 0; i < 1000; i++) many += "<g clip-path=\"url(#c)\"><rect width=\"8\" height=\"8\" fill=\"#00ff00\"/>";
  svg_pixel((many + end).c_str(), 8, 8, p);
  CHECK(p[1] == 255 && p[3] == 255);
}

TEST(svg_embedded_pictures_broken) {
  uchar p[4];
  for (const char *image : { "<image", "<image href=\"", "<image href=\"data:image/png;base64,\"/>", "<image href='data:image/png;base64,AAAA'/>",
                             "<image href=\"/etc/passwd\"/>", "<image width=\"9\" height=\"9\"/>", "<image href=\"" RED_PNG "\"",
                             "<image width=\"1e30\" height=\"1e30\" href=\"" RED_PNG "\"/>", "<image></image>" }) {
    p[2] = 0;
    svg_pixel((std::string("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"8\" height=\"8\"><rect width=\"8\" height=\"8\" fill=\"#0000ff\"/>") +
               image + "</svg>").c_str(), 1, 1, p);
    CHECK(p[2] == 255);                                                 // the rest is drawn
  }
}
#endif
