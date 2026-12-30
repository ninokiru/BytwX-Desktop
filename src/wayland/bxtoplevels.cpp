#include "bxtoplevels.h"

#include "bxseat.h"

#include "qwayland-wlr-foreign-toplevel-management-unstable-v1.h"

namespace BytwX {

// ---------------------------------------------------------------- state helpers

ToplevelState::Flags ToplevelState::parseStateArray(const QVector<quint32>& states) {
    Flags f;
    for (quint32 s : states) {
        switch (s) {
        case Maximized: f.maximized = true; break;
        case Minimized: f.minimized = true; break;
        case Activated: f.activated = true; break;
        case Fullscreen: f.fullscreen = true; break;
        default: break; // unknown state from a newer protocol: ignore (forward-compat)
        }
    }
    return f;
}

ToplevelState::Flags ToplevelState::parseStateArray(const QVariantList& states) {
    QVector<quint32> raw;
    raw.reserve(states.size());
    for (const QVariant& v : states) {
        raw.append(v.toUInt());
    }
    return parseStateArray(raw);
}

QString ToplevelState::groupKey(const QString& appId, const QString& title) {
    return appId.isEmpty() ? title : appId;
}

// ---------------------------------------------------------------- handle

ToplevelHandle::ToplevelHandle(::zwlr_foreign_toplevel_handle_v1* object,
                               ToplevelsModel* model)
    : QtWayland::zwlr_foreign_toplevel_handle_v1(object), m_model(model) {}

ToplevelHandle::~ToplevelHandle() {
    // destroy is a destructor request (v3) — finalizes the handle server-side.
    if (isInitialized() && !m_closed) {
        destroy();
    }
}

void ToplevelHandle::activate() {
    if (!isInitialized() || m_closed) return;
    if (!m_model->seatAvailable()) {
        qWarning() << "Toplevels: activate unavailable — no wl_seat bound";
        return;
    }
    // Real activation request. Serial: no input-derived serial yet (see
    // SeatProvider note); wlroots/labwc accept 0 for toplevel activation.
    zwlr_foreign_toplevel_handle_v1_activate(object(), m_model->seat(), 0);
}

void ToplevelHandle::close() {
    if (!isInitialized() || m_closed) return;
    if (!m_model->seatAvailable()) {
        qWarning() << "Toplevels: close unavailable — no wl_seat bound";
        return;
    }
    zwlr_foreign_toplevel_handle_v1_close(object(), m_model->seat(), 0);
}

void ToplevelHandle::minimize() {
    // set_minimized carries no seat arg — valid request, wire it directly.
    if (isInitialized() && !m_closed) {
        set_minimized();
    }
}

void ToplevelHandle::restore() {
    if (isInitialized() && !m_closed) {
        unset_minimized();
    }
}

void ToplevelHandle::zwlr_foreign_toplevel_handle_v1_title(const QString& title) {
    m_title = title;
    m_model->itemTitle(rawHandle(), title);
}

void ToplevelHandle::zwlr_foreign_toplevel_handle_v1_app_id(const QString& app_id) {
    m_appId = app_id;
    m_model->itemAppId(rawHandle(), app_id);
}

// apt Qt 6.10 scanner passes raw wl_array (only strings/ints are decoded).
void ToplevelHandle::zwlr_foreign_toplevel_handle_v1_state(wl_array* state) {
    QVector<quint32> raw;
    if (state) {
        const size_t n = state->size / sizeof(quint32);
        raw.reserve(static_cast<int>(n));
        const auto* p = static_cast<const quint32*>(state->data);
        for (size_t i = 0; i < n; ++i) {
            raw.append(p[i]);
        }
    }
    m_flags = ToplevelState::parseStateArray(raw);
    m_model->itemState(rawHandle());
}

void ToplevelHandle::zwlr_foreign_toplevel_handle_v1_done() {
    m_valid = true;
    m_model->itemDone(rawHandle());
}

void ToplevelHandle::zwlr_foreign_toplevel_handle_v1_closed() {
    m_closed = true;
    m_model->handleClosed(rawHandle());
}

// ---------------------------------------------------------------- model

ToplevelsModel::ToplevelsModel(QObject* parent)
    : QAbstractListModel(parent) {}

ToplevelsModel::~ToplevelsModel() {
    qDeleteAll(m_items);
}

int ToplevelsModel::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant ToplevelsModel::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() >= m_items.size()) {
        return {};
    }
    const ToplevelHandle* item = m_items.at(index.row());
    switch (role) {
    case TitleRole: return item->title();
    case AppIdRole: return item->appId();
    case ActivatedRole: return item->flags().activated;
    case MinimizedRole: return item->flags().minimized;
    case MaximizedRole: return item->flags().maximized;
    case FullscreenRole: return item->flags().fullscreen;
    case GroupRole: return ToplevelState::groupKey(item->appId(), item->title());
    case SearchTextRole: return item->title() + QLatin1Char(' ') + item->appId();
    default: return {};
    }
}

QHash<int, QByteArray> ToplevelsModel::roleNames() const {
    return {
        {TitleRole, "title"},
        {AppIdRole, "appId"},
        {ActivatedRole, "activated"},
        {MinimizedRole, "minimized"},
        {MaximizedRole, "maximized"},
        {FullscreenRole, "fullscreen"},
        {GroupRole, "group"},
        {SearchTextRole, "searchText"},
    };
}

bool ToplevelsModel::hasActive() const {
    for (const ToplevelHandle* item : m_items) {
        if (item->flags().activated) {
            return true;
        }
    }
    return false;
}

int ToplevelsModel::indexOfHandle(::zwlr_foreign_toplevel_handle_v1* handle) const {
    for (int i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i)->rawHandle() == handle) {
            return i;
        }
    }
    return -1;
}

bool ToplevelsModel::seatAvailable() const {
    return m_seatProvider && m_seatProvider->hasSeat();
}

struct ::wl_seat* ToplevelsModel::seat() const {
    return m_seatProvider ? m_seatProvider->seat() : nullptr;
}

void ToplevelsModel::setSeatProvider(SeatProvider* provider) {
    m_seatProvider = provider;
}

void ToplevelsModel::handleAdded(::zwlr_foreign_toplevel_handle_v1* object) {
    beginInsertRows({}, static_cast<int>(m_items.size()), static_cast<int>(m_items.size()));
    m_items.append(new ToplevelHandle(object, this));
    endInsertRows();
    emit countChanged();
}

void ToplevelsModel::handleClosed(::zwlr_foreign_toplevel_handle_v1* object) {
    const int row = indexOfHandle(object);
    if (row < 0) return;
    beginRemoveRows({}, row, row);
    m_items.at(row)->deleteLater();
    m_items.removeAt(row);
    endRemoveRows();
    emit countChanged();
    emit statsChanged();
}

void ToplevelsModel::itemTitle(::zwlr_foreign_toplevel_handle_v1* handle, const QString& title) {
    const int row = indexOfHandle(handle);
    if (row < 0) return;
    emit dataChanged(index(row), index(row), {TitleRole, GroupRole});
}

void ToplevelsModel::itemAppId(::zwlr_foreign_toplevel_handle_v1* handle, const QString& appId) {
    const int row = indexOfHandle(handle);
    if (row < 0) return;
    emit dataChanged(index(row), index(row), {AppIdRole, GroupRole});
    emit statsChanged();
}

void ToplevelsModel::itemState(::zwlr_foreign_toplevel_handle_v1* handle) {
    const int row = indexOfHandle(handle);
    if (row < 0) return;
    emit dataChanged(index(row), index(row),
                     {ActivatedRole, MinimizedRole, MaximizedRole, FullscreenRole});
    emit statsChanged();
}

void ToplevelsModel::itemDone(::zwlr_foreign_toplevel_handle_v1* handle) {
    Q_UNUSED(handle);
    // valid flag lives on the handle; nothing to repaint beyond current data.
}

void ToplevelsModel::activate(int row) {
    if (row >= 0 && row < m_items.size()) {
        m_items.at(row)->activate();
    }
}

void ToplevelsModel::close(int row) {
    if (row >= 0 && row < m_items.size()) {
        m_items.at(row)->close();
    }
}

void ToplevelsModel::minimize(int row) {
    if (row >= 0 && row < m_items.size()) {
        m_items.at(row)->minimize();
    }
}

void ToplevelsModel::restore(int row) {
    if (row >= 0 && row < m_items.size()) {
        m_items.at(row)->restore();
    }
}

// ---------------------------------------------------------------- manager

ToplevelManager::ToplevelManager(QObject* parent)
    : QWaylandClientExtensionTemplate<ToplevelManager>(6) {
    // Highest version we speak; wl_registry negotiates down to the
    // compositor's. If the global is absent, isActive() stays false —
    // every request path is gated on it (fail-closed).
    initialize();
    ensureSeat();
    connect(this, &QWaylandClientExtension::activeChanged, this,
            &ToplevelManager::availableChanged);
}

void ToplevelManager::ensureSeat() {
    // activate/close (v3) require wl_seat+serial; bind it via the public
    // Qt native interface (C registry) — see SeatProvider.
    m_seatProvider = new SeatProvider(this);
    m_seatProvider->initialize();
    m_model.setSeatProvider(m_seatProvider);
}

void ToplevelManager::zwlr_foreign_toplevel_manager_v1_toplevel(
    ::zwlr_foreign_toplevel_handle_v1* toplevel) {
    m_model.handleAdded(toplevel);
}

void ToplevelManager::zwlr_foreign_toplevel_manager_v1_finished() {
    // Compositor told us to stop — release the manager global. The model
    // empties through per-handle closed events.
    stop();
}

} // namespace BytwX
