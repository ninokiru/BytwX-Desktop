#pragma once

// BytwX::LogindClient — monitors systemd-logind for session lock/unlock events.
// Emits sessionLocked(bool) signal when the session is locked or unlocked.
//
// D-Bus interface: org.freedesktop.login1.Session
//   - Properties: Locked (bool)
//   - Signals: Lock, Unlock

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QObject>

namespace BytwX {

class LogindClient : public QObject {
    Q_OBJECT

public:
    explicit LogindClient(QObject* parent = nullptr);

    bool isLocked() const;

public slots:
    void refresh(); // Re-read Locked property from logind

signals:
    void sessionLocked(bool locked);

private slots:
    void onPropertiesChanged(const QString& interface, const QVariantMap& changed, const QStringList& invalidated);
    void onSessionMessage(const QDBusMessage& msg);

private:
    QString m_sessionPath;
    bool m_locked = false;
    QDBusConnection m_conn;
};

} // namespace BytwX