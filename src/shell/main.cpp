// BytwX shell entry point (Phase-3 M3.1 runtime).
//
// One context property per feature area (ARCHITECTURE.md §3.2):
//   BxSettings — org.bytwx.Settings.v1 client
//   BxApps     — XDG application index
//
// Window-management/compositor integration lands with M3.4/M3.8 milestones.

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>

#include "bxappindex.h"
#include "bxsettingsclient.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("BytwX"));
    app.setApplicationName(QStringLiteral("Shell"));

    BytwX::SettingsClient settingsClient;
    BytwX::AppIndex appIndex;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("BxSettings"), &settingsClient);
    engine.rootContext()->setContextProperty(QStringLiteral("BxApps"), &appIndex);

    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("BytwX.Shell", "Shell");
    return app.exec();
}
