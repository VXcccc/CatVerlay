#pragma once

#include <cstdint>

#include "imgui.h"

struct SoftTarget {
  uint8_t *px = nullptr;
  int width = 0;
  int height = 0;
  int stride = 0;
};

struct SoftRasterStats {
  uint32_t draw_cmds = 0;
  uint32_t rects_fast = 0;
  uint32_t tris_flat = 0;
  uint32_t tris_gouraud = 0;
  uint64_t pixels = 0;
};

namespace SoftRaster {

void init(ImGuiIO &io);
void shutdown();

void render(ImDrawData *dd, const SoftTarget &target);
const SoftRasterStats &last_stats();

ImTextureID create_texture(const uint8_t *rgba, int w, int h);
void destroy_texture(ImTextureID id);

} // namespace SoftRaster
