#include "Helpers.h"
// #include "Config.h"
#include "Constants.h"
// #include "Paths.h"
#include "Resource/ResourceConstants.h"
#include "imgui.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <iostream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#ifdef CATVERLAY_WIN
#include <windows.h>
#endif // CATVERLAY_WIN

namespace Helper {

// TODO rewrite this to crossplatform popup

#ifdef CATVERLAY_WIN

std::wstring strToWide(const std::string &str) {
  return std::wstring(str.begin(), str.end());
}

[[noreturn]] void fatalError(const std::string &message) {
  Helper::fatafatalError(strToWide(str).c_str());
}

static void fatalError(const wchar_t *message) {
  MessageBox(NULL, message, L"CatVerlay Fatal Error", MB_OK | MB_ICONERROR);
  std::exit(EXIT_FAILURE);
}

void errorMesBox(const std::string &str) {
  Helper::errorMesBox(strToWide(str).c_str());
}

static void errorMesBox(const wchar_t *message) {
  MessageBox(NULL, message, L"CatVerlay Error", MB_OK | MB_ICONERROR);
}

#endif

#ifdef CATVERLAY_LINUX

[[noreturn]] void fatalError(const std::string &str) {
  std::cerr << "Fatal error: " << str;
  std::exit(EXIT_FAILURE);
}

std::wstring strToWide(const std::string &str) {
  return std::wstring(str.begin(), str.end());
}

void errorMesBox(const std::string &str) { std::cerr << "Error: " << str; }
#endif

#ifdef CATVERLAY_WIN
void openReleasesPage() {

  ShellExecute(0, 0, L"https://github.com/VXcccc/CatVerlay/releases", 0, 0,
               SW_SHOW);
}
#endif // CATVERLAY_WIN

#ifdef CATVERLAY_LINUX
void openReleasesPage() {
  system("xdg-open https://github.com/VXcccc/CatVerlay/releases");
}
#endif // CATVERLAY_LINUX

// red color as a default
void drawTempTextInSettings(TempText &t, const ImVec4 &color,
                            std::function<void()> onClick) {

  if (t.text.empty()) {
    t.prevText.clear();
    t.hideAt = 0.0;
    return;
  }
  if (t.text != t.prevText) {
    t.prevText = t.text;
    t.hideAt = ImGui::GetTime() + Consts::ERROR_DELETE_TIME;
  }
  if (ImGui::GetTime() >= t.hideAt) {
    t.text.clear();
    t.prevText.clear();
    t.hideAt = 0.0;
    return;
  }

  ImGui::PushStyleColor(ImGuiCol_TextLink, color);
  if (ImGui::TextLink(t.text.c_str())) {
    onClick();
  }
  ImGui::PopStyleColor();
}

void drawErrorInSettings(TempText &error) {
  constexpr ImVec4 redColor = {1, 0.2f, 0.2f, 1};

  drawTempTextInSettings(error, redColor, [&error]() {
    std::string clipboardErrorStr{error.text};
    // removing last '\n' char
    if (!clipboardErrorStr.empty() && clipboardErrorStr.back() == '\n')
      clipboardErrorStr.pop_back();
    ImGui::SetClipboardText(clipboardErrorStr.c_str());
  });
}

void HelpMarker(const char *desc) {
  ImGui::TextDisabled("(?)");
  if (ImGui::BeginItemTooltip()) {
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 35.0f);
    ImGui::TextUnformatted(desc);
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
  }
}

int toColorRGB(float value) {
  value = std::clamp(value, 0.0f, 1.0f);
  return static_cast<int>(std::round(value * 255.0f));
}

float fromColorRGB(int value) {
  value = std::clamp(value, 0, 255);
  return static_cast<float>(value) / 255.0f;
}

Config::ColorRGBA toConfigColor(const ImVec4 &color) {
  return Config::ColorRGBA{
      Helper::toColorRGB(color.x), Helper::toColorRGB(color.y),
      Helper::toColorRGB(color.z), Helper::toColorRGB(color.w)};
}

ImVec4 fromConfigColor(const Config::ColorRGBA &color) {
  return ImVec4{Helper::fromColorRGB(color[0]), Helper::fromColorRGB(color[1]),
                Helper::fromColorRGB(color[2]), Helper::fromColorRGB(color[3])};
}

ImU32 ToImU32(const Config::ColorRGBA &c) {
  return IM_COL32(c[0], c[1], c[2], c[3]);
}

ImU32 ToImU32(const ImVec4 &c) { return ImGui::ColorConvertFloat4ToU32(c); }

bool animate(float &cur, float target, float t) {
  cur = std::lerp(cur, target, t);
  if (std::abs(target - cur) < Consts::MIN_ANIM_STEP) {
    cur = target;
    return false;
  }
  return true;
}

bool animateColor(ImVec4 &cur, const ImVec4 &target, float t) {
  bool moving = false;
  moving |= animate(cur.x, target.x, t);
  moving |= animate(cur.y, target.y, t);
  moving |= animate(cur.z, target.z, t);
  moving |= animate(cur.w, target.w, t);
  return moving;
}

bool SliderInt(const std::string &label, int &v, int v_min, int v_max,
               int c_min, int c_max, const char *format, float sliderWidth,
               ImGuiSliderFlags flags) {
  if (sliderWidth != 0)
    ImGui::SetNextItemWidth(sliderWidth);
  bool result{ImGui::SliderInt(label.c_str(), &v, v_min, v_max, format, flags)};
  v = std::clamp(v, c_min, c_max);
  return result;
}

bool SliderFloat(const std::string &label, float &v, float v_min, float v_max,
                 float c_min, float c_max, const char *format,
                 float sliderWidth, ImGuiSliderFlags flags) {
  if (sliderWidth != 0)
    ImGui::SetNextItemWidth(sliderWidth);
  bool result{
      ImGui::SliderFloat(label.c_str(), &v, v_min, v_max, format, flags)};
  v = std::clamp(v, c_min, c_max);
  return result;
}

void directoryRefresh(std::vector<std::string> &category,
                      const std::filesystem::path &folder) {

  for (const auto &entry : std::filesystem::directory_iterator(folder)) {
    if (!entry.is_directory())
      continue;
    category.push_back(entry.path().filename().string());
  }
}

void refresh(std::vector<std::string> &outCategory,
             const std::filesystem::path &folder, std::string_view ext) {
  outCategory.clear();

  if (!std::filesystem::exists(folder))
    return;

  if (ext == "dir")
    directoryRefresh(outCategory, folder);

  for (const auto &entry : std::filesystem::directory_iterator(folder)) {
    if (!entry.is_regular_file())
      continue;

    if (entry.path().extension() != ext)
      continue;

    outCategory.push_back(entry.path().stem().string());
  }
}

bool installDefault(const std::filesystem::path &source,
                    const std::filesystem::path &destination) {
  std::error_code ec;

  if (std::filesystem::exists(destination, ec)) {
    return true;
  }

  std::filesystem::create_directories(destination, ec);
  if (ec)
    return false;

  std::filesystem::copy(source, destination,
                        std::filesystem::copy_options::recursive |
                            std::filesystem::copy_options::skip_existing,
                        ec);

  return !ec;
}

// bool installDefaults() {
//   if (Consts::IS_PORTABLE)
//     return true;
//
//   std::filesystem::create_directories(Paths::getAppDataDir());
//
//   bool everythingInstalled{false};
//
//   if (installDefault(Paths::getAssetsDir() / "Configs",
//                      Paths::configDirectory()) &&
//       installDefault(Paths::getAssetsDir() / "Layouts",
//                      Paths::layoutDirectory()) &&
//       installDefault(Paths::getAssetsDir() / "Sounds",
//                      Paths::soundsDirectory()) &&
//       installDefault(Paths::getAssetsDir() / "Images",
//                      Paths::imagesDirectory())) {
//     everythingInstalled = true;
//   }
//
//   return everythingInstalled;
// }

bool ColorEdit(const std::string &label, Config::ColorRGBA &outCol,
               ImGuiColorEditFlags flags) {
  ImVec4 ImVecCol{fromConfigColor(outCol)};
  if (ImGui::ColorEdit4(label.c_str(), &ImVecCol.x, flags)) {
    outCol = Helper::toConfigColor(ImVecCol);
    return true;
  }
  return false;
}

std::string getFileCreateError(Helper::FileCreateResult result) {
  switch (result) {
  case Helper::FileCreateResult::Success:
    return {};

  case Helper::FileCreateResult::EmptyName:
    return "Name cannot be empty";

  case Helper::FileCreateResult::NameTooLong:
    return "Name is too long";

  case Helper::FileCreateResult::AlreadyExists:
    return "File already exists";

  case Helper::FileCreateResult::DirectoryError:
    return "Could not create or find directory";

  case Helper::FileCreateResult::FileError:
    return "Could not create file";

  default:
    return "Unknown error";
  };
}

std::string VkToName(int vk) {
  static const std::unordered_map<int, std::string> map{
      {VK_SHIFT, "Shift"},    {VK_CONTROL, "Ctrl"},  {VK_MENU, "Alt"},

      {VK_CAPITAL, "Caps"},   {VK_TAB, "Tab"},       {VK_RETURN, "Enter"},
      {VK_BACK, "Backspace"}, {VK_SPACE, "Space"},   {VK_ESCAPE, "Escape"},
      {VK_DELETE, "Delete"},  {VK_INSERT, "Insert"}, {VK_HOME, "Home"},
      {VK_END, "End"},        {VK_PRIOR, "PageUp"},  {VK_NEXT, "PageDown"},

      {VK_UP, "Up"},          {VK_DOWN, "Down"},     {VK_LEFT, "Left"},
      {VK_RIGHT, "Right"},

      {VK_F1, "F1"},          {VK_F2, "F2"},         {VK_F3, "F3"},
      {VK_F4, "F4"},          {VK_F5, "F5"},         {VK_F6, "F6"},
      {VK_F7, "F7"},          {VK_F8, "F8"},         {VK_F9, "F9"},
      {VK_F10, "F10"},        {VK_F11, "F11"},       {VK_F12, "F12"},

      {VK_NUMPAD0, "Num0"},   {VK_NUMPAD1, "Num1"},  {VK_NUMPAD2, "Num2"},
      {VK_NUMPAD3, "Num3"},   {VK_NUMPAD4, "Num4"},  {VK_NUMPAD5, "Num5"},
      {VK_NUMPAD6, "Num6"},   {VK_NUMPAD7, "Num7"},  {VK_NUMPAD8, "Num8"},
      {VK_NUMPAD9, "Num9"},

      {VK_ADD, "Num+"},       {VK_SUBTRACT, "Num-"}, {VK_MULTIPLY, "Num*"},
      {VK_DIVIDE, "Num/"},    {VK_DECIMAL, "Num."},

      {VK_OEM_1, ";"},        {VK_OEM_PLUS, "="},    {VK_OEM_COMMA, ","},
      {VK_OEM_MINUS, "-"},    {VK_OEM_PERIOD, "."},  {VK_OEM_2, "/"},
      {VK_OEM_3, "`"},        {VK_OEM_4, "["},       {VK_OEM_5, "\\"},
      {VK_OEM_6, "]"},        {VK_OEM_7, "'"},
  };

  const auto it = map.find(vk);

  if (it != map.end())
    return it->second;

  // A-Z
  if (vk >= 'A' && vk <= 'Z')
    return std::string{static_cast<char>(vk)};

  // 0-9
  if (vk >= '0' && vk <= '9')
    return std::string{static_cast<char>(vk)};

  return "Unknown";
}

#ifdef CATVERLAY_WIN
bool isWindowsThemeLight() {
  auto buffer{std::vector<char>(4)};
  auto cbData{static_cast<DWORD>(buffer.size() * sizeof(char))};
  auto res = RegGetValueW(
      HKEY_CURRENT_USER,
      L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
      L"AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, buffer.data(), &cbData);

  if (res != ERROR_SUCCESS) {
    return false;
  }

  auto i = int(buffer[3] << 24 | buffer[2] << 16 | buffer[1] << 8 | buffer[0]);

  return i == 1;
}

void applyDarkMode(HWND hwnd) {
  BOOL useDarkMode{!Helper::isWindowsThemeLight()};

  DwmSetWindowAttribute(hwnd, DWMWINDOWATTRIBUTE::DWMWA_USE_IMMERSIVE_DARK_MODE,
                        &useDarkMode, sizeof(useDarkMode));
}
#endif

std::string VkToShiftLabel(int vk) {
  static const std::unordered_map<int, std::string> map{
      {'1', "!"},          {'2', "@"},          {'3', "#"},
      {'4', "$"},          {'5', "%"},          {'6', "^"},
      {'7', "&"},          {'8', "*"},          {'9', "("},
      {'0', ")"},          {VK_OEM_1, ":"},     {VK_OEM_PLUS, "+"},
      {VK_OEM_COMMA, "<"}, {VK_OEM_MINUS, "_"}, {VK_OEM_PERIOD, ">"},
      {VK_OEM_2, "?"},     {VK_OEM_3, "~"},     {VK_OEM_4, "{"},
      {VK_OEM_5, "|"},     {VK_OEM_6, "}"},     {VK_OEM_7, "\""},
  };

  const auto it = map.find(vk);

  if (it != map.end())
    return it->second;

  return "";
}

} // namespace Helper
