

#pragma once
#include "Render.h"
#include "imgui.h"

namespace Config {
struct Overlay;
} // namespace Config

struct AppState;

// The overlay window as the *app* sees it. Everything here is platform neutral:
// it reads AppState (config, layout, drag / OBS state), builds a
// Render::WindowSpec and lets the renderer turn that into native calls.
namespace MainWindow {

// What the overlay window should currently look like, derived from AppState.
Render::WindowSpec makeSpec(const AppState &app);

void Show();
void Hide();
bool IsVisible();
void toggleOverlay(AppState &app);

// Re-apply position / size from the config and layout.
void ApplyOverlayPosition(const AppState &app);
void ApplyOverlaySize(const AppState &app);

// Streamer mode: captioned, focusable window instead of a click-through
// overlay.
void SetObsMode(bool enabled, const AppState &app);

// Drag mode: leave click-through so the overlay can be moved by hand.
void SetDragMode(bool enabled, AppState &app);

void toggleAutoHide(AppState &app);

// True (once) when the overlay config differs from `outPrevOv`, which is then
// updated. Drives "needs a redraw" in the main loop.
bool overlayChanged(Config::Overlay &outPrevOv, const AppState &app);

// Window clear colour: transparent normally, the chroma-key colour in OBS mode.
ImVec4 getClearColor(const AppState &app);

float getG_MainScale();

} // namespace MainWindow
