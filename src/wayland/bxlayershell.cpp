#include "bxlayershell.h"

#include "qwayland-wlr-layer-shell-unstable-v1.h"

#include <QtGui/QGuiApplication>
#include <QtGui/qpa/qplatformnativeinterface.h> // private header — requires Qt6::GuiPrivate
#include <QDebug>

namespace BytwX {

// Generated protocol wrapper for the manager global.
using ShellWrapper = QtWayland::zwlr_layer_shell_v1;

// Per-window handle wrapping the layer surface.
class LayerSurfaceHandle : public QObject, public QtWayland::zwlr_layer_surface_v1 {
public:
    LayerSurfaceHandle(::zwlr_layer_surface_v1* obj, QQuickWindow* win)
        : QtWayland::zwlr_layer_surface_v1(obj), m_window(win) {}
    ~LayerSurfaceHandle() override {
        if (isInitialized()) zwlr_layer_surface_v1_destroy();
    }

    void zwlr_layer_surface_v1_configure(uint32_t serial, uint32_t width, uint32_t height) {
        ack_configure(serial);
        if (width > 0) m_window->setWidth(static_cast<int>(width));
        if (height > 0) m_window->setHeight(static_cast<int>(height));
    }

    void zwlr_layer_surface_v1_closed() {
        m_window->close();
    }

private:
    QQuickWindow* m_window = nullptr;
};

// ------------------------------------------------------------------ manager

LayerShell::LayerShell(QObject* parent)
    : QWaylandClientExtensionTemplate<LayerShell>(4) {
    initialize();
    connect(this, &QWaylandClientExtension::activeChanged,
            this, &LayerShell::availableChanged);
}

LayerShell::~LayerShell() = default;

zwlr_layer_surface_v1* LayerShell::findSurface(QQuickWindow* window) const {
    for (const auto& entry : m_entries) {
        if (entry.window == window) return entry.surface;
    }
    return nullptr;
}

void LayerShell::attachLayerSurface(QQuickWindow* window,
                                    const QString& layer,
                                    int anchor,
                                    int exclusiveZone,
                                    const QString& ns) {
    if (!isActive() || !window) {
        qWarning() << "LayerShell: not available or null window — surface not attached";
        return;
    }

    // Get the wl_surface backing this QQuickWindow. QPlatformNativeInterface
    // is a private Qt header — the target links Qt6::GuiPrivate (no public
    // wl_surface accessor exists for a plain QQuickWindow in Qt 6).
    auto* native = QGuiApplication::platformNativeInterface();
    auto* wlSurface = static_cast<struct ::wl_surface*>(
        native->nativeResourceForWindow("surface", window));
    if (!wlSurface) {
        qWarning() << "LayerShell: cannot get wl_surface for window";
        return;
    }

    // Map layer name → protocol enum.
    uint32_t layerEnum = 2; // top (default)
    if (layer == QStringLiteral("background")) layerEnum = 0;
    else if (layer == QStringLiteral("bottom")) layerEnum = 1;
    else if (layer == QStringLiteral("overlay")) layerEnum = 3;

    // Create the layer surface via the manager global.
    // The QtWayland generated class provides the request methods.
    auto* shell = static_cast<ShellWrapper*>(this);
    auto* surface = shell->get_layer_surface(
        wlSurface, nullptr /* output = all */, layerEnum, ns.toUtf8().constData());

    // Configure the layer surface.
    auto* handle = new LayerSurfaceHandle(surface, window);

    // Set anchors and exclusive zone.
    handle->set_anchor(static_cast<uint32_t>(anchor));
    handle->set_exclusive_zone(exclusiveZone);
    handle->set_margin(0, 0, 0, 0);

    // Keyboard interactivity.
    handle->set_keyboard_interactivity(
        layer == QStringLiteral("overlay") ? 2 /* on_demand */ : 1 /* exclusive */);

    // Size: 0 means "use compositor-anchored size".
    // For the panel: anchor top|left|right with exclusive zone = panel height.
    handle->set_size(0, 0);

    // Track for cleanup.
    m_entries.append({surface, window});

    // The window needs to be re-mapped for the compositor to pick up the
    // new role. Hide and show triggers a new commit with the layer role.
    window->hide();
    window->show();

    qDebug() << "LayerShell: attached" << ns << "layer=" << layer
             << "anchor=" << anchor << "exclusive=" << exclusiveZone;
}

void LayerShell::setKeyboardInteractivity(QQuickWindow* window, const QString& mode) {
    auto* surface = findSurface(window);
    if (!surface) return;

    // We need the handle wrapper to call the request. Since we stored the
    // raw pointer, we can't easily call methods. For simplicity, just
    // use the raw protocol calls via the generated class.
    // TODO: refactor to store LayerSurfaceHandle pointers.
    Q_UNUSED(mode);
}

void LayerShell::zwlr_layer_surface_v1_configure(
    zwlr_layer_surface_v1* surface, uint32_t serial,
    uint32_t width, uint32_t height) {
    // Delegate to the handle.
    for (const auto& entry : m_entries) {
        if (entry.surface == surface) {
            // ack_configure
            QtWayland::zwlr_layer_surface_v1(surface).ack_configure(serial);
            if (width > 0) entry.window->setWidth(static_cast<int>(width));
            if (height > 0) entry.window->setHeight(static_cast<int>(height));
            return;
        }
    }
}

void LayerShell::zwlr_layer_surface_v1_closed(zwlr_layer_surface_v1* surface) {
    for (int i = 0; i < m_entries.size(); ++i) {
        if (m_entries[i].surface == surface) {
            m_entries[i].window->close();
            m_entries.removeAt(i);
            return;
        }
    }
}

} // namespace BytwX
