//
// N_Vulkan_Window: a window to draw in with Vulkan.
//
// Vulkan's loader is opened when the first window needs it, so programs start
// without one. Each window has a swapchain, one frame in flight and a render
// pass; the widgets are drawn into an N_Layer, which goes into a texture and
// over the scene. Screenshots and printing draw the scene again, into an image
// that can be read. On Android, whose windows are all pictures in one view,
// that is the only way.
//
// Copyright 2026-2027 by the NovaToolkit authors.
//
// This library is free software. Distribution and use rights are outlined in
// the file "COPYING" which should have been included with this file.
//

#include <config.h>
#include <NTK/N_RGB_Image.H>
#include <NTK/Ntk.H>
#include <NTK/n_draw.H>
#include <NTK/platform.H>
#include "N_Screen_Driver.H"
#include "N_Window_Driver.H"

#define VK_NO_PROTOTYPES
#if defined(_WIN32) && !defined(NTK_USE_X11)
#  define VK_USE_PLATFORM_WIN32_KHR
#elif defined(__ANDROID__)
#  include "drivers/Mobile/N_Mobile_Screen_Driver.H"
#  include "drivers/Mobile/n_canvas.h"
#else
#  ifdef NTK_USE_X11
#    define VK_USE_PLATFORM_XLIB_KHR
#  endif
#  ifdef NTK_USE_WAYLAND
#    define VK_USE_PLATFORM_WAYLAND_KHR
#    include "drivers/Wayland/N_Wayland_Window_Driver.H"
#    include "drivers/Wayland/N_Wayland_Graphics_Driver.H"
#  endif
#endif
#ifndef _WIN32
#  include <dlfcn.h>
#endif
#include <vulkan/vulkan.h>
#include <NTK/N_Vulkan_Window.H>
#ifndef __ANDROID__
#  include "N_Layer.H"
#endif
#include "drivers/Vulkan/n_layer_shaders.h"
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

// ------------------------------------------------------------------ Vulkan's functions

#define INSTANCE_FUNCTIONS(F) \
  F(DestroyInstance) F(EnumeratePhysicalDevices) F(GetPhysicalDeviceProperties) F(GetPhysicalDeviceMemoryProperties) \
  F(GetPhysicalDeviceQueueFamilyProperties) F(GetPhysicalDeviceFormatProperties) F(EnumerateDeviceExtensionProperties) \
  F(CreateDevice) F(GetDeviceProcAddr)
#define SURFACE_FUNCTIONS(F) \
  F(DestroySurfaceKHR) F(GetPhysicalDeviceSurfaceSupportKHR) F(GetPhysicalDeviceSurfaceCapabilitiesKHR) \
  F(GetPhysicalDeviceSurfaceFormatsKHR) F(GetPhysicalDeviceSurfacePresentModesKHR)
#define DEVICE_FUNCTIONS(F) \
  F(GetDeviceQueue) F(DeviceWaitIdle) F(QueueSubmit) F(AllocateMemory) F(FreeMemory) F(MapMemory) F(UnmapMemory) F(InvalidateMappedMemoryRanges) \
  F(CreateImage) F(DestroyImage) F(GetImageMemoryRequirements) F(BindImageMemory) F(CreateImageView) F(DestroyImageView) \
  F(CreateBuffer) F(DestroyBuffer) F(GetBufferMemoryRequirements) F(BindBufferMemory) F(CreateSampler) F(DestroySampler) \
  F(CreateRenderPass) F(DestroyRenderPass) F(CreateFramebuffer) F(DestroyFramebuffer) F(CreateShaderModule) F(DestroyShaderModule) \
  F(CreateDescriptorSetLayout) F(DestroyDescriptorSetLayout) F(CreateDescriptorPool) F(DestroyDescriptorPool) F(AllocateDescriptorSets) \
  F(UpdateDescriptorSets) F(CreatePipelineLayout) F(DestroyPipelineLayout) F(CreateGraphicsPipelines) F(DestroyPipeline) \
  F(CreateCommandPool) F(DestroyCommandPool) F(AllocateCommandBuffers) F(ResetCommandPool) F(BeginCommandBuffer) F(EndCommandBuffer) \
  F(CreateFence) F(DestroyFence) F(WaitForFences) F(ResetFences) F(CreateSemaphore) F(DestroySemaphore) \
  F(CmdBeginRenderPass) F(CmdEndRenderPass) F(CmdSetViewport) F(CmdSetScissor) F(CmdBindPipeline) F(CmdBindDescriptorSets) \
  F(CmdPushConstants) F(CmdDraw) F(CmdPipelineBarrier) F(CmdCopyBufferToImage) F(CmdCopyImageToBuffer)
#define SWAPCHAIN_FUNCTIONS(F) \
  F(CreateSwapchainKHR) F(DestroySwapchainKHR) F(GetSwapchainImagesKHR) F(AcquireNextImageKHR) F(QueuePresentKHR)

#define DECLARE(name) static PFN_vk##name vk##name;
INSTANCE_FUNCTIONS(DECLARE) SURFACE_FUNCTIONS(DECLARE) DEVICE_FUNCTIONS(DECLARE) SWAPCHAIN_FUNCTIONS(DECLARE)
#undef DECLARE

static PFN_vkGetInstanceProcAddr get_proc;
static VkInstance the_instance;
static VkPhysicalDevice gpu;
static VkDevice dev;
static VkQueue the_queue;
static uint32_t family;
static bool has_surfaces;                         // the extensions for windows
static uint32_t wanted_version = VK_API_VERSION_1_0;
static const void *wanted_next;
static std::vector<std::string> wanted, enabled;

static bool ok(VkResult r, const char *what) {
  if (r >= 0) return true;
  static VkResult last = VK_SUCCESS;              // once is enough
  if (r != last) Ntk::error("Vulkan: %s failed (%d)", what, (int)r);
  last = r;
  return false;
}

static bool open_loader() {
  static bool tried = false;
  if (tried) return get_proc != 0;
  tried = true;
  const char *file = getenv("NTK_VULKAN_LIBRARY");
#ifdef _WIN32
  HMODULE lib = LoadLibraryA(file ? file : "vulkan-1.dll");
  if (lib) *(FARPROC *)&get_proc = GetProcAddress(lib, "vkGetInstanceProcAddr");
#else
  void *lib = dlopen(file ? file : "libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
  if (!lib && !file) lib = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
  if (lib) *(void **)&get_proc = dlsym(lib, "vkGetInstanceProcAddr");
#endif
  return get_proc != 0;
}

static VKAPI_ATTR VkBool32 VKAPI_CALL debug_message(VkDebugUtilsMessageSeverityFlagBitsEXT, VkDebugUtilsMessageTypeFlagsEXT,
                                                    const VkDebugUtilsMessengerCallbackDataEXT *data, void *) {
  Ntk::warning("Vulkan: %s", data->pMessage);
  return VK_FALSE;
}

static bool make_instance() {
  static bool tried = false;
  if (tried) return the_instance != 0;
  tried = true;
  if (!open_loader()) return false;
  PFN_vkEnumerateInstanceExtensionProperties list = (PFN_vkEnumerateInstanceExtensionProperties)get_proc(0, "vkEnumerateInstanceExtensionProperties");
  PFN_vkEnumerateInstanceLayerProperties layers = (PFN_vkEnumerateInstanceLayerProperties)get_proc(0, "vkEnumerateInstanceLayerProperties");
  PFN_vkCreateInstance create = (PFN_vkCreateInstance)get_proc(0, "vkCreateInstance");
  PFN_vkEnumerateInstanceVersion version = (PFN_vkEnumerateInstanceVersion)get_proc(0, "vkEnumerateInstanceVersion");
  if (!list || !create) return false;
  uint32_t n = 0;
  list(0, &n, 0);
  std::vector<VkExtensionProperties> there(n);
  list(0, &n, there.data());
  std::vector<const char *> use, use_layers;
  static const char *const ours[] = { "VK_KHR_surface", "VK_KHR_xlib_surface", "VK_KHR_wayland_surface", "VK_KHR_win32_surface" };
#ifndef __ANDROID__
  int platforms = 0;
  for (const char *name : ours)
    for (auto &e : there) if (!strcmp(e.extensionName, name)) { use.push_back(name); platforms++; }
  has_surfaces = platforms > 1;
#else
  (void)ours;
#endif
  const char *debug = getenv("NTK_VULKAN_DEBUG");
  bool messages = false;
  if (debug && *debug && *debug != '0') {
    uint32_t k = 0;
    if (layers) layers(&k, 0);
    std::vector<VkLayerProperties> l(k);
    if (layers) layers(&k, l.data());
    for (auto &i : l) if (!strcmp(i.layerName, "VK_LAYER_KHRONOS_validation")) use_layers.push_back("VK_LAYER_KHRONOS_validation");
    if (use_layers.empty()) Ntk::warning("Vulkan: the validation layer isn't installed");
    else { use.push_back("VK_EXT_debug_utils"); messages = true; }
  }
  VkApplicationInfo app = { VK_STRUCTURE_TYPE_APPLICATION_INFO };
  app.pEngineName = "NovaToolkit";
  app.apiVersion = version ? wanted_version : VK_API_VERSION_1_0;                     // a 1.0 loader takes nothing newer
  VkInstanceCreateInfo info = { VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO };
  info.pApplicationInfo = &app;
  info.enabledExtensionCount = (uint32_t)use.size();
  info.ppEnabledExtensionNames = use.data();
  info.enabledLayerCount = (uint32_t)use_layers.size();
  info.ppEnabledLayerNames = use_layers.data();
  if (create(&info, 0, &the_instance) < 0) { the_instance = 0; return false; }
#define LOAD(name) vk##name = (PFN_vk##name)get_proc(the_instance, "vk" #name);
  INSTANCE_FUNCTIONS(LOAD)
  if (has_surfaces) { SURFACE_FUNCTIONS(LOAD) }
#undef LOAD
  if (messages) {
    PFN_vkCreateDebugUtilsMessengerEXT listen = (PFN_vkCreateDebugUtilsMessengerEXT)get_proc(the_instance, "vkCreateDebugUtilsMessengerEXT");
    VkDebugUtilsMessengerCreateInfoEXT m = { VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT };
    m.messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
    m.messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT;
    m.pfnUserCallback = debug_message;
    static VkDebugUtilsMessengerEXT messenger;
    if (listen) listen(the_instance, &m, 0, &messenger);
  }
  return true;
}

static bool device_has(VkPhysicalDevice d, const char *name) {
  uint32_t n = 0;
  vkEnumerateDeviceExtensionProperties(d, 0, &n, 0);
  std::vector<VkExtensionProperties> e(n);
  vkEnumerateDeviceExtensionProperties(d, 0, &n, e.data());
  for (auto &i : e) if (!strcmp(i.extensionName, name)) return true;
  return false;
}

static int graphics_family(VkPhysicalDevice d, VkSurfaceKHR surface) {               // -1: it has none for this window
  uint32_t n = 0;
  vkGetPhysicalDeviceQueueFamilyProperties(d, &n, 0);
  std::vector<VkQueueFamilyProperties> q(n);
  vkGetPhysicalDeviceQueueFamilyProperties(d, &n, q.data());
  for (uint32_t i = 0; i < n; i++) {
    if (!(q[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) continue;
    VkBool32 can = VK_TRUE;
    if (surface && vkGetPhysicalDeviceSurfaceSupportKHR(d, i, surface, &can) < 0) can = VK_FALSE;
    if (can) return (int)i;
  }
  return -1;
}

// The driver's first device that isn't a processor pretending to be one.
static VkPhysicalDevice choose(VkSurfaceKHR surface) {
  uint32_t n = 0;
  if (vkEnumeratePhysicalDevices(the_instance, &n, 0) < 0) return 0;
  std::vector<VkPhysicalDevice> all(n);
  vkEnumeratePhysicalDevices(the_instance, &n, all.data());
  const char *name = getenv("NTK_VULKAN_DEVICE");
  VkPhysicalDevice best = 0;
  int points = -1;
  for (uint32_t i = 0; i < n; i++) {
    VkPhysicalDeviceProperties p;
    vkGetPhysicalDeviceProperties(all[i], &p);
    if (graphics_family(all[i], surface) < 0) continue;
    if (surface) {                                // some say yes and then have no way to show it
      uint32_t formats = 0;
      if (!device_has(all[i], "VK_KHR_swapchain") || vkGetPhysicalDeviceSurfaceFormatsKHR(all[i], surface, &formats, 0) < 0 || !formats) continue;
    }
    int now = p.deviceType == VK_PHYSICAL_DEVICE_TYPE_CPU ? 0 : 1;
    if (name && strstr(p.deviceName, name)) now += 2;
    if (now > points) { points = now; best = all[i]; }
  }
  return best;
}

static bool make_device(VkSurfaceKHR surface) {
  if (dev) return true;
  if (!make_instance()) return false;
  if (!(gpu = choose(surface))) {
    static bool said = false;
    if (!said) Ntk::error("Vulkan: no device can show anything in this window");
    said = true;
    return false;
  }
  family = (uint32_t)graphics_family(gpu, surface);
  float priority = 1;
  VkDeviceQueueCreateInfo q = { VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO };
  q.queueFamilyIndex = family;
  q.queueCount = 1;
  q.pQueuePriorities = &priority;
  enabled.clear();
  if (has_surfaces && device_has(gpu, "VK_KHR_swapchain")) enabled.push_back("VK_KHR_swapchain");
  for (auto &e : wanted) if (device_has(gpu, e.c_str())) enabled.push_back(e);
  std::vector<const char *> names;
  for (auto &e : enabled) names.push_back(e.c_str());
  VkDeviceCreateInfo info = { VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO };
  info.pNext = wanted_next;
  info.queueCreateInfoCount = 1;
  info.pQueueCreateInfos = &q;
  info.enabledExtensionCount = (uint32_t)names.size();
  info.ppEnabledExtensionNames = names.data();
  if (!ok(vkCreateDevice(gpu, &info, 0, &dev), "vkCreateDevice")) { dev = 0; return false; }
#define LOAD(name) vk##name = (PFN_vk##name)vkGetDeviceProcAddr(dev, "vk" #name);
  DEVICE_FUNCTIONS(LOAD)
  if (N_Vulkan_Window::has_extension("VK_KHR_swapchain")) { SWAPCHAIN_FUNCTIONS(LOAD) }
#undef LOAD
  vkGetDeviceQueue(dev, family, 0, &the_queue);
  return true;
}

bool N_Vulkan_Window::available() {
#ifndef __ANDROID__
  return make_instance() && has_surfaces && (dev || choose(0));
#else
  return make_instance() && (dev || choose(0));
#endif
}
void N_Vulkan_Window::api_version(uint32_t v) { wanted_version = v; }
void N_Vulkan_Window::add_extension(const char *name) { wanted.push_back(name); }
bool N_Vulkan_Window::has_extension(const char *name) {
  for (auto &e : enabled) if (e == name) return true;
  return false;
}
void N_Vulkan_Window::device_next(const void *next) { wanted_next = next; }
VkInstance N_Vulkan_Window::instance() { return the_instance; }
VkPhysicalDevice N_Vulkan_Window::physical_device() { return gpu; }
VkDevice N_Vulkan_Window::device() { return dev; }
VkQueue N_Vulkan_Window::queue() { return the_queue; }
uint32_t N_Vulkan_Window::queue_family() { return family; }
void *N_Vulkan_Window::proc(const char *name) {
  if (!open_loader()) return 0;
  void *p = 0;
  if (dev) p = (void *)vkGetDeviceProcAddr(dev, name);
  return p ? p : (void *)get_proc(make_instance() ? the_instance : 0, name);
}

// ------------------------------------------------------------------ images and buffers with their memory

static int memory_type(uint32_t bits, VkMemoryPropertyFlags want) {
  VkPhysicalDeviceMemoryProperties m;
  vkGetPhysicalDeviceMemoryProperties(gpu, &m);
  for (uint32_t i = 0; i < m.memoryTypeCount; i++)
    if ((bits & (1u << i)) && (m.memoryTypes[i].propertyFlags & want) == want) return (int)i;
  return -1;
}

static VkDeviceMemory allocate(const VkMemoryRequirements &r, VkMemoryPropertyFlags want, VkMemoryPropertyFlags better = 0) {
  int type = better ? memory_type(r.memoryTypeBits, want | better) : -1;
  if (type < 0) type = memory_type(r.memoryTypeBits, want);
  if (type < 0) type = memory_type(r.memoryTypeBits, 0);
  VkMemoryAllocateInfo a = { VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
  a.allocationSize = r.size;
  a.memoryTypeIndex = (uint32_t)type;
  VkDeviceMemory m = 0;
  return type >= 0 && ok(vkAllocateMemory(dev, &a, 0, &m), "vkAllocateMemory") ? m : (VkDeviceMemory)0;
}

struct Picture {
  VkImage image;
  VkDeviceMemory memory;
  VkImageView view;
  int w, h;
  Picture() : image(0), memory(0), view(0), w(0), h(0) {}
  bool make(int W, int H, VkFormat f, VkImageUsageFlags use, VkImageAspectFlags aspect, VkSampleCountFlagBits samples = VK_SAMPLE_COUNT_1_BIT) {
    drop();
    VkImageCreateInfo i = { VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO };
    i.imageType = VK_IMAGE_TYPE_2D;
    i.format = f;
    i.extent.width = (uint32_t)W;
    i.extent.height = (uint32_t)H;
    i.extent.depth = 1;
    i.mipLevels = i.arrayLayers = 1;
    i.samples = samples;
    i.tiling = VK_IMAGE_TILING_OPTIMAL;
    i.usage = use;
    if (!ok(vkCreateImage(dev, &i, 0, &image), "vkCreateImage")) { image = 0; return false; }
    VkMemoryRequirements r;
    vkGetImageMemoryRequirements(dev, image, &r);
    if (!(memory = allocate(r, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT))) { drop(); return false; }
    vkBindImageMemory(dev, image, memory, 0);
    if (!(view = view_of(image, f, aspect))) { drop(); return false; }
    w = W;
    h = H;
    return true;
  }
  static VkImageView view_of(VkImage image, VkFormat f, VkImageAspectFlags aspect) {
    VkImageViewCreateInfo v = { VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO };
    v.image = image;
    v.viewType = VK_IMAGE_VIEW_TYPE_2D;
    v.format = f;
    v.subresourceRange.aspectMask = aspect;
    v.subresourceRange.levelCount = v.subresourceRange.layerCount = 1;
    VkImageView view = 0;
    return ok(vkCreateImageView(dev, &v, 0, &view), "vkCreateImageView") ? view : (VkImageView)0;
  }
  void drop() {
    if (view) vkDestroyImageView(dev, view, 0);
    if (image) vkDestroyImage(dev, image, 0);
    if (memory) vkFreeMemory(dev, memory, 0);
    *this = Picture();
  }
};

struct Bytes {                                    // that both sides can reach
  VkBuffer buffer;
  VkDeviceMemory memory;
  void *data;
  size_t size;
  Bytes() : buffer(0), memory(0), data(0), size(0) {}
  bool make(size_t n, VkBufferUsageFlags use, bool reading) {
    if (size >= n) return true;
    drop();
    VkBufferCreateInfo b = { VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    b.size = n;
    b.usage = use;
    if (!ok(vkCreateBuffer(dev, &b, 0, &buffer), "vkCreateBuffer")) { buffer = 0; return false; }
    VkMemoryRequirements r;
    vkGetBufferMemoryRequirements(dev, buffer, &r);
    memory = allocate(r, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, reading ? VK_MEMORY_PROPERTY_HOST_CACHED_BIT : 0);
    if (!memory) { drop(); return false; }
    vkBindBufferMemory(dev, buffer, memory, 0);
    if (!ok(vkMapMemory(dev, memory, 0, VK_WHOLE_SIZE, 0, &data), "vkMapMemory")) { data = 0; drop(); return false; }
    size = n;
    return true;
  }
  void drop() {
    if (data) vkUnmapMemory(dev, memory);
    if (buffer) vkDestroyBuffer(dev, buffer, 0);
    if (memory) vkFreeMemory(dev, memory, 0);
    *this = Bytes();
  }
};

static void barrier(VkCommandBuffer c, VkImage image, VkImageLayout from, VkImageLayout to, VkAccessFlags before, VkAccessFlags after,
                    VkPipelineStageFlags first, VkPipelineStageFlags second) {
  VkImageMemoryBarrier b = { VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER };
  b.srcAccessMask = before;
  b.dstAccessMask = after;
  b.oldLayout = from;
  b.newLayout = to;
  b.srcQueueFamilyIndex = b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
  b.image = image;
  b.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
  b.subresourceRange.levelCount = b.subresourceRange.layerCount = 1;
  vkCmdPipelineBarrier(c, first, second, 0, 0, 0, 0, 0, 1, &b);
}

// ------------------------------------------------------------------ a window's things

class N_Vulkan_Window::Private {
public:
  N_Vulkan_Window *win;
  VkSurfaceKHR surface;
  VkSwapchainKHR chain;
  std::vector<VkImage> images;
  std::vector<VkImageView> views;
  std::vector<VkFramebuffer> frames;
  std::vector<VkSemaphore> drawn;                 // one for each picture: presenting may still need it in the next frame
  VkSemaphore got;
  VkFence done;
  bool pending;                                   // `done` will be signalled
  VkCommandPool pool;
  VkCommandBuffer cmd[2];                         // before the pass, in the pass
  VkFormat colour, depth;
  VkSampleCountFlagBits samples;
  VkRenderPass pass[2];                           // for the screen, for an image to read
  Picture many, deep;                             // for NTK_MULTISAMPLE, NTK_DEPTH
  int pw, ph;                                     // the swapchain's
  bool stale, set_up, recording;
  // an image to read
  Picture still;
  VkFramebuffer still_frame;
  Bytes still_bytes;
  // the widgets
#ifndef __ANDROID__
  N_Layer layer;
#endif
  Picture layer_picture;
  Bytes layer_bytes;
  VkSampler sampler;
  VkDescriptorSetLayout set_layout;
  VkDescriptorPool set_pool;
  VkDescriptorSet set;
  VkPipelineLayout layout;
  VkPipeline pipeline;
  int to_w, to_h;                                 // what is being drawn

  Private(N_Vulkan_Window *w) : win(w), surface(0), chain(0), got(0), done(0), pending(false), pool(0),
    colour(VK_FORMAT_UNDEFINED), depth(VK_FORMAT_UNDEFINED), samples(VK_SAMPLE_COUNT_1_BIT), pw(0), ph(0), stale(false), set_up(false), recording(false),
    still_frame(0), sampler(0), set_layout(0), set_pool(0), set(0), layout(0), pipeline(0), to_w(0), to_h(0) {
    cmd[0] = cmd[1] = 0;
    pass[0] = pass[1] = 0;
  }

  bool make_surface() {
    if (surface) return true;
#ifdef __ANDROID__
    return false;
#else
    if (!make_instance() || !has_surfaces) return false;
    VkResult r = VK_ERROR_EXTENSION_NOT_PRESENT;
#  if defined(VK_USE_PLATFORM_WIN32_KHR)
    PFN_vkCreateWin32SurfaceKHR create = (PFN_vkCreateWin32SurfaceKHR)get_proc(the_instance, "vkCreateWin32SurfaceKHR");
    VkWin32SurfaceCreateInfoKHR i = { VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR };
    i.hinstance = GetModuleHandle(0);
    i.hwnd = n_xid(win);
    if (create) r = create(the_instance, &i, 0, &surface);
#  else
#    ifdef VK_USE_PLATFORM_WAYLAND_KHR
    if (n_wl_display()) {
      PFN_vkCreateWaylandSurfaceKHR create = (PFN_vkCreateWaylandSurfaceKHR)get_proc(the_instance, "vkCreateWaylandSurfaceKHR");
      VkWaylandSurfaceCreateInfoKHR i = { VK_STRUCTURE_TYPE_WAYLAND_SURFACE_CREATE_INFO_KHR };
      i.display = n_wl_display();
      i.surface = n_wl_surface(n_wl_xid(win));
      if (create) r = create(the_instance, &i, 0, &surface);
    } else
#    endif
    {
#    ifdef VK_USE_PLATFORM_XLIB_KHR
      PFN_vkCreateXlibSurfaceKHR create = (PFN_vkCreateXlibSurfaceKHR)get_proc(the_instance, "vkCreateXlibSurfaceKHR");
      VkXlibSurfaceCreateInfoKHR i = { VK_STRUCTURE_TYPE_XLIB_SURFACE_CREATE_INFO_KHR };
      i.dpy = n_display;
      i.window = n_xid(win);
      if (create) r = create(the_instance, &i, 0, &surface);
#    endif
    }
#  endif
    if (!ok(r, "making a surface for the window")) { surface = 0; return false; }
    return true;
#endif
  }

  // What stays while the window is there.
  bool begin() {
    if (set_up) return true;
#ifndef __ANDROID__
    if (!make_surface() || !make_device(surface)) return false;
    VkBool32 can = VK_FALSE;
    if (!vkCreateSwapchainKHR || vkGetPhysicalDeviceSurfaceSupportKHR(gpu, family, surface, &can) < 0 || !can) {
      Ntk::error("Vulkan: the device can't show anything in this window");
      return false;
    }
    uint32_t n = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &n, 0);
    std::vector<VkSurfaceFormatKHR> f(n);
    vkGetPhysicalDeviceSurfaceFormatsKHR(gpu, surface, &n, f.data());
    if (!n) return false;
    colour = f[0].format == VK_FORMAT_UNDEFINED ? VK_FORMAT_B8G8R8A8_UNORM : f[0].format;
    for (auto &i : f)                             // plain numbers, as in other windows
      if (i.format == VK_FORMAT_B8G8R8A8_UNORM || i.format == VK_FORMAT_R8G8B8A8_UNORM) { colour = i.format; break; }
#else
    if (!make_device(0)) return false;
    colour = VK_FORMAT_R8G8B8A8_UNORM;
#endif
    depth = VK_FORMAT_UNDEFINED;
    if (win->mode_ & NTK_DEPTH) {
      static const VkFormat kinds[] = { VK_FORMAT_D32_SFLOAT, VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D16_UNORM };
      for (VkFormat k : kinds) {
        VkFormatProperties p;
        vkGetPhysicalDeviceFormatProperties(gpu, k, &p);
        if (p.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) { depth = k; break; }
      }
    }
    samples = VK_SAMPLE_COUNT_1_BIT;
    if (win->mode_ & NTK_MULTISAMPLE) {
      VkPhysicalDeviceProperties p;
      vkGetPhysicalDeviceProperties(gpu, &p);
      if (p.limits.framebufferColorSampleCounts & p.limits.framebufferDepthSampleCounts & VK_SAMPLE_COUNT_4_BIT) samples = VK_SAMPLE_COUNT_4_BIT;
    }
    VkCommandPoolCreateInfo pi = { VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO };
    pi.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    pi.queueFamilyIndex = family;
    VkFenceCreateInfo fi = { VK_STRUCTURE_TYPE_FENCE_CREATE_INFO };
    VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    if (!ok(vkCreateCommandPool(dev, &pi, 0, &pool), "vkCreateCommandPool") || !ok(vkCreateFence(dev, &fi, 0, &done), "vkCreateFence") ||
        !ok(vkCreateSemaphore(dev, &si, 0, &got), "vkCreateSemaphore")) return false;
    VkCommandBufferAllocateInfo ci = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO };
    ci.commandPool = pool;
    ci.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    ci.commandBufferCount = 2;
    if (!ok(vkAllocateCommandBuffers(dev, &ci, cmd), "vkAllocateCommandBuffers")) return false;
    if (!make_pass(0) || !make_pass(1)) return false;
#ifndef __ANDROID__
    if (!make_pipeline()) return false;
#endif
    set_up = true;
    win->setup();
    return true;
  }

  bool make_pass(int k) {
    VkAttachmentDescription a[3];
    memset(a, 0, sizeof(a));
    uint32_t n = 0;
    bool multi = samples != VK_SAMPLE_COUNT_1_BIT;
    VkImageLayout last = k ? VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL : VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentReference colour_ref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL }, depth_ref = { 0, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL },
      single_ref = { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
    a[n].format = colour;
    a[n].samples = samples;
    a[n].loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    a[n].storeOp = multi ? VK_ATTACHMENT_STORE_OP_DONT_CARE : VK_ATTACHMENT_STORE_OP_STORE;
    a[n].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    a[n].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    a[n].finalLayout = multi ? VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL : last;
    n++;
    if (depth) {
      depth_ref.attachment = n;
      a[n].format = depth;
      a[n].samples = samples;
      a[n].loadOp = a[n].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
      a[n].storeOp = a[n].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
      a[n].finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
      n++;
    }
    if (multi) {
      single_ref.attachment = n;
      a[n].format = colour;
      a[n].samples = VK_SAMPLE_COUNT_1_BIT;
      a[n].loadOp = a[n].stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
      a[n].storeOp = VK_ATTACHMENT_STORE_OP_STORE;
      a[n].stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
      a[n].finalLayout = last;
      n++;
    }
    VkSubpassDescription s;
    memset(&s, 0, sizeof(s));
    s.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    s.colorAttachmentCount = 1;
    s.pColorAttachments = &colour_ref;
    if (depth) s.pDepthStencilAttachment = &depth_ref;
    if (multi) s.pResolveAttachments = &single_ref;
    // The same in both, or pipelines would fit only one of them.
    const VkPipelineStageFlags TESTS = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
    VkSubpassDependency d[2] = {
      { VK_SUBPASS_EXTERNAL, 0, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | TESTS, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT | TESTS,
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, 0 },
      { 0, VK_SUBPASS_EXTERNAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT,
        VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, 0 } };
    VkRenderPassCreateInfo i = { VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO };
    i.attachmentCount = n;
    i.pAttachments = a;
    i.subpassCount = 1;
    i.pSubpasses = &s;
    i.dependencyCount = 2;
    i.pDependencies = d;
    return ok(vkCreateRenderPass(dev, &i, 0, &pass[k]), "vkCreateRenderPass");
  }

  bool make_frame(int k, VkImageView view, int w, int h, VkFramebuffer &f) {
    VkImageView v[3];
    uint32_t n = 0;
    bool multi = samples != VK_SAMPLE_COUNT_1_BIT;
    if ((multi && (many.w != w || many.h != h) && !many.make(w, h, colour, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT, VK_IMAGE_ASPECT_COLOR_BIT, samples)) ||
        (depth && (deep.w != w || deep.h != h) && !deep.make(w, h, depth, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_IMAGE_ASPECT_DEPTH_BIT, samples))) return false;
    v[n++] = multi ? many.view : view;
    if (depth) v[n++] = deep.view;
    if (multi) v[n++] = view;
    VkFramebufferCreateInfo i = { VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO };
    i.renderPass = pass[k];
    i.attachmentCount = n;
    i.pAttachments = v;
    i.width = (uint32_t)w;
    i.height = (uint32_t)h;
    i.layers = 1;
    return ok(vkCreateFramebuffer(dev, &i, 0, &f), "vkCreateFramebuffer");
  }

#ifndef __ANDROID__
  bool make_pipeline() {
    VkSamplerCreateInfo sa = { VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO };
    sa.addressModeU = sa.addressModeV = sa.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    VkDescriptorSetLayoutBinding b = { 0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1, VK_SHADER_STAGE_FRAGMENT_BIT, 0 };
    VkDescriptorSetLayoutCreateInfo sl = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO };
    sl.bindingCount = 1;
    sl.pBindings = &b;
    VkDescriptorPoolSize size = { VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 1 };
    VkDescriptorPoolCreateInfo dp = { VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO };
    dp.maxSets = dp.poolSizeCount = 1;
    dp.pPoolSizes = &size;
    if (!ok(vkCreateSampler(dev, &sa, 0, &sampler), "vkCreateSampler") || !ok(vkCreateDescriptorSetLayout(dev, &sl, 0, &set_layout), "vkCreateDescriptorSetLayout") ||
        !ok(vkCreateDescriptorPool(dev, &dp, 0, &set_pool), "vkCreateDescriptorPool")) return false;
    VkDescriptorSetAllocateInfo da = { VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
    da.descriptorPool = set_pool;
    da.descriptorSetCount = 1;
    da.pSetLayouts = &set_layout;
    VkPushConstantRange push = { VK_SHADER_STAGE_VERTEX_BIT, 0, 8 * sizeof(float) };
    VkPipelineLayoutCreateInfo pl = { VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO };
    pl.setLayoutCount = pl.pushConstantRangeCount = 1;
    pl.pSetLayouts = &set_layout;
    pl.pPushConstantRanges = &push;
    if (!ok(vkAllocateDescriptorSets(dev, &da, &set), "vkAllocateDescriptorSets") || !ok(vkCreatePipelineLayout(dev, &pl, 0, &layout), "vkCreatePipelineLayout")) return false;
    VkPipelineShaderStageCreateInfo stage[2] = { { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO }, { VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO } };
    VkShaderModule module[2] = { 0, 0 };
    for (int k = 0; k < 2; k++) {
      VkShaderModuleCreateInfo m = { VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO };
      m.codeSize = k ? sizeof(n_layer_frag) : sizeof(n_layer_vert);
      m.pCode = k ? n_layer_frag : n_layer_vert;
      ok(vkCreateShaderModule(dev, &m, 0, &module[k]), "vkCreateShaderModule");
      stage[k].stage = k ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT;
      stage[k].module = module[k];
      stage[k].pName = "main";
    }
    VkPipelineVertexInputStateCreateInfo vertices = { VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO };
    VkPipelineInputAssemblyStateCreateInfo strip = { VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO };
    strip.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_STRIP;
    VkPipelineViewportStateCreateInfo view = { VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO };
    view.viewportCount = view.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo raster = { VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO };
    raster.lineWidth = 1;
    VkPipelineMultisampleStateCreateInfo multi = { VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO };
    multi.rasterizationSamples = samples;
    VkPipelineDepthStencilStateCreateInfo no_depth = { VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO };
    VkPipelineColorBlendAttachmentState over;
    memset(&over, 0, sizeof(over));
    over.blendEnable = VK_TRUE;                   // the colours have their alpha in them
    over.srcColorBlendFactor = over.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    over.dstColorBlendFactor = over.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    over.colorWriteMask = 15;
    VkPipelineColorBlendStateCreateInfo blend = { VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO };
    blend.attachmentCount = 1;
    blend.pAttachments = &over;
    static const VkDynamicState later[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR };
    VkPipelineDynamicStateCreateInfo dynamic = { VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO };
    dynamic.dynamicStateCount = 2;
    dynamic.pDynamicStates = later;
    VkGraphicsPipelineCreateInfo i = { VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO };
    i.stageCount = 2;
    i.pStages = stage;
    i.pVertexInputState = &vertices;
    i.pInputAssemblyState = &strip;
    i.pViewportState = &view;
    i.pRasterizationState = &raster;
    i.pMultisampleState = &multi;
    i.pDepthStencilState = &no_depth;
    i.pColorBlendState = &blend;
    i.pDynamicState = &dynamic;
    i.layout = layout;
    i.renderPass = pass[0];
    bool made = module[0] && module[1] && ok(vkCreateGraphicsPipelines(dev, 0, 1, &i, 0, &pipeline), "vkCreateGraphicsPipelines");
    for (int k = 0; k < 2; k++) if (module[k]) vkDestroyShaderModule(dev, module[k], 0);
    return made;
  }

  void draw_layer() {
    int x, y, w, h;
    if (!has_layer || !layer.used(x, y, w, h)) return;
    int W = layer.pixel_w(), H = layer.pixel_h();
    const size_t line = (size_t)w * 4;
    bool fresh = layer_picture.w != W || layer_picture.h != H;
    if (fresh && !layer_picture.make(W, H, N_Layer::bgra() ? VK_FORMAT_B8G8R8A8_UNORM : VK_FORMAT_R8G8B8A8_UNORM,
                                     VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VK_IMAGE_ASPECT_COLOR_BIT)) return;
    if (!layer_bytes.make((size_t)W * H * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, false)) return;
    for (int j = 0; j < h; j++) memcpy((char *)layer_bytes.data + j * line, layer.pixels() + ((size_t)(y + j) * W + x) * 4, line);
    barrier(cmd[0], layer_picture.image, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, VK_ACCESS_TRANSFER_WRITE_BIT,
            VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    VkBufferImageCopy c;
    memset(&c, 0, sizeof(c));
    c.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    c.imageSubresource.layerCount = 1;
    c.imageOffset.x = x;
    c.imageOffset.y = y;
    c.imageExtent.width = (uint32_t)w;
    c.imageExtent.height = (uint32_t)h;
    c.imageExtent.depth = 1;
    vkCmdCopyBufferToImage(cmd[0], layer_bytes.buffer, layer_picture.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &c);
    barrier(cmd[0], layer_picture.image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
            VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    if (fresh) {                                  // (a new view may have the old one's handle)
      VkDescriptorImageInfo i = { sampler, layer_picture.view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
      VkWriteDescriptorSet s = { VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
      s.dstSet = set;
      s.descriptorCount = 1;
      s.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
      s.pImageInfo = &i;
      vkUpdateDescriptorSets(dev, 1, &s, 0, 0);
    }
    whole();
    float place[8] = { x * 2.f / W - 1, y * 2.f / H - 1, (x + w) * 2.f / W - 1, (y + h) * 2.f / H - 1, float(x) / W, float(y) / H, float(x + w) / W, float(y + h) / H };
    vkCmdBindPipeline(cmd[1], VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
    vkCmdBindDescriptorSets(cmd[1], VK_PIPELINE_BIND_POINT_GRAPHICS, layout, 0, 1, &set, 0, 0);
    vkCmdPushConstants(cmd[1], layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(place), place);
    vkCmdDraw(cmd[1], 4, 1, 0, 0);
  }
  bool has_layer = false;                         // draw_begin() was called for this frame
#endif

  void whole() {                                  // the viewport and the scissor
    VkViewport v = { 0, 0, (float)to_w, (float)to_h, 0, 1 };
    VkRect2D s = { { 0, 0 }, { (uint32_t)to_w, (uint32_t)to_h } };
    vkCmdSetViewport(cmd[1], 0, 1, &v);
    vkCmdSetScissor(cmd[1], 0, 1, &s);
  }

  void wait() {
    if (!pending) return;
    vkWaitForFences(dev, 1, &done, VK_TRUE, UINT64_MAX);
    vkResetFences(dev, 1, &done);
    pending = false;
  }

  void drop_chain(bool all) {
    if (dev && (chain || !frames.empty())) { wait(); vkDeviceWaitIdle(dev); }
    for (VkFramebuffer f : frames) if (f) vkDestroyFramebuffer(dev, f, 0);
    for (VkImageView v : views) if (v) vkDestroyImageView(dev, v, 0);
    for (VkSemaphore s : drawn) if (s) vkDestroySemaphore(dev, s, 0);
    frames.clear();
    views.clear();
    drawn.clear();
    images.clear();
    if (all && chain) { vkDestroySwapchainKHR(dev, chain, 0); chain = 0; }
  }

  // The swapchain fits the window. False: there is nothing to draw on now.
  bool fit() {
#ifdef __ANDROID__
    return false;
#else
    int W = win->pixel_w(), H = win->pixel_h();
    VkSurfaceCapabilitiesKHR c;
    if (chain && !stale && pw == W && ph == H) return true;
    VkResult r = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(gpu, surface, &c);
    if (r == VK_ERROR_SURFACE_LOST_KHR) return false;
    if (!ok(r, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR")) return false;
    int w = W, h = H;
    if (c.currentExtent.width != 0xffffffffu) { w = (int)c.currentExtent.width; h = (int)c.currentExtent.height; }
    else {
      if (w < (int)c.minImageExtent.width) w = (int)c.minImageExtent.width;
      if (h < (int)c.minImageExtent.height) h = (int)c.minImageExtent.height;
      if (w > (int)c.maxImageExtent.width) w = (int)c.maxImageExtent.width;
      if (h > (int)c.maxImageExtent.height) h = (int)c.maxImageExtent.height;
    }
    if (w < 1 || h < 1) return false;             // minimized
    if (chain && !stale && real_w == w && real_h == h) return true;                   // the desktop hasn't resized it yet
    VkPresentModeKHR how = VK_PRESENT_MODE_FIFO_KHR;                                  // always there
    if (!win->vsync_) {
      uint32_t n = 0;
      vkGetPhysicalDeviceSurfacePresentModesKHR(gpu, surface, &n, 0);
      std::vector<VkPresentModeKHR> m(n);
      vkGetPhysicalDeviceSurfacePresentModesKHR(gpu, surface, &n, m.data());
      for (VkPresentModeKHR i : m) if (i == VK_PRESENT_MODE_IMMEDIATE_KHR && how != VK_PRESENT_MODE_MAILBOX_KHR) how = i;
        else if (i == VK_PRESENT_MODE_MAILBOX_KHR) how = i;
    }
    drop_chain(false);
    VkSwapchainKHR old = chain;
    VkSwapchainCreateInfoKHR i = { VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR };
    i.surface = surface;
    i.minImageCount = c.minImageCount + 1;
    if (c.maxImageCount && i.minImageCount > c.maxImageCount) i.minImageCount = c.maxImageCount;
    i.imageFormat = colour;
    i.imageColorSpace = VK_COLOR_SPACE_SRGB_NONLINEAR_KHR;
    i.imageExtent.width = (uint32_t)w;
    i.imageExtent.height = (uint32_t)h;
    i.imageArrayLayers = 1;
    i.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    i.preTransform = c.currentTransform;
    static const VkCompositeAlphaFlagBitsKHR kinds[] = { VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR, VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
      VK_COMPOSITE_ALPHA_PRE_MULTIPLIED_BIT_KHR, VK_COMPOSITE_ALPHA_POST_MULTIPLIED_BIT_KHR };
    for (VkCompositeAlphaFlagBitsKHR k : kinds) if (c.supportedCompositeAlpha & k) { i.compositeAlpha = k; break; }
    i.presentMode = how;
    i.clipped = VK_TRUE;
    i.oldSwapchain = old;
    VkResult made = vkCreateSwapchainKHR(dev, &i, 0, &chain);
    if (old) vkDestroySwapchainKHR(dev, old, 0);
    if (!ok(made, "vkCreateSwapchainKHR")) { chain = 0; return false; }
    uint32_t n = 0;
    vkGetSwapchainImagesKHR(dev, chain, &n, 0);
    images.resize(n);
    vkGetSwapchainImagesKHR(dev, chain, &n, images.data());
    if (still_frame) vkDestroyFramebuffer(dev, still_frame, 0);      // it uses them, too
    still_frame = 0;
    many.drop();
    deep.drop();
    for (uint32_t k = 0; k < n; k++) {
      VkImageView v = Picture::view_of(images[k], colour, VK_IMAGE_ASPECT_COLOR_BIT);
      VkFramebuffer f = 0;
      VkSemaphore s = 0;
      VkSemaphoreCreateInfo si = { VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
      views.push_back(v);
      if (!v || !make_frame(0, v, w, h, f) || !ok(vkCreateSemaphore(dev, &si, 0, &s), "vkCreateSemaphore")) { drop_chain(true); return false; }
      frames.push_back(f);
      drawn.push_back(s);
    }
    real_w = w;
    real_h = h;
    pw = W;
    ph = H;
    stale = false;
    return true;
#endif
  }
  int real_w = 0, real_h = 0;

  bool start(int k, VkFramebuffer f, int w, int h) {
    to_w = w;
    to_h = h;
    vkResetCommandPool(dev, pool, 0);
    VkCommandBufferBeginInfo b = { VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    b.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    if (!ok(vkBeginCommandBuffer(cmd[0], &b), "vkBeginCommandBuffer") || !ok(vkBeginCommandBuffer(cmd[1], &b), "vkBeginCommandBuffer")) return false;
    VkClearValue clear[3];
    memset(clear, 0, sizeof(clear));
    memcpy(clear[0].color.float32, win->clear_, sizeof(win->clear_));
    clear[1].depthStencil.depth = 1;
    VkRenderPassBeginInfo i = { VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO };
    i.renderPass = pass[k];
    i.framebuffer = f;
    i.renderArea.extent.width = (uint32_t)w;
    i.renderArea.extent.height = (uint32_t)h;
    i.clearValueCount = depth ? 2 : 1;
    i.pClearValues = clear;
    vkCmdBeginRenderPass(cmd[1], &i, VK_SUBPASS_CONTENTS_INLINE);
    whole();
#ifndef __ANDROID__
    has_layer = false;
#endif
    recording = true;
    return true;
  }

  bool finish(VkSemaphore wait_for, VkSemaphore tell) {
#ifndef __ANDROID__
    draw_layer();                                 // on top of all
#endif
    recording = false;
    vkCmdEndRenderPass(cmd[1]);
    if (!tell) {                                  // into still_bytes
      VkBufferImageCopy c;
      memset(&c, 0, sizeof(c));
      c.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      c.imageSubresource.layerCount = 1;
      c.imageExtent.width = (uint32_t)to_w;
      c.imageExtent.height = (uint32_t)to_h;
      c.imageExtent.depth = 1;
      vkCmdCopyImageToBuffer(cmd[1], still.image, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, still_bytes.buffer, 1, &c);
      VkMemoryBarrier m = { VK_STRUCTURE_TYPE_MEMORY_BARRIER, 0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_HOST_READ_BIT };
      vkCmdPipelineBarrier(cmd[1], VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_HOST_BIT, 0, 1, &m, 0, 0, 0, 0);
    }
    if (!ok(vkEndCommandBuffer(cmd[0]), "vkEndCommandBuffer") || !ok(vkEndCommandBuffer(cmd[1]), "vkEndCommandBuffer")) return false;
    VkPipelineStageFlags stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo s = { VK_STRUCTURE_TYPE_SUBMIT_INFO };
    s.commandBufferCount = 2;
    s.pCommandBuffers = cmd;
    if (wait_for) { s.waitSemaphoreCount = 1; s.pWaitSemaphores = &wait_for; s.pWaitDstStageMask = &stage; }
    if (tell) { s.signalSemaphoreCount = 1; s.pSignalSemaphores = &tell; }
    pending = ok(vkQueueSubmit(the_queue, 1, &s, done), "vkQueueSubmit");
    return pending;
  }

  // The scene as pixels, in still_bytes.
  bool read(int w, int h) {
    if (recording || !begin()) return false;
    wait();
    if (still.w != w || still.h != h) {
      if (still_frame) vkDestroyFramebuffer(dev, still_frame, 0);
      still_frame = 0;
      if (!still.make(w, h, colour, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT)) return false;
    }
    if (!still_frame || (samples != VK_SAMPLE_COUNT_1_BIT && many.w != w) || (depth && deep.w != w)) {
      if (still_frame) vkDestroyFramebuffer(dev, still_frame, 0);
      still_frame = 0;
      if ((many.image && (many.w != w || many.h != h)) || (deep.image && (deep.w != w || deep.h != h))) drop_chain(true);      // its frames use them
      if (!make_frame(1, still.view, w, h, still_frame)) return false;
    }
    if (!still_bytes.make((size_t)w * h * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true) || !start(1, still_frame, w, h)) return false;
    win->draw();
    if (!finish(0, 0)) return false;
    wait();
    return true;
  }

  void drop() {
    if (dev) {
      wait();
      vkDeviceWaitIdle(dev);
      if (set_up) { set_up = false; win->cleanup(); }
      drop_chain(true);
      many.drop();
      deep.drop();
      if (still_frame) vkDestroyFramebuffer(dev, still_frame, 0);
      still.drop();
      still_bytes.drop();
      layer_picture.drop();
      layer_bytes.drop();
      if (pipeline) vkDestroyPipeline(dev, pipeline, 0);
      if (layout) vkDestroyPipelineLayout(dev, layout, 0);
      if (set_pool) vkDestroyDescriptorPool(dev, set_pool, 0);
      if (set_layout) vkDestroyDescriptorSetLayout(dev, set_layout, 0);
      if (sampler) vkDestroySampler(dev, sampler, 0);
      for (VkRenderPass p : pass) if (p) vkDestroyRenderPass(dev, p, 0);
      if (pool) vkDestroyCommandPool(dev, pool, 0);
      if (got) vkDestroySemaphore(dev, got, 0);
      if (done) vkDestroyFence(dev, done, 0);
    }
    if (surface) vkDestroySurfaceKHR(the_instance, surface, 0);
  }

  static void again(void *w) { ((N_Vulkan_Window *)w)->redraw(); }
};

// ------------------------------------------------------------------ the window

void N_Vulkan_Window::init() {
  p_ = new Private(this);
  mode_ = NTK_DEPTH;
  vsync_ = true;
  clear_[0] = clear_[1] = clear_[2] = 0;
  clear_[3] = 1;
  end();
  box(NTK_NO_BOX);
}

void N_Vulkan_Window::drop() {
  Ntk::remove_timeout(Private::again, this);
  p_->drop();
  delete p_;
  p_ = new Private(this);
}

N_Vulkan_Window::~N_Vulkan_Window() {
  hide();
  delete p_;
}

bool N_Vulkan_Window::has_own_surface() const {
#ifdef __ANDROID__
  return false;                                   // a picture like any other window
#else
  return true;
#endif
}

void N_Vulkan_Window::mode(int m) {
  if (m == mode_) return;
  mode_ = m;
  if (shown()) { drop(); redraw(); }
}
void N_Vulkan_Window::vsync(bool on) { vsync_ = on; p_->stale = true; redraw(); }
VkRenderPass N_Vulkan_Window::render_pass() const { return p_->pass[0]; }
int N_Vulkan_Window::format() const { return p_->colour; }
int N_Vulkan_Window::depth_format() const { return p_->depth; }
int N_Vulkan_Window::samples() const { return p_->samples; }
VkCommandBuffer N_Vulkan_Window::commands() const { return p_->recording ? p_->cmd[1] : 0; }
VkCommandBuffer N_Vulkan_Window::commands_before() const { return p_->recording ? p_->cmd[0] : 0; }

float N_Vulkan_Window::pixels_per_unit() {
#ifdef __ANDROID__
  return N_Mobile_Screen_Driver::driver()->scale(0);
#else
  float s = Ntk::screen_scale(screen_num());
#  ifdef NTK_USE_WAYLAND
  if (n_wl_display() && shown()) s *= N_Wayland_Window_Driver::driver(this)->wld_scale();
#  endif
  return s;
#endif
}

int N_Vulkan_Window::pixel_w() {
#ifdef NTK_USE_WAYLAND
  if (n_wl_display() && shown()) { int W, H; N_Wayland_Window_Driver::driver(this)->buffer_size(w(), h(), W, H); return W; }
#endif
  return int(w() * pixels_per_unit() + 0.5f);
}
int N_Vulkan_Window::pixel_h() {
#ifdef NTK_USE_WAYLAND
  if (n_wl_display() && shown()) { int W, H; N_Wayland_Window_Driver::driver(this)->buffer_size(w(), h(), W, H); return H; }
#endif
  return int(h() * pixels_per_unit() + 0.5f);
}

void N_Vulkan_Window::show() { N_Window::show(); }

void N_Vulkan_Window::hide() {
  if (shown()) drop();                            // before the window it belongs to
  N_Window::hide();
}

void N_Vulkan_Window::resize(int X, int Y, int W, int H) {
  bool size = W != w() || H != h() || is_a_rescale();
  N_Window::resize(X, Y, W, H);
  if (size) redraw();
}

void N_Vulkan_Window::draw() {
  draw_begin();
  N_Window::draw();
  draw_end();
}

#ifndef __ANDROID__

void N_Vulkan_Window::draw_begin() {
  damage(NTK_DAMAGE_ALL);
  p_->layer.begin(w(), h(), pixels_per_unit(), !p_->has_layer);
  p_->has_layer = true;
}

void N_Vulkan_Window::draw_end() { p_->layer.end(); }

void N_Vulkan_Window::flush() {
  if (!shown()) return;
  N_X *x = N_X::flx(this);
  if (x->region) { n_graphics_driver->XDestroyRegion(x->region); x->region = 0; }     // it is always all of it
#ifdef NTK_USE_WAYLAND
  if (n_wl_display()) {
    struct wld_window *xid = n_wl_xid(this);
    N_Window *top = top_window();
    if (!xid->configured_width || (top != this && (!top->shown() || !n_wl_xid(top)->configured_width))) {
      Ntk::remove_timeout(Private::again, this);
      Ntk::add_timeout(0.01, Private::again, this);                                   // the desktop hasn't said how large it is
      return;
    }
    N_Wayland_Window_Driver::driver(this)->set_surface_scale();
  }
#endif
  Private &p = *p_;
  if (!p.begin()) return;
  p.wait();
  for (int k = 0; k < 2; k++) {
    if (!p.fit()) return;
    uint32_t i = 0;
    // Not forever: pictures of a hidden window may never be free.
    VkResult r = vkAcquireNextImageKHR(dev, p.chain, 100000000, p.got, 0, &i);
    if (r == VK_ERROR_OUT_OF_DATE_KHR) { p.stale = true; continue; }
    if (r == VK_TIMEOUT || r == VK_NOT_READY) {
      Ntk::remove_timeout(Private::again, this);
      Ntk::add_timeout(0.1, Private::again, this);
      return;
    }
    if (r == VK_ERROR_SURFACE_LOST_KHR) { drop(); redraw(); return; }
    if (!ok(r, "vkAcquireNextImageKHR")) return;
    if (!p.start(0, p.frames[i], p.real_w, p.real_h)) return;
    draw();
    if (!p.finish(p.got, p.drawn[i])) return;
    VkPresentInfoKHR info = { VK_STRUCTURE_TYPE_PRESENT_INFO_KHR };
    info.waitSemaphoreCount = 1;
    info.pWaitSemaphores = &p.drawn[i];
    info.swapchainCount = 1;
    info.pSwapchains = &p.chain;
    info.pImageIndices = &i;
    r = vkQueuePresentKHR(the_queue, &info);
    if (r == VK_ERROR_OUT_OF_DATE_KHR) { p.stale = true; p.wait(); continue; }
    if (r == VK_SUBOPTIMAL_KHR) p.stale = true;   // it was shown; the next one fits
    else ok(r, "vkQueuePresentKHR");
    return;
  }
}

N_RGB_Image *N_Vulkan_Window::own_surface_image(int X, int Y, int W, int H) {
  if (!shown()) return 0;
  int pw = pixel_w(), ph = pixel_h();
  uchar was = damage();
  bool read = p_->read(pw, ph);
  clear_damage(was);
  if (!read) return 0;
  double s = double(pw) / w();
  int x = int(X * s + .5), y = int(Y * s + .5), r = int((X + W) * s + .5), b = int((Y + H) * s + .5);
  if (x < 0) x = 0;
  if (y < 0) y = 0;
  if (r > pw) r = pw;
  if (b > ph) b = ph;
  if (r <= x || b <= y) return 0;
  bool swap = p_->colour == VK_FORMAT_B8G8R8A8_UNORM || p_->colour == VK_FORMAT_B8G8R8A8_SRGB;
  uchar *out = new uchar[(size_t)(r - x) * (b - y) * 3], *q = out;
  for (int j = y; j < b; j++) {
    const uchar *from = (const uchar *)p_->still_bytes.data + ((size_t)j * pw + x) * 4;
    for (int i = x; i < r; i++, from += 4, q += 3) { q[0] = from[swap ? 2 : 0]; q[1] = from[1]; q[2] = from[swap ? 0 : 2]; }
  }
  N_RGB_Image *image = new N_RGB_Image(out, r - x, b - y, 3);
  image->alloc_array = 1;
  return image;
}

#else

// The scene goes into the window's picture, and the widgets are drawn there as in any window.
void N_Vulkan_Window::draw_begin() {
  n_canvas *c = (n_canvas *)n_xid(this);
  Private &p = *p_;
  if (p.recording && c && p.finish(0, 0)) {
    p.wait();
    int stride;
    if (unsigned char *to = c->lock(stride)) {
      for (int y = 0; y < p.to_h; y++) {
        unsigned char *t = to + (size_t)y * stride;
        memcpy(t, (char *)p.still_bytes.data + (size_t)y * p.to_w * 4, (size_t)p.to_w * 4);
        for (int x = 0; x < p.to_w; x++) t[x * 4 + 3] = 255;
      }
      c->unlock();
    }
  }
  damage(NTK_DAMAGE_ALL);
  N_Window_Driver::driver(this)->make_current();
}

void N_Vulkan_Window::draw_end() {}

void N_Vulkan_Window::flush() {
  n_canvas *c = shown() ? (n_canvas *)n_xid(this) : 0;
  if (!c) return;
  N_X *x = N_X::flx(this);
  if (x->region) { n_graphics_driver->XDestroyRegion(x->region); x->region = 0; }
  Private &p = *p_;
  if (!p.begin()) return;
  p.wait();
  if (p.still.w != c->pw || p.still.h != c->ph || !p.still_frame) {
    if (p.still_frame) vkDestroyFramebuffer(dev, p.still_frame, 0);
    p.still_frame = 0;
    if (!p.still.make(c->pw, c->ph, p.colour, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT, VK_IMAGE_ASPECT_COLOR_BIT) ||
        !p.make_frame(1, p.still.view, c->pw, c->ph, p.still_frame)) return;
  }
  if (!p.still_bytes.make((size_t)c->pw * c->ph * 4, VK_BUFFER_USAGE_TRANSFER_DST_BIT, true) || !p.start(1, p.still_frame, c->pw, c->ph)) return;
  draw();
  if (p.recording) { draw_begin(); draw_end(); }  // the app draws no widgets
  N_Mobile_Screen_Driver::driver()->dirty();
}

// For printing: draw() can't be called outside of flush()
N_RGB_Image *N_Vulkan_Window::own_surface_image(int X, int Y, int W, int H) {
  bool sub;
  return shown() ? Ntk::screen_driver()->read_win_rectangle(X, Y, W, H, this, false, &sub) : 0;
}

#endif
