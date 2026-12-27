#include "bxdesktopicons.h"

#include <QDesktopServices>
#include <QUrl>

namespace BytwX {

DesktopIconsModel::DesktopIconsModel(QObject* parent)
    : QAbstractListModel(parent) {
    const QString xdgDir = qEnvironmentVariable("XDG_DESKTOP_DIR");
    m_dir = !xdgDir.isEmpty()
        ? xdgDir
        : QStandardPaths::writableLocation(QStandardPaths::HomeLocation)
              + QStringLiteral("/Desktop");
    refresh();
}

int DesktopIconsModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_entries.size());
}

QVariant DesktopIconsModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_entries.size()) {
        return {};
    }
    const Entry& e = m_entries.at(index.row());
    switch (role) {
    case NameRole: return e.name;
    case PathRole: return e.path;
    case IsDirRole: return e.isDir;
    case IconRole: return e.icon;
    default: return {};
    }
}

QHash<int, QByteArray> DesktopIconsModel::roleNames() const {
    return {
        {NameRole, "name"},
        {PathRole, "path"},
        {IsDirRole, "isDir"},
        {IconRole, "icon"},
    };
}

void DesktopIconsModel::refresh() {
    const QDir dir(m_dir);
    const auto infos = dir.entryInfoList(QDir::AllEntries | QDir::NoDotAndDotDot,
                                         QDir::DirsFirst | QDir::Name);
    beginResetModel();
    m_entries.clear();
    for (const QFileInfo& info : infos) {
        Entry e;
        e.name = info.fileName();
        e.path = info.absoluteFilePath();
        e.isDir = info.isDir();
        if (info.suffix() == QStringLiteral("desktop")) {
            // .desktop shortcuts resolve their target name/icon later; expose
            // the file with a generic icon until M2.6 desktop-entry icon
            // mapping (marked limitation).
            e.icon = QStringLiteral("app-files");
        } else if (info.isDir()) {
            e.icon = QStringLiteral("file-folder");
        } else {
            e.icon = QStringLiteral("file-doc");
        }
        m_entries.append(e);
    }
    endResetModel();
    emit countChanged();
}

void DesktopIconsModel::open(int row) {
    if (row < 0 || row >= m_entries.size()) {
        return;
    }
    QDesktopServices::openUrl(QUrl::fromLocalFile(m_entries.at(row).path));
}

} // namespace BytwX
