#pragma once

#include "AppState.h"
#include "IMainOverlay.h"
#include "imgui_impl_glfw.h"
#include <GLFW/glfw3.h>

class LinuxMainOverlay : public IMainOverlay {
public:
  LinuxMainOverlay() = default;
  bool Create(Vulkan::Data &data, const AppState &app) override;
  void Show() override;
  void Hide() override;
  bool IsVisible() const override;
  void setDragMode(bool enabled) override;
  void toggleOverlay(AppState &app) override;
  void close() override;

private:
  GLFWwindow *m_window;
};
