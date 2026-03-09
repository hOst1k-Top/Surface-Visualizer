#pragma once

#include <memory>
#include <cstdint>
#include <vector>
#include "../core/ElevationData.h"

namespace Processing {
    using Core::Data::ElevationData;

    class HillShader {
    public:
        HillShader();
        HillShader(float azimuth, float altitude);

        std::vector<uint8_t> generateHillshade(
            const std::shared_ptr<ElevationData>& elevData) const;

        void setLightDirection(float azimuth, float altitude);
        float getAzimuth() const { return m_azimuth; }
        float getAltitude() const { return m_altitude; }

        void setZFactor(float zFactor) { m_zFactor = zFactor; }
        void setExaggeration(float exaggeration) { m_exaggeration = exaggeration; }
        void setMultiDirectional(bool enabled) { m_multiDirectional = enabled; }

        float getZFactor() const { return m_zFactor; }
        float getExaggeration() const { return m_exaggeration; }
        bool isMultiDirectional() const { return m_multiDirectional; }

    private:
        float m_azimuth;
        float m_altitude;
        float m_zFactor;
        float m_exaggeration;
        bool m_multiDirectional;

        void calculateGradients(
            const ElevationData& elevData,
            int x, int y,
            float& dzdx,
            float& dzdy
        ) const;

        uint8_t calculateShading(float slope, float aspect) const;

        uint8_t calculateMultiDirectionalShading(
            const ElevationData& elevData,
            int x, int y
        ) const;
    };
}