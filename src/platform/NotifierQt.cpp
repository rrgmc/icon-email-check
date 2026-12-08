#include "platform/Notifier.h"

// Windows and Linux: the tray icon's messages. macOS has its own in NotifierMac.mm.

#include "platform/Tray.h"

namespace iec::platform {

struct Notifier::Private
{
    Tray *tray = nullptr;
    QString lastId;
};

Notifier::Notifier(Tray *tray, QObject *parent)
    : QObject(parent)
    , d(std::make_unique<Private>())
{
    d->tray = tray;
    connect(tray, &Tray::messageClicked, this, [this] { emit clicked(d->lastId); });
}

Notifier::~Notifier() = default;

void Notifier::show(const QString &title, const QString &text, const QString &id)
{
    d->lastId = id;
    d->tray->showMessage(title, text);
}

} // namespace iec::platform
