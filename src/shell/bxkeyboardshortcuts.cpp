#include "bxkeyboardshortcuts.h"

#include <QCoreApplication>
#include <QDebug>
#include <QShortcut>

namespace BytwX {

KeyboardShortcuts::KeyboardShortcuts(QObject* parent)
    : QObject(parent)
{
}

void KeyboardShortcuts::registerDefaultShortcuts()
{
    // Super (Meta) key → launcher
    QShortcut* superShortcut = new QShortcut(QKeySequence(Qt::MetaModifier), this);
    connect(superShortcut, &QShortcut::activated, this, &KeyboardShortcuts::launcherRequested);
    m_shortcuts.append(superShortcut);

    // Super+E → Files
    QShortcut* filesShortcut = new QShortcut(QKeySequence("Meta+E"), this);
    connect(filesShortcut, &QShortcut::activated, this, &KeyboardShortcuts::filesRequested);
    m_shortcuts.append(filesShortcut);

    // Super+T → Terminal
    QShortcut* terminalShortcut = new QShortcut(QKeySequence("Meta+T"), this);
    connect(terminalShortcut, &QShortcut::activated, this, &KeyboardShortcuts::terminalRequested);
    m_shortcuts.append(terminalShortcut);

    // Super+L → Lock screen
    QShortcut* lockShortcut = new QShortcut(QKeySequence("Meta+L"), this);
    connect(lockShortcut, &QShortcut::activated, this, &KeyboardShortcuts::lockScreenRequested);
    m_shortcuts.append(lockShortcut);

    // Super+1-9 → Launch pinned app by index (0-based internally)
    for (int i = 1; i <= 9; ++i) {
        QShortcut* appShortcut = new QShortcut(QKeySequence(QString("Meta+%1").arg(i)), this);
        connect(appShortcut, &QShortcut::activated, this, [this, i]() {
            emit appLaunchRequested(i - 1); // Convert to 0-based index
        });
        m_shortcuts.append(appShortcut);
    }

    qDebug() << "KeyboardShortcuts: registered" << m_shortcuts.size() << "default shortcuts";
}

void KeyboardShortcuts::onShortcutTriggered()
{
    // Placeholder for future logging/handling
}

} // namespace BytwX