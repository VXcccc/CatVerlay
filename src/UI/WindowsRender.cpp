#include "Render.h"

namespace WindowsRender {}

namespace MainWindow {
ID3D11Device *get_pd3dDevice(Render::BackendData &bd) { return bd.pd3dDevice; }

void Show(Render::BackendData &bd) {
  ::ShowWindow(bd.hwnd, SW_SHOW);
  ::SetForegroundWindow(bd.hwnd);
}

void Hide(Render::BackendData &bd) { ::ShowWindow(bd.hwnd, SW_HIDE); }

bool IsVisible(Render::BackendData &bd) {
  return bd.hwnd && ::IsWindowVisible(bd.hwnd);
}

void ApplyOverlayPosition(const AppState &app, Render::BackendData &bd) {
  if (!bd.hwnd || app.dragMode) {
    return;
  }

  const auto &config{app.config};
  const auto &layout{app.layout};
  const auto &ovScale{config.overlay.scale};
  int windowWidth{(int)((layout.windowWidth * g_main_scale) * ovScale)};
  int windowHeight{(int)((layout.windowHeight * g_main_scale) * ovScale)};
  POINT pos{getOverlayPosition(windowWidth, windowHeight, config)};
  SetWindowPos(bd.hwnd, nullptr, pos.x, pos.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

void ApplyOverlaySize(const AppState &app, Render::BackendData &bd) {
  if (!bd.hwnd)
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

  SetWindowPos(bd.hwnd, nullptr, 0, 0, windowWidth, windowHeight,
               SWP_NOMOVE | SWP_NOZORDER);
}

HWND getHWND(Render::BackendData &bd) { return bd.hwnd; }

float getG_MainScale(Render::BackendData &bd) { return g_main_scale; }

ImVec4 getClearColor(const AppState &app) {
  return app.config.misc.obsMode
             ? Helper::fromConfigColor(app.config.theme.obsBackground)
             : Consts::defaultClearColor;
}

void SetDragMode(HWND hWnd, bool enabled) {
  LONG_PTR exStyle{GetWindowLongPtr(hWnd, GWL_EXSTYLE)};
  if (enabled) {
    exStyle &= ~WS_EX_TRANSPARENT;
  } else {
    exStyle |= WS_EX_TRANSPARENT;
  }
  SetWindowLongPtr(hWnd, GWL_EXSTYLE, exStyle);
  SetWindowPos(hWnd, nullptr, 0, 0, 0, 0,
               SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}

void toggleAutoHide(AppState &app) {
  if (SettingsWindow::IsVisible()) {
    app.toggleAutoHideRequested = true;
  } else {
    app.config.overlay.autoHide = !app.config.overlay.autoHide;
  }
}

void SetObsMode(HWND hWnd, bool enabled, const AppState &app) {
  int windowWidth{(int)(app.layout.windowWidth * MainWindow::getG_MainScale())};

  int windowHeight{
      (int)(app.layout.windowHeight * MainWindow::getG_MainScale())};

  // adding 40 pixles cuz of sysmenu
  int obsWindowHeight{
      ((int)(app.layout.windowHeight * MainWindow::getG_MainScale())) + (40)};

  LONG_PTR exStyle{GetWindowLongPtr(hWnd, GWL_EXSTYLE)};
  LONG_PTR style{GetWindowLongPtr(hWnd, GWL_STYLE)};

  if (enabled) {
    exStyle &= ~(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST |
                 WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE);

    style = (style & ~WS_POPUP) |
            (WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_THICKFRAME);

  } else {
    exStyle |= (WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_LAYERED |
                WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE);

    style =
        (style & ~(WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_THICKFRAME)) |
        WS_POPUP;
  }

  SetWindowLongPtr(hWnd, GWL_EXSTYLE, exStyle);
  SetWindowLongPtr(hWnd, GWL_STYLE, style);

  SetWindowPos(hWnd, enabled ? HWND_NOTOPMOST : HWND_TOPMOST, 0, 0, windowWidth,
               enabled ? obsWindowHeight : windowHeight,
               SWP_NOMOVE | SWP_FRAMECHANGED);
}

bool overlayChanged(Config::Overlay &outPrevOv, const AppState &app);

void toggleOverlay(AppState &app) {
  if (!MainWindow::IsVisible()) {
    // app.hideOverlay = false;
    MainWindow::Show();
  } else {
    // app.hideOverlay = true;
    MainWindow::Hide();
  }
}

} // namespace MainWindow
