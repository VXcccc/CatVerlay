#include "MainWindow.h"
#include "AppState.h"
#include "Config.h"
#include "Helpers.h"

#ifdef CATVERLAY_WIN
#include <windows.h>
#endif

#ifdef CATVERLAY_LINUX
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <string>
#include <sys/file.h>
#include <unistd.h>
#endif

static MainWindow::RenderHook g_render_hook = nullptr;

namespace MainWindow {
// void toggleAutoHide(AppState &app) {
//   if (SettingsWindow::IsVisible()) {
//     app.toggleAutoHideRequested = true;
//   } else {
//     app.config.overlay.autoHide = !app.config.overlay.autoHide;
//   }
// }

void setRenderHook(RenderHook hook) { g_render_hook = std::move(hook); }
MainWindow::RenderHook getRenderHook() { return g_render_hook; }

ImVec4 getClearColor(const AppState &app) {
  return app.config.misc.obsMode
             ? Helper::fromConfigColor(app.config.theme.obsBackground)
             : Consts::defaultClearColor;
}

#ifdef CATVERLAY_WIN
bool isInstanceLock() {
  static HANDLE mutex{CreateMutexA(nullptr, FALSE, "Local\\CATVERLAY")};
  if (!mutex)
    return false;
  return GetLastError() != ERROR_ALREADY_EXISTS;
}
#endif

#ifdef CATVERLAY_LINUX
bool isInstanceLocked() {
  const char *runtime{std::getenv("XDG_RUNTIME_DIR")};
  std::string path{runtime && *runtime ? std::string{runtime}
                                       : std::string{"/tmp"}};
  path += runtime && *runtime
              ? "/catverlay.lock"
              : "/catverlay-" + std::to_string(getuid()) + ".lock";

  static int fd{open(path.c_str(), O_CREAT | O_RDWR | O_CLOEXEC, 0600)};
  if (fd < 0)
    return true;

  return flock(fd, LOCK_EX | LOCK_NB) == 0;
}
#endif

// TODO implement
void setObsMode(bool enabled, const AppState &app) {}
void applyOverlayPosition(const AppState &app) {}
void applyOverlaySize(const AppState &app) {}

void handleObsMode(AppState &app) {
  if (app.config.misc.obsMode != app.previousObsMode) {
    MainWindow::setObsMode(app.config.misc.obsMode, app);
    app.previousObsMode = app.config.misc.obsMode;
  }
}

bool overlayChanged(Config::Overlay &outPrevOv, const AppState &app) {
  const bool changed{app.config.overlay.isScaleOrPosDiff(outPrevOv)};

  if (changed) {
    MainWindow::applyOverlaySize(app);
    MainWindow::applyOverlayPosition(app);
    // ik the title bar is flickering when you changing the size or pos in
    // settings, but idk how to deal with unfocus other way
    //
    // TODO make fix for windows
    // if (SettingsWindow::IsVisible()) {
    //   SettingsWindow::ForceForeground(SettingsWindow::GetHWND());
    // }
  }

  outPrevOv = app.config.overlay;
  return changed;
}

} // namespace MainWindow
