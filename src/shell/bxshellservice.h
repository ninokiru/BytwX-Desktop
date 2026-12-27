#pragma once

// BytwX::ShellService — small D-Bus control surface for the shell
// (org.bytwx.Shell.v1). labwc keybinds invoke these via dbus-send, keeping
// the compositor config declarative (M4-Labwc).

#include <QDBusContext>
#include <QObject>

namespace BytwX {

class ShellService : public QObject, protected QDBusContext {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.bytwx.Shell.v1")

public:
    explicit ShellService(QObject* parent = nullptr);

    bool registerService();

public slots:
    // Toggle/advance the window switcher (Alt+Tab path).
    void ShowSwitcher();
    void NextWindow();
    void ShowOverview();
    void CloseOverview();

signals:
    void switcherRequested();
    void nextWindowRequested();
    void overviewRequested();
    void overviewDismissed();
};

} // namespace BytwX
