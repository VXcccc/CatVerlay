// MainWindow namespace also used in Main.cpp (check main for more information)

#include "OverlayCore.h"
#include "AppState.h"
#include "Config.h"
#include "Layouts.h"
#include "SettingsWindow.h"

namespace OverlayCore {

void toggleAutoHide(AppState &app, const ISettingsWindow &settings) {
  if (SettingsWindow::IsVisible()) {
    app.toggleAutoHideRequested = true;
  } else {
    app.config.overlay.autoHide = !app.config.overlay.autoHide;
  }
}

} // namespace OverlayCore
