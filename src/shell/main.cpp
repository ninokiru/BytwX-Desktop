// BytwX shell entry point (Phase-3 M3.1 runtime).
//
// One context property per feature area (ARCHITECTURE.md §3.2):
//   BxSettings — org.bytwx.Settings.v1 client
//   BxApps     — XDG application index
//
// Theme engine (M2.9): theme.* settings keys are wired to the BytwX.Core
// Theme singleton here (settings client → tokens). Window-management/
// compositor integration lands with M3.4/M3.8 milestones.

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

#include "bxaccessibility.h"
#include "bxappindex.h"
#include "bxcalendar.h"
#include "bxpamauth.h"
#include "bxsortfilterproxy.h"
#include "bxdesktopicons.h"
#include "bxclipboard.h"
#include "bxkeyboardshortcuts.h"
#include "bxnotifications.h"
#include "bxsearch.h"
#include "bxquicksettings.h"
#include "bxshellservice.h"
#include "bxsettingsclient.h"
#include "bxthemeiconprovider.h"
#include "../wayland/bxlayershell.h"
#include "../wayland/bxtoplevels.h"
#include "bxtray.h"

#include "bxfonts.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("BytwX"));
    app.setApplicationName(QStringLiteral("Shell"));

    BytwX::loadBundledFonts();

    BytwX::SettingsClient settingsClient;
    BytwX::AppIndex appIndex;
    BytwX::QuickSettings quickSettings;
    BytwX::NotificationServer notificationServer;
    BytwX::TrayModel trayModel;
    BytwX::DesktopIconsModel desktopIcons;
    BytwX::SearchProvider searchProvider;
    BytwX::CalendarSource calendarSource;
    BytwX::ToplevelManager toplevelManager;
    BytwX::LayerShell layerShell;
    BytwX::ClipboardManager clipboardManager;
    BytwX::ShellService shellService;
    BytwX::KeyboardShortcuts keyboardShortcuts;
    BytwX::AccessibilityManager accessibility;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("BxSettings"), &settingsClient);
    engine.rootContext()->setContextProperty(QStringLiteral("BxApps"), &appIndex);
    engine.rootContext()->setContextProperty(QStringLiteral("BxQuick"), &quickSettings);
    engine.rootContext()->setContextProperty(QStringLiteral("BxTray"), &trayModel);
    // Lock-screen authentication (L7): fail closed when built without PAM.
    BytwX::PamAuth pamAuth;
    engine.rootContext()->setContextProperty(QStringLiteral("BxAuth"), &pamAuth);
    engine.rootContext()->setContextProperty(QStringLiteral("BxDesktopIcons"), &desktopIcons);
    engine.rootContext()->setContextProperty(QStringLiteral("BxNotifications"), &notificationServer);
    engine.rootContext()->setContextProperty(QStringLiteral("BxSearch"), &searchProvider);
    engine.rootContext()->setContextProperty(QStringLiteral("BxCalendar"), &calendarSource);
    engine.rootContext()->setContextProperty(QStringLiteral("BxToplevels"), &toplevelManager);
    engine.rootContext()->setContextProperty(QStringLiteral("BxLayerShell"), &layerShell);
    engine.rootContext()->setContextProperty(QStringLiteral("BxClipboard"), &clipboardManager);
    engine.rootContext()->setContextProperty(QStringLiteral("BxShellService"), &shellService);
    engine.rootContext()->setContextProperty(QStringLiteral("BxKeyboard"), &keyboardShortcuts);
    engine.rootContext()->setContextProperty(QStringLiteral("BxAccessibility"), &accessibility);
    keyboardShortcuts.registerDefaultShortcuts();
    searchProvider.setAppIndex(&appIndex);
    if (!notificationServer.registerService()) {
        qWarning() << "org.freedesktop.Notifications not owned — banners disabled";
    }
    if (!shellService.registerService()) {
        qWarning() << "org.bytwx.Shell not owned — keybind switcher disabled";
    }
    engine.addImageProvider(QStringLiteral("bytwx-icons"), new BytwX::ThemeIconProvider());

    // Instantiable QML type (same-module use needs no import in the shell QML).
    qmlRegisterType<BytwX::SortFilterProxyModel>("BytwX.Shell", 1, 0,
                                                 "SortFilterProxyModel");
    // Explicit-import URI shared with test binaries (OverviewTests registers
    // the same uri — Qt ships no QML-usable filter proxy; see
    // bxsortfilterproxy.h).
    qmlRegisterType<BytwX::SortFilterProxyModel>("BytwX.ProxyModels", 1, 0,
                                                 "SortFilterProxyModel");

    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("BytwX.Shell", "Shell");
    return app.exec();
}
