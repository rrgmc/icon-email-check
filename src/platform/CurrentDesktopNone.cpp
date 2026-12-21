#include "platform/CurrentDesktop.h"

// macOS and Linux: Windows has CurrentDesktopWin.cpp. macOS brings the window
// to the current Space in ActiveSpaceMac.mm.

namespace iec::platform {

void moveToCurrentDesktop(QWidget *) {}

void installDialogPlacement() {}

} // namespace iec::platform
