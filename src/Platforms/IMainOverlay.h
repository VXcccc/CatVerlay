#pragma once

#include "AppState.h"
#include "Vulkan.h"
#include "imgui_impl_vulkan.h"

class IMainOverlay {
public:
  virtual ~IMainOverlay() = default;

  virtual bool Create(Vulkan::Data &data, const AppState &app) = 0;
  virtual void Show() = 0;
  virtual void Hide() = 0;
  virtual bool IsVisible() const = 0;
  virtual void setDragMode(bool enabled) = 0;
  // TODO move toggle overlay from here
  virtual void toggleOverlay(AppState &app) = 0;
  virtual void close() = 0;

  float getMainScale() const { return m_mainScale; }
  void setMainScale(float mainScale) { m_mainScale = mainScale; }

private:
  float m_mainScale{};
};

class ISettingsWindow {
public:
  virtual ~ISettingsWindow() = default;

  virtual void toggleWindow() = 0;
};
