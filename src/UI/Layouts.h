#pragma once

#include "Helpers.h"
#include "imgui.h"
#include <array>
#include <nlohmann/json.hpp>
#include <string>
#include <string_view>
#include <vector>

namespace Keyboard {
struct State;
}

struct AppState;

namespace Layouts {

enum class KeyProp { X, Y, W, H, gapX, gapY, MaxProps };
inline const std::array<std::string,
                        static_cast<std::size_t>(KeyProp::MaxProps)>
    KeyPropName{"X", "Y", "W", "H", "gapX", "gapY"};
static_assert(KeyPropName.size() == static_cast<std::size_t>(KeyProp::MaxProps),
              "Key prop array is out of sync with enum");

enum class KeyType {
  Keyboard,
  Wheel,
  ScrollUpDown,
  ScrollUp,
  ScrollDown,
  MaxKeyTypes
};

struct SpecialKey {
  KeyType type;
  std::string name;
};
inline const std::array<SpecialKey, 4> sKeysInfo{
    SpecialKey{KeyType::Wheel, "Wheel"},
    SpecialKey{KeyType::ScrollUpDown, "ScrollUpDown"},
    SpecialKey{KeyType::ScrollUp, "ScrollUp"},
    SpecialKey{KeyType::ScrollDown, "ScrollDown"},
};

struct Key {
  KeyType type{KeyType::Keyboard};
  int code;
  std::string label;
  std::string shiftLabel;
  float x;
  float y;
  float w;
  float h;
  bool usesVk() const { return type == KeyType::Keyboard; }
  bool operator==(const Key &) const = default;
};

struct Mouse {
  float centerX{10.0f};
  float centerY{10.0f};
  float width{100.0f};
  float height{75.0f};
  float radius{37.0f};
};

struct Layout {
  int windowWidth{};
  int windowHeight{};
  Mouse mouse{};
  std::vector<Key> keys{};
};

struct LayoutEditState {
  // Editor layhout
  Layout layout{230, 230};

  // Buffers
  std::vector<Key> copyBuffer{};

  ImGuiSelectionBasicStorage selection;

  std::vector<Layouts::Layout> undoLayouts{};
  std::vector<ImGuiSelectionBasicStorage> undoSelections{};
  std::vector<Layouts::Layout> redoLayouts{};
  std::vector<ImGuiSelectionBasicStorage> redoSelections{};

  // Editor states
  ImVec2 ViewOffset{0.0f, 0.0f};
  void resetViewOffset() { ViewOffset = {0.0f, 0.0f}; }

  float resizeRaw{};
  float resizeFixed{};

  ImVec2 moveRaw{};
  ImVec2 moveAnchor{};

  bool mouseCenterSelected{false};

  bool recordingKeyCode{false};
  bool focusLabelInput{false};

  std::string layoutNameInput;
	Helper::TempText layoutNameError{};

  bool keysDragged{false};

  // User settings
  bool applyGapWithMultiResize{true};
  bool showAdvancedLabelButtons{false};
  bool recordAfterAdding{true};
  bool focusLabelAfterRecord{false};

  bool gridEnabled{true};
  bool snapToGrid{true};
  float gridSize{1.0f};
  float zoom{1.0f};

  float gap{1.0f};
  float step{1.0f};
  float defaultKeyWidth{40.0f};
  float defaultKeyHeight{40.0f};
};

extern std::vector<std::string> layouts;
extern const std::string defaultLayoutName;

void refreshLayouts();
bool loadLayout(std::string_view name, AppState &app);
bool deleteLayout(std::string_view name);

void drawLayoutEditorTab(LayoutEditState &state, AppState &app);

void drawLayoutPropertiesOverlay(LayoutEditState &state, AppState &app);

Layout makeDefaultLayout();
} // namespace Layouts
