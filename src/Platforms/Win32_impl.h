#pragma once

#include "IMainOverlay.h"
#include <windows.h>

class WinMainOverlay : public IMainOverlay {
public:
  explicit WinMainOverlay(HWND hwnd) : m_hwnd(hwnd) {}

  void Show() override;
  void Hide() override;
  bool IsVisible() const override;
  void setDragMode(bool enabled) override;

  void toggleOverlay(AppState &app) override {
    if (!IsVisible()) {
      // app.hideOverlay = false;
      Show();
    } else {
      // app.hideOverlay = true;
      Hide();
    }
  }

  void close() override {
    if (m_hwnd)
      PostMessageW(m_hwnd, WM_CLOSE, 0, 0);
  }

private:
  HWND m_hwnd;
};

class WinSettingsWindow : public ISettingsWindow {
public:
  explicit WinMainWindow(HWND hwnd) : m_hwnd(hwnd) {}


private:
  HWND m_hwnd;
};
