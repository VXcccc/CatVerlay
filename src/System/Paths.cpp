#include "Paths.h"
#include "Constants.h"
#include "Fonts.h"
#include <array>
#include <cstdlib>
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <vector>
#ifdef CATVERLAY_WIN
#include <shlobj.h>
#include <windows.h>
#endif
#ifdef CATVERLAY_LINUX
#include <spawn.h>
#include <thread>
#include <wait.h>
#endif

namespace Paths {
namespace {
std::filesystem::path categoryDirectory(std::string_view category) {
  // if linux the version is always portable only
  if (Consts::IS_PORTABLE) {
    return getExecutableDir() / "Assets" / std::string{category};
  }
  return getAppDataDir() / "Assets" / std::string{category};
}

std::filesystem::path categoryItemPath(std::string_view category,
                                       std::string_view name) {
  return categoryDirectory(category) / (std::string{name} + ".json");
}

bool ensureCategoryDirectory(std::string_view category) {
  const auto path = categoryDirectory(category);
  if (std::filesystem::exists(path))
    return true;
  return std::filesystem::create_directories(path);
}

#ifdef CATVERLAY_WIN
void openPath(const std::filesystem::path &path) {
  ShellExecute(NULL, L"open", path.c_str(), NULL, NULL, SW_SHOWDEFAULT);
}
#endif

#ifdef CATVERLAY_LINUX
void openPath(const std::filesystem::path &path) {
  std::string cmd{"xdg-open"};
  std::string arg{path.string()};
  char *argv[]{cmd.data(), arg.data(), nullptr};
  pid_t pid{};
  if (posix_spawnp(&pid, "xdg-open", nullptr, nullptr, argv, environ) == 0) {
    std::thread([pid] { waitpid(pid, nullptr, 0); }).detach();
  }
}
#endif // CATVERLAY_LINUX

void openCategoryDirectory(std::string_view category) {
  const auto path = categoryDirectory(category);
  openPath(path);
}
} // namespace

static std::filesystem::path userRoot() {
  return Consts::IS_PORTABLE ? getExecutableDir() : getAppDataDir();
}

#ifdef CATVERLAY_WIN
static std::filesystem::path
getKnownFolder(const KNOWNFOLDERID &id,
               const std::filesystem::path &subDir = {}) {
  PWSTR path{nullptr};
  std::filesystem::path folderPath{};

  if (SUCCEEDED(SHGetKnownFolderPath(id, 0, NULL, &path))) {
    std::filesystem::path result{path};
    if (!subDir.empty()) {
      result /= subDir;
    }
    folderPath = result;
  }
  CoTaskMemFree(path);
  return folderPath;
}

std::filesystem::path getAppDataDir() {
  return getKnownFolder(FOLDERID_RoamingAppData, L"CatVerlay");
}

std::filesystem::path getUserFontsFolder() {
  return getKnownFolder(FOLDERID_LocalAppData, L"Microsoft\\Windows\\Fonts");
}

std::filesystem::path getSystemFontsFolder() {
  return getKnownFolder(FOLDERID_Fonts);
}

std::filesystem::path getExecutableDir() {
  static const std::filesystem::path dir = [] {
    wchar_t buf[32768]{};
    const DWORD n{
        GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)))};

    return n ? std::filesystem::path{buf}.parent_path()
             : std::filesystem::current_path();
  }();

  return dir;
}
#endif // CATVERLAY_WIN

#ifdef CATVERLAY_LINUX
static std::filesystem::path dataHome() {
  if (const char *xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg == '/')
    return xdg;
  if (const char *home = std::getenv("HOME"); home && *home)
    return std::filesystem::path{home} / ".local/share";
  return std::filesystem::current_path();
}
std::filesystem::path getAppDataDir() { return dataHome() / "CatVerlay"; }
std::filesystem::path getUserFontsFolder() { return dataHome() / "fonts"; }
std::filesystem::path getSystemFontsFolder() { return "/usr/share/fonts"; }

std::filesystem::path getExecutableDir() {
  std::error_code ec;
  const auto exe = std::filesystem::read_symlink("/proc/self/exe", ec);
  return ec ? std::filesystem::current_path() : exe.parent_path();
}
#endif // CATVERLAY_LINUX

std::vector<std::filesystem::path> fontsDirectories() {
  std::vector<std::filesystem::path> dirs{};
  dirs.push_back(getUserFontsFolder());
  dirs.push_back(getSystemFontsFolder());
  return dirs;
}

std::filesystem::path getAssetsDir() { return getExecutableDir() / ("Assets"); }

std::filesystem::path getActiveConfigPath() {
  return userRoot() / "ActiveConfig.json";
}

std::filesystem::path getUIJsonPath() { return userRoot() / "UI.json"; }

std::filesystem::path configDirectory() { return categoryDirectory("Configs"); }
std::filesystem::path layoutDirectory() { return categoryDirectory("Layouts"); }
std::filesystem::path soundsDirectory() { return categoryDirectory("Sounds"); }
std::filesystem::path imagesDirectory() { return categoryDirectory("Images"); }
std::filesystem::path exportsDirectory() {
  return categoryDirectory("Exports");
}

std::filesystem::path getConfigPath(std::string_view name) {
  return categoryItemPath("Configs", name);
}

std::filesystem::path getLayoutPath(std::string_view name) {
  return categoryItemPath("Layouts", name);
}

std::filesystem::path getSoundPackPath(std::string_view name) {
  return soundsDirectory() / name;
}

std::filesystem::path getSoundPackJsonPath(std::string_view name) {
  return getSoundPackPath(name) / "config.json";
}

std::filesystem::path getExportedCfgPath(std::string_view name) {
  return exportsDirectory() / name;
}

std::optional<std::filesystem::path> getFontPath(const std::string &name) {
  const auto &it{Fonts::fontFiles.find(name)};
  if (it == Fonts::fontFiles.end())
    return std::nullopt;

  return it->second;
}

std::filesystem::path getImagePackPath(std::string_view name) {
  return imagesDirectory() / name;
}

std::filesystem::path getImagePackJson(std::string_view name) {
  return getImagePackPath(name) / "config.json";
}

bool ensureConfigDirectory() { return ensureCategoryDirectory("Configs"); }
bool ensureLayoutDirectory() { return ensureCategoryDirectory("Layouts"); }
bool ensureSoundsDirectory() { return ensureCategoryDirectory("Sounds"); }
bool ensureImagesDirectory() { return ensureCategoryDirectory("Images"); }

void openConfigDirectory() { openCategoryDirectory("Configs"); }
void openLayoutDirectory() { openCategoryDirectory("Layouts"); }
void openSoundsDirectory() { openCategoryDirectory("Sounds"); }
void openImagesDirectory() { openCategoryDirectory("Images"); }
void openExportedCfgDirectory(std::string_view name) {
  openPath(getExportedCfgPath(name).c_str());
  // ShellExecute(NULL, L"open", getExportedCfgPath(name).c_str(), NULL, NULL,
  //              SW_SHOWDEFAULT);
}

// TODO check in linux what its opens actaully and maybe change to user folder
void openFontsDirectory() {
  if (std::filesystem::exists(getSystemFontsFolder())) {
    openPath(getSystemFontsFolder());
  }
}

static inline const std::array<std::string, 4> subDirs{"Configs", "Images",
                                                       "Layouts", "Sounds"};
void createAssetsDirectory() {
  const auto assetsDir{getAssetsDir()};

  std::filesystem::create_directories(assetsDir);
  for (const auto &sDir : subDirs) {
    std::filesystem::create_directories(assetsDir / sDir);
  }
}

} // namespace Paths
