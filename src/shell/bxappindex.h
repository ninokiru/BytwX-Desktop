#pragma once

// BytwX::AppIndex — XDG application index (M1.1 §3 launcher backend).
//
// Parses freedesktop .desktop entries from standard data dirs
// ($XDG_DATA_HOME, ~/.local/share, /usr/share/applications). Real parsing —
// no invented metadata. Refreshes on directory changes.

#include <QAbstractListModel>
#include <QFileSystemWatcher>
#include <QObject>
#include <QString>
#include <QVector>

#include <optional>

namespace BytwX {

struct AppEntry {
    QString name;
    QString exec;
    QString icon;
    QString desktopFile;
    QString categories; // joined ";"
};

class AppIndex : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        NameRole = Qt::UserRole + 1,
        ExecRole,
        IconRole,
        CategoriesRole,
    };

    explicit AppIndex(QObject* parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] int count() const { return static_cast<int>(m_entries.size()); }

    Q_INVOKABLE void refresh();
    Q_INVOKABLE void launch(int row) const;
    Q_INVOKABLE bool launchByName(const QString& appName) const;

signals:
    void countChanged();

private:
    QVector<AppEntry> scanDirs() const;
    static std::optional<AppEntry> parseDesktopFile(const QString& path);
    void setupWatcher();

    QVector<AppEntry> m_entries;
    QFileSystemWatcher m_watcher;
};

} // namespace BytwX
