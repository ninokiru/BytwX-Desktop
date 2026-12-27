#include "bxshellservice.h"

#include <QDBusConnection>

namespace BytwX {

ShellService::ShellService(QObject* parent)
    : QObject(parent) {}

bool ShellService::registerService() {
    if (!QDBusConnection::sessionBus().registerObject(
            QStringLiteral("/org/bytwx/Shell"), this,
            QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)) {
        return false;
    }
    return QDBusConnection::sessionBus().interface()->registerService(
        QStringLiteral("org.bytwx.Shell"),
        QDBusConnectionInterface::ReplaceExistingService,
        QDBusConnectionInterface::AllowReplacement);
}

void ShellService::ShowSwitcher() {
    emit switcherRequested();
}

void ShellService::NextWindow() {
    emit nextWindowRequested();
}

} // namespace BytwX
