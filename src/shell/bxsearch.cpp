#include "bxsearch.h"

#include "bxappindex.h"

#include <QDesktopServices>
#include <QDir>
#include <QDirIterator>
#include <QStandardPaths>
#include <QUrl>

namespace BytwX {

SearchProvider::SearchProvider(QObject* parent)
    : QObject(parent) {
    // Settings page registry — single place; Settings app grows with it.
    m_settingsPages = QVariantList{
        QVariantMap{{"title", "Appearance"}, {"page", "appearance"}},
        QVariantMap{{"title", "Power"}, {"page", "power"}},
        QVariantMap{{"title", "Display"}, {"page", "display"}},
        QVariantMap{{"title", "About"}, {"page", "about"}},
    };
}

void SearchProvider::setAppIndex(AppIndex* index) {
    m_apps = index;
}

QVariantList SearchProvider::search(const QString& term) const {
    QVariantList results;
    if (term.trimmed().isEmpty()) {
        return results;
    }
    const QString needle = term.trimmed();

    // 1) Applications.
    if (m_apps) {
        for (int i = 0; i < m_apps->rowCount(); ++i) {
            const QModelIndex idx = m_apps->index(i, 0);
            const QString name = m_apps->data(idx, AppIndex::NameRole).toString();
            if (name.contains(needle, Qt::CaseInsensitive)) {
                results.append(QVariantMap{
                    {"type", "app"},
                    {"title", name},
                    {"subtitle", "Application"},
                    {"action", name},
                });
            }
            if (results.size() >= 8) {
                return results;
            }
        }
    }

    // 2) Settings pages.
    for (const QVariant& pageVar : m_settingsPages) {
        const QVariantMap page = pageVar.toMap();
        if (page.value("title").toString().contains(needle, Qt::CaseInsensitive)) {
            results.append(QVariantMap{
                {"type", "settings"},
                {"title", page.value("title").toString()},
                {"subtitle", "Settings"},
                {"action", page.value("page").toString()},
            });
        }
        if (results.size() >= 10) {
            return results;
        }
    }

    // 3) Files — shallow walk of user dirs, depth-limited and capped so the
    // search stays fast without an indexer.
    const QString home = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    const QStringList roots = {
        home + QStringLiteral("/Documents"),
        home + QStringLiteral("/Downloads"),
        home + QStringLiteral("/Pictures"),
    };
    int files = 0;
    for (const QString& root : roots) {
        QDirIterator it(root, QDir::Files | QDir::NoDotAndDotDot,
                        QDirIterator::Subdirectories);
        while (it.hasNext() && files < 10 && results.size() < 16) {
            const QString path = it.next();
            if (it.filePath().count(QLatin1Char('/')) - root.count(QLatin1Char('/')) > 3) {
                continue; // depth cap
            }
            const QString name = QFileInfo(path).fileName();
            if (name.contains(needle, Qt::CaseInsensitive)) {
                results.append(QVariantMap{
                    {"type", "file"},
                    {"title", name},
                    {"subtitle", path},
                    {"action", path},
                });
                ++files;
            }
        }
    }
    return results;
}

void SearchProvider::openPath(const QString& path) const {
    QDesktopServices::openUrl(QUrl::fromLocalFile(path));
}

} // namespace BytwX
