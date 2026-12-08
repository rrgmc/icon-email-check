#pragma once

#include <shared/update_check.h>

#include <QObject>
#include <QPointer>
#include <QTimer>

#include <optional>

class QMessageBox;

namespace iec {

class MainWindow;
class Settings;

// Tells the user when a newer Icon Email Check is released, through
// shared::update_check (from personal-ai-shared) and the update.json that each
// release attaches. It only tells: the user downloads the new version.
//
// Automatic checks run at most once a day, while Settings::checkForUpdates is
// on, and stay silent unless they find a newer version. Then available() is
// emitted, and App shows a notification and a tray menu entry that opens the
// notice. "Check for Updates…" runs a check at once and always answers. The
// last check and a skipped version are in QSettings under updates/.
class UpdateNotifier : public QObject
{
    Q_OBJECT

public:
    UpdateNotifier(Settings *settings, MainWindow *window, QObject *parent = nullptr);

    // The first check 10 seconds after start-up, then one every 6 hours.
    void start();
    // Checks now, ignoring the setting, the daily limit and a skipped version.
    void checkNow();

    // The newer version found and not skipped, or nullopt.
    const std::optional<shared::update_check::Update> &update() const { return m_update; }
    // Shows the window and the notice about update(), if there is one.
    void showNotice();

    // GitHub's latest release of rrgmc/icon-email-check, or IEC_UPDATE_URL:
    // a manifest URL or a file, for testing.
    static QUrl manifestUrl();

signals:
    // A newer version was found, or the one found was skipped (update() is
    // then nullopt).
    void changed();

private:
    void checkAutomatically();
    void check(shared::update_check::Trigger trigger);
    void onFinished(const shared::update_check::Result &result);
    void showMessage(const QString &text, bool warning);

    Settings *m_settings;
    MainWindow *m_window;
    shared::update_check::Checker *m_checker = nullptr;
    QTimer m_timer;
    bool m_manual = false;  // the running check was asked for
    std::optional<shared::update_check::Update> m_update;
    QPointer<QMessageBox> m_notice;
};

} // namespace iec
