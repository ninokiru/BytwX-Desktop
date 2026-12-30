#pragma once

// BytwX::SeatProvider — wl_seat binding for foreign-toplevel requests.
//
// QWaylandClientExtensionTemplate cannot bind core globals (wl_seat), so this
// provider listens on the registry via the public Qt 6 native interface
// (QNativeInterface::QWaylandApplication::display()) and binds the first
// wl_seat with the C API. Required by activate/close (v3 seat+serial); the
// serial is the client's last-input serial — 0 is accepted by wlroots-based
// compositors for toplevel activation when no input-derived serial is known
// yet (documented; updated from input events in a later milestone).

#include <QObject>
#include <wayland-client-core.h>

struct wl_registry;
struct wl_seat;

namespace BytwX {

class SeatProvider : public QObject {
    Q_OBJECT

public:
    explicit SeatProvider(QObject* parent = nullptr);
    ~SeatProvider() override;

    // Call once after QGuiApplication is up (grabs the wayland display).
    void initialize();

    [[nodiscard]] wl_seat* seat() const { return m_seat; }
    [[nodiscard]] bool hasSeat() const { return m_seat != nullptr; }

private:
    static void registryHandleGlobal(void* data, wl_registry* registry,
                                     uint32_t name, const char* interface,
                                     uint32_t version);
    static void registryHandleGlobalRemove(void* data, wl_registry* registry,
                                           uint32_t name);

    wl_registry* m_registry = nullptr;
    wl_seat* m_seat = nullptr;
    uint32_t m_seatName = 0;
    uint32_t m_seatVersion = 0;
};

} // namespace BytwX
