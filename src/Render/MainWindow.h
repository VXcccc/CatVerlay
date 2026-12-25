#pragma once
#include "imgui.h"

namespace Config {
struct Overlay;
} // namespace Config

struct AppState;

namespace MainWindow {

// Platform specific functions

void show();
void hide();
bool isVisible();
void toggleOverlay(AppState &app);

void applyOverlayPosition(const AppState &app);
void applyOverlaySize(const AppState &app);

void setObsMode(bool enabled, const AppState &app);
void handleObsMode(AppState &app);

void setDragMode(bool enabled, AppState &app);

void toggleAutoHide(AppState &app);

bool overlayChanged(Config::Overlay &outPrevOv, const AppState &app);

float getG_MainScale();

bool isInstanceLocked();

void close();

// Not platform specific functions
ImVec4 getClearColor(const AppState &app);

} // namespace MainWindow
