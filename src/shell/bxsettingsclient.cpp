#include "bxsettingsclient.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QDBusServiceWatcher>

namespace BytwX {

static const QString kService = QStringLiteral("org.bytwx.Settings");
static const QString kPath = QStringLiteral("/org/bytwx/Settings");
static const QString kInterface = QStringLiteral("org.bytwx.Settings.v1");

SettingsClient::SettingsClient(QObject* parent)
    : QObject(parent) {
    auto* watcher = new QDBusServiceWatcher(
        kService, QDBusConnection::sessionBus(),
        QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration,
        this);
    connect(watcher, &QDBusServiceWatcher::serviceRegistered,
            this, &SettingsClient::refreshConnectionState);
    connect(watcher, &QDBusServiceWatcher::serviceUnregistered,
            this, &SettingsClient::refreshConnectionState);
    refreshConnectionState();
}

void SettingsClient::refreshConnectionState() {
    const bool registered = QDBusConnection::sessionBus().interface()->isServiceRegistered(kService);
    if (registered == m_connected) {
        if (registered) {
            fetchAll();
        }
        return;
    }
    m_connected = registered;
    emit connectedChanged();
    if (m_connected) {
        connectChangedSignal();
        fetchAll();
    } else {
        m_cache.clear();
    }
}

void SettingsClient::connectChangedSignal() {
    QDBusConnection::sessionBus().connect(
        kService, kPath, kInterface, QStringLiteral("Changed"), this,
        SLOT(onSettingsChanged(QString,QDBusVariant)));
}

void SettingsClient::onSettingsChanged(const QString& key, const QDBusVariant& value) {
    m_cache.insert(key, value.variant());
    emit valuesChanged();
}

QVariant SettingsClient::value(const QString& key, const QVariant& fallback) const {
    return m_cache.value(key, fallback);
}

void SettingsClient::setValue(const QString& key, const QVariant& value) {
    if (!m_connected) {
        return;
    }
    QDBusMessage call = QDBusMessage::createMethodCall(
        kService, kPath, kInterface, QStringLiteral("Set"));
    // QVariant::fromValue: QDBusVariant→QVariant implicit conversion is not
    // guaranteed across Qt point releases (apt 6.10 rejects `msg << QDBusVariant`).
    call << key << QVariant::fromValue(QDBusVariant(value));
    QDBusPendingCall pending = QDBusConnection::sessionBus().asyncCall(call);
    auto* watcher = new QDBusPendingCallWatcher(pending, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this, key](QDBusPendingCallWatcher* w) {
                QDBusPendingReply<> reply = *w;
                if (reply.isError()) {
                    qWarning() << "Settings Set failed for" << key << reply.error().message();
                }
                w->deleteLater();
            });
}

void SettingsClient::fetchAll() {
    QDBusMessage call = QDBusMessage::createMethodCall(
        kService, kPath, kInterface, QStringLiteral("GetAll"));
    QDBusPendingCall pending = QDBusConnection::sessionBus().asyncCall(call);
    auto* watcher = new QDBusPendingCallWatcher(pending, this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this,
            [this](QDBusPendingCallWatcher* w) {
                QDBusPendingReply<QVariantMap> reply = *w;
                if (!reply.isError()) {
                    m_cache = reply.value();
                    emit valuesChanged();
                }
                w->deleteLater();
            });
}

} // namespace BytwX
