#include "SettingsWindow.h"
#include "AnalogKeyboard.h"
#include "AppState.h"
#include "Config.h"
#include "Constants.h"
#include "Fonts.h"
#include "Helpers.h"
#include "Hotkeys.h"
#include "Images.h"
#include "JsonParser.h"
#include "Layouts.h"
#include "MainWindow.h"
#include "Mouse.h"
#include "Paths.h"
#include "Resource/PreInstalledFonts.h"
#include "Resource/ResourceConstants.h"
#include "Sound.h"
#include "Themes.h"
#include "Tray.h"
#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"
#include "imgui_internal.h"
#include "imsearch.h"
#include "misc/cpp/imgui_stdlib.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <dwmapi.h>
#include <dxgi.h>
#include <functional>
#include <nlohmann/json.hpp>
#include <string>
#include <type_traits>
#include <vector>
#include <winuser.h>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd,
                                                             UINT msg,
                                                             WPARAM wParam,
                                                             LPARAM lParam);

namespace SettingsWindow {

// Forward declarations
static HWND s_hwnd = nullptr;
static ID3D11Device *s_device = nullptr;
static ID3D11DeviceContext *s_deviceContext = nullptr;
static IDXGISwapChain *s_swapChain = nullptr;
static ID3D11RenderTargetView *s_rtv = nullptr;
static ImGuiContext *s_imguiContext = nullptr;
static UINT s_resizeWidth = 0, s_resizeHeight = 0;

static void CreateRenderTarget() {
  ID3D11Texture2D *backBuffer = nullptr;
  s_swapChain->GetBuffer(0, IID_PPV_ARGS(&backBuffer));
  s_device->CreateRenderTargetView(backBuffer, nullptr, &s_rtv);
  backBuffer->Release();
}

static void CleanupRenderTarget() {
  if (s_rtv) {
    s_rtv->Release();
    s_rtv = nullptr;
  }
}

static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam,
                                LPARAM lParam) {
  ImGuiContext *prev = ImGui::GetCurrentContext();
  ImGui::SetCurrentContext(s_imguiContext);

  LRESULT result = 0;
  bool handled = false;

  if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) {
    handled = true;
    result = true;
  }

  if (!handled) {
    switch (msg) {
    case WM_SETTINGCHANGE:
      if (lParam && (wcsstr((LPCWSTR)lParam, L"ImmersiveColorSet") ||
                     wcsstr((LPCWSTR)lParam, L"WindowsThemeElement"))) {
        Helper::applyDarkMode(hWnd);
      }
      break;
    case WM_SIZE:
      if (wParam != SIZE_MINIMIZED) {
        s_resizeWidth = LOWORD(lParam);
        s_resizeHeight = HIWORD(lParam);
      }
      handled = true;
      break;
    case WM_CLOSE:
      Hide();
      handled = true;
      break;
    case WM_DESTROY:
      handled = true;
      break;
    case WM_GETMINMAXINFO:
      MINMAXINFO *mmi = reinterpret_cast<MINMAXINFO *>(lParam);
      mmi->ptMinTrackSize.x = 600;
      mmi->ptMinTrackSize.y = 300;
      handled = true;
      break;
    }
  }

  ImGui::SetCurrentContext(prev);

  if (handled)
    return result;
  return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}

HWND GetHWND() { return s_hwnd; }

bool Create(HINSTANCE hInstance, ID3D11Device *device,
            ID3D11DeviceContext *deviceContext, AppState &app) {
  s_device = device;
  s_deviceContext = deviceContext;

  WNDCLASSEXW wc{};
  wc.cbSize = sizeof(wc);
  wc.style = CS_CLASSDC;
  wc.lpfnWndProc = WndProc;
  wc.hInstance = hInstance;
  wc.lpszClassName = L"CatVerlaySettingsClass";
  wc.hIcon = static_cast<HICON>(LoadImage(hInstance, MAKEINTRESOURCE(IDI_ICON1),
                                          IMAGE_ICON, 0, 0,
                                          LR_DEFAULTSIZE | LR_SHARED));
  ::RegisterClassExW(&wc);

  s_hwnd = ::CreateWindowExW(0, wc.lpszClassName, L"CatVerlay Settings",
                             WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                             900, 600, nullptr, nullptr, hInstance, nullptr);

  Helper::applyDarkMode(s_hwnd);
  RECT rc;

  GetWindowRect(s_hwnd, &rc);

  // centering the settings window
  int xWindowPos{(GetSystemMetrics(SM_CXSCREEN) - rc.right) / 2};
  int yWindowPos{(GetSystemMetrics(SM_CYSCREEN) - rc.bottom) / 2};

  SetWindowPos(s_hwnd, 0, xWindowPos, yWindowPos, 0, 0,
               SWP_NOZORDER | SWP_NOSIZE);

  if (!s_hwnd)
    return false;

  DXGI_SWAP_CHAIN_DESC sd{};
  sd.BufferCount = 2;
  sd.BufferDesc.Width = 0;
  sd.BufferDesc.Height = 0;
  sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
  sd.BufferDesc.RefreshRate.Numerator = 60;
  sd.BufferDesc.RefreshRate.Denominator = 1;
  sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
  sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.OutputWindow = s_hwnd;
  sd.SampleDesc.Count = 1;
  sd.SampleDesc.Quality = 0;
  sd.Windowed = TRUE;
  sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

  IDXGIDevice *dxgiDevice = nullptr;
  s_device->QueryInterface(IID_PPV_ARGS(&dxgiDevice));
  IDXGIAdapter *dxgiAdapter = nullptr;
  dxgiDevice->GetAdapter(&dxgiAdapter);
  IDXGIFactory *dxgiFactory = nullptr;
  dxgiAdapter->GetParent(IID_PPV_ARGS(&dxgiFactory));

  HRESULT hr = dxgiFactory->CreateSwapChain(s_device, &sd, &s_swapChain);

  dxgiFactory->Release();
  dxgiAdapter->Release();
  dxgiDevice->Release();

  if (FAILED(hr))
    return false;

  CreateRenderTarget();

  s_imguiContext = ImGui::CreateContext();
  ImSearch::CreateContext();
  ImGuiContext *prev = ImGui::GetCurrentContext();
  ImGui::SetCurrentContext(s_imguiContext);

  ImGuiIO &io = ImGui::GetIO();

  Fonts::settingsFont =
      io.Fonts->AddFontFromMemoryTTF(_jetBrainsMonoBold, _jetBrainsMonoBoldSize,
                                     Fonts::settingsFontSizePixels);
  io.FontDefault = Fonts::settingsFont;

  io.IniFilename = nullptr; // .ini for settings
  Themes::LoadUiSettings(app.uiTheme);
  Themes::ApplyTheme(app.uiTheme);
  ImGui_ImplWin32_Init(s_hwnd);
  ImGui_ImplDX11_Init(s_device, s_deviceContext);

  ImGui::SetCurrentContext(prev);

  ::ShowWindow(s_hwnd, SW_HIDE);
  return true;
}

// focuses on the window when oppening it
void ForceForeground(HWND hwnd) {
  HWND foreground{GetForegroundWindow()};
  DWORD foregroundThreadId{GetWindowThreadProcessId(foreground, nullptr)};
  DWORD currentThreadId{GetCurrentThreadId()};

  if (foregroundThreadId != currentThreadId) {
    AttachThreadInput(foregroundThreadId, currentThreadId, TRUE);
    SetForegroundWindow(hwnd);
    AttachThreadInput(foregroundThreadId, currentThreadId, FALSE);
  } else {
    SetForegroundWindow(hwnd);
  }
}

void Show() {
  if (IsIconic(s_hwnd)) {
    ::ShowWindow(s_hwnd, SW_RESTORE);
  } else {
    ::ShowWindow(s_hwnd, SW_SHOW);
  }
  ::SetWindowPos(s_hwnd, HWND_TOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);

  ForceForeground(s_hwnd);
  // ::SetForegroundWindow(s_hwnd);
  // ::SetFocus(s_hwnd);

  ::SetWindowPos(s_hwnd, HWND_NOTOPMOST, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
}

void Hide() { ::ShowWindow(s_hwnd, SW_HIDE); }

bool IsVisible() { return s_hwnd && ::IsWindowVisible(s_hwnd); }

void toggleWindow() {
  if (!SettingsWindow::IsVisible()) {
    SettingsWindow::Show();
  } else {
    SettingsWindow::Hide();
  }
}

// Tabs handling
enum class SettingsTab { Visuals, Layouts, Misc, MaxSettingsTabs };

struct Tab {
  const char *label;
  SettingsTab type;
};

std::array<Tab, static_cast<std::size_t>(SettingsTab::MaxSettingsTabs)> tabs{{
    {"Visuals", SettingsTab::Visuals},
    {"Layouts", SettingsTab::Layouts},
    {"Misc", SettingsTab::Misc},
}};

static_assert(tabs.size() ==
                  static_cast<std::size_t>(SettingsTab::MaxSettingsTabs),
              "tabs array is out of sync with SettingsTab enum");

// Helper functions

struct SettingsEditState {
  Config::Settings previous;

  Config::Theme theme;

  std::string selectedLayout;

  Config::SoundPackSelection soundPack;
  int volumePercent{};

  Binds::BindsVector binds{};

  Config::Overlay overlay{};

  Fonts::Font font{};

  int letterCaseMode{}; // converting to enum in new settings

  Config::Misc misc{};

  std::string configName{};

  Images::Pack imagePack{};

  // not writing this to the config
  std::size_t currentLayout{};
  std::size_t currentConfig{};
  std::size_t currentSound{};
  std::size_t currentFont{};
  std::size_t currentMouseStyle{};
  std::size_t currentImagePack{};
  std::size_t currentTrailStyle{};
  std::size_t currentUITheme{};

  std::string configNameInput{};

  Helper::TempText configNameError;
  Helper::TempText layoutDeleteError{};
  Helper::TempText fontError{};
  Helper::TempText loadConfigError{};
  Helper::TempText exportTextSucsess{};
  Helper::TempText exportTextError{};

  bool showLayoutEditor{};

  std::vector<Config::Settings> undoSettings{};
  std::vector<Config::Settings> redoSettings{};

  Binds::RecordingState recordingState{};
};

void syncCurrentIndices(SettingsEditState &state, const AppState &app);

void restoreFromConfig(SettingsEditState &state,
                       const Config::Settings &prevSettings, AppState &app) {
  app.config = prevSettings;
  state.theme = prevSettings.theme;

  state.soundPack = prevSettings.soundPack;
  state.volumePercent =
      static_cast<int>(std::round(prevSettings.soundPack.volume * 100.0f));

  state.binds = prevSettings.binds;

  state.overlay = prevSettings.overlay;
  state.misc = prevSettings.misc;
  state.configName = prevSettings.configName;

  // font
  state.font = prevSettings.font;
  if (!Fonts::canLoad(state.font.name)) {
    state.loadConfigError.text += "Missing font: " + state.font.name + '\n';
    state.font.name = Fonts::defaultFontName;
  }
  app.config.font = state.font;
  state.letterCaseMode = static_cast<int>(prevSettings.font.letterCase.mode);

  // layout
  state.selectedLayout = prevSettings.selectedLayout;
  if (!Layouts::loadLayout(state.selectedLayout, app)) {
    state.loadConfigError.text +=
        "Missing layout: " + state.selectedLayout + '\n';
    state.selectedLayout = Layouts::defaultLayoutName;
  }

  if (!Sound::loadSoundPack(prevSettings.soundPack.name, app.soundPack)) {
    state.loadConfigError.text +=
        "Missing soundPack: " + prevSettings.soundPack.name + '\n';
  }
  Sound::setMasterVolume(prevSettings.soundPack.volume);

  // image pack
  if (!Images::Load(prevSettings.imagePack.name, app.imagePack)) {
    app.imagePack = prevSettings.imagePack;
    state.loadConfigError.text +=
        "Missing image pack: " + prevSettings.imagePack.name + '\n';
  }
  state.imagePack = app.imagePack;
  app.config.imagePack = app.imagePack;
}

Config::Settings buildSettings(const SettingsEditState &state) {
  return {Consts::CATVERLAY_VERSION,
          state.theme,
          state.selectedLayout,
          Config::SoundPackSelection{
              state.soundPack.name, state.soundPack.enable,
              state.soundPack.layoutKeysOnlySound,
              static_cast<float>(state.volumePercent) / 100.0f},
          state.binds,
          state.overlay,
          state.font,
          state.misc,
          state.configName,
          state.imagePack};
}

void pushUndo(SettingsEditState &state, const Config::Settings &snapshot) {
  if (state.undoSettings.size() >= Consts::MAX_UNDO_STEPS) {
    state.undoSettings.erase(state.undoSettings.begin());
  }
  state.undoSettings.push_back(snapshot);
  state.redoSettings.clear();
}

void clearUndo(SettingsEditState &state) {
  state.undoSettings.clear();
  state.redoSettings.clear();
}

void undo(SettingsEditState &state, AppState &app) {
  if (state.undoSettings.empty())
    return;

  state.redoSettings.push_back(buildSettings(state));

  Config::Settings prevSettings{state.undoSettings.back()};
  state.undoSettings.pop_back();

  restoreFromConfig(state, prevSettings, app);
  syncCurrentIndices(state, app);

  // added this cuz for some reason its loses focus after pressing ctrl z
  ForceForeground(s_hwnd);
}

void redo(SettingsEditState &state, AppState &app) {
  if (state.redoSettings.empty())
    return;

  state.undoSettings.push_back(buildSettings(state));

  Config::Settings nextSettings{state.redoSettings.back()};
  state.redoSettings.pop_back();

  restoreFromConfig(state, nextSettings, app);
  syncCurrentIndices(state, app);
  ForceForeground(s_hwnd);
}

void handleUndoRedoInput(SettingsEditState &state,
                         Config::Settings &lastCommitted,
                         SettingsTab currentTab, AppState &app) {
  if (!ImGui::GetIO().WantTextInput && currentTab != SettingsTab::Layouts) {
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z)) {
      redo(state, app);
      lastCommitted = buildSettings(state);
    } else if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_Z)) {
      undo(state, app);
      lastCommitted = buildSettings(state);
    }
  }
}

void validateCurrentIndex(std::size_t &index, std::size_t size) {
  if (index >= size) {
    index = size == 0 ? 0 : size - 1;
  }
}

std::size_t findIndexByName(const std::vector<std::string> &vec,
                            std::string_view name) {

  const auto it{std::find(vec.begin(), vec.end(), name)};
  if (it == vec.end()) {
    return 0;
  }
  return static_cast<std::size_t>(std::distance(vec.begin(), it));
}

void syncCurrentIndices(SettingsEditState &state, const AppState &app) {
  state.currentConfig = findIndexByName(Config::configs, app.config.configName);
  state.currentLayout =
      findIndexByName(Layouts::layouts, app.config.selectedLayout);
  state.currentSound =
      findIndexByName(Sound::sounds, app.config.soundPack.name);
  state.currentFont = findIndexByName(Fonts::fonts, app.config.font.name);
  state.currentImagePack =
      findIndexByName(Images::packs, app.config.imagePack.name);
  state.currentMouseStyle =
      findIndexByName(Helper::extractNames(Mouse::mouseStyles),
                      app.config.theme.mouse.style.name);
  state.currentTrailStyle =
      findIndexByName(Helper::extractNames(Mouse::trailStyles),
                      app.config.theme.mouse.trail.style.name);
  state.currentUITheme = static_cast<std::size_t>(app.uiTheme);
}

// Helper draw functions
template <typename T>
concept ComboItem =
    std::is_same_v<T, std::string> || std::is_convertible_v<T, const char *>;

// template <typename Container>
//   requires ComboItem<typename Container::value_type>
// void drawGenericCombo(
//     const char *label, const Container &items, const char *emptyLabel,
//     std::size_t &outCurrentItem,
//     std::function<void(std::size_t, const std::string &)> onSelect, bool
//     searchBar = false) {
//   validateCurrentIndex(outCurrentItem, std::size(items));
//
//   const char *preview{items.empty() ? emptyLabel
//                                     : items[outCurrentItem].c_str()};
//
//   if (ImGui::BeginCombo(label, preview)) {
//     for (std::size_t i{0}; i < items.size(); ++i) {
//       bool isSelected{outCurrentItem == i};
//       if (ImGui::Selectable(items[i].c_str(), isSelected)) {
//         onSelect(i, items[i]);
//       }
//       if (isSelected) {
//         ImGui::SetItemDefaultFocus();
//       }
//     }
//     ImGui::EndCombo();
//   }
// }
template <typename Container>
  requires ComboItem<typename Container::value_type>
void drawGenericCombo(
    const char *label, const Container &items, const char *emptyLabel,
    std::size_t &outCurrentItem,
    std::function<void(std::size_t, const std::string &)> onSelect,
    bool searchBar = false) {
  validateCurrentIndex(outCurrentItem, std::size(items));

  const char *preview{items.empty() ? emptyLabel
                                    : items[outCurrentItem].c_str()};

  if (ImGui::BeginCombo(label, preview)) {
    if (ImSearch::BeginSearch()) {
      ImSearch::PushStyleColor(ImSearchCol_TextHighlighted,
                               ImGui::GetStyleColorVec4(ImGuiCol_Text));

      if (searchBar)
        ImSearch::SearchBar();

      for (std::size_t i{0}; i < items.size(); ++i) {
        const auto item = items[i];
        ImSearch::SearchableItem(item.c_str(), [&, i](const auto &name) {
          bool isSelected{outCurrentItem == i};
          if (ImGui::Selectable(name, isSelected)) {
            onSelect(i, name);
          }
          if (isSelected) {
            ImGui::SetItemDefaultFocus();
          }
        });
      }
      ImSearch::EndSearch();
      ImSearch::PopStyleColor();
    }
    ImGui::EndCombo();
  }
}

void drawLayoutCombo(SettingsEditState &state, AppState &app) {
  drawGenericCombo(
      "Layout", Layouts::layouts, "No layouts", state.currentLayout,
      [&state, &app](std::size_t i, const std::string &name) {
        if (Layouts::loadLayout(name, app)) {
          state.currentLayout = i;
          state.selectedLayout = name;
        }
      },
      true);
}

void drawImagePackCombo(SettingsEditState &state, AppState &app) {
  drawGenericCombo("Image Pack", Images::packs, "No image packs",
                   state.currentImagePack,
                   [&state, &app](std::size_t i, const std::string &name) {
                     if (Images::Load(name, app.imagePack)) {
                       state.currentImagePack = i;
                       state.imagePack = app.imagePack;
                     }
                   });
}

void drawFontCombo(SettingsEditState &state, AppState &app) {
  drawGenericCombo(
      "Font", Fonts::fonts, "No fonts", state.currentFont,
      [&state, &app](std::size_t i, const std::string &name) {
        if (Fonts::canLoad(name)) {
          state.currentFont = i;
          state.font.name = name;
          state.fontError.text.clear();
        } else {
          state.fontError.text =
              "Can't load font \"" + name + "\" (unsupported file)";
        }
      },
      true);

  if (!state.fontError.text.empty())
    Helper::drawErrorInSettings(state.fontError);
}

void drawConfigCombo(SettingsEditState &state) {
  drawGenericCombo(
      "Config", Config::configs, "No configs", state.currentConfig,
      [&state](std::size_t i, const std::string &name) {
        state.currentConfig = i;
        state.configName = name;
      },
      true);
}

void drawSoundCombo(SettingsEditState &state, AppState &app) {
  drawGenericCombo(
      "Sound", Sound::sounds, "No sounds", state.currentSound,
      [&state, &app](std::size_t i, const std::string &name) {
        if (Sound::loadSoundPack(name, app.soundPack)) {
          state.currentSound = i;
          state.soundPack.name = name;
        }
      },
      true);
}

void drawMouseStyleCommbo(SettingsEditState &state,
                          const std::vector<std::string> &mouseStyleNames) {
  drawGenericCombo("Mouse style", mouseStyleNames, "No mouse styles",
                   state.currentMouseStyle,
                   [&state](std::size_t i, const std::string &name) {
                     state.currentMouseStyle = i;
                     state.theme.mouse.style.type = static_cast<Mouse::Type>(i);
                     state.theme.mouse.style.name = name;
                   });
}
void drawTrailStyleCombo(SettingsEditState &state,
                         const std::vector<std::string> &trailStyleNames) {
  drawGenericCombo("Trail style", trailStyleNames, "No trail styles",
                   state.currentTrailStyle,
                   [&state](std::size_t i, const std::string &name) {
                     state.currentTrailStyle = i;
                     state.theme.mouse.trail.style.type =
                         static_cast<Mouse::TrailType>(i);
                     state.theme.mouse.trail.style.name = name;
                   });
}

void drawThemeCombo(SettingsEditState &state, AppState &app) {
  drawGenericCombo("UI Theme", Themes::styles, "No Themes",
                   state.currentUITheme,
                   [&state, &app](std::size_t i, const std::string &name) {
                     state.currentUITheme = i;
                     app.uiTheme = static_cast<int>(i);
                     Themes::SaveUiSettings(app.uiTheme);
                     Themes::ApplyTheme(app.uiTheme);
                   });
}

// Draw sections functions
void drawKeyboardColors(SettingsEditState &state) {
  Helper::ColorEdit("Idle fill color", state.theme.idleFill);
  ImGui::SameLine();
  Helper::ColorEdit("Active fill color", state.theme.activeFill);

  Helper::ColorEdit("Idle text color", state.theme.idleText);
  ImGui::SameLine();
  Helper::ColorEdit("Active text color", state.theme.activeText);
}

void drawKeyboardSection(SettingsEditState &state) {
  ImGui::SeparatorText("Keyboard");

  drawKeyboardColors(state);

  Helper::SliderFloat("Rounding", state.theme.keyRounding, 0.0f, 20.0f, 0.0f,
                      1000.0f);

  ImGui::Checkbox("Animations", &state.theme.animation);
  if (state.theme.animation) {
    Helper::RadioEnum("Scale", &state.theme.animType, Config::AnimType::Scale);
    ImGui::SameLine();
    Helper::RadioEnum("Lift", &state.theme.animType, Config::AnimType::Lift);
    if (state.theme.animType == Config::AnimType::Lift) {
      ImGui::SameLine();
      Helper::HelpMarker(
          "Lift mode scale < 1.0 = lift up, scale > 1.0 = lift down");
    }

    ImGui::Checkbox("Animate colors", &state.theme.animateColors);

    switch (state.theme.animType) {
    case Config::AnimType::Scale:
      Helper::SliderFloat("Press scale", state.theme.pressScale, 0.0f, 3.0f,
                          "%.2f");
      break;
    case Config::AnimType::Lift:
      Helper::SliderFloat("Press scale", state.theme.pressScale, -2.0f, 4.0f,
                          "%.2f");
      break;
    default:
      break;
    }

    Helper::SliderInt("Animation speed", state.theme.animationSpeed, 0, 1000);
  }

  ImGui::Checkbox("Enable Outline", &state.theme.keyOutline.enable);
  if (state.theme.keyOutline.enable) {
    Helper::ColorEdit("Idle outline color", state.theme.keyOutline.idleColor);
    ImGui::SameLine();
    Helper::ColorEdit("Active outline color",
                      state.theme.keyOutline.activeColor);

    // you can change clamp value if you want more thickness lol
    Helper::SliderFloat("Thickness", state.theme.keyOutline.thickness, 0.0f,
                        20.0f);
  }
}

void drawMouseSection(SettingsEditState &state) {
  auto &mouse{state.theme.mouse};
  auto &trail{mouse.trail};
  bool circleType{Mouse::isTypeCircle(mouse.style.type)};
  bool rectType{Mouse::isTypeRect(mouse.style.type)};

  ImGui::SeparatorText("Mouse");

  ImGui::Checkbox("Enable mouse input display", &state.theme.mouse.enabled);

  if (state.theme.mouse.enabled) {
    drawMouseStyleCommbo(state, Helper::extractNames(Mouse::mouseStyles));

    Helper::ColorEdit("Outer color", mouse.outer);
    ImGui::SameLine();
    Helper::ColorEdit("Inner color", mouse.inner);
    ImGui::SameLine();
    Helper::ColorEdit("Fill color", mouse.fill);

    ImGui::Checkbox("Invert indicator color", &state.theme.mouse.lerpColor);

    ImGui::Checkbox("Highlight m1", &mouse.highlightM1);
    if (mouse.highlightM1) {
      ImGui::SameLine();
      Helper::ColorEdit("Highlight color", mouse.highlightColor);

      Helper::SliderFloat("Highlight scale", mouse.higlightScale, 0.0f, 3.0f,
                          0.0f, 10.0f);
    }

    Helper::SliderFloat("Indicator radius", state.theme.mouse.smallRadius, 0.0f,
                        100.0f, "%.2f");

    Helper::SliderFloat("Outer thickness", state.theme.mouse.outerThickness,
                        0.0f, 100.0f, "%.2f");

    Helper::SliderFloat("Sensitivity", state.theme.mouse.sensitivity, 0.0f,
                        10.0f, "%.2f");
    if (circleType)
      Helper::SliderFloat("Decay rate", state.theme.mouse.decayRate, 0.0f,
                          100.0f, "%.2f");

    if (rectType) {
      Helper::SliderFloat("Fade time", state.theme.mouse.fadeTime, 0.0f, 3.0f);
      Helper::SliderFloat("Outline rounding", state.theme.mouse.rounding, 0.0f,
                          20.0f, 0.0f, 1000.0f);
    }

    ImGui::Checkbox("Trail", &state.theme.mouse.trail.enable);
    if (state.theme.mouse.trail.enable) {
      ImGui::SameLine();
      Helper::ColorEdit("Trail color", trail.color);

      drawTrailStyleCombo(state, Helper::extractNames(Mouse::trailStyles));

      if (mouse.style.type == Mouse::Type::CatVerlay) {
        Helper::SliderFloat("Trail fade time", state.theme.mouse.fadeTime, 0.0f,
                            3.0f);
      }

      if (mouse.trail.style.type == Mouse::TrailType::Circle) {
        Helper::SliderFloat("Trail duration", state.theme.mouse.trail.duration,
                            0.0f, 3.0f);
      }

      Helper::SliderFloat("Min width", mouse.trail.minWidth, 0.0f, 10.0f,
                          "%.2f");
      Helper::SliderFloat("Max width", mouse.trail.maxWidth, 0.0f, 30.0f,
                          "%.2f");

      if (mouse.trail.style.type == Mouse::TrailType::Catmull) {
        Helper::SliderFloat("Max length", mouse.trail.maxLength, 0.0f, 1000.0f,
                            "%.2f");
        Helper::SliderInt("Subdivisions", mouse.trail.subdivisions, 1.0f, 30.0f,
                          1, 100);
      }
    }
  }
}

void drawImageSection(SettingsEditState &state, AppState &app) {
  ImGui::SeparatorText("Image");

  drawImagePackCombo(state, app);

  if (ImGui::Button("Open images folder")) {
    Paths::openImagesDirectory();
  }

  ImGui::SameLine();

  if (ImGui::Button("Refresh image packs")) {
    Images::refreshImagePacks();
  }

  ImGui::Checkbox("Mouse display", &state.theme.mouse.imagesDisplay);
  auto &mouse{state.theme.mouse};
  if (state.theme.mouse.imagesDisplay) {
    ImGui::SameLine();
    Helper::ColorEdit("Scroll text color", state.theme.mouse.scrollCounter);

    Helper::SliderInt("Mouse opacity", mouse.imageOpacity, 0, 255);
    Helper::SliderFloat("Mouse scale", mouse.imageScale, 0.0f, 3.0f, 0.0f,
                        10.0f);

    ImGui::DragFloat("Offset X", &state.theme.mouse.imageOffsetX);
    ImGui::DragFloat("Offset Y", &state.theme.mouse.imageOffsetY);
  }

  static int prevIdleAlpha{};
  static int prevActiveAlpha{};
  if (ImGui::Checkbox("Keys display", &state.theme.keysImagesDisplay)) {
    if (state.theme.keysImagesDisplay) {
      prevIdleAlpha = state.theme.idleFill[3];
      prevActiveAlpha = state.theme.activeFill[3];

      state.theme.idleFill[3] = 0;
      state.theme.activeFill[3] = 0;
    } else {
      state.theme.idleFill[3] = prevIdleAlpha;
      state.theme.activeFill[3] = prevActiveAlpha;
    }
  }
  if (state.theme.keysImagesDisplay) {
    Images::drawSizeOfImages(state.imagePack, app.layout);
  }

  if (state.theme.keysImagesDisplay) {
    Helper::SliderInt("Keys opacity", state.theme.keysImageOpacity, 0, 255);
  }
}

void drawFontSection(SettingsEditState &state, AppState &app) {
  ImGui::SeparatorText("Font");

  drawFontCombo(state, app);

  Helper::SliderFloat("Font size", state.font.sizePixels, 1.0f, 100.0f, 1.0f,
                      300.0f);

  if (ImGui::Button("Open fonts folder")) {
    Paths::openFontsDirectory();
  }

  ImGui::SameLine();

  if (ImGui::Button("Refresh fonts")) {
    Fonts::refreshFonts();
    validateCurrentIndex(state.currentFont, std::size(Fonts::fonts));
  }

  ImGui::Text("Capitalization of keys: ");

  ImGui::RadioButton("Show all buttons defaulted", &state.letterCaseMode,
                     static_cast<int>(Fonts::LetterCaseMode::DefaultMode));
  ImGui::RadioButton("Show all buttons capitalized", &state.letterCaseMode,
                     static_cast<int>(Fonts::LetterCaseMode::AllCapital));
  ImGui::RadioButton("Show all buttons lower-case", &state.letterCaseMode,
                     static_cast<int>(Fonts::LetterCaseMode::AllLower));
  state.font.letterCase.mode =
      static_cast<Fonts::LetterCaseMode>(state.letterCaseMode);

  ImGui::Text("Options: ");
  ImGui::Checkbox("Caps Lock applying for keys",
                  &state.font.letterCase.options.capsLockDisplay);
  ImGui::Checkbox("Follow shift for caps Lock insensitive keys",
                  &state.font.letterCase.options.capsInsensitiveKeys);
  ImGui::Checkbox("Follow shift for caps Lock sensitive keys",
                  &state.font.letterCase.options.capsSensitiveKeys);
}

// Draw. functions
void drawAnalogSection(SettingsEditState &state, AppState &app) {
  auto &analog{state.theme.analog};
  ImGui::SeparatorText("Analog keyboard");
  if (!Analog::isInited()) {
    ImGui::TextUnformatted("Analog keyboard is not initialized");
    analog.enabled = false;
  } else {
    ImGui::Checkbox("Analog animation", &analog.enabled);
    if (analog.enabled) {
      Helper::RadioEnum("Up", &analog.animType, Analog::AnimType::Up);
      ImGui::SameLine();
      Helper::RadioEnum("Down", &analog.animType, Analog::AnimType::Down);

      Helper::ColorEdit("Color", analog.color);
      ImGui::SameLine();
      Helper::ColorEdit("Pressed color", analog.pressedColor);

      ImGui::Checkbox("Enable text hall effect", &analog.enableHallText);
    }
  }
}

void drawVisualsTab(SettingsEditState &state, AppState &app) {
  drawKeyboardSection(state);
  drawMouseSection(state);

  drawImageSection(state, app);

  drawFontSection(state, app);
  drawAnalogSection(state, app);
}

void drawLayoutsTab(SettingsEditState &state,
                    Layouts::LayoutEditState &layoutEditState, AppState &app) {

  drawLayoutCombo(state, app);
  if (ImGui::Button("Open layouts folder")) {
    Paths::openLayoutDirectory();
  }

  ImGui::SameLine();

  if (ImGui::Button("Refresh layouts")) {
    Layouts::refreshLayouts();
    validateCurrentIndex(state.currentLayout, std::size(Layouts::layouts));
  }

  ImGui::SameLine();

  if (ImGui::Button("Delete layout")) {
    ImGui::OpenPopup("Delete layout");
  }

  if (ImGui::BeginPopupModal("Delete layout", nullptr,
                             ImGuiWindowFlags_AlwaysAutoResize)) {
    ImGui::Text("Are you sure you want to delete %s layout",
                state.selectedLayout.c_str());
    if (ImGui::Button("Yes", ImVec2(100, 0))) {
      state.layoutDeleteError.text.clear();

      Layouts::deleteLayout(state.selectedLayout);
      Layouts::refreshLayouts();
      validateCurrentIndex(state.currentLayout, std::size(Layouts::layouts));

      ImGui::CloseCurrentPopup();
    }

    ImGui::SameLine();
    if (ImGui::Button("No", ImVec2(100, 0))) {
      ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
  }

  if (!state.layoutDeleteError.text.empty()) {
    Helper::drawErrorInSettings(state.layoutDeleteError);
  }

  ImGui::SeparatorText("Editor");

  ImGui::Checkbox("Show layout editor", &state.showLayoutEditor);
  if (state.showLayoutEditor) {
    Layouts::drawLayoutEditorTab(layoutEditState, app);
  }
}

void drawSoundsSection(SettingsEditState &state, AppState &app) {
  ImGui::SeparatorText("Sounds");

  ImGui::Checkbox("Enable asmr sounds", &state.soundPack.enable);
  if (state.soundPack.enable) {
    ImGui::Checkbox("Sounds only for keys in layout",
                    &state.soundPack.layoutKeysOnlySound);

    if (Helper::SliderInt("Volume", state.volumePercent, 0, 100)) {
      Sound::setMasterVolume(static_cast<float>(state.volumePercent / 100.0f));
    }

    drawSoundCombo(state, app);

    if (ImGui::Button("Open sounds folder")) {
      Paths::openSoundsDirectory();
    }

    ImGui::SameLine();

    if (ImGui::Button("Refresh sounds")) {
      Sound::refreshSounds();
      validateCurrentIndex(state.currentSound, std::size(Sound::sounds));
    }
  }
}

void drawMiscSection(SettingsEditState &state, AppState &app) {
  ImGui::SeparatorText("Misc");
  app.config.theme = state.theme;
  app.config.misc = state.misc;
  app.config.overlay = state.overlay;

  ImGui::Checkbox("Enable ObsMode", &state.misc.obsMode);
  if (state.misc.obsMode) {
    Helper::ColorEdit("Background Color", state.theme.obsBackground);
  }

  ImGui::Checkbox("Auto save on close", &state.misc.saveOnClose);

  ImGui::Checkbox("Enable V-Sync", &state.misc.vsync);

  if (!state.misc.vsync)
    Helper::SliderInt("FPS", state.misc.fps, 5, 360, 5, 2000);

  drawThemeCombo(state, app);
}

void drawOverlayPropertiesSection(SettingsEditState &state, AppState &app) {
  ImGui::SeparatorText("Overlay Properties");

  ImGui::Checkbox("Auto hide", &state.overlay.autoHide);
  if (state.overlay.autoHide) {
    Helper::SliderFloat("Hide after", state.overlay.hideAtTime, 0.0f, 10.0f,
                        0.0f, 120.0f);
    ImGui::SameLine();
    Helper::HelpMarker("Seconds");
    Helper::SliderInt("Anim speed", state.overlay.hideAnimSpeed, 0, 1000);
  }

  Helper::HelpMarker(
      "Overlay position that you select here saves into config,\n"
      "if you use drag mode, the position wont be saved");

  if (ImGui::DragInt("OverlayX", &state.overlay.x)) {
    app.config.overlay = state.overlay;
    MainWindow::ApplyOverlayPosition(app);
  }

  if (ImGui::DragInt("OverlayY", &state.overlay.y)) {
    app.config.overlay = state.overlay;
    MainWindow::ApplyOverlayPosition(app);
  }

  if (!state.misc.obsMode) {
    if (Helper::SliderFloat("Overlay Scale", state.overlay.scale, 0.0f, 3.0f,
                            0.00f, 10.0f)) {
      app.config.overlay = state.overlay;
      MainWindow::ApplyOverlaySize(app);
    }

  } else {
    state.overlay.scale = 1.0f;
  }
}

void drawBindsSection(SettingsEditState &state, AppState &app) {
  ImGui::SeparatorText("Hotkeys");
  if (ImGui::BeginTable("Binds", state.binds.size(),
                        ImGuiTableFlags_SizingFixedFit)) {
    for (auto &bind : state.binds) {
      const char *bindName{bind.name.c_str()};
      ImGui::PushID(bindName);

      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::TextUnformatted(bindName);

      ImGui::TableNextColumn();

      if (ImGui::Button(bind.keyName.c_str())) {
        state.recordingState.recordingBind = &bind;
        state.recordingState.recordingPrev = bind;
        state.recordingState.wasDown = app.keyboard.down;
      }

      Binds::recordBind(state.binds, app, state.recordingState);

      ImGui::PopID();
    }
    ImGui::EndTable();
  }
}

void drawConfigsSection(SettingsEditState &state, AppState &app) {
  ImGui::SeparatorText("Config");

  drawConfigCombo(state);

  const bool hasConfigs{!Config::configs.empty()};
  if (hasConfigs) {
    if (ImGui::Button("Save config")) {
      ImGui::OpenPopup("Save config");
    }

    if (ImGui::BeginPopupModal("Save config", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
      ImGui::Text("Are you sure you want to save %s config",
                  Config::configs[state.currentConfig].c_str());
      if (ImGui::Button("Yes", ImVec2(100, 0))) {
        Config::Save(Config::configs[state.currentConfig],
                     buildSettings(state));
        ImGui::CloseCurrentPopup();
      }
      ImGui::SameLine();
      if (ImGui::Button("No", ImVec2(100, 0))) {
        ImGui::CloseCurrentPopup();
      }
      ImGui::EndPopup();
    }

    ImGui::SameLine();

    if (ImGui::Button("Load config")) {
      Config::Settings loadedSettings{};
      if (Config::Load(Config::configs[state.currentConfig], loadedSettings)) {
        // if config renamed forcing Save on load
        if (Config::configs[state.currentConfig] != loadedSettings.configName) {
          loadedSettings.configName = Config::configs[state.currentConfig];
          Config::Save(Config::configs[state.currentConfig], loadedSettings);
        }

        restoreFromConfig(state, loadedSettings, app);
        syncCurrentIndices(state, app);

        MainWindow::ApplyOverlayPosition(app);

        state.previous = app.config;
      }
    }

    ImGui::SameLine();

    if (ImGui::Button("Delete config")) {
      ImGui::OpenPopup("Delete config");
    }

    if (ImGui::BeginPopupModal("Delete config", nullptr,
                               ImGuiWindowFlags_AlwaysAutoResize)) {
      ImGui::Text("Are you sure you want to delete %s config",
                  Config::configs[state.currentConfig].c_str());
      if (ImGui::Button("Yes", ImVec2(100, 0))) {
        Config::Delete(Config::configs[state.currentConfig]);
        Config::refreshConfigs();
        validateCurrentIndex(state.currentConfig, std::size(Config::configs));
        ImGui::CloseCurrentPopup();
      }
      ImGui::SameLine();
      if (ImGui::Button("No", ImVec2(100, 0))) {
        ImGui::CloseCurrentPopup();
      }
      ImGui::EndPopup();
    }
  } else {
    ImGui::TextDisabled("No configs found. Create one below.");
  }

  ImGui::InputText("##Config name", &state.configNameInput);
  ImGui::SameLine();
  if (ImGui::Button("Create config")) {
    state.configNameError.text =
        Helper::getFileCreateError(Config::Create(state.configNameInput));
    if (state.configNameError.text.empty()) {
      Config::refreshConfigs();
      syncCurrentIndices(state, app);
    }
  }

  if (!state.configNameError.text.empty()) {
    Helper::drawErrorInSettings(state.configNameError);
  }

  if (!state.loadConfigError.text.empty()) {
    Helper::drawErrorInSettings(state.loadConfigError);
  }

  if (ImGui::Button("Open configs folder")) {
    Paths::openConfigDirectory();
  }

  ImGui::SameLine();

  if (ImGui::Button("Refresh configs")) {
    Config::refreshConfigs();
    validateCurrentIndex(state.currentConfig, std::size(Config::configs));
  }

  std::string_view selectedCfg{Config::configs[state.currentConfig]};
  if (ImGui::Button("Export selected config")) {
    if (Config::exportConfig(selectedCfg)) {
      state.exportTextSucsess.text =
          "Exported to: " + Paths::getExportedCfgPath(selectedCfg).string();
    } else {
      state.exportTextError.text =
          "Failed to export: " + std::string{selectedCfg};
    }
  }

  if (!state.exportTextSucsess.text.empty())
    Config::drawExportText(state.exportTextSucsess, selectedCfg);
  if (!state.exportTextError.text.empty())
    Helper::drawErrorInSettings(state.exportTextError);

  ImGui::Text("Version: v%s", Consts::CATVERLAY_VERSION_STR.c_str());
  ImGui::SameLine();
  if (ImGui::Button("Open releases page")) {
    Helper::openReleasesPage();
  }
}

void drawMiscTab(SettingsEditState &state, AppState &app) {
  drawConfigsSection(state, app);
  drawBindsSection(state, app);
  drawMiscSection(state, app);
  drawOverlayPropertiesSection(state, app);
  drawSoundsSection(state, app);
}

void drawApplyCancel(SettingsEditState &state,
                     const Config::Settings &newSettings, AppState &app) {

  if (ImGui::Button("Apply")) {
    app.config = newSettings;
    app.imagePack = state.imagePack;
    Config::Apply(newSettings);
    state.previous = newSettings;
  }
  ImGui::SameLine();

  if (ImGui::Button("Cancel")) {
    restoreFromConfig(state, state.previous, app);
    syncCurrentIndices(state, app);
  }
}

void drawSettingsTabs(SettingsTab &outCurrentTab) {
  for (size_t i{0}; i < std::size(tabs); ++i) {
    if (ImGui::Button(tabs[i].label,
                      ImVec2(ImGui::GetWindowSize().x / std::size(tabs) - 15.0f,
                             25.0f))) // todo remove magic numbers
      outCurrentTab = tabs[i].type;

    if (i + 1 < std::size(tabs))
      ImGui::SameLine();
  }
}

void RenderFrame(AppState &app) {
  static bool wasVisibleLastFrame = false;
  if (!IsVisible()) {
    wasVisibleLastFrame = false;
    return;
  }

  ImGuiContext *prev = ImGui::GetCurrentContext();
  ImGui::SetCurrentContext(s_imguiContext);

  if (s_resizeWidth != 0 && s_resizeHeight != 0) {
    CleanupRenderTarget();
    s_swapChain->ResizeBuffers(0, s_resizeWidth, s_resizeHeight,
                               DXGI_FORMAT_UNKNOWN, 0);
    s_resizeWidth = s_resizeHeight = 0;
    CreateRenderTarget();
  }
  // Draw functions

  // Main Loop Variables
  bool visibleNow = SettingsWindow::IsVisible();

  static SettingsEditState editState{};
  static Layouts::LayoutEditState layoutEditState{};
  static SettingsTab currentTab = SettingsTab::Visuals;

  static Config::Settings lastCommitted{};

  if (visibleNow && !wasVisibleLastFrame) {
    Layouts::refreshLayouts();
    Config::refreshConfigs();
    Sound::refreshSounds();

    editState.previous = app.config;
    restoreFromConfig(editState, editState.previous, app);
    syncCurrentIndices(editState, app);
    lastCommitted = editState.previous;
  }
  wasVisibleLastFrame = visibleNow;

  ImGui_ImplDX11_NewFrame();
  ImGui_ImplWin32_NewFrame();
  ImGui::NewFrame();

  ImGui::PushFont(Fonts::settingsFont);

  // maybe destroy the win titlebar and use imgui but idk rn
  ImGui::SetNextWindowPos(ImVec2(0, 0));
  ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
  ImGui::Begin(
      "SettingsRoot", nullptr,
      ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
          ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
          ImGuiWindowFlags_NoSavedSettings |
          ImGuiWindowFlags_NoBringToFrontOnFocus); // ImGuiWindowFlags_HorizontalScrollbar

  drawSettingsTabs(currentTab);

  handleUndoRedoInput(editState, lastCommitted, currentTab, app);

  ImGui::PushItemWidth(ImGui::GetWindowWidth() * 0.35);
  switch (currentTab) {
  case SettingsTab::Visuals:
    drawVisualsTab(editState, app);
    break;
  case SettingsTab::Layouts:
    drawLayoutsTab(editState, layoutEditState, app);
    break;
  case SettingsTab::Misc:
    drawMiscTab(editState, app);
    break;
  default:
    break;
  }
  ImGui::PopItemWidth();

  // I used this because when you change the Config settings defined in
  // settingswindow outside of settingswindow(for example from Tray, or from
  // Hotkeys) the setting window just gonna overwrite it
  // later if we add more functions to the tray, hotkeys, that uses
  // Config::Settings variables, im gonna do a separate struct for this, and
  // maybe handler
  if (app.toggleAutoHideRequested) {
    editState.overlay.autoHide = !editState.overlay.autoHide;
    app.toggleAutoHideRequested = false;
  }

  Config::Settings newSettings = buildSettings(editState);
  // Passing new settings but dont saving them
  app.config = newSettings;
  // app.imagePack = editState.imagePack;

  bool settingsChanged{nlohmann::json(newSettings).dump() !=
                       nlohmann::json(lastCommitted).dump()};
  if (settingsChanged && !ImGui::IsAnyItemActive() &&
      currentTab != SettingsTab::Layouts) {
    pushUndo(editState, lastCommitted);
    lastCommitted = newSettings;
  }

  if (currentTab == SettingsTab::Visuals || currentTab == SettingsTab::Misc) {
    drawApplyCancel(editState, newSettings, app);
  }

  ImGui::PopFont();
  ImGui::End();

  if (currentTab == SettingsTab::Layouts && editState.showLayoutEditor)
    Layouts::drawLayoutPropertiesOverlay(layoutEditState, app);

  ImGui::Render();

  const ImVec4 bg = ImGui::GetStyle().Colors[ImGuiCol_WindowBg];
  const float clearColor[4] = {bg.x, bg.y, bg.z, bg.w};
  s_deviceContext->OMSetRenderTargets(1, &s_rtv, nullptr);
  s_deviceContext->ClearRenderTargetView(s_rtv, clearColor);
  ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
  s_swapChain->Present(1, 0);

  ImGui::SetCurrentContext(prev);
}

void Shutdown() {
  if (!s_hwnd)
    return;

  ImGuiContext *prev = ImGui::GetCurrentContext();
  ImGui::SetCurrentContext(s_imguiContext);
  ImGui_ImplDX11_Shutdown();
  ImGui_ImplWin32_Shutdown();
  ImGui::DestroyContext(s_imguiContext);
  ImSearch::DestroyContext();
  ImGui::SetCurrentContext(prev);

  CleanupRenderTarget();
  if (s_swapChain) {
    s_swapChain->Release();
    s_swapChain = nullptr;
  }

  ::DestroyWindow(s_hwnd);
  s_hwnd = nullptr;
}

} // namespace SettingsWindow
