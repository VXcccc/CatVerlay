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

#include "AppState.h"
#include "Config.h"
#include "Constants.h"
// #include "Fonts.h"
#include "Helpers.h"
// #include "Images.h"
// #include "Keyboard.h"
// #include "Layouts.h"
#include "Keyboard.h"
#include "MainWindow.h"
// #include "Mouse.h"
// #include "Paths.h"
// #include "SettingsWindow.h"
#include "SoftRaster.h"
// #include "Sound.h"
// #include "Tray.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <vector>

// Data
static float g_main_scale{};
static void *g_fpsTimer = nullptr;

// forward delcaration of helper functions
// POINT getOverlayPosition(int windowWidth, int windowHeight,
//                          const Config::Settings &config);
// bool RegisterRawMouseInput(HWND hwnd);
// float getDeltaTime(const LARGE_INTEGER &freq, LARGE_INTEGER
// &outLastDeltaTime); void fpsLimitter(
//     const std::chrono::time_point<std::chrono::steady_clock> &frameStart,
//     const double &fps);
// void handleObsMode(AppState &app);
// void initDebugConsole();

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

void initTasks(AppState &app) {
  // Config::LoadActiveConfig(app.config);
  // app.previousObsMode = app.config.misc.obsMode;
  //
  // // if (!std::filesystem::exists(Paths::getAssetsDir())) {
  // //   Helper::errorMesBox("Missing assets folder");
  // //   Paths::createAssetsDirectory();
  // // }
  //
  // if (!Helper::installDefaults()) {
  //   Helper::errorMesBox("Failed to install default Assets");
  // }
  //
  // Config::refreshConfigs();
  //
  // Layouts::refreshLayouts();
  //
  // if (!(Layouts::loadLayout(app.config.selectedLayout, app))) {
  //   Helper::errorMesBox(std::string("Missing layout: ") +
  //                       app.config.selectedLayout);
  // }
  //
  // Sound::refreshSounds();
  //
  // if (!(Sound::initAudio())) {
  //   Helper::fatalError("Failed to init audio backends\nTry: vcpkg install "
  //                      "libvorbis --triplet x64-mingw-dynamic");
  // }
  //
  // if (!(Sound::loadSoundPack(app.config.soundPack.name, app.soundPack))) {
  //   Helper::errorMesBox(std::string("Missing sound pack: ") +
  //                       app.config.soundPack.name);
  // }
  //
  // // if (!(Images::Load(app.config.imagePack.name, app.imagePack))) {
  // //   Helper::errorMesBox(std::string("Missing image pack: ") +
  // //                       app.config.imagePack.name);
  // // }
  // // app.config.imagePack = app.imagePack;
  // // Images::refreshImagePacks();
}

static void renderHook(uint8_t *px, int w, int h, int stride, float dt) {
  auto &io = ImGui::GetIO();
  io.DisplaySize = ImVec2(w, h);
  io.DisplayFramebufferScale = ImVec2(1, 1);
  io.DeltaTime = dt > 0 ? dt : 1.f / 60.f;
  ImDrawList *drawlist = ImGui::GetBackgroundDrawList();

  ImGui::NewFrame();
  drawlist->AddRectFilled(ImVec2(20, 20), ImVec2(220, 120),
                          IM_COL32(255, 80, 80, 200), 12.f);
  ImGui::Render();

  SoftRaster::render(ImGui::GetDrawData(), SoftTarget{px, w, h, stride});
}

volatile std::sig_atomic_t g_terminateRequested = 0;
void onTerminateSignal(int) { g_terminateRequested = 1; }
// Main code
int main(int, char **) {
  // std::signal(SIGINT, onTerminateSignal);
  // std::signal(SIGTERM, onTerminateSignal);

  if (!MainWindow::isInstanceLocked()) {
    Helper::fatalError("CatVerlay already running");
  }

  // the state holding all active variables;
  AppState app;

  // Analog::init();

  initTasks(app);
  app.config = Config::Settings{}; // debug only default init

  // Make process DPI aware and obtain main monitor scale
  // ImGui_ImplWin32_EnableDpiAwareness();
  // g_main_scale = ;

  // Create application window
  // TODO

  // Show the window
  // TODO
  // MainWindow::Show();

  // Setup Dear ImGui context
  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
  SoftRaster::init(io);
  io.Fonts->AddFontDefaultVector();

  ImGuiStyle &style = ImGui::GetStyle();
  ImGui::StyleColorsDark();

  // Setup scaling
  // style.ScaleAllSizes(
  //     g_main_scale); // Bake a fixed style scale. (until we have a solution
  //     for
  //                    // dynamic style scaling, changing this requires
  //                    resetting
  //                    // Style + calling this again)
  // style.FontScaleDpi =
  //     g_main_scale; // Set initial font scale. (in docking branch: using
  //                   // io.ConfigDpiScaleFonts=true automatically overrides
  //                   this
  //                   // for every window depending on the current monitor)

  // if (!Fonts::refreshFonts()) {
  //   Helper::errorMesBox("Failed to get system fonts folder");
  // };

  // if (!(Fonts::loadFont(app.config.font, Fonts::overlayFont))) {
  //   if (!(Fonts::loadFont(Fonts::Font{}, Fonts::overlayFont))) {
  //     Helper::errorMesBox(
  //         "Failed to load any fonts, check your fonts directory");
  //   }
  // }

  // SettingsWindow::Create(wc.hInstance, g_pd3dDevice, g_pd3dDeviceContext,
  // app);

  // creating tray icon
  // TODO
  // Tray::g_nid = Tray::init(s_hwnd, wc.hInstance);

  // MainWindow::setObsMode(app.config.misc.obsMode, app);

  // Main loop variables

  // arrays for full keyboard
  bool firstFrame = true;
  int prevScrollState{};
  Config::Overlay prevOverlay{};
  // Fonts::Font lastAppliedFont{};

  Timer hideTimer{};

  // deltaTime
  // TODO

  MainWindow::setRenderHook(renderHook);
  MainWindow::init();

  while (MainWindow::pumpEvents()) {
    const auto frameStart{std::chrono::steady_clock::now()};

    // Fonts::updateFont(lastAppliedFont, Fonts::overlayFont, app.config.font);

    MainWindow::handleObsMode(app);

    // MSG msg;
    // while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
    //   ::TranslateMessage(&msg);
    //   ::DispatchMessage(&msg);
    //   if (msg.message == WM_QUIT)
    //     done = true;
    // }
    // if (done)
    //   break;

    // Handle window being minimized or screen locked
    // TODO

    // TODO get delta time
    // float deltaTime{getDeltaTime(freq, lastDeltaTime)};

    // bool overlayPropertiesChanged{MainWindow::overlayChanged(prevOverlay,
    // app)};

    // Handle window resize (we don't resize directly in the WM_SIZE handler)
    // TODO make platform specific
    // if (g_ResizeWidth != 0 && g_ResizeHeight != 0) {
    //   CleanupRenderTarget();
    //   g_pSwapChain->ResizeBuffers(0, g_ResizeWidth, g_ResizeHeight,
    //                               DXGI_FORMAT_UNKNOWN, 0);
    //   g_ResizeWidth = g_ResizeHeight = 0;
    //   CreateRenderTarget();
    // }

    // almost everything commented below has deltaTime so uncoment when
    // implemented
    // app.keyboard.pollFullKeyboard();

    // mouse poll
    // app.mouse.consumePendingDelta();

    const auto &ovScale{app.config.overlay.scale};

    // if (app.config.theme.mouse.enabled) {
    //   const Mouse::Type &curType{app.config.theme.mouse.style.type};
    //
    //   if (app.config.theme.mouse.highlightM1)
    //     app.mouse.setM1Highlighted(app.keyboard.down[VK_LBUTTON]);
    //   else
    //     app.mouse.setM1Highlighted(false);
    //
    //   if (Mouse::isTypeCircle(curType)) {
    //     // app.mouse.updateMouseState(deltaTime, app.layout.mouse.radius,
    //     //                            app.config.theme.mouse, ovScale);
    //   } else if (Mouse::isTypeRect(curType)) {
    //     // app.mouse.updateMouseState(deltaTime, (app.layout.mouse.width /
    //     2),
    //     //                            (app.layout.mouse.height / 2),
    //     //                            app.config.theme.mouse, ovScale);
    //   }
    // }

    // app.mouse.updateScroll(deltaTime);

    // if (app.config.theme.mouse.trail.enable)
    // app.mouse.updateTrail(deltaTime, app.config.theme.mouse, ovScale);

    //   bool anyKeyChanged{app.keyboard.anyChanged()};
    //
    // Keyboard::updateActive(app.layout, app.keyboard, app.mouse,
    // app.config);

    // bool scaleAnimating{Keyboard::updateScale(app.layout, app.keyboard,
    //                                           deltaTime,
    //                                           app.config.theme)};

    // bool keyColorsAnimating{Keyboard::updateKeyColors(
    //     app.layout, app.keyboard, deltaTime, app.config.theme,
    //     app.hideOverlay, app.config.overlay.hideAnimSpeed)};

    // bool mouseColorsAnimating{app.mouse.updateColors(
    //     deltaTime, app.config.theme.mouse, app.hideOverlay,
    //     app.config.overlay.hideAnimSpeed)};

    // bool
    // imagePackOpacityAnimating{app.imagePack.opacity.updateImageOpacity(
    //     app.config.theme, deltaTime, app.hideOverlay,
    //     app.config.overlay.hideAnimSpeed)};

    // bool analogAnimating{};
    // if (app.config.theme.analog.enabled) {
    //   analogAnimating = Keyboard::updateAnalogAnimations(
    //       app.layout, app.keyboard, app.config.theme, ovScale);
    // }

    // bool animationActive{scaleAnimating || keyColorsAnimating ||
    //                      mouseColorsAnimating || analogAnimating ||
    //                      imagePackOpacityAnimating};

    // only for debug purpose animationactive is always true
    bool animationActive{true};

    // Binds::handleBinds(app);

    // if (app.config.soundPack.enable) {
    //   Keyboard::hadnleKeySounds(app.keyboard,
    //                             app.config.soundPack.layoutKeysOnlySound,
    //                             app.layout, app.soundPack);
    // }

    // int currentScrollState{app.mouse.getScrollDownTimes() +
    //                        app.mouse.getScrollUpTimes()};
    // bool scrollActive{prevScrollState != currentScrollState};
    // prevScrollState = currentScrollState;

    // const bool mouseIndicatorActive{
    //     std::abs(app.mouse.getOffsetX()) > app.mouse.getSensivity() ||
    //     std::abs(app.mouse.getOffsetY()) > app.mouse.getSensivity() ||
    //     scrollActive};

    // const bool needsRender{/*anyKeyChanged ||*/ firstFrame
    // mouseIndicatorActive || animationActive ||
    // overlayPropertiesChanged
    /*(g_ResizeWidth != 0 && g_ResizeHeight != 0) ||*/
    // /*SettingsWindow::IsVisible()*/};

    // const bool anyKeyHeld{
    //     app.keyboard.anyKeyHeld(app.layout) ||
    //     (app.config.theme.mouse
    //          .imagesDisplay /*&& Images::isMouseKeysHeld(app)*/)};
    // const bool hasActivity{
    //     anyKeyHeld || (app.config.theme.mouse.enabled &&
    //     mouseIndicatorActive)};

    // handling autoHide
    // if (app.config.overlay.autoHide) {
    //   if (hasActivity) {
    //     hideTimer.reset();
    //     app.hideOverlay = false;
    //   } else if (hideTimer.elapsed() > app.config.overlay.hideAtTime) {
    //     app.hideOverlay = true;
    //   }
    // } else {
    //   app.hideOverlay = false;
    // }

    // if (!needsRender) {
    //   // SettingsWindow::RenderFrame(app);
    //   // fpsLimitter(frameStart, app.config.misc.vsync ? g_vSyncRefreshRate
    //   //                                               :
    //   app.config.misc.fps); continue;
    // }

    firstFrame = false;

    // Start the Dear ImGui frame

    // ImGui::NewFrame();

    // Keyboard::renderKeyboard(app);

    // ImVec2 mouseCenter(app.layout.mouse.centerX * ovScale,
    //                    app.layout.mouse.centerY * ovScale);
    // if (app.config.theme.mouse.imagesDisplay) {
    //   Images::drawMouseImages(ImGui::GetBackgroundDrawList(), mouseCenter,
    //   app);
    // }
    // if (app.config.theme.mouse.enabled) {
    //   Mouse::renderMouseIndicator(mouseCenter,
    //                               app.config.theme.mouse.style.type, app);
    // }

    // debug
#ifdef DEBUG_CATVERLAY
    // ImGui::Text("Application average %.3f ms/frame (%.1f FPS)",
    //             1000.0f / io.Framerate, io.Framerate);
    ImGui::ShowDemoWindow();
    ImGui::ShowMetricsWindow();
#endif // !DEBUG_CATVERLAY

    // ImGui::ShowDemoWindow();

    const auto frameEnd{std::chrono::steady_clock::now()};

    // Rendering
    // ImGui::Render();
    // const ImVec4 clearColor{MainWindow::getClearColor(app)};
    // const float clear_color_with_alpha[4] = {
    //     clearColor.x * clearColor.w, clearColor.y * clearColor.w,
    //     clearColor.z * clearColor.w, clearColor.w};

    // Present
    // HRESULT hr = g_pSwapChain->Present(1, 0); // Present with vsync
    // HRESULT hr = g_pSwapChain->Present(0, 0); // Present without vsync

    // todo move it to seperate function
    //  fps limiter
    // if (!app.config.misc.vsync)
    //   fpsLimitter(frameStart, app.config.misc.fps);
  }

  // Cleanup
  // SettingsWindow::Shutdown();
  // Sound::ShutdownAudio();
  MainWindow::shutdown();
  ImGui::DestroyContext();

  // TODO make platform specific MainWindow::cleanup()
  // ::DestroyWindow(s_hwnd);
  // ::UnregisterClassW(wc.lpszClassName, wc.hInstance);

  // Tray::remove();

  // applying config before quit
  // Config::Apply(app.config);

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

// float getDeltaTime(const LARGE_INTEGER &freq, LARGE_INTEGER
// &outLastDeltaTime) {
//   LARGE_INTEGER now;
//   QueryPerformanceCounter(&now);
//   float dt = static_cast<float>(now.QuadPart - outLastDeltaTime.QuadPart) /
//              freq.QuadPart;
//   outLastDeltaTime = now;
//
//   return dt;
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

// void initDebugConsole() {
//   if (GetConsoleWindow() == nullptr && !AllocConsole())
//     return;
//
//   FILE *stream{};
//
//   if (freopen_s(&stream, "CONIN$", "r", stdin) != 0)
//     return;
//
//   if (freopen_s(&stream, "CONOUT$", "w", stdout) != 0)
//     return;
//
//   if (freopen_s(&stream, "CONOUT$", "w", stderr) != 0)
//     return;
//
//   std::printf("Debugging Window:\n");
//   std::fflush(stdout);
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

// Forward declare message handler from imgui_impl_win32.cpp
// extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd,
//                                                              UINT msg,
//                                                              WPARAM wParam,
//                                                              LPARAM lParam);

// LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
//   if (msg == WM_NCCREATE) {
//     const auto *createInfo{reinterpret_cast<const CREATESTRUCTW *>(lParam)};
//     SetWindowLongPtrW(hWnd, GWLP_USERDATA,
//                       reinterpret_cast<LONG_PTR>(createInfo->lpCreateParams));
//   }
//   auto *app{
//       reinterpret_cast<AppState *>(GetWindowLongPtrW(hWnd, GWLP_USERDATA))};
//
//   if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam))
//     return true;
//
//   switch (msg) {
//   case WM_INPUT: {
//     if (app)
//       WM_RawMouseInputHandle(lParam, app->mouse);
//     break;
//   }
//     return 0;
//   case WM_SIZE:
//     if (wParam == SIZE_MINIMIZED)
//       return 0;
//     g_ResizeWidth = (UINT)LOWORD(lParam); // Queue resize
//     g_ResizeHeight = (UINT)HIWORD(lParam);
//     return 0;
//   case WM_SYSCOMMAND:
//     if ((wParam & 0xfff0) == SC_KEYMENU) // Disable ALT application menu
//       return 0;
//     break;
//   // handle tray icon
//   case Consts::WM_TRAYICON:
//     if (app)
//       Tray::On_TrayWM_NOTIFYICON(wParam, lParam, hWnd, *app);
//     return 0;
//   // handle menu
//   case WM_COMMAND:
//     if (app)
//       Tray::On_WM_COMMAND(wParam, lParam, hWnd, *app);
//     return 0;
//   case WM_NCHITTEST:
//     if (app && app->dragMode) {
//       LRESULT position = DefWindowProc(hWnd, msg, wParam, lParam);
//       return position == HTCLIENT ? HTCAPTION : position;
//     }
//     return 0;
//   case WM_EXITSIZEMOVE: {
//     // RECT rect;
//     // GetWindowRect(hWnd, &rect);
//     // app.config.overlay.x = rect.left;
//     // app.config.overlay.y = rect.top;
//     if (app)
//       Config::Apply(app->config);
//     return 0;
//   }
//   case WM_DISPLAYCHANGE:
//     g_vSyncRefreshRate = getDXRefreshRate();
//     return 0;
//   case WM_DESTROY:
//     if (app->config.misc.saveOnClose) {
//       Config::Apply(app->config);
//     }
//     Tray::remove();
//     ::PostQuitMessage(0);
//     return 0;
//   }
//   return ::DefWindowProcW(hWnd, msg, wParam, lParam);
// }
//
