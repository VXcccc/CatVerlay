// CatVerlay
// Copyright (C) 2026 VXcccc
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published
// by the Free Software Foundation, either version 3 of the License,
// or (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
// See the GNU General Public License for more details.
//
// See LICENSE for the full license text.

#include "Paths.h"
#include "Render.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_vulkan.h"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <filesystem>
#include <vulkan/vulkan_core.h>
#ifndef DEBUG_CATVERLAY
// #define DEBUG_CATVERLAY
#endif

#include "AppState.h"
#include "Config.h"
#include "Constants.h"
#include "Fonts.h"
#include "Helpers.h"
#include "Images.h"
#include "Keyboard.h"
#include "Layouts.h"
#include "MainWindow.h"
#include "Mouse.h"
#include "SettingsWindow.h"
#include "Sound.h"
#include "Tray.h"
#include "imgui.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <conio.h>
#include <cstdlib>
#include <hidclass.h>
#include <hidusage.h>
#include <iostream>
#include <tchar.h>
#include <vector>

#ifdef APP_USE_VULKAN_DEBUG_REPORT
VKAPI_ATTR VkBool32 VKAPI_CALL
debug_report(VkDebugReportFlagsEXT flags, VkDebugReportObjectTypeEXT objectType,
             uint64_t object, size_t location, int32_t messageCode,
             const char *pLayerPrefix, const char *pMessage, void *pUserData) {
  (void)flags;
  (void)object;
  (void)location;
  (void)messageCode;
  (void)pUserData;
  (void)pLayerPrefix; // Unused arguments
  fprintf(stderr, "[vulkan] Debug report from ObjectType: %i\nMessage: %s\n\n",
          objectType, pMessage);
  return VK_FALSE;
}
#endif // APP_USE_VULKAN_DEBUG_REPORT
       //

static Render::BackendData g_bd{};

class Timer {
private:
  using Clock = std::chrono::steady_clock;
  using Second = std::chrono::duration<double, std::ratio<1>>;

  std::chrono::time_point<Clock> m_beg{Clock::now()};

public:
  void reset() { m_beg = Clock::now(); }

  float elapsed() const {
    return std::chrono::duration_cast<Second>(Clock::now() - m_beg).count();
  }
};

float getDeltaTime(std::chrono::steady_clock::time_point &outLastDeltaTime) {
  auto now{std::chrono::steady_clock::now()};

  float dt{std::chrono::duration<float>(now - outLastDeltaTime).count()};

  outLastDeltaTime = now;

  return dt;
}

void initTasks(AppState &app) {
  Config::LoadActiveConfig(app.config);
  app.previousObsMode = app.config.misc.obsMode;

  if (!std::filesystem::exists(Paths::getAssetsDir())) {
    Helper::errorMesBox(L"Missing assets folder");
    Paths::createAssetsDirectory();
  }

  if (!Helper::installDefaults()) {
    Helper::errorMesBox("Failed to install default Assets");
  }

  Config::refreshConfigs();

  Layouts::refreshLayouts();

  if (!(Layouts::loadLayout(app.config.selectedLayout, app))) {
    Helper::errorMesBox(std::string("Missing layout: ") +
                        app.config.selectedLayout);
  }

  Sound::refreshSounds();

  if (!(Sound::initAudio())) {
    Helper::fatalError(L"Failed to init audio backends\nTry: vcpkg install "
                       L"libvorbis --triplet x64-mingw-dynamic");
  }

  if (!(Sound::loadSoundPack(app.config.soundPack.name, app.soundPack))) {
    Helper::errorMesBox(std::string("Missing sound pack: ") +
                        app.config.soundPack.name);
  }

  if (!(Images::Load(app.config.imagePack.name, app.imagePack))) {
    Helper::errorMesBox(std::string("Missing image pack: ") +
                        app.config.imagePack.name);
  }
  app.config.imagePack = app.imagePack;
  Images::refreshImagePacks();
}

// Main code
int main(int, char **) {
  // timeBeginPeriod(1);
#ifdef CATVERLAY_WIN32
  CreateMutexA(0, FALSE, "Local\\CATVERLAY");
  if (GetLastError() == ERROR_ALREADY_EXISTS)
    Helper::fatalError(L"CatVerlay already running");
#endif // CATVERLAY_WIN32

  glfwSetErrorCallback(Render::glfw_error_callback);
  if (!glfwInit())
    return 1;

  // the state holding all active variables;
  AppState app;

  initTasks(app);

  // rework it with soup
  // Analog::init();

  glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
  float main_scale{
      ImGui_ImplGlfw_GetContentScaleForMonitor(glfwGetPrimaryMonitor())};

  int windowWidth{
      (int)((app.layout.windowWidth * main_scale) * app.config.overlay.scale)};
  int windowHeight{
      (int)((app.layout.windowHeight * main_scale) * app.config.overlay.scale)};

  GLFWwindow *window{glfwCreateWindow(windowWidth, windowHeight, "CatVerlay",
                                      nullptr, nullptr)};
  if (!glfwVulkanSupported()) {
    fprintf(stdout, "GLFW: Vulkan Not Supported\n");
    return 1;
  }

  ImVector<const char *> extensions;
  uint32_t extensions_count = 0;
  const char **glfw_extensions =
      glfwGetRequiredInstanceExtensions(&extensions_count);
  for (uint32_t i = 0; i < extensions_count; i++)
    extensions.push_back(glfw_extensions[i]);
  Render::SetupVulkan(extensions, g_bd);

  // Create window surface
  VkSurfaceKHR surface;
  VkResult err{
      glfwCreateWindowSurface(g_bd.Instance, window, g_bd.Allocator, &surface)};
  Render::check_vk_result(err);

  // Create Framebuffers
  int w;
  int h;
  glfwGetFramebufferSize(window, &w, &h);
  ImGui_ImplVulkanH_Window *wd = &g_bd.MainWindowData;
  Render::SetupVulkanWindow(wd, surface, w, h, g_bd);

#ifdef CATVERLAY_WIN32
  // windows
  Make process DPI aware and obtain main monitor scale
  ImGui_ImplWin32_EnableDpiAwareness();
  g_main_scale = ImGui_ImplWin32_GetDpiScaleForMonitor(
      ::MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY));

  // Create application window
  WNDCLASSEXW wc = {sizeof(wc), CS_CLASSDC,   WndProc,
                    0L,         0L,           GetModuleHandle(nullptr),
                    nullptr,    nullptr,      nullptr,
                    nullptr,    L"CatVerlay", nullptr};
  ::RegisterClassExW(&wc);

  POINT pos = getOverlayPosition(windowWidth, windowHeight, app.config);

  s_hwnd = ::CreateWindowExW(
      WS_EX_NOREDIRECTIONBITMAP | WS_EX_TRANSPARENT | WS_EX_TOPMOST |
          WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
      wc.lpszClassName, L"CatVerlay", WS_POPUP, pos.x, pos.y, windowWidth,
      windowHeight, nullptr, nullptr, wc.hInstance, &app);
  // ::SetLayeredWindowAttributes(s_hwnd, RGB(0, 0, 0), 0, LWA_COLORKEY);

  if (!RegisterRawMouseInput(s_hwnd)) {
    Helper::fatalError(L"Failed to register mouse input");
  }

  // Initialize Direct3D
  if (!CreateDeviceD3D(s_hwnd, app.layout)) {
    CleanupDeviceD3D();
    ::UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return 1;
  }

  // Show the window
  ::ShowWindow(s_hwnd, SW_SHOWDEFAULT);
  ::UpdateWindow(s_hwnd);
#endif // CATVERLAY_WIN32

  // Setup Dear ImGui context
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;
  (void)io;
  io.ConfigFlags |=
      ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
  io.ConfigFlags |=
      ImGuiConfigFlags_NavEnableGamepad; // Enable Gamepad Controls

  // Setup Dear ImGui style
  ImGui::StyleColorsDark();
  // ImGui::StyleColorsLight();

  // Setup scaling
  ImGuiStyle &style = ImGui::GetStyle();
  style.ScaleAllSizes(
      main_scale); // Bake a fixed style scale. (until we have a solution for
                   // dynamic style scaling, changing this requires resetting
                   // Style + calling this again)
  style.FontScaleDpi =
      main_scale; // Set initial font scale. (in docking branch: using
                  // io.ConfigDpiScaleFonts=true automatically overrides this
                  // for every window depending on the current monitor)

  // Setup platform/render Backends
  ImGui_ImplGlfw_InitForVulkan(window, true);
  ImGui_ImplVulkan_InitInfo init_info = {};
  // init_info.ApiVersion = VkApplicationInfo::apiVersion;
  init_info.Instance = g_bd.Instance;
  init_info.PhysicalDevice = g_bd.PhysicalDevice;
  init_info.Device = g_bd.Device;
  init_info.QueueFamily = g_bd.QueueFamily;
  init_info.Queue = g_bd.Queue;
  init_info.PipelineCache = g_bd.PipelineCache;
  init_info.DescriptorPool = g_bd.DescriptorPool;
  init_info.MinImageCount = g_bd.MinImageCount;
  init_info.ImageCount = wd->ImageCount;
  init_info.Allocator = g_bd.Allocator;
  init_info.PipelineInfoMain.RenderPass = wd->RenderPass;
  init_info.PipelineInfoMain.Subpass = 0;
  init_info.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;
  init_info.CheckVkResultFn = Render::check_vk_result;
  ImGui_ImplVulkan_Init(&init_info);

#ifdef CATVERLAY_WIN32
  // Setup Platform/Renderer backends
  ImGui_ImplWin32_Init(s_hwnd);
  ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);
#endif

  if (!Fonts::refreshFonts()) {
    Helper::errorMesBox(L"Failed to get system fonts folder");
  };

  if (!(Fonts::loadFont(app.config.font, Fonts::overlayFont))) {
    if (!(Fonts::loadFont(Fonts::Font{}, Fonts::overlayFont))) {
      Helper::errorMesBox(
          L"Failed to load any fonts, check your fonts directory");
    }
  }

  // SettingsWindow::Create(wc.hInstance, g_pd3dDevice, g_pd3dDeviceContext,
  // app);

  // to do make fpsTimer for linux
  // g_fpsTimer = CreateWaitableTimerExW(nullptr, nullptr,
  //                                     CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
  //                                     TIMER_MODIFY_STATE | SYNCHRONIZE);

  // if (!g_fpsTimer) {
  //   Helper::fatalError(L"Failed to create FPS timer");
  // }
  // g_vSyncRefreshRate = getDXRefreshRate();

  // creating tray icon
  // Tray::g_nid = Tray::init(s_hwnd, wc.hInstance);

  // MainWindow::SetObsMode(s_hwnd, app.config.misc.obsMode, app);

  // Main loop variables
  bool done = false;

  // prevKeyState holding previous frame state

  // arrays for full keyboard
  bool firstFrame = true;
  int prevScrollState{};
  Config::Overlay prevOverlay{};
  Fonts::Font lastAppliedFont{};

  Timer hideTimer{};

  // there should be another method of getting deltaTime
  // deltaTime
  // LARGE_INTEGER freq;
  std::chrono::steady_clock::time_point lastDeltaTime;
  // QueryPerformanceFrequency(&freq);
  // QueryPerformanceCounter(&lastDeltaTime);

  while (!glfwWindowShouldClose(window)) {
    const auto frameStart{std::chrono::steady_clock::now()};

    Fonts::updateFont(lastAppliedFont, Fonts::overlayFont, app.config.font);

    // handleObsMode(app);
    glfwPollEvents();

    // Resize swap chain?
    int fb_width;
    int fb_height;
    glfwGetFramebufferSize(window, &fb_width, &fb_height);
    if (fb_width > 0 && fb_height > 0 &&
        (g_bd.SwapChainRebuild || g_bd.MainWindowData.Width != fb_width ||
         g_bd.MainWindowData.Height != fb_height)) {
      ImGui_ImplVulkan_SetMinImageCount(g_bd.MinImageCount);
      ImGui_ImplVulkanH_CreateOrResizeWindow(
          g_bd.Instance, g_bd.PhysicalDevice, g_bd.Device, wd, g_bd.QueueFamily,
          g_bd.Allocator, fb_width, fb_height, g_bd.MinImageCount, 0);
      g_bd.MainWindowData.FrameIndex = 0;
      g_bd.SwapChainRebuild = false;
    }
    if (glfwGetWindowAttrib(window, GLFW_ICONIFIED) != 0) {
      ImGui_ImplGlfw_Sleep(10);
      continue;
    }

    // for wnd proc
#ifdef CATVERLAY_WIN32
    MSG msg;
    while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
      ::TranslateMessage(&msg);
      ::DispatchMessage(&msg);
      if (msg.message == WM_QUIT)
        done = true;
    }
    if (done)
      break;

    // Handle window resize (we don't resize directly in the WM_SIZE handler)
    if (g_ResizeWidth != 0 && g_ResizeHeight != 0) {
      CleanupRenderTarget();
      g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight,
                                  DXGI_FORMAT_UNKNOWN, 0);
      g_ResizeWidth = g_ResizeHeight = 0;
      CreateRenderTarget();
    }
#endif // CATVERLAY_WIN32

    float deltaTime{getDeltaTime(lastDeltaTime)};

    // bool overlayPropertiesChanged{MainWindow::overlayChanged(prevOverlay,
    // app)};

    // app.keyboard.pollFullKeyboard();

    // mouse poll
    // app.mouse.consumePendingDelta();

    const auto &ovScale{app.config.overlay.scale};

    if (app.config.theme.mouse.enabled) {
      const Mouse::Type &curType{app.config.theme.mouse.style.type};

      if (app.config.theme.mouse.highlightM1)
        app.mouse.setM1Highlighted(app.keyboard.down[VK_LBUTTON]);
      else
        app.mouse.setM1Highlighted(false);

      if (Mouse::isTypeCircle(curType)) {
        app.mouse.updateMouseState(deltaTime, app.layout.mouse.radius,
                                   app.config.theme.mouse, ovScale);
      } else if (Mouse::isTypeRect(curType)) {
        app.mouse.updateMouseState(deltaTime, (app.layout.mouse.width / 2),
                                   (app.layout.mouse.height / 2),
                                   app.config.theme.mouse, ovScale);
      }
    }

    app.mouse.updateScroll(deltaTime);

    if (app.config.theme.mouse.trail.enable)
      app.mouse.updateTrail(deltaTime, app.config.theme.mouse, ovScale);

    bool anyKeyChanged{app.keyboard.anyChanged()};

    Keyboard::updateActive(app.layout, app.keyboard, app.mouse, app.config);

    bool scaleAnimating{Keyboard::updateScale(app.layout, app.keyboard,
                                              deltaTime, app.config.theme)};

    bool keyColorsAnimating{Keyboard::updateKeyColors(
        app.layout, app.keyboard, deltaTime, app.config.theme, app.hideOverlay,
        app.config.overlay.hideAnimSpeed)};

    bool mouseColorsAnimating{app.mouse.updateColors(
        deltaTime, app.config.theme.mouse, app.hideOverlay,
        app.config.overlay.hideAnimSpeed)};

    bool imagePackOpacityAnimating{app.imagePack.opacity.updateImageOpacity(
        app.config.theme, deltaTime, app.hideOverlay,
        app.config.overlay.hideAnimSpeed)};

    bool analogAnimating{};
    if (app.config.theme.analog.enabled) {
      analogAnimating = Keyboard::updateAnalogAnimations(
          app.layout, app.keyboard, app.config.theme, ovScale);
    }

    bool animationActive{scaleAnimating || keyColorsAnimating ||
                         mouseColorsAnimating || analogAnimating ||
                         imagePackOpacityAnimating};

    // handle binds
    // Binds::handleBinds(s_hwnd, app);

    if (app.config.soundPack.enable) {
      Keyboard::hadnleKeySounds(app.keyboard,
                                app.config.soundPack.layoutKeysOnlySound,
                                app.layout, app.soundPack);
    }

    int currentScrollState{app.mouse.getScrollDownTimes() +
                           app.mouse.getScrollUpTimes()};
    bool scrollActive{prevScrollState != currentScrollState};
    prevScrollState = currentScrollState;

    const bool mouseIndicatorActive{
        std::abs(app.mouse.getOffsetX()) > app.mouse.getSensivity() ||
        std::abs(app.mouse.getOffsetY()) > app.mouse.getSensivity() ||
        scrollActive};

    const bool needsRender{anyKeyChanged || firstFrame ||
                           mouseIndicatorActive || animationActive ||
                           // overlayPropertiesChanged ||
                           // (g_ResizeWidth != 0 && g_ResizeHeight != 0) ||
                           SettingsWindow::IsVisible()};
    const bool anyKeyHeld{
        app.keyboard.anyKeyHeld(app.layout) ||
        (app.config.theme.mouse.imagesDisplay && Images::isMouseKeysHeld(app))};
    const bool hasActivity{
        anyKeyHeld || (app.config.theme.mouse.enabled && mouseIndicatorActive)};

    // handling autoHide
    if (app.config.overlay.autoHide) {
      if (hasActivity) {
        hideTimer.reset();
        app.hideOverlay = false;
      } else if (hideTimer.elapsed() > app.config.overlay.hideAtTime) {
        app.hideOverlay = true;
      }
    } else {
      app.hideOverlay = false;
    }

    if (!needsRender) {
      SettingsWindow::RenderFrame(app);
      // TODO fps limit on linux
      // fpsLimitter(frameStart, app.config.misc.vsync ? g_vSyncRefreshRate
      //                                               : app.config.misc.fps);
      continue;
    }

    firstFrame = false;

    // Start the Dear ImGui frame
    ImGui_ImplVulkan_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    Keyboard::renderKeyboard(app);

    ImVec2 mouseCenter(app.layout.mouse.centerX * ovScale,
                       app.layout.mouse.centerY * ovScale);
    if (app.config.theme.mouse.imagesDisplay) {
      Images::drawMouseImages(ImGui::GetBackgroundDrawList(), mouseCenter, app);
    }
    if (app.config.theme.mouse.enabled) {
      Mouse::renderMouseIndicator(mouseCenter,
                                  app.config.theme.mouse.style.type, app);
    }

    // debug
#ifdef DEBUG_CATVERLAY
    // ImGui::Text("Application average %.3f ms/frame (%.1f FPS)",
    //             1000.0f / io.Framerate, io.Framerate);
    ImGui::ShowDemoWindow();
    ImGui::ShowMetricsWindow();
#endif // !DEBUG_CATVERLAY

    const auto frameEnd{std::chrono::steady_clock::now()};

    // Rendering
    ImGui::Render();
    const ImVec4 clear_color{MainWindow::getClearColor(app)};
    const float clear_color_with_alpha[4] = {
        clear_color.x * clear_color.w, clear_color.y * clear_color.w,
        clear_color.z * clear_color.w, clear_color.w};
    ImGui::Render();
    ImDrawData *draw_data = ImGui::GetDrawData();
    const bool is_minimized =
        (draw_data->DisplaySize.x <= 0.0f || draw_data->DisplaySize.y <= 0.0f);
    if (!is_minimized) {
      wd->ClearValue.color.float32[0] = clear_color.x * clear_color.w;
      wd->ClearValue.color.float32[1] = clear_color.y * clear_color.w;
      wd->ClearValue.color.float32[2] = clear_color.z * clear_color.w;
      wd->ClearValue.color.float32[3] = clear_color.w;
      Render::FrameRender(wd, draw_data, g_bd);
      Render::FramePresent(wd, g_bd);
    }

    // SettingsWindow::RenderFrame(app);

    // todo move it to seperate function
    //  fps limiter
    // if (!app.config.misc.vsync)
    //   fpsLimitter(frameStart, app.config.misc.fps);
  }

  // Cleanup
  // Cleanup
  err = vkDeviceWaitIdle(g_bd.Device);
  Render::check_vk_result(err);
  ImGui_ImplVulkan_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();

  Render::CleanupVulkanWindow(&g_bd.MainWindowData, g_bd);
  Render::CleanupVulkan(g_bd);

  glfwDestroyWindow(window);
  glfwTerminate();

  // Tray::remove();

  // applying config before quit
  Config::Apply(app.config);

  // if (g_fpsTimer) {
  //   CloseHandle(g_fpsTimer);
  //   g_fpsTimer = nullptr;
  // }

  return 0;
}

// Main functions

// to do make it by toogle

// void handleObsMode(AppState &app) {
//   if (app.config.misc.obsMode != app.previousObsMode) {
//     MainWindow::SetObsMode(s_hwnd, app.config.misc.obsMode, app);
//     app.previousObsMode = app.config.misc.obsMode;
//   }
// }

// Helper functions
// bool RegisterRawMouseInput(HWND hwnd) {
//   RAWINPUTDEVICE rid{};
//   rid.usUsagePage = HID_USAGE_GENERIC_POINTER;
//   rid.usUsage = HID_USAGE_GENERIC_MOUSE;
//   rid.dwFlags = RIDEV_INPUTSINK; // input without focus
//   rid.hwndTarget = hwnd;
//
//   return RegisterRawInputDevices(&rid, 1, sizeof(rid));
// }

// double getDXRefreshRate() {
//   DWM_TIMING_INFO ti{};
//   ti.cbSize = (sizeof(ti));
//
//   if (FAILED(DwmGetCompositionTimingInfo(nullptr, &ti)))
//     return 60.0;
//   if (ti.rateRefresh.uiDenominator == 0)
//     return 60.0;
//
//   return static_cast<double>(ti.rateRefresh.uiNumerator) /
//          ti.rateRefresh.uiDenominator;
// }

// maybe not the best practice idk
// void fpsLimitter(
//     const std::chrono::time_point<std::chrono::steady_clock> &frameStart,
//     const double &fps) {
//   using Clock = std::chrono::steady_clock;
//   using HundredNanoseconds =
//       std::chrono::duration<long long, std::ratio<1, 10000000>>;
//
//   if (fps <= 0.0 || g_fpsTimer == nullptr) {
//     return;
//   }
//
//   const auto targetFrame{std::chrono::duration_cast<Clock::duration>(
//       std::chrono::duration<double>(1.0 / fps))};
//
//   const auto targetTime{frameStart + targetFrame};
//   const auto now{Clock::now()};
//
//   if (now >= targetTime) {
//     return;
//   }
//
//   const auto remaining{targetTime - now};
//
//   const auto remaining100ns{
//       std::chrono::duration_cast<HundredNanoseconds>(remaining).count()};
//
//   if (remaining100ns <= 0) {
//     return;
//   }
//
//   LARGE_INTEGER dueTime{};
//   dueTime.QuadPart = -remaining100ns;
//
//   if (!SetWaitableTimer(g_fpsTimer, &dueTime, 0, nullptr, nullptr, FALSE)) {
//     return;
//   }
//
//   WaitForSingleObject(g_fpsTimer, INFINITE);
// }

// POINT getOverlayPosition(int windowWidth, int windowHeight,
//                          const Config::Settings &config) {
//   POINT savedPos{config.overlay.x, config.overlay.y};
//
//   // todo maybe rework this shi
//   int centerX{savedPos.x + windowWidth / 2};
//   int centerY{savedPos.y + windowHeight / 2};
//
//   HMONITOR monitor{
//       MonitorFromPoint(POINT{centerX, centerY}, MONITOR_DEFAULTTONEAREST)};
//
//   MONITORINFO mi{};
//   mi.cbSize = sizeof(mi);
//   GetMonitorInfo(monitor, &mi);
//
//   int minX = mi.rcWork.left;
//   int minY = mi.rcWork.top;
//   int maxX = (std::max)(minX, static_cast<int>(mi.rcWork.right -
//   windowWidth)); int maxY =
//       (std::max)(minY, static_cast<int>(mi.rcWork.bottom - windowHeight));
//
//   POINT result;
//   result.x = std::clamp(static_cast<int>(savedPos.x), minX, maxX);
//   result.y = std::clamp(static_cast<int>(savedPos.y), minY, maxY);
//   return result;
// }

#ifdef CATVERLAY_WIN32
void initDebugConsole() {
  if (GetConsoleWindow() == nullptr && !AllocConsole())
    return;

  FILE *stream{};

  if (freopen_s(&stream, "CONIN$", "r", stdin) != 0)
    return;

  if (freopen_s(&stream, "CONOUT$", "w", stdout) != 0)
    return;

  if (freopen_s(&stream, "CONOUT$", "w", stderr) != 0)
    return;

  std::printf("Debugging Window:\n");
  std::fflush(stdout);
}
#endif

// bool CreateDeviceD3D(HWND hWnd, const Layouts::Layout &layout) {
//   D3D_FEATURE_LEVEL featureLevel;
//   const D3D_FEATURE_LEVEL featureLevelArray[2]{D3D_FEATURE_LEVEL_11_0,
//                                                D3D_FEATURE_LEVEL_10_0};
//
//   D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr,
//                     D3D11_CREATE_DEVICE_BGRA_SUPPORT, featureLevelArray, 2,
//                     D3D11_SDK_VERSION, &g_pd3dDevice, &featureLevel,
//                     &g_pd3dDeviceContext);
//
//   IDXGIDevice *dxgiDevice{nullptr};
//   g_pd3dDevice->QueryInterface(IID_PPV_ARGS(&dxgiDevice));
//   IDXGIAdapter *dxgiAdapter{nullptr};
//   dxgiDevice->GetAdapter(&dxgiAdapter);
//   IDXGIFactory2 *dxgiFactory{nullptr};
//   dxgiAdapter->GetParent(IID_PPV_ARGS(&dxgiFactory));
//
//   DXGI_SWAP_CHAIN_DESC1 sd{};
//   sd.Width = static_cast<UINT>(layout.windowWidth * g_main_scale);
//   sd.Height = static_cast<UINT>(layout.windowHeight * g_main_scale);
//   sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
//
//   sd.BufferCount = 2;
//   sd.SampleDesc.Count = 1;
//   sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
//
//   sd.Scaling = DXGI_SCALING_STRETCH;
//   sd.AlphaMode = DXGI_ALPHA_MODE_PREMULTIPLIED;
//   sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
//
//   dxgiFactory->CreateSwapChainForComposition(g_pd3dDevice, &sd, nullptr,
//                                              &g_pSwapChain);
//
//   DCompositionCreateDevice(dxgiDevice, IID_PPV_ARGS(&g_dcompDevice));
//   g_dcompDevice->CreateTargetForHwnd(hWnd, TRUE, &g_dcompTarget);
//   g_dcompDevice->CreateVisual(&g_dcompVisual);
//   g_dcompVisual->SetContent(g_pSwapChain);
//   g_dcompTarget->SetRoot(g_dcompVisual);
//   g_dcompDevice->Commit();
//
//   dxgiFactory->Release();
//   dxgiAdapter->Release();
//   dxgiDevice->Release();
//
//   CreateRenderTarget();
//   return true;
// }

// void WM_RawMouseInputHandle(LPARAM lParam, Mouse::State &mouseState) {
//   UINT dataSize;
//   GetRawInputData((HRAWINPUT)lParam, RID_INPUT, nullptr, &dataSize,
//                   sizeof(RAWINPUTHEADER));
//
//   if (dataSize > 0) {
//     std::vector<BYTE> buffer(dataSize);
//     if (GetRawInputData((HRAWINPUT)lParam, RID_INPUT, buffer.data(),
//     &dataSize,
//                         sizeof(RAWINPUTHEADER)) == dataSize) {
//       RAWINPUT *raw = (RAWINPUT *)buffer.data();
//       if (raw->header.dwType == RIM_TYPEMOUSE) {
//         LONG rawDeltaX = raw->data.mouse.lLastX;
//         LONG rawDeltaY = raw->data.mouse.lLastY;
//         mouseState.addRawDelta(rawDeltaX, rawDeltaY);
//       }
//       if (raw->data.mouse.usButtonFlags & RI_MOUSE_WHEEL) {
//         short wheelDelta{static_cast<short>(raw->data.mouse.usButtonData)};
//         mouseState.registerScroll(wheelDelta);
//       }
//     }
//   }
// }

#ifdef CATVERLAY_WIN32
// Forward declare message handler from imgui_impl_win32.cpp
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd,
                                                             UINT msg,
                                                             WPARAM wParam,
                                                             LPARAM lParam);

// Win32 message handler
// You can read the io.WantCaptureMouse and io.WantCaptureKeyboard flags to tell
// if dear imgui wants to use your inputs.
// - When io.WantCaptureMouse is true, do not dispatch mouse input data to
// your main application, or clear/overwrite your copy of the mouse data.
// - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data
// to your main application, or clear/overwrite your copy of the keyboard data.
// Generally you may always pass all inputs to dear imgui, and hide them
// from your application based on those two flags.
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
  if (msg == WM_NCCREATE) {
    const auto *createInfo{reinterpret_cast<const CREATESTRUCTW *>(lParam)};
    SetWindowLongPtrW(hWnd, GWLP_USERDATA,
                      reinterpret_cast<LONG_PTR>(createInfo->lpCreateParams));
  }
  auto *app{
      reinterpret_cast<AppState *>(GetWindowLongPtrW(hWnd, GWLP_USERDATA))};

  if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
    return true;

  switch (msg) {
  case WM_INPUT: {
    if (app)
      WM_RawMouseInputHandle(lParam, app->mouse);
    break;
  }
    return 0;
  case WM_SIZE:
    if (wParam == SIZE_MINIMIZED)
      return 0;
    g_ResizeWidth = (UINT)LOWORD(lParam); // Queue resize
    g_ResizeHeight = (UINT)HIWORD(lParam);
    return 0;
  case WM_SYSCOMMAND:
    if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
      return 0;
    break;
  // handle tray icon
  case Consts::WM_TRAYICON:
    if (app)
      Tray::On_TrayWM_NOTIFYICON(wParam, lParam, hWnd, *app);
    return 0;
  // handle menu
  case WM_COMMAND:
    if (app)
      Tray::On_WM_COMMAND(wParam, lParam, hWnd, *app);
    return 0;
  case WM_NCHITTEST:
    if (app && app->dragMode) {
      LRESULT position = DefWindowProc(hWnd, msg, wParam, lParam);
      return position == HTCLIENT ? HTCAPTION : position;
    }
    return 0;
  case WM_EXITSIZEMOVE: {
    // RECT rect;
    // GetWindowRect(hWnd, &rect);
    // app.config.overlay.x = rect.left;
    // app.config.overlay.y = rect.top;
    if (app)
      Config::Apply(app->config);
    return 0;
  }
  case WM_DISPLAYCHANGE:
    g_vSyncRefreshRate = getDXRefreshRate();
    return 0;
  case WM_DESTROY:
    if (app->config.misc.saveOnClose) {
      Config::Apply(app->config);
    }
    Tray::remove();
    ::PostQuitMessage(0);
    return 0;
  }
  return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}
#endif // CATVERLAY_WIN32
