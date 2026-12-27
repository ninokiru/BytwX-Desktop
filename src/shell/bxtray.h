#pragma once

// BytwX::TrayModel — StatusNotifierItem (FDO) system tray client (M3.3).
// Watches org.kde.StatusNotifierWatcher, lists registered items with real
// icon data (IconName → theme lookup, or IconPixmap), and activates items on
// click. Menu interaction via DBusMenu is a follow-up; display + activate
// are real.

#include <QAbstractListModel>
#include <QDBusConnection>
#include <QDBusArgument>
#include <QImage>
#include <QObject>

#include <optional>
#include <QVariantMap>

namespace BytwX {

struct TrayItem {
    QString service;     // D-Bus bus name owner
    QString path;        // object path
    QString title;
    QString iconName;
    QImage iconPixmap;
};

class TrayModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles { TitleRole = Qt::UserRole + 1, IconNameRole, IconPixmapRole, ServiceRole };

    explicit TrayModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] int count() const { return static_cast<int>(m_items.size()); }

    Q_INVOKABLE void activate(int row);
    Q_INVOKABLE void refresh();

signals:
    void countChanged();
    void itemRegistered();
    void itemUnregistered();

private slots:
    void onItemRegistered(const QString& service, const QDBusObjectPath& path);
    void onItemUnregistered(const QString& service, const QDBusObjectPath& path);
    void onServiceOwnerChanged(const QString& name, const QString& oldOwner,
                               const QString& newOwner);

private:
    void scanRegisteredItems();
    std::optional<TrayItem> fetchItem(const QString& service, const QString& path) const;
    void removeByService(const QString& service);

    QVector<TrayItem> m_items;
};

} // namespace BytwX
