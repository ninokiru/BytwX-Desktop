#include "bxappindex.h"

#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QStringList>

#include <algorithm>

namespace BytwX {

AppIndex::AppIndex(QObject* parent)
    : QAbstractListModel(parent) {
    m_watcher.setObjectName(QStringLiteral("BytwXAppIndexWatcher"));
    connect(&m_watcher, &QFileSystemWatcher::directoryChanged,
            this, &AppIndex::refresh);
    refresh();
}

int AppIndex::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
}

QVariant AppIndex::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_entries.size()) {
        return {};
    }
    const AppEntry& entry = m_entries.at(index.row());
    switch (role) {
    case NameRole: return entry.name;
    case ExecRole: return entry.exec;
    case IconRole: return entry.icon;
    case CategoriesRole: return entry.categories;
    default: return {};
    }
}

QHash<int, QByteArray> AppIndex::roleNames() const {
    return {
        {NameRole, "name"},
        {ExecRole, "exec"},
        {IconRole, "icon"},
        {CategoriesRole, "categories"},
    };
}

QStringList xdgDataDirs() {
    QStringList dirs;
    const QString xdgDataHome = qEnvironmentVariable("XDG_DATA_HOME");
    if (!xdgDataHome.isEmpty()) {
        dirs << xdgDataHome;
    }
    const QString home = qEnvironmentVariable("HOME");
    if (!home.isEmpty()) {
        dirs << (home + QStringLiteral("/.local/share"));
    }
    dirs << QStringLiteral("/usr/share")
         << QStringLiteral("/usr/local/share");
    const QString xdgDataDirs = qEnvironmentVariable("XDG_DATA_DIRS");
    if (!xdgDataDirs.isEmpty()) {
        dirs << xdgDataDirs.split(QLatin1Char(':'), Qt::SkipEmptyParts);
    }
    QStringList unique;
    for (const QString& d : dirs) {
        const QString app = d + QStringLiteral("/applications");
        if (!unique.contains(app) && QDir(app).exists()) {
            unique << app;
        }
    }
    return unique;
}

std::optional<AppEntry> AppIndex::parseDesktopFile(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return std::nullopt;
    }

    // Minimal freedesktop .desktop parsing (real file format, no external dep).
    bool inDesktopSection = false;
    QString name, exec, icon, categories;
    bool noDisplay = false;

    while (!file.atEnd()) {
        const QString line = QString::fromUtf8(file.readLine()).trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) {
            continue;
        }
        if (line == QStringLiteral("[Desktop Entry]")) {
            inDesktopSection = true;
            continue;
        }
        if (line.startsWith(QLatin1Char('['))) {
            inDesktopSection = false; // other sections (Actions) ignored
            continue;
        }
        if (!inDesktopSection || !line.contains(QLatin1Char('='))) {
            continue;
        }
        const QString key = line.section(QLatin1Char('='), 0, 0).trimmed();
        const QString value = line.section(QLatin1Char('='), 1).trimmed();
        if (key == QStringLiteral("Name") && name.isEmpty()) {
            name = value; // non-localized Name; localized keys like Name[vi] skipped
        } else if (key == QStringLiteral("Exec")) {
            exec = value;
        } else if (key == QStringLiteral("Icon")) {
            icon = value;
        } else if (key == QStringLiteral("Categories")) {
            categories = value;
        } else if (key == QStringLiteral("NoDisplay")) {
            noDisplay = value.compare(QLatin1String("true"), Qt::CaseInsensitive) == 0;
        }
    }

    if (name.isEmpty() || exec.isEmpty() || noDisplay) {
        return std::nullopt;
    }
    return AppEntry{name, exec, icon, path, categories};
}

QVector<AppEntry> AppIndex::scanDirs() const {
    QVector<AppEntry> entries;
    QSet<QString> seenNames;
    for (const QString& dir : xdgDataDirs()) {
        const QDir appDir(dir);
        const QStringList files = appDir.entryList(
            QStringList() << QStringLiteral("*.desktop"), QDir::Files);
        for (const QString& f : files) {
            const QString path = appDir.filePath(f);
            auto entry = parseDesktopFile(path);
            if (entry && !seenNames.contains(entry->name)) {
                seenNames.insert(entry->name);
                entries.push_back(*entry);
            }
        }
    }
    std::sort(entries.begin(), entries.end(),
              [](const AppEntry& a, const AppEntry& b) {
                  return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
              });
    return entries;
}

void AppIndex::refresh() {
    const QVector<AppEntry> fresh = scanDirs();
    if (fresh.size() == m_entries.size() && std::equal(fresh.begin(), fresh.end(), m_entries.begin(),
            [](const AppEntry& a, const AppEntry& b) { return a.name == b.name && a.exec == b.exec; })) {
        return; // no visible change; avoid churn
    }
    beginResetModel();
    m_entries = fresh;
    endResetModel();
    emit countChanged();
    setupWatcher();
}

bool AppIndex::launchByName(const QString& appName) const {
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries.at(i).name.compare(appName, Qt::CaseInsensitive) == 0) {
            launch(i);
            return true;
        }
    }
    return false;
}

void AppIndex::launch(int row) const {
    if (row < 0 || row >= m_entries.size()) {
        return;
    }
    // Strip freedesktop field codes (%f %F %u %U %d %D %n %N %i %c %k %v %m);
    // launch detached with no file argument.
    QString exec = m_entries.at(row).exec;
    static const QRegularExpression fieldCode(QStringLiteral("%[fFuUdDnNickvm]"));
    exec.remove(fieldCode);
    exec = exec.trimmed();
    if (exec.isEmpty()) {
        return;
    }
    const QStringList args = QProcess::splitCommand(exec);
    if (args.isEmpty()) {
        return;
    }
    QProcess::startDetached(args.first(), args.mid(1));
}

void AppIndex::setupWatcher() {
    const QStringList watched = m_watcher.directories();
    if (!watched.isEmpty()) {
        m_watcher.removePaths(watched);
    }
    m_watcher.addPaths(xdgDataDirs());
}

} // namespace BytwX
