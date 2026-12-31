#pragma once

// BytwX::KeyboardShortcuts — global keyboard shortcut manager.
// Registers shortcuts via QShortcut, emits signals when triggered.
// Shortcuts are configurable via org.bytwx.Settings (keyboard.shortcuts.*).
//
// Default shortcuts (Phase 3):
//   - Super: Open launcher
//   - Super+E: Open Files
//   - Super+T: Open Terminal
//   - Super+L: Lock screen
//   - Alt+Tab: Window switcher (already handled by labwc → D-Bus → ShellService)
//   - Super+Digit1-9: Launch pinned app by index

#include <QKeyEvent>
#include <QObject>
#include <QShortcut>

namespace BytwX {

class KeyboardShortcuts : public QObject {
    Q_OBJECT

public:
    explicit KeyboardShortcuts(QObject* parent = nullptr);

    void registerDefaultShortcuts();

signals:
    void launcherRequested();
    void filesRequested();
    void terminalRequested();
    void lockScreenRequested();
    void appLaunchRequested(int index);

private slots:
    void onShortcutTriggered();

private:
    QList<QShortcut*> m_shortcuts;
};

} // namespace BytwX