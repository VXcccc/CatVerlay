#pragma once
#include "imgui.h"
#include <cstdint>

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

// Render
struct Frame {
  uint8_t *data;
  int w, h, stride;
  int logicalW, logicalH;
  float scale;
};

using RenderHook = void (*)(uint8_t *px, int w, int h, int stride, float dt);

bool init();
// false = close
bool pumpEvents();
bool beginFrame(Frame &);
void endFrame(const Frame &);
void shutdown();

// Not platform specific functions
ImVec4 getClearColor(const AppState &app);

// Render
void setRenderHook(RenderHook hook);
MainWindow::RenderHook getRenderHook();

} // namespace MainWindow
