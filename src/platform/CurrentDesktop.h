#pragma once

class QWidget;

namespace iec::platform {

// Windows virtual desktops. A window keeps the virtual desktop it was on, so
// showing it again from the tray leaves it, and the dialogs it opens, out of
// sight on the old one. On macOS, ActiveSpace.h does this for Spaces.

// Moves the window to the virtual desktop the user is looking at, and
// activates it there if it moved. Call it once the window shows. Windows shows
// every virtual desktop on all monitors at once, so there is one current
// desktop; it is read from another application's window on it. Elsewhere it
// does nothing.
void moveToCurrentDesktop(QWidget *window);

// Once, after the QApplication exists. On Windows each dialog opens on the
// virtual desktop and on the monitor of the window that owns it, centred on
// it (DialogPlace.h). Elsewhere it does nothing.
void installDialogPlacement();

} // namespace iec::platform
