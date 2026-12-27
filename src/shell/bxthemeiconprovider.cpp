#include "bxthemeiconprovider.h"

#include <QIcon>
#include <QPainter>

namespace BytwX {

ThemeIconProvider::ThemeIconProvider()
    : QQuickImageProvider(QQuickImageProvider::Pixmap) {}

QPixmap ThemeIconProvider::requestPixmap(const QString& id, QSize* size,
                                         const QSize& requestedSize) {
    const int target = requestedSize.width() > 0 ? requestedSize.width() : 32;
    QIcon icon = QIcon::fromTheme(id, QIcon::fromTheme(
        QStringLiteral("application-x-executable")));

    QPixmap pixmap = icon.pixmap(target, target);
    if (pixmap.isNull()) {
        pixmap = QPixmap(target, target);
        pixmap.fill(Qt::transparent);
    }
    if (size) {
        *size = pixmap.size();
    }
    return pixmap;
}

} // namespace BytwX
