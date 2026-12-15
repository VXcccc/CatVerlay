#include "Platforms/Win32_impl.h"
#include "WindowsIMPL.h"

void WinMainOverlay::Show() {
  ::ShowWindow(m_hwnd, SW_SHOW);
  ::SetForegroundWindow(m_hwnd);
}
void WinMainOverlay::Hide() { ::ShowWindow(m_hwnd, SW_HIDE); }

bool WinMainOverlay::IsVisible() {
  return m_hwnd && ::IsWindowVisible(bd.hwnd);
}

void WinMainWindow::setDragMode(bool enabled) {

  LONG_PTR exStyle{GetWindowLongPtr(m_hwnd, GWL_EXSTYLE)};
  if (enabled) {
    exStyle &= ~WS_EX_TRANSPARENT;
  } else {
    exStyle |= WS_EX_TRANSPARENT;
  }
  SetWindowLongPtr(m_hwnd, GWL_EXSTYLE, exStyle);
  SetWindowPos(m_hwnd, nullptr, 0, 0, 0, 0,
               SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}
