#pragma once
#include <string>
#include <vector>

// we gonna use windows vk_codes system agnostic
namespace Input {
enum class Kind { Mouse, Keyboard, Other };

struct DeviceInfo {
  std::string id;
  std::string name;
  std::string path; // linux only parametr ig
  Input::Kind kind;
};

std::vector<DeviceInfo> listDevices();

bool selectMouse(const std::string &mouse_id);
bool selectKeyboard(const std::string &keyboard_id);

void pump();
bool isKeyDown(int vk);
bool pressed(int vk);
bool released(int vk);
void shutdown();

} // namespace Input
