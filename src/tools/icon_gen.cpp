#include <QDir>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <iostream>

int main(int argc, char *argv[]) {
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    QGuiApplication app(argc, argv);

    if (argc < 3) {
        std::cerr << "Usage: dscale-icon-gen <input.svg> <output_hicolor_dir>\n";
        return 1;
    }

    const QString svgPath = QString::fromLocal8Bit(argv[1]);
    const QString outBase = QString::fromLocal8Bit(argv[2]);

    QSvgRenderer renderer(svgPath);
    if (!renderer.isValid()) {
        std::cerr << "Invalid SVG file: " << svgPath.toStdString() << "\n";
        return 2;
    }

    const int sizes[] = {16, 24, 32, 48, 64, 128, 256, 512};
    for (int sz : sizes) {
        const QString dirPath =
            QStringLiteral("%1/%2x%2/apps").arg(outBase).arg(sz);
        QDir().mkpath(dirPath);

        QImage img(sz, sz, QImage::Format_ARGB32_Premultiplied);
        img.fill(Qt::transparent);

        QPainter painter(&img);
        painter.setRenderHint(QPainter::Antialiasing, true);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, true);
        renderer.render(&painter, QRectF(0, 0, sz, sz));
        painter.end();

        const QString pngPath = dirPath + QStringLiteral("/io.github.vnschneider.dscale.png");
        if (!img.save(pngPath, "PNG")) {
            std::cerr << "Failed to write PNG: " << pngPath.toStdString() << "\n";
            return 3;
        }
    }

    return 0;
}
