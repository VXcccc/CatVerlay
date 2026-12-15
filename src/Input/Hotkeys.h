#pragma once

#include "Constants.h"
#include "IMainOverlay.h"
#include <array>
#include <bitset>
#include <cstddef>
#include <string>
#include <vector>

struct AppState;

namespace Keyboard {
using KeyBitSet = std::bitset<Consts::VK_COUNT>;
}

namespace Binds {
// binds

enum class BindType {
  dragMode,
  toggleOverlay,
  toggleSettings,
  autoHide,
  exit,
  MaxbindTypes
};

struct Bind {
  std::string name;
  int vkCode;
  std::string keyName;
  bool empty;
  BindType type;
  std::vector<int> modifierKeys{};
  bool operator==(const Bind &) const = default;
};

struct RecordingState {
  Bind *recordingBind{nullptr};
  Bind recordingPrev{};
  Keyboard::KeyBitSet wasDown{};
};

using BindsArray =
    std::array<Bind, static_cast<std::size_t>(BindType::MaxbindTypes)>;

using BindsVector = std::vector<Bind>;

extern const BindsArray defaultBinds;

void recordBind(const BindsVector &binds, AppState &app, RecordingState &state);

void handleBinds(AppState &app);

BindsVector syncBindsOrder(const BindsVector &prevBinds, IMainOverlay &ov);
} // namespace Binds
