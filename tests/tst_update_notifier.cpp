// UpdateNotifier end to end on the offscreen platform: a manifest file stands
// in for the update.json of the latest GitHub release, and the settings go to
// a temporary folder.
#include "Settings.h"
#include "accounts/SecretStore.h"
#include "mail/MailMonitor.h"
#include "ui/MainWindow.h"
#include "ui/UpdateNotifier.h"

#include <QApplication>
#include <QFile>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include <memory>

using namespace iec;

namespace {

const QString LastCheckKey = QStringLiteral("updates/lastCheck");
const QString SkippedKey = QStringLiteral("updates/skippedVersion");

QByteArray manifest(const QString &version)
{
    const QString json = QStringLiteral("{\"schema\":1,\"version\":\"%1\",\"tag\":\"v%1\","
                                        "\"published\":\"2026-12-01T12:00:00Z\",\"prerelease\":false,"
                                        "\"notes\":\"- Something new.\","
                                        "\"url\":\"https://github.com/rrgmc/icon-email-check/releases/tag/v%1\","
                                        "\"assets\":{}}");
    return json.arg(version).toUtf8();
}

QMessageBox *box(const QWidget &window, const QString &name)
{
    for (QMessageBox *b : window.findChildren<QMessageBox *>(name)) {
        if (b->isVisible())
            return b;
    }
    return nullptr;
}

} // namespace

class TestUpdateNotifier : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QVERIFY(m_settingsDir.isValid());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, m_settingsDir.path());
        QApplication::setOrganizationName(QStringLiteral("iec-tests"));
        QApplication::setApplicationName(QStringLiteral("tst_update_notifier"));
        QApplication::setApplicationVersion(QStringLiteral("1.2.0"));
        // The checker reads the URL when it is made, so it is set before any test.
        QVERIFY(m_manifestDir.isValid());
        m_manifestPath = m_manifestDir.filePath(QStringLiteral("update.json"));
        qputenv("IEC_UPDATE_URL", m_manifestPath.toUtf8());
    }

    void init()
    {
        QSettings().clear();
        QFile::remove(m_manifestPath);
        m_monitor = std::make_unique<MailMonitor>(&m_secrets, [] { return gmail::OAuthClient{}; });
        m_window = std::make_unique<MainWindow>(&m_settings, &m_secrets, m_monitor.get());
        m_notifier = std::make_unique<UpdateNotifier>(&m_settings, m_window.get());
    }

    void cleanup()
    {
        m_notifier.reset();
        m_window.reset();
        m_monitor.reset();
    }

    void manifestUrlFromEnvironment()
    {
        QCOMPARE(UpdateNotifier::manifestUrl(), QUrl::fromLocalFile(m_manifestPath));
    }

    void manualCheckShowsTheNewVersion()
    {
        writeManifest(QStringLiteral("1.3.0"));
        QSignalSpy changed(m_notifier.get(), &UpdateNotifier::changed);
        m_notifier->checkNow();
        QVERIFY(changed.wait(5000));
        QVERIFY(m_notifier->update());
        QCOMPARE(m_notifier->update()->version, QStringLiteral("1.3.0"));
        QVERIFY(QSettings().value(LastCheckKey).toDateTime().isValid());

        QMessageBox *notice = box(*m_window, QStringLiteral("updateNotice"));
        QVERIFY(notice);
        QVERIFY(notice->text().contains(QStringLiteral("1.3.0")));
        QCOMPARE(notice->detailedText(), QStringLiteral("- Something new."));
    }

    void skipForgetsTheVersion()
    {
        writeManifest(QStringLiteral("1.3.0"));
        QSignalSpy changed(m_notifier.get(), &UpdateNotifier::changed);
        m_notifier->checkNow();
        QVERIFY(changed.wait(5000));
        QMessageBox *notice = box(*m_window, QStringLiteral("updateNotice"));
        QVERIFY(notice);
        for (QAbstractButton *button : notice->buttons()) {
            if (notice->buttonRole(button) == QMessageBox::DestructiveRole)
                button->click();
        }
        QCOMPARE(changed.count(), 2);
        QVERIFY(!m_notifier->update());
        QCOMPARE(QSettings().value(SkippedKey).toString(), QStringLiteral("1.3.0"));
    }

    void automaticCheckIsSilentWithTheLatestVersion()
    {
        writeManifest(QStringLiteral("1.2.0"));
        QSignalSpy changed(m_notifier.get(), &UpdateNotifier::changed);
        m_notifier->start();
        QVERIFY(QTest::qWaitFor([] { return QSettings().contains(LastCheckKey); }, 15000));
        QCOMPARE(changed.count(), 0);
        QVERIFY(!box(*m_window, QStringLiteral("updateMessage")));
        QVERIFY(!m_window->isVisible());
    }

    void automaticCheckHonoursTheSetting()
    {
        writeManifest(QStringLiteral("1.3.0"));
        m_settings.setCheckForUpdates(false);
        QSignalSpy changed(m_notifier.get(), &UpdateNotifier::changed);
        m_notifier->start();
        QTest::qWait(11000);
        QCOMPARE(changed.count(), 0);
        QVERIFY(!QSettings().contains(LastCheckKey));
    }

    void manualCheckAnswersWhenUpToDate()
    {
        writeManifest(QStringLiteral("1.2.0"));
        m_notifier->checkNow();
        QVERIFY(QTest::qWaitFor([this] { return box(*m_window, QStringLiteral("updateMessage")) != nullptr; }, 5000));
        QVERIFY(box(*m_window, QStringLiteral("updateMessage"))->text().contains(QStringLiteral("latest version")));
        QVERIFY(!m_notifier->update());
    }

    void manualCheckReportsAFailure()
    {
        // No manifest file.
        m_notifier->checkNow();
        QVERIFY(QTest::qWaitFor([this] { return box(*m_window, QStringLiteral("updateMessage")) != nullptr; }, 5000));
        QCOMPARE(box(*m_window, QStringLiteral("updateMessage"))->icon(), QMessageBox::Warning);
    }

private:
    void writeManifest(const QString &version)
    {
        QFile file(m_manifestPath);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(manifest(version));
    }

    QTemporaryDir m_settingsDir;
    QTemporaryDir m_manifestDir;
    QString m_manifestPath;
    Settings m_settings;
    SecretStore m_secrets;
    std::unique_ptr<MailMonitor> m_monitor;
    std::unique_ptr<MainWindow> m_window;
    std::unique_ptr<UpdateNotifier> m_notifier;
};

QTEST_MAIN(TestUpdateNotifier)
#include "tst_update_notifier.moc"
