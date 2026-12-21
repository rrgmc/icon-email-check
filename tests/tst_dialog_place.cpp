// Where a dialog opens: centred on its window, inside that window's screen.
#include "ui/DialogPlace.h"

#include <QTest>

using namespace iec;

class TestDialogPlace : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void centresOnTheWindow()
    {
        const QRect available(0, 0, 1920, 1040);
        const QPoint place = centredOnWindow(QRect(100, 100, 800, 600), QSize(400, 300), QMargins(8, 31, 8, 8), available);
        // The frame is 416 x 339; the window's centre is (499, 399).
        QCOMPARE(place, QPoint(499 - 208, 399 - 169));
    }

    // A window near the edge of its screen: the dialog stays on that screen,
    // not half on the next one.
    void staysInsideTheScreen()
    {
        const QRect available(1920, 0, 1920, 1040);
        const QPoint place = centredOnWindow(QRect(3500, 800, 400, 300), QSize(500, 400), QMargins(), available);
        QCOMPARE(place, QPoint(1920 + 1920 - 500, 1040 - 400));
    }

    // A screen left of and above the primary one has negative coordinates.
    void worksOnAScreenAtNegativeCoordinates()
    {
        const QRect available(-2560, -400, 2560, 1400);
        const QPoint place = centredOnWindow(QRect(-3000, -800, 400, 300), QSize(300, 200), QMargins(), available);
        QCOMPARE(place, QPoint(-2560, -400));
        const QPoint centred = centredOnWindow(QRect(-1500, 0, 600, 400), QSize(300, 200), QMargins(), available);
        // The window's centre is (-1200, 199).
        QCOMPARE(centred, QPoint(-1200 - 150, 199 - 100));
    }

    // A dialog larger than the screen keeps its top-left corner, and so its
    // title bar, on it.
    void keepsTheTitleBarOfALargeDialogOnScreen()
    {
        const QRect available(0, 0, 1280, 720);
        const QPoint place = centredOnWindow(QRect(0, 0, 1280, 720), QSize(1600, 900), QMargins(8, 31, 8, 8), available);
        QCOMPARE(place, available.topLeft());
    }
};

QTEST_APPLESS_MAIN(TestDialogPlace)
#include "tst_dialog_place.moc"
