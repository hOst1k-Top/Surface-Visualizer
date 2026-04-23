#include "ColorMapper.h"
using namespace Processing;

Processing::ColorMapper::ColorMapper() :
    m_minValue(0.0f),
    m_maxValue(1.0f),
    m_scheme(ColorScheme::Terrain),
    m_exaggeration(1.0)
{
    buildGradient();
}

Processing::ColorMapper::ColorMapper(ColorScheme scheme):
    m_minValue(0.0f),
    m_maxValue(1.0f),
    m_scheme(scheme),
    m_exaggeration(1.0)
{
    buildGradient();
}

Processing::ColorMapper::ColorMapper(float minValue, float maxValue, ColorScheme scheme):
    m_minValue(minValue),
    m_maxValue(maxValue),
    m_scheme(scheme),
    m_exaggeration(1.0)
{

}

QColor Processing::ColorMapper::mapValueToColor(float value) const
{
    float normalized = normalize(value);
    return interpolateColor(normalized);
}

void Processing::ColorMapper::setRange(float minValue, float maxValue)
{
    if(maxValue <= minValue) {
        spdlog::warn("Invalid range: min={}, max={}. Using default.", minValue, maxValue);
        m_minValue = 0.0f;
        m_maxValue = 1.0f;
        return;
    }

    m_minValue = minValue;
    m_maxValue = maxValue;

    spdlog::debug("ColorMapper range set to [{}, {}]", minValue, maxValue);
}

void Processing::ColorMapper::setMinValue(float minValue)
{
    m_minValue == minValue;

    spdlog::debug("Color mapper range minium set to {}", minValue);
}

void Processing::ColorMapper::setMaxValue(float maxValue)
{
    m_maxValue = maxValue;

    spdlog::debug("Color mapper range maxium set to {}", maxValue);
}

void Processing::ColorMapper::setColorScheme(ColorScheme scheme)
{
    m_scheme = scheme;
    buildGradient();
}

void Processing::ColorMapper::setCustomStops(const QGradientStops& stops)
{
    if (stops.isEmpty()) {
        spdlog::warn("Cannot set empty gradient stops");
        return;
    }

    m_gradientStops = stops;
    m_scheme = ColorScheme::Custom;

    spdlog::debug("Custom gradient set with {} stops", stops.size());
}

void Processing::ColorMapper::setExaggeration(float factor)
{
    if (factor <= 0.0f) {
        spdlog::warn("Invalid exaggeration factor: {}. Using 1.0", factor);
        m_exaggeration = 1.0f;
        return;
    }

    m_exaggeration = factor;
    spdlog::debug("Exaggeration set to {}", factor);
}

void ColorMapper::buildGradient() {
    m_gradientStops.clear();

    switch (m_scheme) {
    case ColorScheme::Grayscale:
        buildGrayscaleGradient();
        break;
    case ColorScheme::Terrain:
        buildTerrainGradient();
        break;
    case ColorScheme::Atlas:
        buildAtlasGradient();
        break;
    case ColorScheme::Hypsometric:
        buildHypsometricGradient();
        break;
    case ColorScheme::Custom:
        break;
    }
}

void ColorMapper::buildGrayscaleGradient() {
    m_gradientStops.clear();
    m_gradientStops << QGradientStop(0.0, QColor(0, 0, 0))
        << QGradientStop(1.0, QColor(255, 255, 255));
}

void ColorMapper::buildTerrainGradient() {
    m_gradientStops.clear();
    m_gradientStops << QGradientStop(0.0, QColor(34, 139, 34))
        << QGradientStop(0.25, QColor(144, 238, 144))
        << QGradientStop(0.5, QColor(255, 255, 0))
        << QGradientStop(0.7, QColor(139, 69, 19))
        << QGradientStop(0.85, QColor(128, 128, 128))
        << QGradientStop(1.0, QColor(255, 255, 255));
}

void ColorMapper::buildAtlasGradient() {
    m_gradientStops.clear();
    m_gradientStops << QGradientStop(0.0, QColor(0, 102, 204))
        << QGradientStop(0.2, QColor(102, 204, 102))
        << QGradientStop(0.4, QColor(255, 255, 102))
        << QGradientStop(0.6, QColor(255, 153, 51))
        << QGradientStop(0.8, QColor(204, 102, 51))
        << QGradientStop(1.0, QColor(255, 255, 255));
}

void ColorMapper::buildHypsometricGradient() {
    m_gradientStops.clear();
    m_gradientStops << QGradientStop(0.0, QColor(0, 0, 139))
        << QGradientStop(0.2, QColor(135, 206, 250))
        << QGradientStop(0.5, QColor(210, 180, 140))
        << QGradientStop(0.7, QColor(34, 139, 34))
        << QGradientStop(0.85, QColor(139, 69, 19))
        << QGradientStop(1.0, QColor(255, 255, 255));
}

QColor Processing::ColorMapper::interpolateColor(float position) const
{
    if (m_gradientStops.isEmpty()) {
        spdlog::warn("No gradient stops defined, returning black");
        return Qt::black;
    }

    position = std::clamp(position, 0.0f, 1.0f);

    for (const auto& stop : m_gradientStops) {
        if (std::abs(stop.first - position) < 1e-6f) {
            return stop.second;
        }
    }

    const QGradientStop* lowerStop = nullptr;
    const QGradientStop* upperStop = nullptr;

    for (int i = 0; i < m_gradientStops.size() - 1; ++i) {
        if (m_gradientStops[i].first <= position &&
            m_gradientStops[i + 1].first >= position) {
            lowerStop = &m_gradientStops[i];
            upperStop = &m_gradientStops[i + 1];
            break;
        }
    }

    if (!lowerStop || !upperStop) {
        if (position <= m_gradientStops.first().first) {
            return m_gradientStops.first().second;
        }
        else {
            return m_gradientStops.last().second;
        }
    }

    float segmentLength = upperStop->first - lowerStop->first;
    float t = (position - lowerStop->first) / segmentLength;

    QColor lowerColor = lowerStop->second;
    QColor upperColor = upperStop->second;

    int r = static_cast<int>(lowerColor.red() * (1.0f - t) + upperColor.red() * t);
    int g = static_cast<int>(lowerColor.green() * (1.0f - t) + upperColor.green() * t);
    int b = static_cast<int>(lowerColor.blue() * (1.0f - t) + upperColor.blue() * t);
    int a = static_cast<int>(lowerColor.alpha() * (1.0f - t) + upperColor.alpha() * t);

    return QColor(r, g, b, a);
}

float ColorMapper::normalize(float value) const {
    float normalized = (value - m_minValue) / (m_maxValue - m_minValue);

    if(m_exaggeration != 1.0f) normalized = std::pow(normalized, 1.0f / m_exaggeration);

    return std::clamp(normalized, 0.0f, 1.0f);
}