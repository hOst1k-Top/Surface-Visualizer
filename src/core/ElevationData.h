#pragma once

#include <vector>
#include <limits>
#include <cmath>
#include <algorithm>
#include <stdexcept>

namespace Core {
    namespace Data {

        struct Bounds {
            double minX = 0.0;
            double minY = 0.0;
            double maxX = 0.0;
            double maxY = 0.0;

            Bounds() = default;
            Bounds(double minX, double minY, double maxX, double maxY)
                : minX(minX), minY(minY), maxX(maxX), maxY(maxY) {
            }

            double width() const { return maxX - minX; }
            double height() const { return maxY - minY; }
            bool isValid() const { return maxX > minX && maxY > minY; }
        };

        class ElevationData {
        public:
            ElevationData(int width, int height);

            float getElevation(int x, int y) const;
            void setElevation(int x, int y, float value);

            int getWidth() const { return m_width; }
            int getHeight() const { return m_height; }
            float getMinElevation() const { return m_minElev; }
            float getMaxElevation() const { return m_maxElev; }
            const Bounds& getBounds() const { return m_geoBounds; }

            void setBounds(const Bounds& bounds) { m_geoBounds = bounds; }
            void setBounds(double minX, double minY, double maxX, double maxY) {
                m_geoBounds = Bounds(minX, minY, maxX, maxY);
            }

            bool isValid(int x, int y) const {
                return x >= 0 && x < m_width && y >= 0 && y < m_height;
            }

            float getInterpolated(float x, float y) const;
            void recalculateMinMax();

            const std::vector<float>& data() const { return m_data; }
            std::vector<float>& data() { return m_data; }

            float getMean() const;
            float getStdDev() const;

        private:
            int m_width;
            int m_height;
            std::vector<float> m_data;
            float m_minElev;
            float m_maxElev;
            Bounds m_geoBounds;

            void updateMinMax(float value);
        };
    }
}