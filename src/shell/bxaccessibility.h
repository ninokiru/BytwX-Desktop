#pragma once

// BytwX::AccessibilityManager — basic accessibility support (Phase 3).
// Provides:
//   - High contrast mode toggle (via settings)
//   - Reduced motion support (already in Theme singleton)
//   - Screen reader announcements (placeholder — Qt6 QAccessible integration)
//   - Focus tracing for keyboard navigation

#include <QObject>

namespace BytwX {

class AccessibilityManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool highContrast READ highContrast WRITE setHighContrast NOTIFY highContrastChanged)
    Q_PROPERTY(bool screenReaderActive READ screenReaderActive NOTIFY screenReaderActiveChanged)

public:
    explicit AccessibilityManager(QObject* parent = nullptr);

    bool highContrast() const;
    void setHighContrast(bool enabled);

    bool screenReaderActive() const;

public slots:
    void announce(const QString& message); // For screen readers (placeholder)

signals:
    void highContrastChanged(bool enabled);
    void screenReaderActiveChanged(bool active);

private:
    bool m_highContrast = false;
    bool m_screenReaderActive = false;
};

} // namespace BytwX