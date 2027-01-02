//
// A window to draw in with Vulkan.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

/** \file
    N_Vulkan_Window. */

#ifndef N_Vulkan_Window_H
#define N_Vulkan_Window_H

#include "N_Window.H"
#include <stdint.h>

// The names from <vulkan/vulkan.h>, which this header doesn't need. Include
// yours before or after it.
#ifndef VULKAN_CORE_H_
typedef struct VkInstance_T *VkInstance;
typedef struct VkPhysicalDevice_T *VkPhysicalDevice;
typedef struct VkDevice_T *VkDevice;
typedef struct VkQueue_T *VkQueue;
typedef struct VkCommandBuffer_T *VkCommandBuffer;
#  if defined(__LP64__) || defined(_WIN64) || (defined(__x86_64__) && !defined(__ILP32__)) || defined(_M_X64) || defined(__ia64) || defined(_M_IA64) || defined(__aarch64__) || defined(__powerpc64__) || (defined(__riscv) && __riscv_xlen == 64)
typedef struct VkRenderPass_T *VkRenderPass;
#  else
typedef uint64_t VkRenderPass;
#  endif
#endif

/**
  A window to draw in with Vulkan, with NTK's widgets on top if you like.

  NTK looks after what every program needs: the instance and the device, the
  window's pictures, resizing, waiting. You record commands in draw():

  \code
  class Scene : public N_Vulkan_Window {
    void setup() override { ... make the pipeline, for render_pass() and samples() ... }
    void cleanup() override { ... destroy it ... }
    void draw() override {
      vkCmdBindPipeline(commands(), VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
      vkCmdDraw(commands(), 3, 1, 0, 0);
      N_Vulkan_Window::draw();              // the widgets in it
    }
  public:
    Scene(int x, int y, int w, int h) : N_Vulkan_Window(x, y, w, h) {}
    ~Scene() { hide(); }                    // calls cleanup(), which it can't later
  };
  \endcode

  In draw() the render pass has begun, the picture is clear_color(), and the
  viewport and the scissor (both must be dynamic states of your pipelines)
  cover the window. redraw() asks for the next picture. The graphics card
  never works on more than one picture of a window at a time: in draw() you may
  change buffers and the like that the last one used.

  All these windows share one device. The program needs neither the Vulkan SDK
  nor a Vulkan driver to start: see available(). The functions come from
  proc(), or from Vulkan's loader if you link with it.

  Link with ntk::vulkan (ntk-config --use-vulkan).

  Variables for testing: NTK_VULKAN_DEVICE=name (a part of a device's name),
  NTK_VULKAN_DEBUG=1 (the validation layer, if it is installed, writes what the
  program does wrong), NTK_VULKAN_LIBRARY=file (another loader).

  There is none on macOS and iOS: they have N_Metal_Window.
*/
class NTK_EXPORT N_Vulkan_Window : public N_Window {
  class Private;
  friend class Private;
  Private *p_;
  int mode_;
  float clear_[4];
  bool vsync_;
  void init();
  void drop();
protected:
  /** The device and render_pass() are there: make pipelines, load textures.
      Called before the first draw(), and again after cleanup(). */
  virtual void setup() {}
  /** Destroy what setup() has made. The device has finished all work. */
  virtual void cleanup() {}
  /** Yours records the scene into commands(). This one draws the widgets in the window. */
  void draw() NTK_OVERRIDE;
  /** For drawing with NTK's functions (n_draw.H): what is drawn until
      draw_end() goes on top of the scene. */
  void draw_begin();
  void draw_end();
  void flush() NTK_OVERRIDE;
public:
  N_Vulkan_Window(int W, int H, const char *l = 0) : N_Window(W, H, l) { init(); }
  N_Vulkan_Window(int X, int Y, int W, int H, const char *l = 0) : N_Window(X, Y, W, H, l) { init(); }
  ~N_Vulkan_Window();

  /** Is there a device that can draw? The first call looks. */
  static bool available();
  /** Before the first window: the Vulkan version your program is for, as in VkApplicationInfo. 1.0 if you don't say. */
  static void api_version(uint32_t v);
  /** Before the first window: an extension for the device. It is left out if the device doesn't have it, see has_extension(). */
  static void add_extension(const char *name);
  static bool has_extension(const char *name);
  /** Before the first window: the pNext of VkDeviceCreateInfo, for features (a VkPhysicalDeviceFeatures2). It must stay valid. */
  static void device_next(const void *next);

  // These are 0 before available() or the first draw().
  static VkInstance instance();
  static VkPhysicalDevice physical_device();
  static VkDevice device();
  static VkQueue queue();                         ///< for graphics
  static uint32_t queue_family();
  /** A Vulkan function: \code auto draw = (PFN_vkCmdDraw)N_Vulkan_Window::proc("vkCmdDraw"); \endcode */
  static void *proc(const char *name);

  /** NTK_DEPTH and NTK_MULTISAMPLE (4 samples), or 0. The first one is the default. Set it before the window is shown. */
  void mode(int m);
  int mode() const { return mode_; }
  void clear_color(float r, float g, float b, float a = 1) { clear_[0] = r; clear_[1] = g; clear_[2] = b; clear_[3] = a; redraw(); }
  /** Wait for the screen, so that nothing tears and no picture is wasted? It does if you don't say. */
  void vsync(bool on);
  bool vsync() const { return vsync_; }

  /** The render pass draw() is in: subpass 0 has one colour attachment, and one for the depth if mode() says so. */
  VkRenderPass render_pass() const;
  int format() const;                             ///< the colour attachment's VkFormat
  int depth_format() const;                       ///< VkFormat, 0: no depth
  int samples() const;                            ///< VkSampleCountFlagBits
  /** In draw(): records into the render pass. */
  VkCommandBuffer commands() const;
  /** In draw(): what is recorded here happens before the render pass. For copies and compute shaders. */
  VkCommandBuffer commands_before() const;

  float pixels_per_unit();
  int pixel_w();
  int pixel_h();

  void show() NTK_OVERRIDE;
  void show(int argc, char **argv) { N_Window::show(argc, argv); }
  void hide() NTK_OVERRIDE;
  void resize(int X, int Y, int W, int H) NTK_OVERRIDE;
  bool has_own_surface() const NTK_OVERRIDE;
  N_RGB_Image *own_surface_image(int X, int Y, int W, int H) NTK_OVERRIDE;
};

#endif
