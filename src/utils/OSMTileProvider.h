#pragma once
#include "../core/ElevationData.h"
#include <QImage>
#include <QPainter>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QEventLoop>
#include <QCache>
#include <QThread>
#include <cmath>
#include <QFile>
#include <spdlog/spdlog.h>

namespace Core {
    namespace Utils {

        class OSMTileProvider {
        public:
            struct TileRange {
                int minX, maxX;
                int minY, maxY;
                int zoom;
            };

            OSMTileProvider()
            {
                m_manager = std::make_unique<QNetworkAccessManager>();
            }

            TileRange getTileRange(const Data::Bounds& bounds, int zoom) const {
                auto t1 = geoToTile(bounds.minY, bounds.minX, zoom);
                auto t2 = geoToTile(bounds.maxY, bounds.maxX, zoom);

                TileRange r;
                r.minX = std::min(t1.first, t2.first);
                r.maxX = std::max(t1.first, t2.first);
                r.minY = std::min(t1.second, t2.second);
                r.maxY = std::max(t1.second, t2.second);
                r.zoom = zoom;
                return r;
            }

            QImage buildTexture(const Data::Bounds& bounds, int zoom) {
                auto range = getTileRange(bounds, zoom);

                int tileSize = 256;
                int width = (range.maxX - range.minX + 1) * tileSize;
                int height = (range.maxY - range.minY + 1) * tileSize;

                QImage result(width, height, QImage::Format_RGB32);
                result.fill(Qt::black);

                QPainter painter(&result);

                for (int x = range.minX; x <= range.maxX; ++x) {
                    for (int y = range.minY; y <= range.maxY; ++y) {

                        QImage tile = getTile(x, y, zoom);

                        int px = (x - range.minX) * tileSize;
                        int py = (y - range.minY) * tileSize;

                        painter.drawImage(px, py, tile);

                        QThread::msleep(50);
                    }
                }

                return result;
            }

        private:
            std::pair<int, int> geoToTile(double lat, double lon, int zoom) const {
                double latRad = lat * M_PI / 180.0;
                int n = 1 << zoom;

                int xtile = static_cast<int>((lon + 180.0) / 360.0 * n);
                int ytile = static_cast<int>(
                    (1.0 - std::log(std::tan(latRad) + 1.0 / std::cos(latRad)) / M_PI) / 2.0 * n
                    );

                return { xtile, ytile };
            }

            QString tileKey(int x, int y, int z) const {
                return QString("%1_%2_%3").arg(z).arg(x).arg(y);
            }

            QImage getTile(int x, int y, int zoom) {
                QString key = tileKey(x, y, zoom);

                if (m_cache.contains(key)) {
                    return *m_cache.object(key);
                }

                QImage img = downloadTile(x, y, zoom);

                if (!img.isNull()) {
                    m_cache.insert(key, new QImage(img));
                }

                return img;
            }

            QImage downloadTile(int x, int y, int zoom) {
                QString urlStr = QString("https://tile.openstreetmap.org/%1/%2/%3.png")
                    .arg(zoom).arg(x).arg(y);

                QUrl url(urlStr);

                QNetworkRequest request(url);
                request.setRawHeader("User-Agent", "TerrainViewer/1.0 (contact: local-app)");
                request.setRawHeader("Referer", "https://localhost/");

                QNetworkReply* reply = m_manager->get(request);

                QEventLoop loop;
                QObject::connect(reply, &QNetworkReply::finished,
                    &loop, &QEventLoop::quit);
                loop.exec();

                QByteArray data = reply->readAll();
                reply->deleteLater();

                QImage img;
                bool ok = img.loadFromData(data);
                return img;
            }

        private:
            std::unique_ptr<QNetworkAccessManager> m_manager;
            QCache<QString, QImage> m_cache{ 200 };
        };

    }
}