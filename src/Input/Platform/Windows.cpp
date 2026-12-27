#include "InputPlatform.h"
#include <windows.h>

namespace Input {
bool isKeyDown(int vk) { return (GetAsyncKeyState(vk) & 0x8000) != 0; }

} // namespace Input
