#pragma once
#include "../core/ElevationData.h"
#include <QVector2D>
#include <QPoint>
#include <QPointF>

namespace Core {
    namespace Utils {
        class ElevationCoordMapper {
        public:
            ElevationCoordMapper(const Data::ElevationData& data)
                : m_data(data) {
            }

            QVector2D toNormalized(int x, int y) const {
                return {
                    static_cast<float>(x) / (m_data.getWidth() - 1),
                    static_cast<float>(y) / (m_data.getHeight() - 1)
                };
            }

            QPoint toGrid(float u, float v) const {
                int x = static_cast<int>(u * (m_data.getWidth() - 1));
                int y = static_cast<int>(v * (m_data.getHeight() - 1));
                return { x, y };
            }

            QVector2D toGeo(int x, int y) const {
                auto uv = toNormalized(x, y);
                const auto& b = m_data.getBounds();

                return {
                    static_cast<float>(b.minX + uv.x() * b.width()),
                    static_cast<float>(b.minY + uv.y() * b.height())
                };
            }

            QPointF toGrid(double geoX, double geoY) const {
                const auto& b = m_data.getBounds();

                double u = (geoX - b.minX) / b.width();
                double v = (geoY - b.minY) / b.height();

                double x = u * (m_data.getWidth() - 1);
                double y = v * (m_data.getHeight() - 1);

                return { x, y };
            }

            QVector2D geoToNormalized(double geoX, double geoY) const {
                const auto& b = m_data.getBounds();

                float u = static_cast<float>((geoX - b.minX) / b.width());
                float v = static_cast<float>((geoY - b.minY) / b.height());

                return { u, v };
            }

        private:
            const Data::ElevationData& m_data;
        };
    }
}