#pragma once

// BytwX::DesktopIconsModel — real entries from the user's Desktop directory
// (XDG_DESKTOP_DIR / ~/Desktop), M3.2. Opens via QDesktopServices. Grid
// positions are auto-arranged; drag-position persistence is planned.

#include <QAbstractListModel>
#include <QDir>
#include <QObject>
#include <QStandardPaths>
#include <QVector>

namespace BytwX {

class DesktopIconsModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(QString desktopDir READ desktopDir CONSTANT)

public:
    enum Roles { NameRole = Qt::UserRole + 1, PathRole, IsDirRole, IconRole };

    explicit DesktopIconsModel(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] int count() const { return static_cast<int>(m_entries.size()); }
    [[nodiscard]] QString desktopDir() const { return m_dir; }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void open(int row);

signals:
    void countChanged();

private:
    QString m_dir;
    struct Entry {
        QString name;
        QString path;
        bool isDir = false;
        QString icon;
    };
    QVector<Entry> m_entries;
};

} // namespace BytwX
