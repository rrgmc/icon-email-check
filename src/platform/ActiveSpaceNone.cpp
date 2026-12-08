#include "platform/ActiveSpace.h"

// Windows and Linux: nothing to do. macOS has its own in ActiveSpaceMac.mm.
namespace iec::platform {

void showOnActiveSpace(const QList<QWidget *> &windows) { Q_UNUSED(windows); }

} // namespace iec::platform
