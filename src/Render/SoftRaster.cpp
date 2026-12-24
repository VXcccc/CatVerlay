#include "soft_raster.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

namespace {

struct SoftTex {
  const uint8_t *px = nullptr;
  int w = 0, h = 0;
  bool alpha8 = false;
  std::vector<uint8_t> owned;
  ImTextureData *src = nullptr;
};

SoftRasterStats g_stats;

struct Clip {
  int x0, y0, x1, y1;
};

struct V {
  float x, y, u, v;
  uint32_t col;
};

struct Rgba {
  uint32_t r, g, b, a;
};

inline uint32_t div255(uint32_t x) {
  x += 128;
  return (x + (x >> 8)) >> 8;
}

inline Rgba sample(const SoftTex *t, float u, float v) {
  if (!t || !t->px)
    return {255, 255, 255, 255};
  int x = std::clamp(int(u * float(t->w)), 0, t->w - 1);
  int y = std::clamp(int(v * float(t->h)), 0, t->h - 1);
  if (t->alpha8)
    return {255, 255, 255, t->px[size_t(y) * size_t(t->w) + size_t(x)]};
  const uint8_t *p = t->px + (size_t(y) * size_t(t->w) + size_t(x)) * 4;
  return {p[0], p[1], p[2], p[3]};
}

inline void blend(uint8_t *d, uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
  if (a == 0)
    return;
  if (a == 255) {
    d[0] = uint8_t(r);
    d[1] = uint8_t(g);
    d[2] = uint8_t(b);
    d[3] = 255;
    return;
  }
  uint32_t ia = 255 - a;
  d[0] = uint8_t(std::min(255u, div255(r * a) + div255(d[0] * ia)));
  d[1] = uint8_t(std::min(255u, div255(g * a) + div255(d[1] * ia)));
  d[2] = uint8_t(std::min(255u, div255(b * a) + div255(d[2] * ia)));
  d[3] = uint8_t(std::min(255u, a + div255(d[3] * ia)));
}

struct SolidSrc {
  uint32_t r, g, b, a, ia;
};
inline SolidSrc make_solid(uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
  return {div255(r * a), div255(g * a), div255(b * a), a, 255 - a};
}
inline void blend_solid(uint8_t *d, const SolidSrc &s) {
  if (s.a == 255) {
    d[0] = uint8_t(s.r);
    d[1] = uint8_t(s.g);
    d[2] = uint8_t(s.b);
    d[3] = 255;
    return;
  }
  d[0] = uint8_t(std::min(255u, s.r + div255(d[0] * s.ia)));
  d[1] = uint8_t(std::min(255u, s.g + div255(d[1] * s.ia)));
  d[2] = uint8_t(std::min(255u, s.b + div255(d[2] * s.ia)));
  d[3] = uint8_t(std::min(255u, s.a + div255(d[3] * s.ia)));
}

void fill_quad(const SoftTarget &T, const Clip &c, const V &a,
               const V &d_c /*opposite corner*/, uint32_t col,
               const SoftTex *tex, bool uv_const) {
  const float minx = std::min(a.x, d_c.x), maxx = std::max(a.x, d_c.x);
  const float miny = std::min(a.y, d_c.y), maxy = std::max(a.y, d_c.y);
  const int x0 = std::max(c.x0, int(std::ceil(minx - 0.5f)));
  const int x1 = std::min(c.x1, int(std::ceil(maxx - 0.5f)));
  const int y0 = std::max(c.y0, int(std::ceil(miny - 0.5f)));
  const int y1 = std::min(c.y1, int(std::ceil(maxy - 0.5f)));
  if (x0 >= x1 || y0 >= y1)
    return;
  g_stats.pixels += uint64_t(x1 - x0) * uint64_t(y1 - y0);

  const uint32_t cr = col & 255, cg = (col >> 8) & 255, cb = (col >> 16) & 255,
                 ca = col >> 24;

  if (uv_const) {
    Rgba t = sample(tex, a.u, a.v);
    uint32_t a8 = div255(t.a * ca);
    if (a8 == 0)
      return;
    SolidSrc s =
        make_solid(div255(t.r * cr), div255(t.g * cg), div255(t.b * cb), a8);
    for (int y = y0; y < y1; ++y) {
      uint8_t *p = T.px + size_t(y) * size_t(T.stride) + size_t(x0) * 4;
      if (s.a == 255) {
        uint32_t px32 = s.r | (s.g << 8) | (s.b << 16) | (255u << 24);
        uint32_t *p32 = reinterpret_cast<uint32_t *>(
            p); // rows are 4-byte aligned (stride = w*4)
        for (int x = x0; x < x1; ++x)
          *p32++ = px32;
      } else {
        for (int x = x0; x < x1; ++x, p += 4)
          blend_solid(p, s);
      }
    }
    return;
  }

  const float rw = d_c.x - a.x, rh = d_c.y - a.y;
  if (rw == 0.f || rh == 0.f)
    return;
  const float du = (d_c.u - a.u) / rw, dv = (d_c.v - a.v) / rh;
  for (int y = y0; y < y1; ++y) {
    const float v = a.v + (float(y) + 0.5f - a.y) * dv;
    uint8_t *p = T.px + size_t(y) * size_t(T.stride) + size_t(x0) * 4;
    float u = a.u + (float(x0) + 0.5f - a.x) * du;
    for (int x = x0; x < x1; ++x, p += 4, u += du) {
      Rgba t = sample(tex, u, v);
      blend(p, div255(t.r * cr), div255(t.g * cg), div255(t.b * cb),
            div255(t.a * ca));
    }
  }
}

inline int64_t ceil_div(int64_t n, int64_t d) { // d > 0
  return n >= 0 ? (n + d - 1) / d : -((-n) / d);
}
inline int64_t floor_div(int64_t n, int64_t d) { // d > 0
  return n >= 0 ? n / d : -((-n + d - 1) / d);
}

struct Edge {
  int64_t e;      // value at the first pixel centre of the bbox
  int64_t sx, sy; // step per pixel in x / y
  int64_t bias;   // 0 for top/left edges, 1 for the others (top-left fill rule)
};

Edge make_edge(int64_t px, int64_t py, int64_t qx, int64_t qy, int64_t ox,
               int64_t oy) {
  const int64_t dx = qx - px, dy = qy - py;
  Edge ed;
  ed.e = dx * (oy - py) - dy * (ox - px);
  ed.sx = -dy * 16;
  ed.sy = dx * 16;
  ed.bias = (dy < 0 || (dy == 0 && dx > 0)) ? 0 : 1;
  return ed;
}

void fill_tri(const SoftTarget &T, const Clip &c, const V &va, const V &vb,
              const V &vc, const SoftTex *tex) {
  auto fx = [](float f) { return int64_t(std::lround(f * 16.f)); };
  int64_t ax = fx(va.x), ay = fx(va.y), bx = fx(vb.x), by = fx(vb.y),
          cx = fx(vc.x), cy = fx(vc.y);
  int64_t area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay);
  if (area == 0)
    return;

  const V *p0 = &va;
  const V *p1 = &vb;
  const V *p2 = &vc;
  if (area < 0) { // normalise winding so that inside means edge functions >= 0
    std::swap(p1, p2);
    std::swap(bx, cx);
    std::swap(by, cy);
    area = -area;
  }

  const int x0 = std::max(c.x0, int(std::min({ax, bx, cx}) >> 4));
  const int x1 = std::min(c.x1, int((std::max({ax, bx, cx}) + 15) >> 4));
  const int y0 = std::max(c.y0, int(std::min({ay, by, cy}) >> 4));
  const int y1 = std::min(c.y1, int((std::max({ay, by, cy}) + 15) >> 4));
  if (x0 >= x1 || y0 >= y1)
    return;

  const int64_t ox = int64_t(x0) * 16 + 8, oy = int64_t(y0) * 16 + 8;
  const Edge e0 = make_edge(bx, by, cx, cy, ox, oy); 
  const Edge e1 = make_edge(cx, cy, ax, ay, ox, oy); 
  const Edge e2 = make_edge(ax, ay, bx, by, ox, oy); 

  const bool flat = p0->col == p1->col && p1->col == p2->col &&
                    p0->u == p1->u && p1->u == p2->u && p0->v == p1->v &&
                    p1->v == p2->v;

  SolidSrc solid{};
  if (flat) {
    const uint32_t col = p0->col;
    Rgba t = sample(tex, p0->u, p0->v);
    uint32_t a8 = div255(t.a * (col >> 24));
    if (a8 == 0)
      return;
    solid =
        make_solid(div255(t.r * (col & 255)), div255(t.g * ((col >> 8) & 255)),
                   div255(t.b * ((col >> 16) & 255)), a8);
    ++g_stats.tris_flat;
  } else {
    ++g_stats.tris_gouraud;
  }

  const float inv_area = 1.0f / float(area);
  const float c0[4] = {float(p0->col & 255), float((p0->col >> 8) & 255),
                       float((p0->col >> 16) & 255), float(p0->col >> 24)};
  const float c1[4] = {float(p1->col & 255), float((p1->col >> 8) & 255),
                       float((p1->col >> 16) & 255), float(p1->col >> 24)};
  const float c2[4] = {float(p2->col & 255), float((p2->col >> 8) & 255),
                       float((p2->col >> 16) & 255), float(p2->col >> 24)};

  for (int y = y0; y < y1; ++y) {
    const int64_t r = y - y0;
    const int64_t E0 = e0.e + e0.sy * r, E1 = e1.e + e1.sy * r,
                  E2 = e2.e + e2.sy * r;

    int64_t kmin = 0, kmax = int64_t(x1 - x0) - 1;
    bool empty = false;
    auto clip_edge = [&](int64_t E, const Edge &ed) {
      if (ed.sx == 0) {
        if (E < ed.bias)
          empty = true;
      } else if (ed.sx > 0) {
        kmin = std::max(kmin, ceil_div(ed.bias - E, ed.sx));
      } else {
        kmax = std::min(kmax, floor_div(E - ed.bias, -ed.sx));
      }
    };
    clip_edge(E0, e0);
    clip_edge(E1, e1);
    clip_edge(E2, e2);
    if (empty || kmin > kmax)
      continue;

    uint8_t *p =
        T.px + size_t(y) * size_t(T.stride) + size_t(x0 + int(kmin)) * 4;
    int64_t w0 = E0 + e0.sx * kmin, w1 = E1 + e1.sx * kmin,
            w2 = E2 + e2.sx * kmin;
    g_stats.pixels += uint64_t(kmax - kmin + 1);

    if (flat) {
      for (int64_t k = kmin; k <= kmax; ++k, p += 4)
        blend_solid(p, solid);
    } else {
      for (int64_t k = kmin; k <= kmax;
           ++k, p += 4, w0 += e0.sx, w1 += e1.sx, w2 += e2.sx) {
        const float l0 = float(w0) * inv_area, l1 = float(w1) * inv_area,
                    l2 = float(w2) * inv_area;
        float cr = c0[0] * l0 + c1[0] * l1 + c2[0] * l2;
        float cg = c0[1] * l0 + c1[1] * l1 + c2[1] * l2;
        float cb = c0[2] * l0 + c1[2] * l1 + c2[2] * l2;
        float ca = c0[3] * l0 + c1[3] * l1 + c2[3] * l2;
        uint32_t r8 = uint32_t(std::clamp(cr + 0.5f, 0.f, 255.f));
        uint32_t g8 = uint32_t(std::clamp(cg + 0.5f, 0.f, 255.f));
        uint32_t b8 = uint32_t(std::clamp(cb + 0.5f, 0.f, 255.f));
        uint32_t a8 = uint32_t(std::clamp(ca + 0.5f, 0.f, 255.f));
        if (tex) {
          const float u = p0->u * l0 + p1->u * l1 + p2->u * l2;
          const float v = p0->v * l0 + p1->v * l1 + p2->v * l2;
          Rgba t = sample(tex, u, v);
          r8 = div255(r8 * t.r);
          g8 = div255(g8 * t.g);
          b8 = div255(b8 * t.b);
          a8 = div255(a8 * t.a);
        }
        blend(p, r8, g8, b8, a8);
      }
    }
  }
}

void refresh_tex(ImTextureData *td) {
  auto *st = static_cast<SoftTex *>(td->BackendUserData);
  st->px = td->Pixels;
  st->w = td->Width;
  st->h = td->Height;
  st->alpha8 = td->Format == ImTextureFormat_Alpha8;
}

void destroy_atlas_tex(ImTextureData *td) {
  delete static_cast<SoftTex *>(td->BackendUserData);
  td->BackendUserData = nullptr;
  td->SetTexID(ImTextureID_Invalid);
  td->SetStatus(ImTextureStatus_Destroyed);
}

void reset_render_state_cb(const ImDrawList *, const ImDrawCmd *) {}

void update_textures(ImDrawData *dd) {
  if (!dd->Textures)
    return;
  for (ImTextureData *td : *dd->Textures) {
    switch (td->Status) {
    case ImTextureStatus_WantCreate: {
      auto *st = new SoftTex;
      st->src = td;
      td->BackendUserData = st;
      refresh_tex(td);
      td->SetTexID(ImTextureID(reinterpret_cast<uintptr_t>(st)));
      td->SetStatus(ImTextureStatus_OK);
      break;
    }
    case ImTextureStatus_WantUpdates:
      refresh_tex(td);
      td->SetStatus(ImTextureStatus_OK);
      break;
    case ImTextureStatus_WantDestroy:
      if (td->UnusedFrames > 0 && td->BackendUserData)
        destroy_atlas_tex(td);
      break;
    case ImTextureStatus_OK:
      if (td->BackendUserData)
        refresh_tex(td);
      break;
    default:
      break;
    }
  }
}

} // namespace

namespace SoftRaster {

void init(ImGuiIO &io) {
  io.BackendRendererName = "soft_raster";
  io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset |
                     ImGuiBackendFlags_RendererHasTextures;
  ImGui::GetPlatformIO().DrawCallback_ResetRenderState = reset_render_state_cb;
}

void shutdown() {
  for (ImTextureData *td : ImGui::GetPlatformIO().Textures)
    if (td->RefCount == 1 && td->BackendUserData)
      destroy_atlas_tex(td);
}

const SoftRasterStats &last_stats() { return g_stats; }

ImTextureID create_texture(const uint8_t *rgba, int w, int h) {
  auto *st = new SoftTex;
  st->owned.assign(rgba, rgba + size_t(w) * size_t(h) * 4);
  st->px = st->owned.data();
  st->w = w;
  st->h = h;
  return ImTextureID(reinterpret_cast<uintptr_t>(st));
}

void destroy_texture(ImTextureID id) {
  delete reinterpret_cast<SoftTex *>(uintptr_t(id));
}

void render(ImDrawData *dd, const SoftTarget &T) {
  g_stats = SoftRasterStats{};
  if (!dd || !T.px)
    return;
  update_textures(dd);

  const float sx = dd->FramebufferScale.x, sy = dd->FramebufferScale.y;
  const float ox = dd->DisplayPos.x, oy = dd->DisplayPos.y;

  for (const ImDrawList *dl : dd->CmdLists) {
    const ImDrawVert *vtx = dl->VtxBuffer.Data;
    const ImDrawIdx *idx = dl->IdxBuffer.Data;

    for (const ImDrawCmd &cmd : dl->CmdBuffer) {
      if (cmd.UserCallback) {
        if (cmd.UserCallback != reset_render_state_cb)
          cmd.UserCallback(dl, &cmd);
        continue;
      }
      if (cmd.ElemCount == 0)
        continue;
      ++g_stats.draw_cmds;

      Clip c;
      c.x0 = int(std::clamp((cmd.ClipRect.x - ox) * sx, 0.f, float(T.width)));
      c.y0 = int(std::clamp((cmd.ClipRect.y - oy) * sy, 0.f, float(T.height)));
      c.x1 = int(std::clamp((cmd.ClipRect.z - ox) * sx, 0.f, float(T.width)));
      c.y1 = int(std::clamp((cmd.ClipRect.w - oy) * sy, 0.f, float(T.height)));
      if (c.x0 >= c.x1 || c.y0 >= c.y1)
        continue;

      const SoftTex *tex =
          reinterpret_cast<const SoftTex *>(uintptr_t(cmd.GetTexID()));
      const ImDrawVert *vb = vtx + cmd.VtxOffset;
      const ImDrawIdx *ib = idx + cmd.IdxOffset;

      auto load = [&](ImDrawIdx i) {
        const ImDrawVert &s = vb[i];
        return V{(s.pos.x - ox) * sx, (s.pos.y - oy) * sy, s.uv.x, s.uv.y,
                 s.col};
      };

      const unsigned n = cmd.ElemCount;
      for (unsigned i = 0; i + 3 <= n;) {
        if (i + 6 <= n && ib[i + 3] == ib[i] && ib[i + 4] == ib[i + 2]) {
          const V a = load(ib[i]), b = load(ib[i + 1]), cc = load(ib[i + 2]),
                  d = load(ib[i + 5]);
          const bool aligned =
              a.y == b.y && b.x == cc.x && cc.y == d.y && d.x == a.x;
          const bool uv_ok =
              b.u == cc.u && b.v == a.v && d.u == a.u && d.v == cc.v;
          const bool col_ok =
              a.col == b.col && b.col == cc.col && cc.col == d.col;
          if (aligned && uv_ok && col_ok) {
            const bool uv_const = a.u == cc.u && a.v == cc.v;
            fill_quad(T, c, a, cc, a.col, tex, uv_const);
            ++g_stats.rects_fast;
            i += 6;
            continue;
          }
        }
        fill_tri(T, c, load(ib[i]), load(ib[i + 1]), load(ib[i + 2]), tex);
        i += 3;
      }
    }
  }
}

} // namespace SoftRaster
