#pragma once

// BytwX::QuickSettings — typed platform state for the quick settings panel
// (M3.6). Reads/writes go to BytwX platform daemons only
// (org.bytwx.Power/Display/Network/Bluetooth.v1). Values degrade to defaults
// with connected=false when daemons are absent (honest states, no fakes).

#include <QObject>
#include <QString>
#include <QVariant>

namespace BytwX {

class QuickSettings : public QObject {
    Q_OBJECT
    // Battery (org.bytwx.Power.v1)
    Q_PROPERTY(int batteryPercent READ batteryPercent NOTIFY batteryChanged)
    Q_PROPERTY(QString batteryStatus READ batteryStatus NOTIFY batteryChanged)
    // Display (org.bytwx.Display.v1)
    Q_PROPERTY(int brightness READ brightness NOTIFY brightnessChanged)
    Q_PROPERTY(bool hasBacklight READ hasBacklight NOTIFY brightnessChanged)
    // Network (org.bytwx.Network.v1)
    Q_PROPERTY(bool wirelessEnabled READ wirelessEnabled NOTIFY networkChanged)
    // Bluetooth (org.bytwx.Bluetooth.v1)
    Q_PROPERTY(bool bluetoothPowered READ bluetoothPowered NOTIFY bluetoothChanged)
    Q_PROPERTY(bool bluetoothAvailable READ bluetoothAvailable NOTIFY bluetoothChanged)
    // Session-local state
    Q_PROPERTY(bool doNotDisturb READ doNotDisturb WRITE setDoNotDisturb NOTIFY dndChanged)

public:
    explicit QuickSettings(QObject* parent = nullptr);

    [[nodiscard]] int batteryPercent() const { return m_batteryPercent; }
    [[nodiscard]] QString batteryStatus() const { return m_batteryStatus; }
    [[nodiscard]] int brightness() const { return m_brightness; }
    [[nodiscard]] bool hasBacklight() const { return m_hasBacklight; }
    [[nodiscard]] bool wirelessEnabled() const { return m_wirelessEnabled; }
    [[nodiscard]] bool bluetoothPowered() const { return m_bluetoothPowered; }
    [[nodiscard]] bool bluetoothAvailable() const { return m_bluetoothAvailable; }
    [[nodiscard]] bool doNotDisturb() const { return m_doNotDisturb; }

    Q_INVOKABLE void setBrightness(int percent);
    Q_INVOKABLE void setWirelessEnabled(bool enabled);
    Q_INVOKABLE void setBluetoothPowered(bool powered);
    Q_INVOKABLE void setDoNotDisturb(bool enabled);
    // Session power action via org.bytwx.Power daemon (logind bridge, polkit).
    Q_INVOKABLE void suspend();

    Q_INVOKABLE void refresh();

signals:
    void batteryChanged();
    void brightnessChanged();
    void networkChanged();
    void bluetoothChanged();
    void dndChanged();

private:
    static QVariant callDaemonProperty(const QString& service, const QString& name);
    static QVariant callDaemon(const QString& service, const QString& method,
                               const QVariantList& args = {});
    static bool hasService(const QString& service);

    int m_batteryPercent = 100;
    QString m_batteryStatus = QStringLiteral("NotPresent");
    int m_brightness = 80;
    bool m_hasBacklight = false;
    bool m_wirelessEnabled = false;
    bool m_bluetoothPowered = false;
    bool m_bluetoothAvailable = false;
    bool m_doNotDisturb = false;
};

} // namespace BytwX
