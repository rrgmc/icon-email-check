#include "platform/Foreground.h"

// macOS and Linux: any app may bring its window to the front. Windows has
// ForegroundWin.cpp.

#include <QtGlobal>

namespace iec::platform {

void allowForegroundFor(qint64 pid)
{
    Q_UNUSED(pid);
}

} // namespace iec::platform
