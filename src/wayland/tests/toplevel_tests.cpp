// Unit tests for foreign-toplevel state logic (M4-Labwc).
// These cover everything testable without a live compositor; see
// Phase-3/foreign-toplevel.md for the real-labwc test checklist.
#include <QTest>

#include "../bxtoplevels.h"

using namespace BytwX;
using namespace ToplevelState;

class ToplevelTests : public QObject {
    Q_OBJECT

private slots:
    void state_parsing() {
        Flags f = parseStateArray(QVector<quint32>{0, 2}); // maximized + activated
        QVERIFY(f.maximized);
        QVERIFY(f.activated);
        QVERIFY(!f.minimized);
        QVERIFY(!f.fullscreen);

        Flags g = parseStateArray(QVector<quint32>{1, 3});
        QVERIFY(g.minimized && g.fullscreen && !g.activated);
    }

    void state_empty_means_no_flags() {
        Flags f = parseStateArray(QVector<quint32>{});
        QVERIFY(!f.maximized && !f.minimized && !f.activated && !f.fullscreen);
    }

    void unknown_states_ignored_forward_compat() {
        Flags f = parseStateArray(QVector<quint32>{99, 2});
        QVERIFY(f.activated);
        QVERIFY(!f.maximized);
    }

    void group_key_prefers_appid() {
        QCOMPARE(groupKey("org.bytwx.Terminal", "Terminal — ~"), QStringLiteral("org.bytwx.Terminal"));
    }

    void group_key_falls_back_to_title() {
        QCOMPARE(groupKey("", "Untitled window"), QStringLiteral("Untitled window"));
    }

    void variant_list_overload() {
        QVariantList raw{0u, 1u};
        Flags f = parseStateArray(raw);
        QVERIFY(f.maximized && f.minimized && !f.activated);
    }
};

QTEST_MAIN(ToplevelTests)
#include "toplevel_tests.moc"
