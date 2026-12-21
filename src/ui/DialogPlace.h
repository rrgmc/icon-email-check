#pragma once

#include <QMargins>
#include <QPoint>
#include <QRect>
#include <QSize>

namespace iec {

// The top-left corner of a dialog's frame, centred on its window's frame and
// kept inside available, the free area of the screen that holds the window.
// size is the dialog without its frame, frame the frame's width on each side.
// A dialog larger than available keeps its top-left corner inside.
QPoint centredOnWindow(const QRect &window, const QSize &size, const QMargins &frame, const QRect &available);

} // namespace iec
