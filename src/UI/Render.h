#pragma once

#pragma once

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_vulkan.h"
#include <stdio.h>  // printf, fprintf
#include <stdlib.h> // abort
#define GLFW_INCLUDE_NONE
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#ifdef _DEBUG
#define APP_USE_VULKAN_DEBUG_REPORT
VkDebugReportCallbackEXT g_DebugReport = VK_NULL_HANDLE;
#endif

namespace Render {
struct BackendData {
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
void glfw_error_callback(int error, const char *description);
void check_vk_result(VkResult err);

bool IsExtensionAvailable(const ImVector<VkExtensionProperties> &properties,
                          const char *extension);

void SetupVulkan(ImVector<const char *> instance_extensions, BackendData &bd);

// All the ImGui_ImplVulkanH_XXX structures/functions are optional helpers used
// by the demo. Your real engine/app may not use them.
void SetupVulkanWindow(ImGui_ImplVulkanH_Window *wd, VkSurfaceKHR surface,
                       int width, int height, BackendData &bd);

void CleanupVulkan(BackendData &bd);

void CleanupVulkanWindow(ImGui_ImplVulkanH_Window *wd, BackendData &bd);

void FrameRender(ImGui_ImplVulkanH_Window *wd, ImDrawData *draw_data,
                 BackendData &bd);

void FramePresent(ImGui_ImplVulkanH_Window *wd, BackendData &bd);

} // namespace Render
namespace MainWindow {} // namespace MainWindow
