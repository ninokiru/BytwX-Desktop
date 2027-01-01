#include "bxlogindclient.h"

#include <QCoreApplication>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QDBusVariant>
#include <QDebug>

namespace BytwX {

LogindClient::LogindClient(QObject* parent)
    : QObject(parent)
    // systemd-logind publishes org.freedesktop.login1 on the SYSTEM bus —
    // the session bus has no such service (P0 review fix).
    , m_conn(QDBusConnection::systemBus())
{
    // Find our session path from XDG_SESSION_PATH or query logind
    QByteArray sessionPath = qgetenv("XDG_SESSION_PATH");
    if (sessionPath.isEmpty()) {
        // Fallback: query org.freedesktop.login1.Session.GetSessionByPID for our PID
        QDBusInterface mgr("org.freedesktop.login1", "/org/freedesktop/login1",
                           "org.freedesktop.login1.Manager", m_conn);
        QDBusMessage reply = mgr.call("GetSessionByPID", QVariant::fromValue(static_cast<qlonglong>(QCoreApplication::applicationPid())));
        if (reply.type() == QDBusMessage::ReplyMessage && !reply.arguments().isEmpty()) {
            sessionPath = reply.arguments().first().toString().toUtf8();
        }
    }

    if (sessionPath.isEmpty()) {
        qWarning() << "LogindClient: could not determine session path";
        return;
    }

    m_sessionPath = QString::fromUtf8(sessionPath);

    // Monitor PropertiesChanged on the session object
    m_conn.connect(
        "org.freedesktop.login1", m_sessionPath,
        "org.freedesktop.DBus.Properties", "PropertiesChanged",
        this, SLOT(onPropertiesChanged(QString,QVariantMap,QStringList))
    );

    // Monitor Lock/Unlock signals (alternative to PropertiesChanged)
    m_conn.connect(
        "org.freedesktop.login1", m_sessionPath,
        "org.freedesktop.login1.Session", "Lock",
        this, SLOT(onSessionMessage(QDBusMessage))
    );
    m_conn.connect(
        "org.freedesktop.login1", m_sessionPath,
        "org.freedesktop.login1.Session", "Unlock",
        this, SLOT(onSessionMessage(QDBusMessage))
    );

    // Initial read
    refresh();
}

bool LogindClient::isLocked() const
{
    return m_locked;
}

void LogindClient::refresh()
{
    if (m_sessionPath.isEmpty()) return;

    QDBusInterface session("org.freedesktop.login1", m_sessionPath,
                           "org.freedesktop.login1.Session", m_conn);
    if (!session.isValid()) {
        qWarning() << "LogindClient: session interface not valid";
        return;
    }

    QVariant lockedVar = session.property("Locked");
    if (lockedVar.isValid()) {
        bool newLocked = lockedVar.toBool();
        if (newLocked != m_locked) {
            m_locked = newLocked;
            emit sessionLocked(m_locked);
        }
    }
}

void LogindClient::onPropertiesChanged(const QString& interface, const QVariantMap& changed, const QStringList& invalidated)
{
    Q_UNUSED(invalidated)
    if (interface != "org.freedesktop.login1.Session") return;

    if (changed.contains("Locked")) {
        bool newLocked = changed.value("Locked").toBool();
        if (newLocked != m_locked) {
            m_locked = newLocked;
            emit sessionLocked(m_locked);
        }
    }
}

void LogindClient::onSessionMessage(const QDBusMessage& msg)
{
    if (msg.type() == QDBusMessage::SignalMessage) {
        if (msg.member() == "Lock") {
            m_locked = true;
            emit sessionLocked(true);
        } else if (msg.member() == "Unlock") {
            m_locked = false;
            emit sessionLocked(false);
        }
    }
}

} // namespace BytwX