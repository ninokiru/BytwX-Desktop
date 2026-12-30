#pragma once

// BytwX::LayerShell — wlr-layer-shell-v1 client (M3.1/Phase 2).
//
// Assigns the layer-shell role to a QQuickWindow's wl_surface, making the
// compositor dock it as a panel/overlay/background instead of a floating
// window. QML sets properties; this class wires the protocol.
//
// Fail-closed: if the compositor doesn't advertise zwlr_layer_shell_v1,
// `available` stays false and windows behave as regular Wayland toplevels.

#include <QQuickWindow>
#include <QWaylandClientExtensionTemplate>
#include <wayland-client-core.h>
#include <QObject>
#include <QString>

struct zwlr_layer_surface_v1;
struct zwlr_layer_shell_v1;

namespace BytwX {

class LayerShell : public QWaylandClientExtensionTemplate<LayerShell> {
public:
    static const struct wl_interface* interface() {
        extern const struct wl_interface wlr_layer_shell_unstable_v1_interface;
        return &wlr_layer_shell_unstable_v1_interface;
    }

    Q_OBJECT
    Q_PROPERTY(bool available READ available NOTIFY availableChanged)

public:
    explicit LayerShell(QObject* parent = nullptr);
    ~LayerShell() override;

    [[nodiscard]] bool available() const { return isActive(); }

    // Attach a QQuickWindow as a layer surface.
    //   layer: "background" | "bottom" | "top" | "overlay"
    //   anchor: bitfield — top=1, bottom=2, left=4, right=8
    //   exclusiveZone: -1 = auto (reserve space), 0 = none, >0 = explicit px
    //   ns: namespace string (e.g. "bytwx-panel")
    Q_INVOKABLE void attachLayerSurface(QQuickWindow* window,
                                        const QString& layer,
                                        int anchor,
                                        int exclusiveZone,
                                        const QString& ns);

    Q_INVOKABLE void setKeyboardInteractivity(QQuickWindow* window,
                                              const QString& mode); // none|exclusive|on_demand

signals:
    void availableChanged();

protected:
    // Generated dispatcher — called when the compositor sends configure/closed
    void zwlr_layer_surface_v1_configure(zwlr_layer_surface_v1* surface,
                                         uint32_t serial, uint32_t width, uint32_t height);
    void zwlr_layer_surface_v1_closed(zwlr_layer_surface_v1* surface);

private:
    struct LayerEntry {
        zwlr_layer_surface_v1* surface = nullptr;
        QQuickWindow* window = nullptr;
    };
    void configureWindow(QQuickWindow* window, uint32_t width, uint32_t height);
    zwlr_layer_surface_v1* findSurface(QQuickWindow* window) const;

    QVector<LayerEntry> m_entries;
};

} // namespace BytwX
