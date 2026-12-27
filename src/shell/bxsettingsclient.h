#pragma once

// BytwX::SettingsClient — typed QML wrapper over org.bytwx.Settings.v1
// (API.md L3). QML never calls D-Bus directly (ARCHITECTURE.md §3.2).
//
// Degrades gracefully when the daemon is absent: connected == false and
// callers get their fallback values. Reconnects on service owner changes.

#include <QDBusPendingCallWatcher>
#include <QDBusVariant>
#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantMap>

namespace BytwX {

class SettingsClient : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    // Bindings must read through `values` so they re-evaluate on change;
    // value(key, fallback) is for one-shot reads (ARCHITECTURE.md §3.2).
    Q_PROPERTY(QVariantMap values READ values NOTIFY valuesChanged)

public:
    explicit SettingsClient(QObject* parent = nullptr);

    [[nodiscard]] bool connected() const { return m_connected; }
    [[nodiscard]] QVariantMap values() const { return m_cache; }

    Q_INVOKABLE QVariant value(const QString& key, const QVariant& fallback) const;
    Q_INVOKABLE void setValue(const QString& key, const QVariant& value);

signals:
    void connectedChanged();
    void valuesChanged();

private slots:
    void onSettingsChanged(const QString& key, const QDBusVariant& value);

private:
    void refreshConnectionState();
    void fetchAll();
    void connectChangedSignal();

    QVariantMap m_cache;
    bool m_connected = false;
};

} // namespace BytwX
