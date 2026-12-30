#include "bxquicksettings.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusVariant>
#include <QDBusPendingReply>
#include <QTimer>

namespace BytwX {

QuickSettings::QuickSettings(QObject* parent)
    : QObject(parent) {
    // Poll daemon state on a 5s cadence — daemons push changes via their own
    // signals for interactive toggles; polling covers external changes.
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &QuickSettings::refresh);
    timer->start(5000);
    refresh();
}

bool QuickSettings::hasService(const QString& service) {
    return QDBusConnection::sessionBus().interface()->isServiceRegistered(service);
}

QVariant QuickSettings::callDaemonProperty(const QString& service, const QString& name) {
    // zbus daemons expose #[zbus(property)] via org.freedesktop.DBus.Properties,
    // NOT as interface methods. Calling them as methods fails with UnknownMethod.
    QDBusInterface props(service, QStringLiteral("/org/bytwx/") + service.section('.', 2),
                         QStringLiteral("org.freedesktop.DBus.Properties"),
                         QDBusConnection::sessionBus());
    if (!props.isValid()) {
        return {};
    }
    const QDBusMessage reply = props.call(QDBus::Block, QStringLiteral("Get"),
                                          service + QStringLiteral(".v1"), name);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        return {};
    }
    // Get returns a QDBusVariant wrapping the value.
    const QVariant v = reply.arguments().first().value<QDBusVariant>().variant();
    return v;
}

QVariant QuickSettings::callDaemon(const QString& service, const QString& method,
                                   const QVariantList& args) {
    QDBusInterface iface(service, QStringLiteral("/org/bytwx/") + service.section('.', 2),
                         service + QStringLiteral(".v1"), QDBusConnection::sessionBus());
    if (!iface.isValid()) {
        return {};
    }
    QDBusMessage reply = iface.callWithArgumentList(QDBus::Block, method, args);
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
        return {};
    }
    return reply.arguments().first();
}

void QuickSettings::refresh() {
    // Power.
    if (hasService(QStringLiteral("org.bytwx.Power"))) {
        // battery_percent/battery_status are zbus properties — read via Properties.Get.
        const QVariant pct = callDaemonProperty(QStringLiteral("org.bytwx.Power"),
                                                QStringLiteral("BatteryPercent"));
        const QVariant status = callDaemonProperty(QStringLiteral("org.bytwx.Power"),
                                                   QStringLiteral("BatteryStatus"));
        if (pct.isValid() && status.isValid()) {
            m_batteryPercent = pct.toInt();
            m_batteryStatus = status.toString();
            emit batteryChanged();
        }
    }

    // Display/backlight.
    const QVariant devices = callDaemon(QStringLiteral("org.bytwx.Display"),
                                        QStringLiteral("Devices"));
    if (devices.isValid()) {
        const QStringList list = devices.toStringList();
        m_hasBacklight = !list.isEmpty();
        if (m_hasBacklight) {
            const QVariant level = callDaemon(
                QStringLiteral("org.bytwx.Display"), QStringLiteral("GetBrightness"),
                {list.first()});
            if (level.isValid()) {
                m_brightness = level.toInt();
            }
        }
        emit brightnessChanged();
    }

    // Network.
    const QVariant wireless = callDaemon(QStringLiteral("org.bytwx.Network"),
                                         QStringLiteral("WirelessEnabled"));
    if (wireless.isValid()) {
        m_wirelessEnabled = wireless.toBool();
        emit networkChanged();
    }

    // Bluetooth.
    m_bluetoothAvailable = hasService(QStringLiteral("org.bytwx.Bluetooth"));
    if (m_bluetoothAvailable) {
        const QVariant powered = callDaemon(QStringLiteral("org.bytwx.Bluetooth"),
                                            QStringLiteral("AdapterPowered"));
        if (powered.isValid()) {
            m_bluetoothPowered = powered.toBool();
        }
    }
    emit bluetoothChanged();
}

void QuickSettings::setBrightness(int percent) {
    const QVariant devices = callDaemon(QStringLiteral("org.bytwx.Display"),
                                        QStringLiteral("Devices"));
    if (!devices.isValid() || devices.toStringList().isEmpty()) {
        return;
    }
    callDaemon(QStringLiteral("org.bytwx.Display"), QStringLiteral("SetBrightness"),
               {devices.toStringList().first(), percent});
    m_brightness = percent;
    emit brightnessChanged();
}

void QuickSettings::setWirelessEnabled(bool enabled) {
    // org.bytwx.Network.v1 SetWirelessEnabled bridges NetworkManager.
    if (!hasService(QStringLiteral("org.bytwx.Network"))) {
        return;
    }
    callDaemon(QStringLiteral("org.bytwx.Network"),
               QStringLiteral("SetWirelessEnabled"), {enabled});
    refresh();
}

void QuickSettings::setBluetoothPowered(bool powered) {
    if (!hasService(QStringLiteral("org.bytwx.Bluetooth"))) {
        return;
    }
    callDaemon(QStringLiteral("org.bytwx.Bluetooth"), QStringLiteral("SetAdapterPowered"),
               {powered});
    m_bluetoothPowered = powered;
    emit bluetoothChanged();
}

void QuickSettings::suspend() {
    // Session suspend: org.bytwx.Power daemon bridges logind; polkit
    // confirms interactively at the system bus (fail-closed).
    if (!hasService(QStringLiteral("org.bytwx.Power"))) {
        return;
    }
    callDaemon(QStringLiteral("org.bytwx.Power"), QStringLiteral("Suspend"));
}

void QuickSettings::setDoNotDisturb(bool enabled) {
    m_doNotDisturb = enabled;
    emit dndChanged();
}

} // namespace BytwX
