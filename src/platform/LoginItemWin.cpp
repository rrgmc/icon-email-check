#include "platform/LoginItem.h"

// Windows: the per-user Run key. macOS has its own in LoginItemMac.mm, Linux in LoginItemLinux.cpp.

#include <QCoreApplication>
#include <QDir>
#include <QSettings>

namespace iec::platform::loginitem {

namespace {

const QString runKey = QStringLiteral("HKEY_CURRENT_USER\\Software\\Microsoft\\Windows\\CurrentVersion\\Run");
const QString valueName = QStringLiteral("IconEmailCheck");

} // namespace

bool isSupported() { return true; }

bool isEnabled() { return QSettings(runKey, QSettings::NativeFormat).contains(valueName); }

bool setEnabled(bool enabled, QString *error)
{
    QSettings run(runKey, QSettings::NativeFormat);
    if (enabled) {
        const QString exe = QDir::toNativeSeparators(QCoreApplication::applicationFilePath());
        run.setValue(valueName, QStringLiteral("\"%1\" --hidden").arg(exe));
    } else {
        run.remove(valueName);
    }
    run.sync();
    if (run.status() != QSettings::NoError) {
        *error = QCoreApplication::translate("LoginItem", "The registry could not be written.");
        return false;
    }
    return true;
}

bool needsApproval() { return false; }

void openSystemSettings() {}

void whenLaunched(std::function<void(bool)> callback) { callback(false); }

} // namespace iec::platform::loginitem
