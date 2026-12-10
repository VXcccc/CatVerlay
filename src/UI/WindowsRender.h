#pragma once

#include "Layouts.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include <dcomp.h>
#include <libloaderapi.h>
#include <minwindef.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <strsafe.h>
#include <windef.h>
#include <windows.h>
#include <winnt.h>
#include <winuser.h>

// to do add backends abstraction for cross platform use
#include "imgui.h"
namespace WindowsRender {
struct BackendData {
  ID3D11Device *pd3dDevice = nullptr;
  ID3D11DeviceContext *pd3dDeviceContext = nullptr;
  IDXGISwapChain1 *pSwapChain = nullptr;
  bool SwapChainOccluded = false;
  UINT ResizeWidth = 0, ResizeHeight = 0;
  ID3D11RenderTargetView *mainRenderTargetView = nullptr;
  HWND hwnd = nullptr;
  IDCompositionDevice *dcompDevice = nullptr;
  IDCompositionTarget *dcompTarget = nullptr;
  IDCompositionVisual *dcompVisual = nullptr;

  float main_scale{};
  HANDLE fpsTimer = nullptr;
  double vSyncRefreshRate{60.0};
};

// Forward declarations of backend helper functions
bool CreateDeviceD3D(HWND hWnd, const Layouts::Layout &layout);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// forward delcaration of helper functions
POINT getOverlayPosition(int windowWidth, int windowHeight,
                         const Config::Settings &config);
bool RegisterRawMouseInput(HWND hwnd);
float getDeltaTime(const LARGE_INTEGER &freq, LARGE_INTEGER &outLastDeltaTime);
void fpsLimitter(
    const std::chrono::time_point<std::chrono::steady_clock> &frameStart,
    const double &fps);
double getDXRefreshRate();
void handleObsMode(AppState &app);
void initDebugConsole();

} // namespace Render

namespace MainWindow {
ID3D11Device *get_pd3dDevice(Render::BackendData &bd);
void Show(Render::BackendData &bd);
void Hide(Render::BackendData &bd);
bool IsVisible(Render::BackendData &bd);
void ApplyOverlayPosition(const AppState &app, Render::BackendData &bd);
void ApplyOverlaySize(const AppState &app, Render::BackendData &bd);
HWND getHWND(Render::BackendData &bd);
float getG_MainScale(Render::BackendData &bd);
ImVec4 getClearColor(const AppState &app);

void SetDragMode(HWND hWnd, bool enabled);

void toggleAutoHide(AppState &app);

// fix obs mode

void SetObsMode(HWND hWnd, bool enabled, const AppState &app) ;

bool overlayChanged(Config::Overlay &outPrevOv, const AppState &app);

void toggleOverlay(AppState &app);

} // namespace MainWindow
