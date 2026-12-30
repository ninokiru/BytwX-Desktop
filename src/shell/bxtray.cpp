#include "bxtray.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusPendingCall>
#include <QDBusVariant>
#include <QVariant>
#include <QVariantList>

namespace BytwX {

static const QString kWatcher = QStringLiteral("org.kde.StatusNotifierWatcher");
static const QString kWatcherPath = QStringLiteral("/StatusNotifierWatcher");
static const QString kWatcherIface = QStringLiteral("org.kde.StatusNotifierWatcher");
static const QString kItemIface = QStringLiteral("org.kde.StatusNotifierItem");

TrayModel::TrayModel(QObject* parent)
    : QAbstractListModel(parent) {
    // sessionBus() returns QDBusConnection by value — auto* cannot deduce it.
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(kWatcher, kWatcherPath, kWatcherIface,
                QStringLiteral("StatusNotifierItemRegistered"),
                this, SLOT(onItemRegistered(QString,QDBusObjectPath)));
    bus.connect(kWatcher, kWatcherPath, kWatcherIface,
                QStringLiteral("StatusNotifierItemUnregistered"),
                this, SLOT(onItemUnregistered(QString,QDBusObjectPath)));
    bus.connect(QString(), QString(), QStringLiteral("org.freedesktop.DBus"),
                QStringLiteral("NameOwnerChanged"),
                this, SLOT(onServiceOwnerChanged(QString,QString,QString)));
    // The watcher itself may appear late.
    connect(bus.interface(), &QDBusConnectionInterface::serviceRegistered,
            this, [this](const QString& s) {
        if (s == kWatcher) refresh();
    });
    refresh();
}

int TrayModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant TrayModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_items.size()) {
        return {};
    }
    const TrayItem& item = m_items.at(index.row());
    switch (role) {
    case TitleRole: return item.title;
    case IconNameRole: return item.iconName;
    case IconPixmapRole: return item.iconPixmap;
    case ServiceRole: return item.service;
    default: return {};
    }
}

QHash<int, QByteArray> TrayModel::roleNames() const {
    return {
        {TitleRole, "title"},
        {IconNameRole, "iconName"},
        {IconPixmapRole, "iconPixmap"},
        {ServiceRole, "service"},
    };
}

std::optional<TrayItem> TrayModel::fetchItem(const QString& service,
                                             const QString& path) const {
    QDBusInterface item(service, path, kItemIface, QDBusConnection::sessionBus());
    if (!item.isValid()) {
        return std::nullopt;
    }
    TrayItem out;
    out.service = service;
    out.path = path;
    out.title = item.property("Title").toString();
    out.iconName = item.property("IconName").toString();

    // IconPixmap: (ii)ay — width, height, row-major ARGB32 bytes.
    const QVariant pixmapVar = item.property("IconPixmap");
    if (pixmapVar.canConvert<QDBusArgument>()) {
        QDBusArgument arg = pixmapVar.value<QDBusArgument>();
        arg.beginArray();
        while (!arg.atEnd()) {
            arg.beginStructure();
            qint32 w = 0, h = 0;
            arg >> w >> h;
            QByteArray bytes;
            arg >> bytes;
            arg.endStructure();
            if (w > 0 && h > 0 && bytes.size() >= w * h * 4) {
                QImage img(reinterpret_cast<const uchar*>(bytes.constData()), w, h,
                           QImage::Format_ARGB32);
                out.iconPixmap = img.copy();
                break; // first provided size wins
            }
            if (w <= 0 || h <= 0) break;
        }
        arg.endArray();
    }

    if (out.title.isEmpty() && out.iconName.isEmpty() && out.iconPixmap.isNull()) {
        return std::nullopt;
    }
    return out;
}

void TrayModel::scanRegisteredItems() {
    QDBusInterface watcher(kWatcher, kWatcherPath, kWatcherIface,
                           QDBusConnection::sessionBus());
    if (!watcher.isValid()) {
        return; // no watcher host yet — nothing to show, honest empty state
    }
    const QVariantList items = watcher.property("RegisteredStatusNotifierItems").toList();
    QVector<TrayItem> fresh;
    for (const QVariant& v : items) {
        const QString full = v.toString(); // "org.example.Service/StatusNotifierItem"
        const int slash = full.indexOf(QLatin1Char('/'));
        if (slash <= 0) continue;
        const QString service = full.left(slash);
        const QString path = full.mid(slash);
        if (auto item = fetchItem(service, path)) {
            fresh.append(*item);
        }
    }
    beginResetModel();
    m_items = fresh;
    endResetModel();
    emit countChanged();
}

void TrayModel::refresh() {
    scanRegisteredItems();
}

void TrayModel::onItemRegistered(const QString& service, const QDBusObjectPath& path) {
    if (auto item = fetchItem(service, path.path())) {
        beginInsertRows({}, static_cast<int>(m_items.size()), static_cast<int>(m_items.size()));
        m_items.append(*item);
        endInsertRows();
        emit countChanged();
    }
}

void TrayModel::onItemUnregistered(const QString& service, const QDBusObjectPath& path) {
    Q_UNUSED(path);
    removeByService(service);
}

void TrayModel::onServiceOwnerChanged(const QString& name, const QString& oldOwner,
                                      const QString& newOwner) {
    if (name == kWatcher) {
        if (newOwner.isEmpty()) {
            // Watcher died — tray items are gone.
            beginResetModel();
            m_items.clear();
            endResetModel();
            emit countChanged();
        } else if (oldOwner.isEmpty()) {
            refresh();
        }
        return;
    }
    if (newOwner.isEmpty() && !oldOwner.isEmpty()) {
        removeByService(name);
    }
}

void TrayModel::removeByService(const QString& service) {
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).service == service) {
            beginRemoveRows({}, i, i);
            m_items.removeAt(i);
            endRemoveRows();
            emit countChanged();
            return;
        }
    }
}

void TrayModel::activate(int row) {
    if (row < 0 || row >= m_items.size()) {
        return;
    }
    const TrayItem& item = m_items.at(row);
    QDBusInterface itemIface(item.service, item.path, kItemIface,
                             QDBusConnection::sessionBus());
    if (itemIface.isValid()) {
        itemIface.asyncCall(QStringLiteral("Activate"));
    }
}

} // namespace BytwX
