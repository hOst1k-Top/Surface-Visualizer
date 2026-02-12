#include "HillShader.h"
#include <cmath>
#include <algorithm>

using namespace Processing;
using Core::Data::ElevationData;

namespace {
    constexpr float DEG_TO_RAD = 3.14159265358979323846f / 180.0f;
}

HillShader::HillShader()
    : m_azimuth(315.0f),
    m_altitude(45.0f),
    m_zFactor(1.0f),
    m_exaggeration(1.0f),
    m_multiDirectional(false)
{
}

HillShader::HillShader(float azimuth, float altitude)
    : m_azimuth(azimuth),
    m_altitude(altitude),
    m_zFactor(1.0f),
    m_exaggeration(1.0f),
    m_multiDirectional(false)
{
}

void HillShader::setLightDirection(float azimuth, float altitude)
{
    m_azimuth = std::fmod(azimuth, 360.0f);
    if (m_azimuth < 0.0f)
        m_azimuth += 360.0f;

    m_altitude = std::clamp(altitude, 0.0f, 90.0f);
}

std::vector<uint8_t> HillShader::generateHillshade(
    const std::shared_ptr<ElevationData>& elevData) const
{
    if (!elevData)
        throw std::invalid_argument("ElevationData is null");

    const int width = elevData->getWidth();
    const int height = elevData->getHeight();

    std::vector<uint8_t> result(width * height);

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            if (m_multiDirectional)
            {
                result[y * width + x] =
                    calculateMultiDirectionalShading(*elevData, x, y);
            }
            else
            {
                float dzdx = 0.0f;
                float dzdy = 0.0f;

                calculateGradients(*elevData, x, y, dzdx, dzdy);

                float slope = std::atan(m_exaggeration *
                    std::sqrt(dzdx * dzdx + dzdy * dzdy));

                float aspect = std::atan2(dzdy, -dzdx);

                result[y * width + x] =
                    calculateShading(slope, aspect);
            }
        }
    }

    return result;
}

void HillShader::calculateGradients(
    const ElevationData& elevData,
    int x, int y,
    float& dzdx,
    float& dzdy
) const
{
    auto clampX = [&](int v) {
        return std::clamp(v, 0, elevData.getWidth() - 1);
        };
    auto clampY = [&](int v) {
        return std::clamp(v, 0, elevData.getHeight() - 1);
        };

    float z1 = elevData.getElevation(clampX(x - 1), clampY(y - 1));
    float z2 = elevData.getElevation(clampX(x), clampY(y - 1));
    float z3 = elevData.getElevation(clampX(x + 1), clampY(y - 1));
    float z4 = elevData.getElevation(clampX(x - 1), clampY(y));
    float z5 = elevData.getElevation(clampX(x), clampY(y));
    float z6 = elevData.getElevation(clampX(x + 1), clampY(y));
    float z7 = elevData.getElevation(clampX(x - 1), clampY(y + 1));
    float z8 = elevData.getElevation(clampX(x), clampY(y + 1));
    float z9 = elevData.getElevation(clampX(x + 1), clampY(y + 1));

    float cellSizeX = static_cast<float>(
        elevData.getBounds().width() / elevData.getWidth());
    float cellSizeY = static_cast<float>(
        elevData.getBounds().height() / elevData.getHeight());

    cellSizeX = std::max(cellSizeX, 1e-6f);
    cellSizeY = std::max(cellSizeY, 1e-6f);

    dzdx = ((z3 + 2 * z6 + z9) - (z1 + 2 * z4 + z7)) /
        (8.0f * cellSizeX) * m_zFactor;

    dzdy = ((z7 + 2 * z8 + z9) - (z1 + 2 * z2 + z3)) /
        (8.0f * cellSizeY) * m_zFactor;
}

uint8_t HillShader::calculateShading(float slope, float aspect) const
{
    float azimuthRad = (360.0f - m_azimuth + 90.0f);
    if (azimuthRad >= 360.0f)
        azimuthRad -= 360.0f;

    azimuthRad *= DEG_TO_RAD;
    float altitudeRad = m_altitude * DEG_TO_RAD;

    float shaded =
        std::sin(altitudeRad) * std::sin(slope) +
        std::cos(altitudeRad) * std::cos(slope) *
        std::cos(azimuthRad - aspect);

    shaded = std::max(0.0f, shaded);

    return static_cast<uint8_t>(
        std::clamp(shaded * 255.0f, 0.0f, 255.0f));
}

uint8_t HillShader::calculateMultiDirectionalShading(
    const ElevationData& elevData,
    int x, int y
) const
{
    constexpr float directions[4] = { 315.0f, 45.0f, 225.0f, 135.0f };

    float dzdx = 0.0f;
    float dzdy = 0.0f;

    calculateGradients(elevData, x, y, dzdx, dzdy);

    float slope = std::atan(m_exaggeration *
        std::sqrt(dzdx * dzdx + dzdy * dzdy));
    float aspect = std::atan2(dzdy, -dzdx);

    float sum = 0.0f;

    for (float dir : directions)
    {
        float az = (360.0f - dir + 90.0f);
        if (az >= 360.0f)
            az -= 360.0f;

        az *= DEG_TO_RAD;
        float alt = m_altitude * DEG_TO_RAD;

        float shaded =
            std::sin(alt) * std::sin(slope) +
            std::cos(alt) * std::cos(slope) *
            std::cos(az - aspect);

        sum += std::max(0.0f, shaded);
    }

    float avg = sum / 4.0f;

    return static_cast<uint8_t>(
        std::clamp(avg * 255.0f, 0.0f, 255.0f));
}