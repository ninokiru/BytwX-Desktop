#include "bxaccessibility.h"

#include <QDebug>

namespace BytwX {

AccessibilityManager::AccessibilityManager(QObject* parent)
    : QObject(parent)
{
    // TODO: Detect screen reader via QT_ACCESSIBILITY env or platform settings
    // For now, assume inactive unless explicitly enabled
}

bool AccessibilityManager::highContrast() const
{
    return m_highContrast;
}

void AccessibilityManager::setHighContrast(bool enabled)
{
    if (m_highContrast != enabled) {
        m_highContrast = enabled;
        emit highContrastChanged(m_highContrast);
        qDebug() << "Accessibility: high contrast" << (m_highContrast ? "enabled" : "disabled");
    }
}

bool AccessibilityManager::screenReaderActive() const
{
    return m_screenReaderActive;
}

void AccessibilityManager::announce(const QString& message)
{
    // Placeholder for screen reader integration.
    // Qt6 has QAccessible interface, but full integration requires platform-specific
    // work (e.g., AT-SPI on Linux, UIA on Windows). For now, just log.
    if (m_screenReaderActive) {
        qDebug() << "Accessibility announcement:" << message;
    }
}

} // namespace BytwX