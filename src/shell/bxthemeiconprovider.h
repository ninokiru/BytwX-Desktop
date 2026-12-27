#pragma once

// BytwX::ThemeIconProvider — freedesktop icon theme lookup exposed to QML as
// "image://bytwx-icons/<name>" (M2.6 icon lookup for third-party app icons).
// Falls back to the generic executable icon, then to an empty pixmap.

#include <QQuickImageProvider>

namespace BytwX {

class ThemeIconProvider : public QQuickImageProvider {
public:
    explicit ThemeIconProvider();

    QPixmap requestPixmap(const QString& id, QSize* size,
                          const QSize& requestedSize) override;
};

} // namespace BytwX
