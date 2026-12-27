#include "AppState.h"
#include "InputPlatform.h"
#include "Keyboard.h"
#include <algorithm>
#include <array>
#include <bitset>
#include <cstddef>
#include <cstdio>
#include <fcntl.h>
#include <filesystem>
#include <iterator>
#include <linux/input-event-codes.h>
#include <linux/input.h>
#include <memory>
#include <print>
#include <stdlib.h>
#include <string>
#include <sys/ioctl.h>
#include <unistd.h>
#include <vector>

struct EvkEntry {
  uint16_t ev;
  uint16_t vk;
};

static constexpr EvkEntry evk_table[] = {
    {KEY_ESC, VK_ESCAPE},
    {KEY_1, VK_1},
    {KEY_2, VK_2},
    {KEY_3, VK_3},
    {KEY_4, VK_4},
    {KEY_5, VK_5},
    {KEY_6, VK_6},
    {KEY_7, VK_7},
    {KEY_8, VK_8},
    {KEY_9, VK_9},
    {KEY_0, VK_0},
    {KEY_MINUS, VK_OEM_MINUS},
    {KEY_EQUAL, VK_OEM_PLUS},
    {KEY_BACKSPACE, VK_BACK},
    {KEY_TAB, VK_TAB},
    {KEY_Q, VK_Q},
    {KEY_W, VK_W},
    {KEY_E, VK_E},
    {KEY_R, VK_R},
    {KEY_T, VK_T},
    {KEY_Y, VK_Y},
    {KEY_U, VK_U},
    {KEY_I, VK_I},
    {KEY_O, VK_O},
    {KEY_P, VK_P},
    {KEY_LEFTBRACE, VK_OEM_4},
    {KEY_RIGHTBRACE, VK_OEM_6},
    {KEY_ENTER, VK_RETURN},
    {KEY_LEFTCTRL, VK_LCONTROL},
    {KEY_A, VK_A},
    {KEY_S, VK_S},
    {KEY_D, VK_D},
    {KEY_F, VK_F},
    {KEY_G, VK_G},
    {KEY_H, VK_H},
    {KEY_J, VK_J},
    {KEY_K, VK_K},
    {KEY_L, VK_L},
    {KEY_SEMICOLON, VK_OEM_1},
    {KEY_APOSTROPHE, VK_OEM_7},
    {KEY_GRAVE, VK_OEM_3},
    {KEY_LEFTSHIFT, VK_LSHIFT},
    {KEY_BACKSLASH, VK_OEM_5},
    {KEY_Z, VK_Z},
    {KEY_X, VK_X},
    {KEY_C, VK_C},
    {KEY_V, VK_V},
    {KEY_B, VK_B},
    {KEY_N, VK_N},
    {KEY_M, VK_M},
    {KEY_COMMA, VK_OEM_COMMA},
    {KEY_DOT, VK_OEM_PERIOD},
    {KEY_SLASH, VK_OEM_2},
    {KEY_RIGHTSHIFT, VK_RSHIFT},
    {KEY_KPASTERISK, VK_MULTIPLY},
    {KEY_LEFTALT, VK_LMENU},
    {KEY_SPACE, VK_SPACE},
    {KEY_CAPSLOCK, VK_CAPITAL},
    {KEY_F1, VK_F1},
    {KEY_F2, VK_F2},
    {KEY_F3, VK_F3},
    {KEY_F4, VK_F4},
    {KEY_F5, VK_F5},
    {KEY_F6, VK_F6},
    {KEY_F7, VK_F7},
    {KEY_F8, VK_F8},
    {KEY_F9, VK_F9},
    {KEY_F10, VK_F10},
    {KEY_NUMLOCK, VK_NUMLOCK},
    {KEY_SCROLLLOCK, VK_SCROLL},
    {KEY_KP7, VK_NUMPAD7},
    {KEY_KP8, VK_NUMPAD8},
    {KEY_KP9, VK_NUMPAD9},
    {KEY_KPMINUS, VK_SUBTRACT},
    {KEY_KP4, VK_NUMPAD4},
    {KEY_KP5, VK_NUMPAD5},
    {KEY_KP6, VK_NUMPAD6},
    {KEY_KPPLUS, VK_ADD},
    {KEY_KP1, VK_NUMPAD1},
    {KEY_KP2, VK_NUMPAD2},
    {KEY_KP3, VK_NUMPAD3},
    {KEY_KP0, VK_NUMPAD0},
    {KEY_KPDOT, VK_DECIMAL},
    {KEY_ZENKAKUHANKAKU, VK_KANA},
    {KEY_102ND, VK_OEM_102},
    {KEY_F11, VK_F11},
    {KEY_F12, VK_F12},
    {KEY_HENKAN, VK_CONVERT},
    {KEY_MUHENKAN, VK_NONCONVERT},
    {KEY_KPENTER, VK_RETURN},
    {KEY_RIGHTCTRL, VK_RCONTROL},
    {KEY_KPSLASH, VK_DIVIDE},
    {KEY_SYSRQ, VK_SNAPSHOT},
    {KEY_RIGHTALT, VK_RMENU},
    {KEY_LINEFEED, VK_PA1},
    {KEY_HOME, VK_HOME},
    {KEY_UP, VK_UP},
    {KEY_PAGEUP, VK_PRIOR},
    {KEY_LEFT, VK_LEFT},
    {KEY_RIGHT, VK_RIGHT},
    {KEY_END, VK_END},
    {KEY_DOWN, VK_DOWN},
    {KEY_PAGEDOWN, VK_NEXT},
    {KEY_INSERT, VK_INSERT},
    {KEY_DELETE, VK_DELETE},
    {KEY_MUTE, VK_VOLUME_MUTE},
    {KEY_VOLUMEDOWN, VK_VOLUME_DOWN},
    {KEY_VOLUMEUP, VK_VOLUME_UP},
    {KEY_PAUSE, VK_PAUSE},
    {KEY_KPCOMMA, VK_SEPARATOR},
    {KEY_HANGEUL, VK_KANA},
    {KEY_HANJA, VK_HANJA},
    {KEY_LEFTMETA, VK_LWIN},
    {KEY_RIGHTMETA, VK_RWIN},
    {KEY_HELP, VK_HELP},
    {KEY_MENU, VK_APPS},
    {KEY_SLEEP, VK_SLEEP},
    {KEY_MAIL, VK_LAUNCH_MAIL},
    {KEY_BOOKMARKS, VK_BROWSER_FAVORITES},
    {KEY_BACK, VK_BROWSER_BACK},
    {KEY_FORWARD, VK_BROWSER_FORWARD},
    {KEY_NEXTSONG, VK_MEDIA_NEXT_TRACK},
    {KEY_PLAYPAUSE, VK_MEDIA_PLAY_PAUSE},
    {KEY_PREVIOUSSONG, VK_MEDIA_PREV_TRACK},
    {KEY_STOPCD, VK_MEDIA_STOP},
    {KEY_HOMEPAGE, VK_BROWSER_HOME},
    {KEY_REFRESH, VK_BROWSER_REFRESH},
    {KEY_F13, VK_F13},
    {KEY_F14, VK_F14},
    {KEY_F15, VK_F15},
    {KEY_F16, VK_F16},
    {KEY_F17, VK_F17},
    {KEY_F18, VK_F18},
    {KEY_F19, VK_F19},
    {KEY_F20, VK_F20},
    {KEY_F21, VK_F21},
    {KEY_F22, VK_F22},
    {KEY_F23, VK_F23},
    {KEY_F24, VK_F24},
    {KEY_SELECT, VK_SELECT},
    {KEY_CLEAR, VK_CLEAR},
    {KEY_CONTEXT_MENU, VK_APPS},
};

inline constexpr auto evtable_size = sizeof(evk_table) / sizeof(evk_table[0]);

static constexpr bool sorted() {
  for (std::size_t i = 1; i < evtable_size; ++i)
    if (evk_table[i].ev <= evk_table[i - 1].ev)
      return false;
  return true;
}
static_assert(sorted());

static constexpr uint16_t no_vk = 0; // == VK_NULL

static constexpr uint16_t evdev_to_vk(int code) {
  auto it = std::lower_bound(
      evk_table, evk_table + evtable_size, static_cast<uint16_t>(code),
      [](const EvkEntry &e, uint16_t v) { return e.ev < v; });
  if (it == evk_table + evtable_size || it->ev != static_cast<uint16_t>(code))
    return no_vk;
  return it->vk;
}

class IoctlStr {

public:
  explicit IoctlStr(int fd) : fd_(fd) {}

  std::string get(unsigned long request) const {
    std::array<char, Len> buf{};
    if (::ioctl(fd_, request, buf.data()) < 0)
      return {};
    buf.back() = '\0';
    return buf.data();
  }

  std::string get_id(unsigned long request) const {
    input_id id{};
    if (::ioctl(fd_, request, &id) < 0) {
      std::print(stderr, "Cant get id from IoctlStr::get_id function");
      return {};
    }
    char buf[16];
    std::snprintf(buf, sizeof buf, "%04x:%04x", id.vendor, id.product);
    return buf;
  }

  std::string id() const { return get_id(EVIOCGID) + " " + name(); }
  std::string name() const { return get(EVIOCGNAME(Len)); }
  std::string phys() const { return get(EVIOCGPHYS(Len)); }
  std::string uniq() const { return get(EVIOCGUNIQ(Len)); }
  std::string props() const { return get(EVIOCGPROP(Len)); }

private:
  static constexpr std::size_t Len = 256;
  int fd_;
};

static constexpr int kB{512}; // 4096 bits covers KEY_MAX
struct EventCaps {
  std::array<std::array<unsigned char, kB>, 4> raw{};
  bool ok = false;
  bool has(int ev, int code) const {
    switch (ev) {
    case 0:
      return (raw[0][code / 8] >> (code % 8)) & 1u;
    case EV_KEY:
      return (raw[1][code / 8] >> (code % 8)) & 1u;
    case EV_REL:
      return (raw[2][code / 8] >> (code % 8)) & 1u;
    case EV_ABS:
      return (raw[3][code / 8] >> (code % 8)) & 1u;
    default:
      return false;
    }
  }
};

EventCaps readCaps(int fd) {
  EventCaps c;
  const int types[4] = {0, EV_KEY, EV_REL, EV_ABS};
  for (int i = 0; i < 4; ++i)
    if (::ioctl(fd, EVIOCGBIT(types[i], kB), c.raw[i].data()) >= 0)
      c.ok = true; // >= 0 on a bitmap that is all-zero too
  return c;
}

Input::Kind getEventKind(const EventCaps &c) {
  const bool absXY = c.has(EV_ABS, ABS_X) && c.has(EV_ABS, ABS_Y);
  const bool relXY = c.has(EV_REL, REL_X) && c.has(EV_REL, REL_Y);

  if (c.has(EV_KEY, BTN_LEFT) && (absXY || relXY))
    return Input::Kind::Mouse;

  int letters = 0;
  for (int k = KEY_A; k <= KEY_Z; ++k)
    if (c.has(EV_KEY, k))
      ++letters;

  if (letters >= 4 || (c.has(EV_KEY, KEY_SPACE) && c.has(EV_KEY, KEY_ENTER)))
    return Input::Kind::Keyboard;

  return Input::Kind::Other;
}

struct RawDevice {
  Input::DeviceInfo info;
  int fd{-1};
  bool dropping = false;
  RawDevice() = default;
  RawDevice(const RawDevice &) = delete;
  RawDevice &operator=(const RawDevice &) = delete;
  ~RawDevice() { close(); };

  void close() {
    if (fd >= 0) {
      ::close(fd);
      fd = -1;
    }
  };
  bool open(const std::filesystem::path &path);
};

bool RawDevice::open(const std::filesystem::path &path) {
  info.path = path;
  int local_fd{::open(path.c_str(), O_RDONLY | O_CLOEXEC | O_NONBLOCK)};
  if (local_fd < 0) {
    std::print(stderr, "Can't read file descriptor of device");
    return false;
  }
  fd = local_fd;

  IoctlStr dev(fd);
  info.name = dev.name();
  info.id = dev.id();
  const EventCaps caps{readCaps(fd)};
  info.kind = getEventKind(caps);
  return true;
}

struct RawKeyboard : public RawDevice {
  std::bitset<KEY_MAX + 1> evDown;
  Keyboard::KeyBitSet down{};
  Keyboard::KeyBitSet pressedEdge{};
  Keyboard::KeyBitSet releasedEdge{};

  bool isDown(int vk) const { return down[vk]; }
  bool pressed(int vk) const { return pressedEdge[vk]; }
  bool released(int vk) const { return releasedEdge[vk]; }

  void beginFrame() {
    pressedEdge.reset();
    releasedEdge.reset();
  }
  void commit();
};

void RawKeyboard::commit() {
  const auto old = down;
  down.reset();
  for (const auto &e : evk_table)
    if (evDown[e.ev])
      down[e.vk] = true;
  down[VK_SHIFT] = down[VK_LSHIFT] || down[VK_RSHIFT];
  down[VK_CONTROL] = down[VK_LCONTROL] || down[VK_RCONTROL];
  down[VK_MENU] = down[VK_LMENU] || down[VK_RMENU];

  for (int vk = 0; vk < 256; ++vk) {
    if (down[vk] && !old[vk])
      pressedEdge[vk] = true;
    else if (!down[vk] && old[vk])
      releasedEdge[vk] = true;
  }
}

enum class ResyncResult { Ok, Cleared, DeviceLost, MaxResults };
std::array<std::string, static_cast<size_t>(ResyncResult::MaxResults)>
    ResyncResult_str{"Ok", "Cleared", "DeviceLost"};

ResyncResult resyncViaEVIOCGKEY(RawKeyboard *dev) {
  unsigned char keys[KEY_MAX / 8 + 1]{};

  int rc;
  do {
    rc = ::ioctl(dev->fd, EVIOCGKEY(sizeof(keys)), keys);
  } while (rc < 0 && errno == EINTR);

  if (rc >= 0) {
    dev->evDown.reset();
    for (int code = 0; code <= KEY_MAX; ++code)
      dev->evDown[code] = (keys[code / 8] >> (code % 8)) & 1u;
    dev->commit();
    return ResyncResult::Ok;
  }

  const int err = errno;
  dev->evDown.reset();
  dev->commit();
  return err == ENODEV ? ResyncResult::DeviceLost : ResyncResult::Cleared;
}

bool drainEvents(RawKeyboard *dev) {
  input_event ev;
  while (true) {
    const ssize_t n = ::read(dev->fd, &ev, sizeof ev);

    if (n == static_cast<ssize_t>(sizeof ev)) {
      if (ev.type == EV_SYN && ev.code == SYN_DROPPED) {
        dev->dropping = true;
        continue;
      }
      if (ev.type == EV_SYN && ev.code == SYN_REPORT && dev->dropping) {
        dev->dropping = false;
        if (resyncViaEVIOCGKEY(dev) == ResyncResult::DeviceLost) {
          return false;
        }
        continue;
      }
      if (dev->dropping) {
        continue;
      }

      if (ev.type == EV_KEY && ev.code <= KEY_MAX) {
        // 0 = up, 1 = down, 2 = hold
        const bool nowDown = ev.value != 0;
        if (dev->evDown[ev.code] != nowDown) {
          dev->evDown[ev.code] = nowDown;
          dev->commit();
        }
      }
      continue;
    }

    if (n < 0) {
      if (errno == EINTR)
        continue;
      if (errno == EAGAIN)
        return true; // buffer empty
      if (errno == ENODEV)
        return false; // keyboard plugged out
      return true;
    }
    return true;
  }
}

struct ActiveDevices {
  std::unique_ptr<RawKeyboard> keyboard;
  RawDevice mouse; // TODO get evenets for mouse
};

static ActiveDevices s_active{};

namespace Input {
// returning an empty vector if devices not found or /dev/input/ doesnt
// exists/ destructor should close fd for us
std::vector<Input::DeviceInfo> listDevices() {
  namespace fs = std::filesystem;
  std::vector<Input::DeviceInfo> devices{};

  std::error_code ec;
  std::filesystem::path devs_path{"/dev/input"};
  if (!fs::is_directory(devs_path, ec)) {
    return devices;
  }

  for (const fs::directory_entry &entry :
       fs::directory_iterator(devs_path, ec)) {
    const fs::path path{entry.path()};
    const std::string fname{path.filename().string()};

    const bool name_starts_with_event{fname.rfind("event", 0) == 0};
    if (name_starts_with_event) {
      RawDevice raw_dev{};
      if (!raw_dev.open(path)) {
        std::print(
            stderr,
            "Cannot open event file, trye: sudo usermod -aG input $USER");
        continue;
      };
      devices.push_back(raw_dev.info);
    }
  }
  return devices;
}

// maybe rework select functions to generic one, but im too lazy
bool selectMouse(const std::string &mouse_id) {
  // TODO create logic for mouse
  return false;
}
bool selectKeyboard(const std::string &keyboard_id) {
  for (const DeviceInfo &dev : listDevices()) {
    if (dev.kind != Kind::Keyboard || dev.id != keyboard_id) {
      continue;
    }
    auto kb = std::make_unique<RawKeyboard>();
    if (!kb->open(dev.path)) {
      return false;
    }
    resyncViaEVIOCGKEY(kb.get());
    s_active.keyboard = std::move(kb);
    return true;
  }
  return false;
}
static bool selectFirstKeyboard() {
  for (const DeviceInfo &d : listDevices())
    if (d.kind == Kind::Keyboard && selectKeyboard(d.id))
      return true;
  return false;
}

bool init(const AppState &app) {
  // TODO add check for keyboard id selected in cfg for now we gonna just use
  // firstKeyboard
  // if (!Input::selectKeyboard(cfg.keyboardId))
  Input::selectFirstKeyboard();
}

bool isKeyDown(int vk) {
  auto *k = s_active.keyboard.get();
  return k && k->isDown(vk);
}
bool pressed(int vk) {
  auto *k = s_active.keyboard.get();
  return k && k->pressed(vk);
}
bool released(int vk) {
  auto *k = s_active.keyboard.get();
  return k && k->released(vk);
}

void pump() {
  auto *kb = s_active.keyboard.get();
  if (!kb) {
    return;
  }
  kb->beginFrame();
  if (!drainEvents(kb)) {
    kb->evDown.reset();
    kb->commit();
    s_active.keyboard.reset();
  }
}

void shutdown() {
  s_active.keyboard.reset();
  // s_active.mouse.reset();
}

} // namespace Input
