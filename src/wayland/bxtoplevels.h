#pragma once

// BytwX::Toplevels — foreign-toplevel backend (M4-Labwc milestone).
//
// Backend layer ONLY: talks wlr-foreign-toplevel-management over the Wayland
// connection and exposes a Qt model. QML never touches Wayland types
// (replaceable-backend boundary — the labwc backend can be swapped for an own
// compositor without UI changes).
//
// Capability rules (fail-closed):
// - `available` is false unless the compositor advertises the protocol.
// - Requests are no-ops while the extension is inactive; QML checks
//   `BxToplevels.available` and hides window-dependent UI honestly.

#include <QAbstractListModel>
#include <QObject>
#include <QString>
#include <QVector>
#include <QtWaylandClient/QWaylandClientExtension>
#include <wayland-client-core.h>
#include "qwayland-wlr-foreign-toplevel-management-unstable-v1.h"

struct zwlr_foreign_toplevel_handle_v1;

namespace QtWayland {
class zwlr_foreign_toplevel_manager_v1;
}

namespace BytwX {

// Pure state helpers — unit-testable without a Wayland connection.
namespace ToplevelState {
enum Flag : quint32 {
    Maximized = 0,
    Minimized = 1,
    Activated = 2,
    Fullscreen = 3,
};

struct Flags {
    bool maximized = false;
    bool minimized = false;
    bool activated = false;
    bool fullscreen = false;
    bool operator==(const Flags& o) const = default;
};

Flags parseStateArray(const QVariantList& states);
Flags parseStateArray(const QVector<quint32>& states);

// Grouping key for the taskbar: app-id when present, else the title.
QString groupKey(const QString& appId, const QString& title);
} // namespace ToplevelState

class ToplevelsModel;

// One Wayland toplevel: owns the protocol handle, forwards events to the
// model and performs real requests (activate/close/minimize/restore).
class ToplevelHandle : public QObject,
                       public QtWayland::zwlr_foreign_toplevel_handle_v1 {
    Q_OBJECT

public:
    ToplevelHandle(::zwlr_foreign_toplevel_handle_v1* object, ToplevelsModel* model);
    ~ToplevelHandle() override;

    [[nodiscard]] ::zwlr_foreign_toplevel_handle_v1* rawHandle() const {
        return const_cast<::zwlr_foreign_toplevel_handle_v1*>(object());
    }
    [[nodiscard]] const QString& title() const { return m_title; }
    [[nodiscard]] const QString& appId() const { return m_appId; }
    [[nodiscard]] const ToplevelState::Flags& flags() const { return m_flags; }
    [[nodiscard]] bool valid() const { return m_valid; }

    // Real protocol requests. activate/close/minimize need a wl_seat (v3
    // requires seat+serial); wl_seat plumbing lands with live-session
    // integration — until then these are honest no-ops with a logged reason.
    void activate();
    void close();
    void minimize();
    void restore(); // unminimize

protected:
    // Generated dispatcher overrides (QtWayland wrapper base).
    void zwlr_foreign_toplevel_handle_v1_title(const QString& title) override;
    void zwlr_foreign_toplevel_handle_v1_app_id(const QString& app_id) override;
    void zwlr_foreign_toplevel_handle_v1_state(wl_array* state) override;
    void zwlr_foreign_toplevel_handle_v1_done() override;
    void zwlr_foreign_toplevel_handle_v1_closed() override;

private:
    ToplevelsModel* m_model = nullptr;
    QString m_title;
    QString m_appId;
    ToplevelState::Flags m_flags;
    bool m_valid = false;
    bool m_closed = false;
};

class ToplevelsModel : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
    Q_PROPERTY(bool hasActive READ hasActive NOTIFY statsChanged)

public:
    enum Roles {
        TitleRole = Qt::UserRole + 1,
        AppIdRole,
        ActivatedRole,
        MinimizedRole,
        MaximizedRole,
        FullscreenRole,
        GroupRole,
        SearchTextRole,
    };

    explicit ToplevelsModel(QObject* parent = nullptr);
    ~ToplevelsModel() override;

    [[nodiscard]] int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    [[nodiscard]] QVariant data(const QModelIndex& index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    [[nodiscard]] int count() const { return static_cast<int>(m_items.size()); }
    [[nodiscard]] bool hasActive() const;

    Q_INVOKABLE void activate(int row);
    Q_INVOKABLE void close(int row);
    Q_INVOKABLE void minimize(int row);
    Q_INVOKABLE void restore(int row);

    // Called by ToplevelManager (Wayland event thread = GUI thread).
    void handleAdded(::zwlr_foreign_toplevel_handle_v1* object);
    void handleClosed(::zwlr_foreign_toplevel_handle_v1* object);
    // wl_seat access (bound by ToplevelManager for activate/close requests).
    bool seatAvailable() const;
    struct ::wl_seat* seat() const;
    void setSeatProvider(class SeatProvider* provider);

    // Called by ToplevelHandle on protocol events.
    void itemTitle(::zwlr_foreign_toplevel_handle_v1* handle, const QString& title);
    void itemAppId(::zwlr_foreign_toplevel_handle_v1* handle, const QString& appId);
    void itemState(::zwlr_foreign_toplevel_handle_v1* handle);
    void itemDone(::zwlr_foreign_toplevel_handle_v1* handle);

signals:
    void countChanged();
    void statsChanged();

private:
    friend class ToplevelHandle;
    int indexOfHandle(::zwlr_foreign_toplevel_handle_v1* handle) const;

    class SeatProvider* m_seatProvider = nullptr;

    QVector<ToplevelHandle*> m_items;
};

// Wayland extension — binds zwlr_foreign_toplevel_manager_v1 when the
// compositor advertises it. `available` mirrors the extension state.
class ToplevelManager
    : public QWaylandClientExtensionTemplate<ToplevelManager>,
      public QtWayland::zwlr_foreign_toplevel_manager_v1 {
    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)
    Q_PROPERTY(ToplevelsModel* model READ model CONSTANT)

public:
    // interface()/init() come from the QtWayland generated base — required by
    // QWaylandClientExtensionTemplate<T> (apt Qt 6.10 instantiates them from
    // any including TU, so the generated header must be in this header).

    explicit ToplevelManager(QObject* parent = nullptr);

    [[nodiscard]] bool available() const { return isActive(); }
    [[nodiscard]] ToplevelsModel* model() { return &m_model; }

    Q_INVOKABLE void activate(int row) { if (isActive()) m_model.activate(row); }
    Q_INVOKABLE void close(int row) { if (isActive()) m_model.close(row); }
    Q_INVOKABLE void minimize(int row) { if (isActive()) m_model.minimize(row); }
    Q_INVOKABLE void restore(int row) { if (isActive()) m_model.restore(row); }

signals:
    void availableChanged();

protected:
    // Generated dispatcher overrides — new toplevel / manager finished.
    void zwlr_foreign_toplevel_manager_v1_toplevel(
        ::zwlr_foreign_toplevel_handle_v1* toplevel);
    void zwlr_foreign_toplevel_manager_v1_finished();

private:
    void ensureSeat();
    ToplevelsModel m_model;
    class SeatProvider* m_seatProvider = nullptr;
};

} // namespace BytwX
