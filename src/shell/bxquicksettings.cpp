#include "bxquicksettings.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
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
        const QVariant pct = callDaemon(QStringLiteral("org.bytwx.Power"),
                                        QStringLiteral("BatteryPercent"));
        const QVariant status = callDaemon(QStringLiteral("org.bytwx.Power"),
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
    // NM wireless toggle lives behind the network daemon's Bridge? The
    // daemon exposes WirelessEnabled (read); toggling goes via NM directly
    // from the daemon — added as SetWirelessEnabled in a follow-up. Honest
    // state only: no-op when unsupported.
    Q_UNUSED(enabled);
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

void QuickSettings::setDoNotDisturb(bool enabled) {
    m_doNotDisturb = enabled;
    emit dndChanged();
}

} // namespace BytwX
