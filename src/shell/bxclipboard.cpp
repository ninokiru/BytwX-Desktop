#include "bxclipboard.h"

#include <QGuiApplication>
#include <QMimeData>

namespace BytwX {

ClipboardManager::ClipboardManager(QObject* parent)
    : QObject(parent) {
    m_clipboard = QGuiApplication::clipboard();
    connect(m_clipboard, &QClipboard::dataChanged,
            this, &ClipboardManager::onClipboardChanged);
}

void ClipboardManager::onClipboardChanged() {
    if (!m_enabled) return;
    const QMimeData* mime = m_clipboard->mimeData();
    if (!mime->hasText()) return;
    const QString text = mime->text().trimmed();
    if (text.isEmpty() || text.length() < 2) return;
    // Dedup: most recent first.
    m_history.removeAll(text);
    m_history.prepend(text);
    while (m_history.size() > kMaxEntries) {
        m_history.removeLast();
    }
    emit countChanged();
}

QString ClipboardManager::entryAt(int index) const {
    return (index >= 0 && index < m_history.size()) ? m_history.at(index) : QString();
}

void ClipboardManager::pasteEntry(int index) {
    if (index < 0 || index >= m_history.size()) return;
    m_clipboard->setText(m_history.at(index));
}

void ClipboardManager::clearHistory() {
    m_history.clear();
    emit countChanged();
}

void ClipboardManager::removeEntry(int index) {
    if (index < 0 || index >= m_history.size()) return;
    m_history.removeAt(index);
    emit countChanged();
}

void ClipboardManager::setEnabled(bool enabled) {
    if (m_enabled == enabled) return;
    m_enabled = enabled;
    if (!m_enabled) clearHistory();
    emit enabledChanged();
}

} // namespace BytwX
