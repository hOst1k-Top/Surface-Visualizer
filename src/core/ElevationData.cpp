#include "ElevationData.h"
#include <spdlog/spdlog.h>
#include <numeric>

using namespace Core::Data;

ElevationData::ElevationData(int width, int height)
    : m_width(width)
    , m_height(height)
    , m_data(static_cast<size_t>(width)* height, 0.0f)
    , m_minElev(std::numeric_limits<float>::max())
    , m_maxElev(std::numeric_limits<float>::lowest())
    , m_geoBounds()
{
    if (width <= 0 || height <= 0) {
        spdlog::error("Invalid dimensions: {}x{}", width, height);
        throw std::invalid_argument("Width and height must be positive");
    }

    spdlog::trace("Created ElevationData: {}x{}", width, height);
}

float ElevationData::getElevation(int x, int y) const {
    if (!isValid(x, y)) {
        spdlog::error("Coordinates out of bounds: ({}, {}), valid range: [0, {}) x [0, {})",
            x, y, m_width, m_height);
        throw std::out_of_range("Coordinates out of bounds");
    }
    return m_data[y * m_width + x];
}

void ElevationData::setElevation(int x, int y, float value) {
    if (!isValid(x, y)) {
        spdlog::error("Coordinates out of bounds: ({}, {}), valid range: [0, {}) x [0, {})",
            x, y, m_width, m_height);
        throw std::out_of_range("Coordinates out of bounds");
    }

    m_data[y * m_width + x] = value;
    updateMinMax(value);
}

void ElevationData::updateMinMax(float value) {
    if (std::isnan(value) || std::isinf(value)) {
        return;
    }

    if (value < m_minElev) {
        m_minElev = value;
    }
    if (value > m_maxElev) {
        m_maxElev = value;
    }
}

void ElevationData::recalculateMinMax() {
    m_minElev = std::numeric_limits<float>::max();
    m_maxElev = std::numeric_limits<float>::lowest();

    for (const float& value : m_data) {
        updateMinMax(value);
    }

    spdlog::debug("Recalculated min/max: {:.2f} / {:.2f}", m_minElev, m_maxElev);
}

float ElevationData::getInterpolated(float x, float y) const {
    int x0 = static_cast<int>(std::floor(x));
    int y0 = static_cast<int>(std::floor(y));
    int x1 = x0 + 1;
    int y1 = y0 + 1;

    if (x0 < 0 || x1 >= m_width || y0 < 0 || y1 >= m_height) {
        int clampedX = std::clamp(static_cast<int>(x), 0, m_width - 1);
        int clampedY = std::clamp(static_cast<int>(y), 0, m_height - 1);
        return getElevation(clampedX, clampedY);
    }

    // Веса интерполяции
    float wx = x - x0;
    float wy = y - y0;

    float v00 = getElevation(x0, y0);
    float v10 = getElevation(x1, y0);
    float v01 = getElevation(x0, y1);
    float v11 = getElevation(x1, y1);

    if (std::isnan(v00) || std::isnan(v10) || std::isnan(v01) || std::isnan(v11)) {
        if (!std::isnan(v00)) return v00;
        if (!std::isnan(v10)) return v10;
        if (!std::isnan(v01)) return v01;
        if (!std::isnan(v11)) return v11;
        return std::numeric_limits<float>::quiet_NaN();
    }

    // Билинейная интерполяция
    float v0 = v00 * (1.0f - wx) + v10 * wx;
    float v1 = v01 * (1.0f - wx) + v11 * wx;

    return v0 * (1.0f - wy) + v1 * wy;
}

float ElevationData::getMean() const {
    float sum = 0.0f;
    size_t validCount = 0;

    for (const float& value : m_data) {
        if (!std::isnan(value) && !std::isinf(value)) {
            sum += value;
            validCount++;
        }
    }

    return validCount > 0 ? sum / validCount : 0.0f;
}

float ElevationData::getStdDev() const {
    float mean = getMean();
    float sumSquaredDiff = 0.0f;
    size_t validCount = 0;

    for (const float& value : m_data) {
        if (!std::isnan(value) && !std::isinf(value)) {
            float diff = value - mean;
            sumSquaredDiff += diff * diff;
            validCount++;
        }
    }

    return validCount > 1 ? std::sqrt(sumSquaredDiff / (validCount - 1)) : 0.0f;
}