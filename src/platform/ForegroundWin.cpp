#include "platform/Foreground.h"

// Windows only. macOS and Linux need nothing: ForegroundNone.cpp.

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace iec::platform {

void allowForegroundFor(qint64 pid)
{
    AllowSetForegroundWindow(pid > 0 ? DWORD(pid) : ASFW_ANY);
}

} // namespace iec::platform
