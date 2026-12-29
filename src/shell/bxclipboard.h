#pragma once

// BytwX::ClipboardManager (Phase 3) — clipboard history stored in-session.
// Uses QClipboard for real system clipboard access. History is session-local
// (not persisted — privacy by default, user can enable persistence later).

#include <QClipboard>
#include <QObject>
#include <QStringList>
#include <QTimer>

namespace BytwX {

class ClipboardManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)

public:
    explicit ClipboardManager(QObject* parent = nullptr);

    [[nodiscard]] int count() const { return static_cast<int>(m_history.size()); }
    [[nodiscard]] bool enabled() const { return m_enabled; }

    Q_INVOKABLE QString entryAt(int index) const;
    Q_INVOKABLE void pasteEntry(int index); // set system clipboard + notify
    Q_INVOKABLE void clearHistory();
    Q_INVOKABLE void removeEntry(int index);

    void setEnabled(bool enabled);

signals:
    void countChanged();
    void enabledChanged();

private:
    void onClipboardChanged();

    QClipboard* m_clipboard = nullptr;
    QStringList m_history;
    bool m_enabled = true;
    static constexpr int kMaxEntries = 50;
};

} // namespace BytwX
