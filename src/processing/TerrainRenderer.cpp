#include "TerrainRenderer.h"
#include <cmath>
#include <stdexcept>
#include <QDir>

using namespace Processing;
using Core::Data::ElevationData;

namespace {
    constexpr float RAD_TO_DEG = 180.0f / 3.14159265358979323846f;
}

TerrainRenderer::TerrainRenderer()
    : m_colorMapper(),
    m_hillShader(),
    m_hillshadeOpacity(0.6f),
    m_blendMode(QPainter::CompositionMode_Multiply)
{
}

QImage TerrainRenderer::render(
    const std::shared_ptr<ElevationData>& elevData,
    RenderMode mode)
{
    if (elevData)
    {
        switch (mode)
        {
        case RenderMode::ColorMap:
            return renderColorMap(*elevData);
        case RenderMode::Hillshade:
            return renderHillshade(*elevData);
        case RenderMode::HillshadeColor:
            return renderHillshadeColor(*elevData);
        default:
            spdlog::warn("Unknown render mode");
            return QImage();
        }
    }
    else
    {
        spdlog::warn("ElevationData is null");
    }
}

void TerrainRenderer::setHillshadeOpacity(float opacity)
{
    m_hillshadeOpacity = std::clamp(opacity, 0.0f, 1.0f);
}

void TerrainRenderer::setBlendMode(QPainter::CompositionMode mode)
{
    m_blendMode = mode;
}

QImage TerrainRenderer::renderColorMap(const ElevationData& elevData)
{
    const int w = elevData.getWidth();
    const int h = elevData.getHeight();

    m_colorMapper.setRange(
        elevData.getMinElevation(),
        elevData.getMaxElevation());

    QImage img(w, h, QImage::Format_ARGB32);

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            float val = elevData.getElevation(x, y);
            img.setPixelColor(x, y, m_colorMapper.mapValueToColor(val));
        }
    }

    return img;
}

QImage TerrainRenderer::renderHillshade(const ElevationData& elevData)
{
    const int w = elevData.getWidth();
    const int h = elevData.getHeight();

    auto hill = m_hillShader.generateHillshade(
        std::make_shared<ElevationData>(elevData));

    QImage img(w, h, QImage::Format_ARGB32);

    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            uint8_t shade = hill[y * w + x];
            img.setPixelColor(x, y, QColor(shade, shade, shade));
        }
    }

    return img;
}

QImage TerrainRenderer::renderHillshadeColor(const ElevationData& elevData)
{
    QImage color = renderColorMap(elevData);
    QImage hill = renderHillshade(elevData);

    return blendImages(color, hill,
        m_hillshadeOpacity,
        m_blendMode);
}

QImage TerrainRenderer::blendImages(
    const QImage& base,
    const QImage& overlay,
    float opacity,
    QPainter::CompositionMode mode)
{
    QImage result = base.copy();

    QPainter painter(&result);
    painter.setCompositionMode(mode);
    painter.setOpacity(opacity);
    painter.drawImage(0, 0, overlay);
    painter.end();

    return result;
}
