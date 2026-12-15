// MainWindow namespace also used in Main.cpp (check main for more information)

#include "OverlayCore.h"
#include "AppState.h"
#include "Config.h"
#include "IMainOverlay.h"
#include "Layouts.h"
#include "SettingsWindow.h"

namespace OverlayCore {

void toggleOverlay(IMainOverlay &ov) {
  if (!ov.IsVisible()) {
    // app.hideOverlay = false;
    ov.Show();
  } else {
    // app.hideOverlay = true;
    ov.Hide();
  }
}

void toggleAutoHide(AppState &app, const ISettingsWindow &settings) {
  if (SettingsWindow::IsVisible()) {
    app.toggleAutoHideRequested = true;
  } else {
    app.config.overlay.autoHide = !app.config.overlay.autoHide;
  }
}


ImVec4 getClearColor(const AppState &app) {
  return app.config.misc.obsMode
             ? Helper::fromConfigColor(app.config.theme.obsBackground)
             : Consts::defaultClearColor;
}

} // namespace OverlayCore
