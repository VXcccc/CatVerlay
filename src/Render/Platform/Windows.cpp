#include <windows.h>

void Show() {
  ::ShowWindow(s_hwnd, SW_SHOW);
  ::SetForegroundWindow(s_hwnd);
}

void Hide() { ::ShowWindow(s_hwnd, SW_HIDE); }

bool IsVisible() { return s_hwnd && ::IsWindowVisible(s_hwnd); }

void ApplyOverlayPosition(const AppState &app) {
  if (!s_hwnd || app.dragMode) {
    return;
  }

  const auto &config{app.config};
  const auto &layout{app.layout};
  const auto &ovScale{config.overlay.scale};
  int windowWidth{(int)((layout.windowWidth * g_main_scale) * ovScale)};
  int windowHeight{(int)((layout.windowHeight * g_main_scale) * ovScale)};
  POINT pos{getOverlayPosition(windowWidth, windowHeight, config)};
  SetWindowPos(s_hwnd, nullptr, pos.x, pos.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

void ApplyOverlaySize(const AppState &app) {
  if (!s_hwnd)
    return;

  const auto &config{app.config};
  const auto &layout{app.layout};
  bool obsMode{config.misc.obsMode};
  const auto &ovScale{config.overlay.scale};
  int windowWidth{
      static_cast<int>((layout.windowWidth * g_main_scale) * ovScale)};

  int windowHeight{static_cast<int>(
      obsMode ? ((layout.windowHeight + 40.0f) * g_main_scale) * ovScale
              : (layout.windowHeight * g_main_scale) * ovScale)};

  SetWindowPos(s_hwnd, nullptr, 0, 0, windowWidth, windowHeight,
               SWP_NOMOVE | SWP_NOZORDER);
}

HWND getHWND() { return s_hwnd; }

float getG_MainScale() { return g_main_scale; }
