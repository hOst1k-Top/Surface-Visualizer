#pragma once

#include <QImage>
#include <QPainter>
#include <memory>
#include "ColorMapper.h"
#include "HillShader.h"
#include "../core/ElevationData.h"

namespace Processing {
    using Core::Data::ElevationData;

    enum class RenderMode {
        ColorMap,
        Hillshade,
        HillshadeColor
    };

    class TerrainRenderer {
    public:
        TerrainRenderer();

        QImage render(
            const std::shared_ptr<ElevationData>& elevData,
            RenderMode mode = RenderMode::HillshadeColor
        );

        ColorMapper& colorMapper() { return m_colorMapper; }
        HillShader& hillShader() { return m_hillShader; }

        const ColorMapper& colorMapper() const { return m_colorMapper; }
        const HillShader& hillShader() const { return m_hillShader; }

        void setHillshadeOpacity(float opacity);
        float getHillshadeOpacity() const { return m_hillshadeOpacity; }

        void setBlendMode(QPainter::CompositionMode mode);
        QPainter::CompositionMode getBlendMode() const { return m_blendMode; }

    private:
        ColorMapper m_colorMapper;
        HillShader m_hillShader;

        float m_hillshadeOpacity;
        QPainter::CompositionMode m_blendMode;

        QImage renderColorMap(const ElevationData& elevData);
        QImage renderHillshade(const ElevationData& elevData);
        QImage renderHillshadeColor(const ElevationData& elevData);

        QImage blendImages(const QImage& base, const QImage& overlay,
            float opacity, QPainter::CompositionMode mode);
    };
}