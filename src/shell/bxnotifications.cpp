#include "bxnotifications.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>

namespace BytwX {

NotificationServer::NotificationServer(QObject* parent)
    : QObject(parent) {}

bool NotificationServer::registerService() {
    auto* iface = QDBusConnection::sessionBus().interface();
    // Replace any previous owner (e.g. a stale daemon) — the shell owns
    // notification display for the session.
    if (!QDBusConnection::sessionBus().registerObject(
            QStringLiteral("/org/freedesktop/Notifications"), this,
            QDBusConnection::ExportAllSlots | QDBusConnection::ExportAllSignals)) {
        qWarning() << "failed to register notifications object";
        return false;
    }
    return iface->registerService(
        QStringLiteral("org.freedesktop.Notifications"),
        QDBusConnectionInterface::ReplaceExistingService,
        QDBusConnectionInterface::AllowReplacement);
}

void NotificationServer::emitAction(uint id, const QString& actionKey) {
    emit ActionInvoked(id, actionKey);
}

uint NotificationServer::Notify(const QString& app_name, uint replaces_id,
                                const QString& app_icon, const QString& summary,
                                const QString& body, const QStringList& actions,
                                const QVariantMap& hints, int expire_timeout) {
    Q_UNUSED(app_icon);
    Q_UNUSED(hints);
    Q_UNUSED(expire_timeout);

    const uint id = replaces_id != 0 ? replaces_id : m_nextId++;
    if (replaces_id == 0) {
        ++m_nextId;
    }
    emit notificationArrived(id, app_name, summary, body, actions);
    return id;
}

void NotificationServer::CloseNotification(uint id) {
    // 3 = ClosedReason: closed by a call to CloseNotification.
    emit NotificationClosed(id, 3);
}

QStringList NotificationServer::GetCapabilities() const {
    return {QStringLiteral("actions"), QStringLiteral("body")};
}

QVariantMap NotificationServer::GetServerInformation() const {
    return {
        {QStringLiteral("name"), QStringLiteral("BytwX Shell")},
        {QStringLiteral("vendor"), QStringLiteral("BytwX")},
        {QStringLiteral("version"), QStringLiteral("0.1.0")},
        {QStringLiteral("spec_version"), QStringLiteral("1.2")},
    };
}

} // namespace BytwX
