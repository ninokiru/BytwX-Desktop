#pragma once

// BytwX::SearchProvider (M3.9) — unified local search:
//   applications (from AppIndex) · settings pages (static registry) ·
//   files in user dirs (shallow walk, capped). No web results by design
//   (M1.1 §4). Real lookups only.

#include <QObject>
#include <QString>
#include <QVariantList>

namespace BytwX {

class AppIndex;

class SearchProvider : public QObject {
    Q_OBJECT

public:
    explicit SearchProvider(QObject* parent = nullptr);

    void setAppIndex(AppIndex* index);

    // Returns [{type, title, subtitle, action}] — action is consumed by QML.
    Q_INVOKABLE QVariantList search(const QString& term) const;
    Q_INVOKABLE void openPath(const QString& path) const;

private:
    QVariantList m_settingsPages; // static registry {title, page}
    AppIndex* m_apps = nullptr;
};

} // namespace BytwX
