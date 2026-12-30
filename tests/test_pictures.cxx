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
