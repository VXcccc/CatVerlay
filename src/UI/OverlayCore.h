#pragma once
#include "IMainOverlay.h"
#include "imgui.h"

namespace Config {
struct Overlay;
} // namespace Config

struct AppState;

namespace OverlayCore {

void toggleOverlay(IMainOverlay& ov);

void ApplyOverlayPosition(const AppState &app);
void ApplyOverlaySize(const AppState &app);

void toggleAutoHide(AppState &app, const ISettingsWindow &settings);

bool overlayChanged(Config::Overlay &outPrevOv, const AppState &app);
ImVec4 getClearColor(const AppState &app);
} // namespace OverlayCore
