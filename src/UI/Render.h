#pragma once

namespace Render {
struct WindowSpec {
  int x{0};
  int y{0};
  int widthPx{0};
  int heightPx{0};
  bool obsMode{false};
  bool clickThrough{true};
  bool visible{true};
};
} // namespace Render
