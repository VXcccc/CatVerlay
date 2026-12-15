#pragma once

#include "IMainOverlay.h"
#include "imgui_impl_vulkan.h"

class LinuxMainOverlay : public IMainOverlay {
public:
  LinuxMainOverlay() = default;
  bool Create() override;
  void Show() override;
  void Hide() override;
  bool IsVisible() const override;
  void setDragMode(bool enabled) override;
  void toggleOverlay(AppState &app) override;
  void close() override;

private:
  VkAllocationCallbacks *Allocator = nullptr;
  VkInstance Instance = VK_NULL_HANDLE;
  VkPhysicalDevice PhysicalDevice = VK_NULL_HANDLE;
  VkDevice Device = VK_NULL_HANDLE;
  uint32_t QueueFamily = (uint32_t)-1;
  VkQueue Queue = VK_NULL_HANDLE;
  VkPipelineCache PipelineCache = VK_NULL_HANDLE;
  VkDescriptorPool DescriptorPool = VK_NULL_HANDLE;

  ImGui_ImplVulkanH_Window MainWindowData;
  uint32_t MinImageCount = 2;
  bool SwapChainRebuild = false;
};
