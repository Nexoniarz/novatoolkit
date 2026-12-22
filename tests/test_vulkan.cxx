// N_Vulkan_Window: the scene, widgets on top, resizing, hiding, screenshots.
#include "test.h"
#include <NTK/N_Box.H>
#include <NTK/N_Double_Window.H>
#include <NTK/N_Image_Surface.H>
#include <NTK/N_RGB_Image.H>
#include <NTK/N_Vulkan_Window.H>
#include <NTK/n_draw.H>
#define VK_NO_PROTOTYPES
#include <vulkan/vulkan.h>
#include <string.h>

struct Scene : N_Vulkan_Window {                  // the lower half green, the rest the background: red
  int setups, cleanups, draws;
  bool text;
  Scene(int X, int Y, int W, int H) : N_Vulkan_Window(X, Y, W, H), setups(0), cleanups(0), draws(0), text(false) { clear_color(1, 0, 0); }
  ~Scene() { hide(); }
  void setup() override { setups++; CHECK(device() != 0); CHECK(render_pass() != 0); }
  void cleanup() override { cleanups++; }
  void draw() override {
    draws++;
    PFN_vkCmdClearAttachments clear = (PFN_vkCmdClearAttachments)proc("vkCmdClearAttachments");
    VkClearAttachment a;
    memset(&a, 0, sizeof(a));
    a.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    a.clearValue.color.float32[1] = a.clearValue.color.float32[3] = 1;
    VkClearRect r = { { { 0, pixel_h() / 2 }, { (uint32_t)pixel_w(), (uint32_t)(pixel_h() - pixel_h() / 2) } }, 0, 1 };
    CHECK(commands() != 0 && commands_before() != 0);
    clear(commands(), 1, &a, 1, &r);
    N_Vulkan_Window::draw();
    if (text) {                                   // again, on top of the widgets
      draw_begin();
      n_color(NTK_WHITE);
      n_rectf(0, 0, 10, 10);
      Ntk::set_color(NTK_FREE_COLOR, 0, 0, 255, 128);
      n_color(NTK_FREE_COLOR);
      n_rectf(20, 0, 10, 10);
      draw_end();
    }
  }
};

static unsigned pixel(N_Window *w, int x, int y) {
  N_RGB_Image *i = n_capture_window(w, x, y, 4, 4);
  unsigned v = 1;
  if (i) {
    const uchar *p = (const uchar *)i->data()[0] + (i->ld() ? i->ld() : i->data_w() * i->d()) * (i->data_h() / 2) + i->data_w() / 2 * i->d();
    v = p[0] << 16 | p[1] << 8 | p[2];
  }
  delete i;
  return v;
}

TEST(vulkan_window) {
  if (!N_Vulkan_Window::available()) { printf("    (no Vulkan here)\n"); return; }
  for (int mode : { 0, (int)NTK_DEPTH, NTK_DEPTH | NTK_MULTISAMPLE }) {
    N_Double_Window win(200, 200);
    Scene v(50, 50, 100, 100);
    v.mode(mode);
    v.begin();
    N_Box b(40, 60, 20, 20);
    b.box(NTK_FLAT_BOX);
    b.color(n_rgb_color(0, 0, 255));
    v.end();
    win.resizable(v);
    win.end();
    show(&win);
    wait_until([&] { return !win.damage() && !v.damage() && v.draws; });
    CHECK_EQ(v.setups, 1);
    CHECK_EQ(v.depth_format() != 0, (mode & NTK_DEPTH) != 0);
    CHECK_EQ(v.samples(), mode & NTK_MULTISAMPLE ? 4 : 1);
    CHECK_EQ(pixel(&win, 60, 60), 0xff0000u);
    CHECK_EQ(pixel(&win, 60, 140), 0x00ff00u);
    CHECK_EQ(pixel(&win, 98, 118), 0x0000ffu);    // the widget
    win.size(300, 300);
    wait_until([&] { return !win.damage() && !v.damage(); });
    CHECK_EQ(pixel(&win, 60, 60), 0xff0000u);
    CHECK_EQ(pixel(&win, 60, 240), 0x00ff00u);
    v.clear_color(0, 0, 0);
    v.text = true;
    int before = v.draws;
    wait_until([&] { return !v.damage() && v.draws > before; });
    CHECK_EQ(pixel(&win, 70, 60), 0x000000u);
    CHECK_EQ(pixel(&win, 52, 52), 0xffffffu);
    unsigned half = pixel(&win, 73, 53);
    CHECK((half & 255) > 100 && (half & 255) < 155 && !(half >> 8));
    N_Image_Surface paper(300, 300);              // printing
    N_Surface_Device::push_current(&paper);
    paper.draw(&win);
    N_RGB_Image *i = paper.image();
    N_Surface_Device::pop_current();
    const uchar *p = (const uchar *)i->data()[0] + (240 * i->data_w() + 60) * i->d();
    CHECK_EQ(p[0] << 16 | p[1] << 8 | p[2], 0x00ff00);
    delete i;
    win.hide();
    CHECK_EQ(v.cleanups, 1);
    CHECK_EQ(v.commands() == 0, true);
    before = v.draws;
    show(&win);                                   // and again
    wait_until([&] { return !win.damage() && !v.damage() && v.draws > before; });
    CHECK_EQ(v.setups, 2);
    CHECK_EQ(pixel(&win, 60, 240), 0x00ff00u);
    win.hide();
  }
}

TEST(vulkan_window_alone) {                       // it can be a window of its own; two share the device
  if (!N_Vulkan_Window::available()) { printf("    (no Vulkan here)\n"); return; }
  Scene a(0, 0, 120, 90), b(0, 0, 90, 120);
  show(&a);
  wait_until([&] { return a.draws && !a.damage(); });
  auto play = [](Scene &w) {                      // the pictures keep coming
    int before = w.draws;
    for (int k = 0; k < 20; k++) { w.redraw(); wait_until([&] { return !w.damage(); }); }
    return w.draws - before;
  };
  CHECK(play(a) >= 1);                            // (how many is up to the desktop: headless Weston gives any Vulkan program a few)
  VkDevice d = N_Vulkan_Window::device();
  b.vsync(false);
  show(&b);
  wait_until([&] { return b.draws && !b.damage(); });
  CHECK(d == N_Vulkan_Window::device());
  CHECK(play(b) >= 1);                            // (it may cover the other one, which then has nothing to do)
  a.redraw();
  wait_until([&] { return !a.damage(); });
  CHECK_EQ(pixel(&a, 10, 10), 0xff0000u);
  CHECK_EQ(pixel(&b, 10, 100), 0x00ff00u);
}
