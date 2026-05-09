#pragma once

#include <vector>
#include <memory>
#include <QVector3D>
#include <QVector2D>
#include <spdlog/spdlog.h>
#include "ElevationData.h"
#include "../processing/ColorMapper.h"

namespace Enums
{
    enum class ColorScheme;
    enum class ColorMode
    {
        Absolute,
        Relative,
        Texture
    };
}

namespace Processing 
{
    class ColorMapper;
}

namespace Core {
    namespace Visualization {
        using Data::ElevationData;

        struct Vertex {
            QVector3D position;
            QVector3D normal;
            QVector3D color;
            QVector2D uv;

            Vertex() = default;
            Vertex(const QVector3D& pos, const QVector3D& norm = QVector3D(0, 1, 0), const QVector3D& col = QVector3D(1, 1, 1), const QVector2D& texture = QVector2D(1,1))
                : position(pos), normal(norm), color(col), uv(texture) 
            {
            }
        };

        class TerrainMesh {
        public:
            TerrainMesh(float verticalScale = 1.0f, int lodLevel = 0, Enums::ColorScheme scheme = Enums::ColorScheme::Terrain);
            explicit TerrainMesh(const std::shared_ptr<ElevationData>& elevData, float verticalScale = 1.0f, int lodLevel = 0, Enums::ColorScheme scheme = Enums::ColorScheme::Terrain);

            void setData(const std::shared_ptr<ElevationData>& elevData);
            void setLodLevel(int targerReduction);
            void setVerticalScale(float targetScale);
            void setSmooth(bool enabled);
            void setSmoothIterations(int iteration);
            void setColorMode(Enums::ColorMode mode);
            void setColorScheme(Enums::ColorScheme scheme);
            
            const std::vector<Vertex>& vertices() const { return m_vertices; }
            const std::vector<unsigned int>& indices() const { return m_indices; }
            
            std::vector<Vertex>& vertices() { return m_vertices; }
            std::vector<unsigned int>& indices() { return m_indices; }
            
            size_t vertexCount() const { return m_vertices.size(); }
            size_t indexCount() const { return m_indices.size(); }

            float getVerticalScale() const { return m_verticalScale; }
            int getLodLevel() const { return m_lodLevel; }

            void clear();
            void recalculateColors();
            
        private:
            std::vector<Vertex> m_vertices;
            std::vector<unsigned int> m_indices;
            std::shared_ptr<ElevationData> m_elev;
            Processing::ColorMapper m_colorMapper;
            Enums::ColorMode m_currentMode;

            float m_verticalScale;
            int m_lodLevel, m_smoothIterations;
            bool isSmooth;

            void processMesh();
            void smooth(int iterations = 1);
            void recalculateNormals();
        };
    }
}