#include "Helpers.h"
#include "MainWindow.h"
#include "imgui.h"
#include "wayland-client-core.h"
#include "wayland-client-protocol.h"
#include <string_view>
#include <wayland-util.h>
extern "C" {
#include "wlr-layer-shell-unstable-v1-client-protocol.h"
#include "xdg-shell-client-protocol.h"
}
#include <assert.h>
#include <cstdint>
#include <cstdio>
#include <print>
#include <sys/types.h>
// #define _POSIX_C_SOURCE 200112L
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/input-event-codes.h>
#include <print>
#include <stdbool.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <unistd.h>
#include <wayland-client.h>
#include <xkbcommon/xkbcommon.h>

// shared memory
static void randname(char *buf) {
  struct timespec ts;
  clock_gettime(CLOCK_REALTIME, &ts);
  long r = ts.tv_nsec;
  for (int i = 0; i < 6; ++i) {
    buf[i] = 'A' + (r & 15) + (r & 16) * 2;
    r >>= 5;
  }
}

static int create_shm_file(void) {
  int retries = 100;
  do {
    char name[] = "/wl_shm-XXXXXX";
    randname(name + sizeof(name) - 7);
    --retries;
    int fd = shm_open(name, O_RDWR | O_CREAT | O_EXCL, 0600);
    if (fd >= 0) {
      shm_unlink(name);
      return fd;
    }
  } while (retries > 0 && errno == EEXIST);
  return -1;
}

static int allocate_shm_file(size_t size) {
  int fd = create_shm_file();
  if (fd < 0)
    return -1;
  int ret;
  do {
    ret = ftruncate(fd, size);
  } while (ret < 0 && errno == EINTR);
  if (ret < 0) {
    close(fd);
    return -1;
  }
  return fd;
}

struct client_state {
  // globals
  wl_display *display;
  wl_registry *registry;
  wl_shm *shm;
  wl_compositor *compositor;

  // Objects
  wl_surface *surface;
  zwlr_layer_surface_v1 *wlr_surface;
  zwlr_layer_shell_v1 *wlr_shell;
  wl_region *region;

  // State
  MainWindow::RenderHook render_hook;
  uint32_t last_frame;
  int width;
  int height;
  float scale;
  bool closed;
  bool configured;
  bool has_abgr;
  float dt;
};

static client_state g_state {
  .width = 640, .height = 480
};

static void wl_buffer_release(void *data, struct wl_buffer *wl_buffer) {
  wl_buffer_destroy(wl_buffer);
}

static const wl_buffer_listener buffer_listener = {
    .release = wl_buffer_release,
};

static constexpr void put_pixel(uint8_t *data, int width, int x, int y,
                                uint8_t r, uint8_t g, uint8_t b, uint8_t a,
                                bool abgr) {
  uint8_t *p = data + (y * width + x) * 4;
  if (abgr) {
    p[0] = r;
    p[1] = g;
    p[2] = b;
    p[3] = a;
  } else {
    p[0] = b;
    p[1] = g;
    p[2] = r;
    p[3] = a;
  }
}

wl_buffer *draw_frame(client_state *state) {
  int stride = state->width * 4;
  int size = stride * state->height;

  int fd = allocate_shm_file(size);
  if (fd == -1) {
    return NULL;
  }

  auto *data = static_cast<uint8_t *>(
      mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0));
  if (data == MAP_FAILED) {
    close(fd);
    return nullptr;
  }

  struct wl_shm_pool *pool = wl_shm_create_pool(state->shm, fd, size);
  uint32_t fmt =
      state->has_abgr ? WL_SHM_FORMAT_ABGR8888 : WL_SHM_FORMAT_ARGB8888;
  struct wl_buffer *buffer = wl_shm_pool_create_buffer(
      pool, 0, state->width, state->height, stride, fmt);
  wl_shm_pool_destroy(pool);
  close(fd);


  // for (int y = 0; y < state->height; ++y) {
  //   for (int x = 0; x < state->width; ++x) {
  //     put_pixel(data, state->width, x, y, 255, 255, 0, 128, state->has_abgr);
  //   }
  // }

  uint8_t *px = static_cast<uint8_t *>(static_cast<void *>(data));
  memset(px, 0, size);
  if (state->render_hook)
    state->render_hook(px, state->width, state->height, stride, state->dt);
  munmap(data, size);
  wl_buffer_add_listener(buffer, &buffer_listener, nullptr);
  return buffer;
}

struct FrameHandler {
  static void done(void *data, wl_callback *cb, uint32_t time) {
    wl_callback_destroy(cb);

    // Request another frame
    client_state *state = static_cast<client_state *>(data);
    cb = wl_surface_frame(state->surface);
    wl_callback_add_listener(cb, &listener, state);

    // Update scroll amount at 24 pixels per second
    if (state->last_frame != 0) {
      int elapsed = time - state->last_frame;
      state->dt += elapsed / 1000.0;
    }

    // sumbit a new frame
    wl_buffer *buffer = draw_frame(state);
    wl_surface_attach(state->surface, buffer, 0, 0);
    wl_surface_damage_buffer(state->surface, 0, 0, INT32_MAX, INT32_MAX);
    wl_surface_commit(state->surface);

    state->last_frame = time;
  }
  static constexpr wl_callback_listener listener{.done = done};
};

static void wlr_surface_configure(void *data, zwlr_layer_surface_v1 *surface,
                                  uint32_t serial, uint32_t width,
                                  uint32_t height) {
  client_state *state = static_cast<client_state *>(data);
  zwlr_layer_surface_v1_ack_configure(surface, serial);

  if (width) {
    state->width = width;
  }
  if (height) {
    state->height = height;
  }

  wl_buffer *buffer = draw_frame(state);
  if (!buffer) {
    std::println(stderr, "wlr_surface_configure draw_frame failed");
  }

  // settuping main callback here (using vsync)
  if (!state->configured) {
    state->configured = true;
    wl_callback *cb = wl_surface_frame(state->surface);
    wl_callback_add_listener(cb, &FrameHandler::listener, state);

    // making click through
    state->region = wl_compositor_create_region(state->compositor);
    wl_surface_set_input_region(state->surface, state->region);
    wl_region_destroy(state->region);
  }

  wl_surface_attach(state->surface, buffer, 0, 0);
  wl_surface_damage_buffer(state->surface, 0, 0, INT32_MAX, INT32_MAX);
  wl_surface_commit(state->surface);
}

static void wlr_surface_closed(void *data, zwlr_layer_surface_v1 *surface) {
  client_state *state = static_cast<client_state *>(data);
  state->closed = true;
}

static const zwlr_layer_surface_v1_listener wlr_listener{
    .configure = wlr_surface_configure, .closed = wlr_surface_closed};

static void shm_format(void *data, struct wl_shm *wl_shm, uint32_t format) {
  client_state *state = static_cast<client_state *>(data);
  if (format == WL_SHM_FORMAT_ABGR8888) {
    state->has_abgr = true;
  } else {
    state->has_abgr = false;
  }
}

static const wl_shm_listener shm_listener{.format = shm_format};

static void registry_global(void *data, wl_registry *registry, uint32_t name,
                            const char *interface, uint32_t version) {
  client_state *state = static_cast<client_state *>(data);

  if (strcmp(interface, wl_shm_interface.name) == 0) {
    state->shm = static_cast<wl_shm *>(
        wl_registry_bind(registry, name, &wl_shm_interface, 1));
    // wl_shm_add_listener(state->shm, &shm_listener, state);

  } else if (strcmp(interface, wl_compositor_interface.name) == 0) {
    state->compositor = static_cast<wl_compositor *>(
        wl_registry_bind(registry, name, &wl_compositor_interface, 4));
  } else if (strcmp(interface, zwlr_layer_shell_v1_interface.name) == 0) {
    state->wlr_shell = static_cast<zwlr_layer_shell_v1 *>(
        wl_registry_bind(registry, name, &zwlr_layer_shell_v1_interface, 4));
  }
}

static void registry_global_remove(void *data, wl_registry *registry,
                                   uint32_t name) {
  // blank
}

static const wl_registry_listener registry_listener{
    .global = registry_global,
    .global_remove = registry_global_remove,
};

namespace MainWindow {
bool init() {
  client_state *state = &g_state;
  state->render_hook = getRenderHook();

  state->display = wl_display_connect(nullptr);
  state->registry = wl_display_get_registry(state->display);

  wl_registry_add_listener(state->registry, &registry_listener, state);
  wl_display_roundtrip(state->display);
  if (!state->compositor || !state->wlr_shell || !state->shm) {
    Helper::errorMesBox("Critical error something from this list couldnt load "
                        "wl_compositor , "
                        "wlr_shell , wl_shm");
    return false;
  }
  state->surface = wl_compositor_create_surface(state->compositor);
  state->wlr_surface = zwlr_layer_shell_v1_get_layer_surface(
      state->wlr_shell, state->surface, nullptr,
      ZWLR_LAYER_SHELL_V1_LAYER_OVERLAY, "CatVerlay");

  zwlr_layer_surface_v1_add_listener(state->wlr_surface, &wlr_listener, state);
  zwlr_layer_surface_v1_set_anchor(state->wlr_surface,
                                   ZWLR_LAYER_SURFACE_V1_ANCHOR_BOTTOM |
                                       ZWLR_LAYER_SURFACE_V1_ANCHOR_LEFT);
  zwlr_layer_surface_v1_set_size(state->wlr_surface, state->width,
                                 state->height);
  wl_surface_commit(state->surface);

  return true;
}

bool pumpEvents() {
  client_state *state = &g_state;

  while (!state->closed && wl_display_dispatch(state->display) != -1) {
    return true;
  }
  return false;
}

void shutdown() {
  client_state *state = &g_state;

  wl_display_disconnect(state->display);
}
} // namespace MainWindow
