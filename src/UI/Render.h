#pragma once

#ifdef CATVERLAY_LINUX
#include "LinuxRender.h"
#endif

#ifdef CATVERLAY_WINDOWS
#include "WindowsRender.h"
#endif // CATVERLAY_WINDOWS

namespace Render{
#ifdef CATVERLAY_LINUX
#include "LinuxRender.h"
#endif

}
