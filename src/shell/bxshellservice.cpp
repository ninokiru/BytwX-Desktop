#include "bxshellservice.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>

namespace BytwX {

ShellService::ShellService(QObject* parent)
    : QObject(parent)
    , m_logind(new LogindClient(this))
{
    connect(m_logind, &LogindClient::sessionLocked, this, &ShellService::onSessionLocked);
}

bool ShellService::sessionLocked() const
{
    return m_logind->isLocked();
}

void ShellService::onSessionLocked(bool locked)
{
    emit sessionLockedChanged(locked);
}

bool ShellService::registerService() {
    if (!QDBusConnection::sessionBus().registerObject(
            QStringLiteral("/org/bytwx/Shell"), this,
            QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)) {
        return false;
    }
    const auto reply = QDBusConnection::sessionBus().interface()->registerService(
        QStringLiteral("org.bytwx.Shell"),
        QDBusConnectionInterface::ReplaceExistingService,
        QDBusConnectionInterface::AllowReplacement);
    return reply.isValid() && reply.value() == QDBusConnectionInterface::ServiceRegistered;
}

void ShellService::ShowSwitcher() {
    emit switcherRequested();
}

void ShellService::NextWindow() {
    emit nextWindowRequested();
}

void ShellService::ShowOverview() {
    emit overviewRequested();
}

void ShellService::CloseOverview() {
    emit overviewDismissed();
}

} // namespace BytwX
