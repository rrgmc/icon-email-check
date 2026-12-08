#include "ui/UpdateNotifier.h"

#include "Settings.h"
#include "ui/MainWindow.h"

#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>

namespace iec {

namespace uc = shared::update_check;

namespace {

constexpr auto StartDelay = std::chrono::seconds(10);  // keep start-up quick
constexpr auto RecheckInterval = std::chrono::hours(6);  // the checker allows one a day

const QString LastCheckKey = QStringLiteral("updates/lastCheck");
const QString SkippedKey = QStringLiteral("updates/skippedVersion");

} // namespace

UpdateNotifier::UpdateNotifier(Settings *settings, MainWindow *window, QObject *parent)
    : QObject(parent)
    , m_settings(settings)
    , m_window(window)
{
    // Field by field: GCC warns about the fields a designated initializer leaves out.
    uc::Checker::Options options;
    options.appName = QStringLiteral("icon-email-check");
    options.currentVersion = QApplication::applicationVersion();
    options.manifestUrl = manifestUrl();
    m_checker = new uc::Checker(std::move(options), this);
    connect(m_checker, &uc::Checker::finished, this, &UpdateNotifier::onFinished);
    m_timer.setInterval(RecheckInterval);
    connect(&m_timer, &QTimer::timeout, this, &UpdateNotifier::checkAutomatically);
}

QUrl UpdateNotifier::manifestUrl()
{
    const QString overrideUrl = qEnvironmentVariable("IEC_UPDATE_URL");
    if (overrideUrl.isEmpty())
        return uc::manifestUrl(u"rrgmc", u"icon-email-check");
    // A URL, or a path to a manifest file (which need not exist yet).
    return QUrl::fromUserInput(overrideUrl, QDir::currentPath(), QUrl::AssumeLocalFile);
}

void UpdateNotifier::start()
{
    QTimer::singleShot(StartDelay, this, &UpdateNotifier::checkAutomatically);
    m_timer.start();
}

void UpdateNotifier::checkAutomatically() { check(uc::Trigger::Automatic); }

void UpdateNotifier::checkNow()
{
    m_manual = true;
    if (m_checker->isRunning())
        return;  // its result answers this request too
    check(uc::Trigger::Manual);
}

void UpdateNotifier::check(uc::Trigger trigger)
{
    QSettings settings;
    const uc::State state{m_settings->checkForUpdates(), settings.value(LastCheckKey).toDateTime(),
                          settings.value(SkippedKey).toString()};
    m_checker->check(state, trigger);
}

void UpdateNotifier::onFinished(const uc::Result &result)
{
    const bool manual = std::exchange(m_manual, false);
    if (result.state.lastCheck.isValid())
        QSettings().setValue(LastCheckKey, result.state.lastCheck);

    if (result.outcome == uc::Result::Outcome::UpdateAvailable) {
        m_update = result.update;
        emit changed();
        if (manual)
            showNotice();
        return;
    }
    // Automatic checks stay quiet; an asked-for check always answers.
    if (!manual)
        return;
    const QString app = QApplication::applicationDisplayName();
    if (result.outcome == uc::Result::Outcome::Failed)
        showMessage(tr("%1 could not check for a new version: %2").arg(app, result.error), true);
    else
        showMessage(tr("%1 %2 is the latest version.").arg(app, QApplication::applicationVersion()), false);
}

void UpdateNotifier::showMessage(const QString &text, bool warning)
{
    m_window->showAndRaise();
    if (m_notice)
        m_notice->close();
    // Not modal, like the notice: the window stays usable.
    auto *box = new QMessageBox(warning ? QMessageBox::Warning : QMessageBox::Information,
                                tr("Check for Updates"), text, QMessageBox::Ok, m_window);
    box->setObjectName(QStringLiteral("updateMessage"));
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setWindowModality(Qt::NonModal);
    m_notice = box;
    box->show();
}

void UpdateNotifier::showNotice()
{
    if (!m_update)
        return;
    m_window->showAndRaise();
    if (m_notice)
        m_notice->close();

    const uc::Update update = *m_update;
    const QString app = QApplication::applicationDisplayName();
    // Not modal: the user may keep working and answer later.
    auto *box = new QMessageBox(m_window);
    box->setObjectName(QStringLiteral("updateNotice"));  // macOS shows no title to find it by
    box->setAttribute(Qt::WA_DeleteOnClose);
    box->setWindowModality(Qt::NonModal);
    box->setIcon(QMessageBox::Information);
    box->setWindowTitle(tr("New Version"));
    box->setText(tr("%1 %2 is available. You have %3.").arg(app, update.version, QApplication::applicationVersion()));
    box->setInformativeText(update.asset ? tr("Download the new version now?") : tr("Open the release page now?"));
    if (!update.notes.isEmpty())
        box->setDetailedText(update.notes);
    QPushButton *download = box->addButton(update.asset ? tr("&Download") : tr("&Open"), QMessageBox::AcceptRole);
    QPushButton *skip = box->addButton(tr("&Skip This Version"), QMessageBox::DestructiveRole);
    box->addButton(tr("&Later"), QMessageBox::RejectRole);
    box->setDefaultButton(download);

    const QUrl url = update.asset ? update.asset->url : update.url;
    connect(box, &QMessageBox::buttonClicked, this, [this, download, skip, url, version = update.version](auto *button) {
        if (button == download) {
            QDesktopServices::openUrl(url);
        } else if (button == skip) {
            QSettings().setValue(SkippedKey, version);
            m_update.reset();
            emit changed();
        }
    });
    m_notice = box;
    box->show();
}

} // namespace iec
