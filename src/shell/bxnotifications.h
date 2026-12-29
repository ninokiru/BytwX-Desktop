#pragma once

// BytwX::NotificationServer — org.freedesktop.Notifications implementation
// (M3.7). Real D-Bus service on the session bus: any application can send
// notifications; the shell shows banners and keeps history.
//
// Implements: Notify, CloseNotification, GetCapabilities,
// GetServerInformation + signals NotificationClosed / ActionInvoked.
// History persistence and do-not-disturb live in QML state via the
// notificationArrived signal.

#include <QDBusContext>
#include <QObject>
#include <QStringList>
#include <QVariantMap>

namespace BytwX {

class NotificationServer : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")

public:
    explicit NotificationServer(QObject* parent = nullptr);

    Q_INVOKABLE bool registerService();

    Q_INVOKABLE void emitAction(uint id, const QString& actionKey);
    Q_INVOKABLE QVariantList loadHistory() const;
    Q_INVOKABLE void saveHistory(const QVariantList& history) const;
    // QML entry point (QML lookup is case-sensitive; CloseNotification is the
    // D-Bus slot name — this wrapper keeps the FDO interface untouched).
    Q_INVOKABLE void closeNotification(uint id) { CloseNotification(id); }

public slots:
    // org.freedesktop.Notifications
    uint Notify(const QString& app_name, uint replaces_id, const QString& app_icon,
                const QString& summary, const QString& body,
                const QStringList& actions, const QVariantMap& hints, int expire_timeout);
    void CloseNotification(uint id);
    QStringList GetCapabilities() const;
    QVariantMap GetServerInformation() const;

signals:
    // org.freedesktop.Notifications signals
    void NotificationClosed(uint id, uint reason);
    void ActionInvoked(uint id, const QString& action_key);

    // Internal bridge to QML (banner + history).
    void notificationArrived(uint id, const QString& appName, const QString& summary,
                             const QString& body, const QStringList& actions);

private:
    uint m_nextId = 1;
};

} // namespace BytwX
