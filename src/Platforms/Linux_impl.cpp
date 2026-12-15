#include "Linux_impl.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_vulkan.h"
#include <GLFW/glfw3.h>
#include <vulkan/vulkan.h>

bool LinuxMainOverlay::Create(Vulkan::Data &data, const AppState &app) {}

void LinuxMainOverlay::Show() {}
void LinuxMainOverlay::Hide() {}
bool LinuxMainOverlay::IsVisible() const {}
void LinuxMainOverlay::setDragMode(bool enabled) {}
void LinuxMainOverlay::toggleOverlay(AppState &app) {}

void LinuxMainOverlay::close() {
  if (m_window)
    glfwSetWindowShouldClose(m_window, GLFW_TRUE);
}
