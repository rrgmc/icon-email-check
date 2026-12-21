// MainWindow on the offscreen platform: hiding to the tray and coming back.
// The settings go to a temporary folder.
#include "Settings.h"
#include "accounts/SecretStore.h"
#include "mail/MailMonitor.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QScreen>
#include <QSettings>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace iec;

class TestMainWindow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_settingsDir.isValid());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settingsDir.path());
        QApplication::setOrganizationName(QStringLiteral("iec-tests"));
        QApplication::setApplicationName(QStringLiteral("tst_main_window"));
    }

    void init()
    {
        QSettings().clear();
        m_monitor = std::make_unique<MailMonitor>(&m_secrets, [] { return gmail::OAuthClient{}; });
        m_window = std::make_unique<MainWindow>(&m_settings, &m_secrets, m_monitor.get());
        m_window->setTrayPresent(true);
    }

    void cleanup()
    {
        m_window.reset();
        m_monitor.reset();
    }

    // The system moves a hidden window when its monitor leaves, and does not
    // move it back when the monitor returns: the window comes back where it
    // was hidden.
    void comesBackWhereItWasHidden()
    {
        MainWindow &window = *m_window;
        window.showAndRaise();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const QRect screen = window.screen()->availableGeometry();
        window.setGeometry(QRect(screen.topLeft() + QPoint(40, 30), window.size()));
        const QRect before = window.geometry();

        window.close();
        QVERIFY(!window.isVisible());
        window.move(before.topLeft() + QPoint(25, 15));
        QVERIFY(window.geometry() != before);

        window.showAndRaise();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QCOMPARE(window.geometry(), before);
    }

    // A maximised window comes back maximised, and keeps the place it is
    // restored to.
    void comesBackMaximised()
    {
        MainWindow &window = *m_window;
        window.showAndRaise();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        const QRect screen = window.screen()->availableGeometry();
        window.setGeometry(QRect(screen.topLeft() + QPoint(40, 30), window.size()));
        const QRect normal = window.geometry();
        window.showMaximized();
        QTRY_VERIFY(window.isMaximized());

        window.hideToTray();
        QVERIFY(!window.isVisible());
        window.setWindowState(Qt::WindowNoState);
        window.move(normal.topLeft() + QPoint(25, 15));

        window.showAndRaise();
        QVERIFY(QTest::qWaitForWindowExposed(&window));
        QTRY_VERIFY(window.isMaximized());
        QCOMPARE(window.normalGeometry(), normal);
    }

    // The saved place is restored when the window first shows, not when it
    // is made: started hidden at sign-in, a monitor may still be missing.
    void restoresItsPlaceOnTheFirstShow()
    {
        m_window->showAndRaise();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        const QRect screen = m_window->screen()->availableGeometry();
        m_window->setGeometry(QRect(screen.topLeft() + QPoint(60, 50), m_window->size()));
        const QRect saved = m_window->geometry();
        m_window->saveState();

        m_window = std::make_unique<MainWindow>(&m_settings, &m_secrets, m_monitor.get());
        QVERIFY(m_window->geometry() != saved);
        m_window->showAndRaise();
        QVERIFY(QTest::qWaitForWindowExposed(m_window.get()));
        QCOMPARE(m_window->geometry(), saved);
    }

private:
    QTemporaryDir m_settingsDir;
    Settings m_settings;
    SecretStore m_secrets;
    std::unique_ptr<MailMonitor> m_monitor;
    std::unique_ptr<MainWindow> m_window;
};

QTEST_MAIN(TestMainWindow)
#include "tst_main_window.moc"
