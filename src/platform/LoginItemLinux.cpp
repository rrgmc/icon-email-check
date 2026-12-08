#include "platform/LoginItem.h"

// Linux: an XDG autostart file. macOS has its own in LoginItemMac.mm, Windows in LoginItemWin.cpp.

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

namespace iec::platform::loginitem {

namespace {

// The XDG autostart file. See the Desktop Application Autostart Specification.
QString autostartFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
        + QStringLiteral("/autostart/icon-email-check.desktop");
}

} // namespace

bool isSupported() { return true; }

bool isEnabled() { return QFileInfo::exists(autostartFile()); }

bool setEnabled(bool enabled, QString *error)
{
    const QString path = autostartFile();
    if (!enabled) {
        if (QFile::exists(path) && !QFile::remove(path)) {
            *error = QCoreApplication::translate("LoginItem", "%1 could not be removed.").arg(path);
            return false;
        }
        return true;
    }
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (file.open(QIODevice::WriteOnly)) {
        const QString exe = QCoreApplication::applicationFilePath();
        const QString text = QStringLiteral("[Desktop Entry]\n"
                                            "Type=Application\n"
                                            "Name=Icon Email Check\n"
                                            "Exec=\"%1\" --hidden\n"
                                            "Icon=icon-email-check\n"
                                            "Terminal=false\n"
                                            "X-GNOME-Autostart-enabled=true\n")
                                 .arg(exe);
        file.write(text.toUtf8());
        if (file.commit())
            return true;
    }
    *error = QCoreApplication::translate("LoginItem", "%1 could not be written.").arg(path);
    return false;
}

bool needsApproval() { return false; }

void openSystemSettings() {}

void whenLaunched(std::function<void(bool)> callback) { callback(false); }

} // namespace iec::platform::loginitem
