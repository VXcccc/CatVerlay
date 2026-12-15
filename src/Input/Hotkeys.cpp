#include "Hotkeys.h"
#include "AppState.h"
#include "Config.h"
#include "Constants.h"
#include "Helpers.h"
#include "IMainOverlay.h"
#include "Keyboard.h"
#include "OverlayCore.h"
#include "SettingsWindow.h"
#include "Tray.h"
#include <array>
#include <vector>

namespace Binds {

// If you want to add custom hotkey add new Type in BindType also add new Bind
// to this Array and finally add functionality that you want your bind execute
// in handleBindType() switch statement
const BindsArray defaultBinds{
    Bind{"Drag mode",
         VK_F4,
         Consts::EMPTY_HOTKEY_NAME,
         true,
         BindType::dragMode,
         {}},
    Bind{"Toggle overlay", VK_F6, "F6", false, BindType::toggleOverlay, {}},
    Bind{"Toggle settings",
         VK_F9,
         Consts::EMPTY_HOTKEY_NAME,
         true,
         BindType::toggleSettings,
         {}},
    Bind{"AutoHide",
         VK_F2,
         Consts::EMPTY_HOTKEY_NAME,
         true,
         BindType::autoHide,
         {}},
    Bind{"Exit", VK_F12, Consts::EMPTY_HOTKEY_NAME, true, BindType::exit, {}},
};

static_assert(defaultBinds.size() ==
                  static_cast<std::size_t>(BindType::MaxbindTypes),
              "default binds array out of sync with bind type enum");

void handleBindType(const BindType type, AppState &app, IMainOverlay &ov,
                    ISettingsWindow &settings) {
  switch (type) {
  case BindType::dragMode:
    app.dragMode = !app.dragMode;
    ov.setDragMode(app.dragMode);
    break;
  case BindType::toggleOverlay:
    OverlayCore::toggleOverlay(ov);
    break;
  case BindType::toggleSettings:
    SettingsWindow::toggleWindow();
    break;
  case BindType::exit:
    ov.close();
    break;
  case BindType::autoHide:
    OverlayCore::toggleAutoHide(app, settings);
    break;

    // case BindType::resizeMode:
    //   app.resizeMode = !app.resizeMode;
    //   MainWindow::SetResizeMode(hWnd, app.resizeMode);

  case BindType::MaxbindTypes:
    break;
  }
}

static bool isModifersPressed(const std::vector<int> &modifierKeys,
                              const AppState &app) {
  if (modifierKeys.empty())
    return true;
  for (const int mKey : modifierKeys) {
    if (!app.keyboard.down[mKey]) {
      return false;
    }
  }
  return true;
}

void handleBinds(AppState &app, IMainOverlay &ov, ISettingsWindow &settings) {
  if (app.bindJustRecorded) {
    app.bindJustRecorded = false;
    return;
  }

  const Bind *best = nullptr;

  for (const auto &bind : app.config.binds) {
    if (bind.empty)
      continue;
    if (!app.keyboard.inRange(bind.vkCode) ||
        !app.keyboard.pressed(bind.vkCode))
      continue;
    if (!isModifersPressed(bind.modifierKeys, app))
      continue;

    if (!best || bind.modifierKeys.size() > best->modifierKeys.size())
      best = &bind;
  }

  if (best) {
    const BindType type = best->type;
    handleBindType(type, app, ov, settings);
  }
}

bool isBindFree(int vk, const BindsVector &binds,
                const std::vector<int> &modifierKeys) {
  for (const auto &existingBind : binds) {
    bool vkCodesEqual{vk == existingBind.vkCode};
    if (vkCodesEqual && !existingBind.empty &&
        existingBind.modifierKeys.empty() && modifierKeys.empty()) {
      return false;
    } else if (!existingBind.modifierKeys.empty()) {
      if (modifierKeys == existingBind.modifierKeys && vkCodesEqual &&
          !existingBind.empty) {
        return false;
      }
    }
  }
  return true;
}

static void makeEmpty(Bind &outBind) {
  outBind.empty = true;
  outBind.keyName = Consts::EMPTY_HOTKEY_NAME;
}

static bool isModifierVk(int vk) {
  return vk == VK_CONTROL || vk == VK_SHIFT || vk == VK_MENU ||
         (vk >= VK_LSHIFT && vk <= VK_RMENU); // 0xA0..0xA5
}

// doesnt tested cuz i cant compile right now
void recordBind(const BindsVector &binds, AppState &app,
                RecordingState &state) {
  // if you want to add more modifierKeys add vk codes to this array and change
  // isModifierVk function
  if (!state.recordingBind)
    return;
  Bind &outBind = *state.recordingBind;
  const auto kb{app.keyboard};
  constexpr std::array modifierKeys{VK_CONTROL, VK_SHIFT, VK_MENU};
  static Keyboard::KeyBitSet wasDown{state.wasDown};

  Bind prevBindState{state.recordingPrev};

  bool escapeDown{kb.down[VK_ESCAPE]};

  if (!wasDown[VK_ESCAPE] && escapeDown) {
    makeEmpty(outBind);
    return;
  }

  for (int vk{0}; vk < 256; ++vk) {
    bool down{kb.down[vk]};

    if (wasDown[vk]) {
      if (!down) {
        wasDown[vk] = false;
      }
      continue;
    }

    if (isModifierVk(vk))
      continue;

    if (down) {
      if (Helper::VkToName(vk) == "Unknown") {
        makeEmpty(outBind);
        app.bindJustRecorded = true;
        return;
      }

      // record all pressed modifierKeys
      std::vector<int> recordedMKeys{};
      for (const int mKey : modifierKeys) {
        if (Keyboard::isKeyDown(mKey))
          recordedMKeys.push_back(mKey);
      }

      if (!(isBindFree(vk, binds, recordedMKeys))) {
        outBind = prevBindState;
        app.bindJustRecorded = true;
        return;
      }

      outBind.modifierKeys.clear();
      outBind.modifierKeys = std::move(recordedMKeys);

      outBind.empty = false;
      outBind.vkCode = vk;
      if (outBind.modifierKeys.empty()) {
        outBind.keyName = Helper::VkToName(vk);
      } else {
        std::string keyNameResult{};
        for (const int mKey : outBind.modifierKeys) {
          keyNameResult += Helper::VkToName(mKey);
          keyNameResult += " + ";
        }
        keyNameResult += Helper::VkToName(vk);

        outBind.keyName = keyNameResult;
      }

      app.bindJustRecorded = true;

      return;
    }
  }
  state.recordingBind = nullptr;
  return;
}

BindsVector syncBindsOrder(const BindsVector &prevBinds) {
  BindsVector ordered;
  ordered.reserve(Binds::defaultBinds.size());

  for (const auto &defaultBind : Binds::defaultBinds) {
    const auto it = std::find_if(prevBinds.begin(), prevBinds.end(),
                                 [&defaultBind](const Bind &bind) {
                                   return (bind.type == defaultBind.type &&
                                           bind.name == defaultBind.name);
                                 });

    if (it != prevBinds.end()) {
      ordered.push_back(*it);
    } else {
      ordered.push_back(defaultBind);
    }
  }

  return ordered;
}

} // namespace Binds
