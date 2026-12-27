// BytwX shell entry point (Phase-3 M3.1 runtime skeleton).
// Minimal QML host; session/window-manager integration lands with M3.1 work.
#include <QGuiApplication>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        []() { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("BytwX.Shell", "Shell");
    return app.exec();
}
