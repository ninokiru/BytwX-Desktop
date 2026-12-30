#include "bxseat.h"

#include <QGuiApplication>
#include <QDebug>
#include <QtGui/QNativeInterface>

#include <wayland-client.h>

namespace BytwX {

namespace {

constexpr wl_registry_listener kRegistryListener = {
    registryHandleGlobal,
    registryHandleGlobalRemove,
};

} // namespace

SeatProvider::SeatProvider(QObject* parent) : QObject(parent) {}

SeatProvider::~SeatProvider() {
    if (m_seat) {
        wl_seat_release(m_seat); // v5+ release; falls back semantically
    }
    if (m_registry) {
        wl_registry_destroy(m_registry);
    }
}

void SeatProvider::initialize() {
    auto* waylandApp = QGuiApplication::nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!waylandApp || !waylandApp->display()) {
        qWarning() << "SeatProvider: no Wayland display (offscreen or non-Wayland platform)";
        return;
    }
    auto* display = waylandApp->display();
    m_registry = wl_display_get_registry(display);
    wl_registry_add_listener(m_registry, &kRegistryListener, this);
    // Roundtrip twice: first delivers globals, second delivers bind replies.
    wl_display_roundtrip(display);
    wl_display_roundtrip(display);
    if (m_seat) {
        qDebug() << "SeatProvider: wl_seat bound (version" << m_seatVersion << ")";
    } else {
        qWarning() << "SeatProvider: no wl_seat advertised — window activation requests will be disabled";
    }
}

void SeatProvider::registryHandleGlobal(void* data, wl_registry* registry,
                                        uint32_t name, const char* interface,
                                        uint32_t version) {
    auto* self = static_cast<SeatProvider*>(data);
    if (qstrcmp(interface, "wl_seat") == 0 && !self->m_seat) {
        self->m_seat = static_cast<wl_seat*>(
            wl_registry_bind(registry, name, &wl_seat_interface,
                             qMin(version, 5u)));
        self->m_seatName = name;
        self->m_seatVersion = qMin(version, 5u);
    }
}

void SeatProvider::registryHandleGlobalRemove(void* data, wl_registry* registry,
                                              uint32_t name) {
    Q_UNUSED(registry);
    auto* self = static_cast<SeatProvider*>(data);
    if (self->m_seat && name == self->m_seatName) {
        wl_seat_release(self->m_seat);
        self->m_seat = nullptr;
    }
}

} // namespace BytwX
