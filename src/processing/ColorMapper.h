#pragma once

#include <QColor>
#include <QLinearGradient>
#include <QMap>
#include <memory>
#include <spdlog/spdlog.h>

namespace Enums
{
    enum class ColorScheme {
        Grayscale,
        Terrain,
        Atlas,
        Hypsometric,
        Custom
    };
}

namespace Processing {
    using Enums::ColorScheme;

    class ColorMapper {
    public:
        ColorMapper();
        explicit ColorMapper(ColorScheme scheme);
        ColorMapper(float minValue, float maxValue, ColorScheme scheme = ColorScheme::Terrain);

        QColor mapValueToColor(float value) const;

        void setRange(float minValue, float maxValue);
        void setMinValue(float minValue);
        void setMaxValue(float maxValue);
        float getMinValue() const { return m_minValue; }
        float getMaxValue() const { return m_maxValue; }

        void setColorScheme(ColorScheme scheme);
        ColorScheme getColorScheme() const { return m_scheme; }

        const QGradientStops& gradientStops() const { return m_gradientStops; }

        void setCustomStops(const QGradientStops& stops);

        void setExaggeration(float factor);
        
    private:
        float m_minValue;
        float m_maxValue;
        ColorScheme m_scheme;
        QGradientStops m_gradientStops;
        float m_exaggeration;

        void buildGradient();
        void buildGrayscaleGradient();
        void buildTerrainGradient();
        void buildAtlasGradient();
        void buildHypsometricGradient();

        QColor interpolateColor(float position) const;
        float normalize(float value) const;
    };
}