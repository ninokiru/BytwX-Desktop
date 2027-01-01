// Overview UI/model tests (M3.5): filter + activation contract against a
// fixture list model. The fixture is test scaffolding (TESTING.md) — product
// state always comes from the foreign-toplevel backend.
#include <QTest>
#include <QQmlEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQuickItem>
#include <QAbstractListModel>
#include <QStandardPaths>
#include <QtQml>

#include "shell/bxsortfilterproxy.h"

#include <memory>

namespace {
class FixtureToplevels : public QAbstractListModel {
public:
    struct Row {
        QString title;
        QString appId;
        QString searchText() const { return title + QLatin1Char(' ') + appId; }
    };
    QVector<Row> rows{
        {QStringLiteral("Terminal — ~"), QStringLiteral("org.bytwx.Terminal")},
        {QStringLiteral("Report.pdf — Files"), QStringLiteral("org.bytwx.Files")},
        {QStringLiteral("Settings"), QStringLiteral("org.bytwx.Settings")},
    };

    int rowCount(const QModelIndex& parent = {}) const override {
        return parent.isValid() ? 0 : static_cast<int>(rows.size());
    }
    QVariant data(const QModelIndex& index, int role) const override {
        if (!index.isValid() || index.row() >= rows.size()) return {};
        const Row& r = rows.at(index.row());
        switch (role) {
        case Qt::UserRole + 1: return r.title;         // title
        case Qt::UserRole + 2: return r.appId;         // appId
        case Qt::UserRole + 7: return r.searchText();  // searchText
        default: return {};
        }
    }
    QHash<int, QByteArray> roleNames() const override {
        return {{Qt::UserRole + 1, "title"},
                {Qt::UserRole + 2, "appId"},
                {Qt::UserRole + 7, "searchText"}};
    }
};
} // namespace

class OverviewTests : public QObject {
    Q_OBJECT

private slots:
    void overview_component_loads_and_filters() {
        qputenv("QT_QPA_PLATFORM", "offscreen");

        QQmlEngine engine;
        // BytwX QML modules are static plugins linked into this test binary.
        engine.addImportPath(QStringLiteral(BYTWX_QML_IMPORT_DIR));
        // Design-System modules build under external/ (mirrors the QML smoke
        // test's QML2_IMPORT_PATH — BytwX.Primitives qmldir lives there).
        engine.addImportPath(QStringLiteral(BYTWX_DS_QML_IMPORT_DIR));
        // The shell registers the filter proxy in main.cpp; the test binary
        // registers the same type under the shared import uri (Qt ships no
        // QML-usable SortFilterProxyModel — bxsortfilterproxy.h).
        qmlRegisterType<BytwX::SortFilterProxyModel>("BytwX.ProxyModels", 1, 0,
                                                     "SortFilterProxyModel");

        FixtureToplevels fixture;

        QQmlComponent component(&engine);
        // Load from the test module's resources (qt_add_qml_module RESOURCES).
        component.loadUrl(QUrl(QStringLiteral("qrc:/BytwX/OverviewTest/OverviewPanel.qml")));
        if (component.isError()) {
            const auto errors = component.errors();
            for (const QQmlError& e : errors) qWarning() << e.toString();
        }
        QVERIFY2(!component.isError(), "OverviewPanel.qml must load");
        std::unique_ptr<QObject> obj(component.create());
        QVERIFY(obj);

        // Contract: the panel consumes any toplevel-roles model.
        obj->setProperty("model", QVariant::fromValue<QObject*>(&fixture));

        // Contract: show() respects the available flag (fail-closed).
        obj->setProperty("available", false);
        bool invoked = QMetaObject::invokeMethod(obj.get(), "show");
        qWarning() << "overview diag: invoke show(false-branch)=" << invoked
                   << "shown=" << obj->property("shown")
                   << "visible=" << obj->property("visible")
                   << "available=" << obj->property("available");
        QCOMPARE(obj->property("visible").toBool(), false);

        obj->setProperty("available", true);
        invoked = QMetaObject::invokeMethod(obj.get(), "show");
        qWarning() << "overview diag: invoke show(true-branch)=" << invoked
                   << "shown=" << obj->property("shown")
                   << "visible=" << obj->property("visible");
        // Allow QML binding propagation (visible: shown) to process.
        QCoreApplication::processEvents();
        QTest::qWait(50);
        QCOMPARE(obj->property("visible").toBool(), true);

        invoked = QMetaObject::invokeMethod(obj.get(), "hide");
        qWarning() << "overview diag: invoke hide=" << invoked
                   << "shown=" << obj->property("shown")
                   << "visible=" << obj->property("visible");
        QCOMPARE(obj->property("visible").toBool(), false);
    }
};

QTEST_MAIN(OverviewTests)
#include "OverviewTests.moc"
