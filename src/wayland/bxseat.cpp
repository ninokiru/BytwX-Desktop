#include "bxseat.h"

#include <QGuiApplication>
#include <QByteArray>
#include <QDebug>
// Public header declaring QNativeInterface::QWaylandApplication (QtGui).
// <QtGui/QNativeInterface> does not exist (verified in CI — apt Qt 6.10).
#include <QtGui/qguiapplication_platform.h>

#include <wayland-client.h>

namespace BytwX {

// (Listener callbacks are private static members of SeatProvider — the
// wl_registry_listener is built inside initialize(), where member names
// resolve; namespace-scope private access does not.)

SeatProvider::SeatProvider(QObject* parent) : QObject(parent) {}

SeatProvider::~SeatProvider() {
    if (m_seat) {
        // release is the v5+ destructor request — sending it to a v<5 seat
        // is a protocol error. Older seats have no destructor request:
        // destroy the proxy client-side only.
        if (m_seatVersion >= 5) {
            wl_seat_release(m_seat);
        } else {
            wl_seat_destroy(m_seat);
        }
    }
    if (m_registry) {
        wl_registry_destroy(m_registry);
    }
}

void SeatProvider::initialize() {
    // nativeInterface<T>() is a const member — call it on the instance
    // (QGuiApplication::nativeInterface without an object is ill-formed).
    auto* waylandApp = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>();
    if (!waylandApp || !waylandApp->display()) {
        qWarning() << "SeatProvider: no Wayland display (offscreen or non-Wayland platform)";
        return;
    }
    auto* display = waylandApp->display();
    // Static local: the listener struct must outlive add_listener (libwayland
    // stores the pointer) and member functions are only nameable here.
    static const wl_registry_listener kRegistryListener = {
        &SeatProvider::registryHandleGlobal,
        &SeatProvider::registryHandleGlobalRemove,
    };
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
    if (qstrcmp(interface, "wl_seat") == 0 && !self->hasSeat()) {
        const uint32_t bound = qMin(version, 5u);
        self->m_seat = static_cast<wl_seat*>(
            wl_registry_bind(registry, name, &wl_seat_interface, bound));
        self->m_seatName = name;
        self->m_seatVersion = bound;
    }
}

void SeatProvider::registryHandleGlobalRemove(void* data, wl_registry* registry,
                                              uint32_t name) {
    Q_UNUSED(registry);
    auto* self = static_cast<SeatProvider*>(data);
    if (self->m_seat && name == self->m_seatName) {
        if (self->m_seatVersion >= 5) {
            wl_seat_release(self->m_seat);
        } else {
            wl_seat_destroy(self->m_seat);
        }
        self->m_seat = nullptr;
    }
}

} // namespace BytwX
