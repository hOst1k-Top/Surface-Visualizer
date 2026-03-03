#include "TerrainMesh.h"

using Core::Data::ElevationData;

Core::Visualization::TerrainMesh::TerrainMesh() :
	m_verticalScale(1), m_lodLevel(0)
{
}

Core::Visualization::TerrainMesh::TerrainMesh(float verticalScale, int lodLevel)
{
	setVerticalScale(verticalScale);
    setLodLevel(lodLevel);
}

Core::Visualization::TerrainMesh::TerrainMesh(float verticalScale, int lodLevel, Enums::ColorScheme scheme)
{
    setVerticalScale(verticalScale);
    setLodLevel(lodLevel);
    m_colorMapper.setColorScheme(scheme);
}

Core::Visualization::TerrainMesh::TerrainMesh(const std::shared_ptr<ElevationData>& elevData) :
	m_verticalScale(1), m_lodLevel(0)
{
    setData(elevData);
	processMesh();
}

Core::Visualization::TerrainMesh::TerrainMesh(const std::shared_ptr<ElevationData>& elevData, float verticalScale, int lodLevel)
{
    setData(elevData);
	setVerticalScale(verticalScale);
    setLodLevel(lodLevel);
}

Core::Visualization::TerrainMesh::TerrainMesh(const std::shared_ptr<ElevationData>& elevData, float verticalScale, int lodLevel, Enums::ColorScheme scheme)
{
    setData(elevData);
    setVerticalScale(verticalScale);
    setLodLevel(lodLevel);
    m_colorMapper.setColorScheme(scheme);
}

void Core::Visualization::TerrainMesh::setData(const std::shared_ptr<ElevationData>& elevData)
{
	m_elev = elevData;
    m_colorMapper.setRange(elevData->getMinElevation(),
        elevData->getMaxElevation());
	processMesh();
}

void Core::Visualization::TerrainMesh::setLodLevel(int targerReduction)
{
	m_lodLevel = targerReduction < 0 ? 0 : targerReduction;
    spdlog::debug("LOD Level set to: {}", m_lodLevel);
    if (m_elev) processMesh();
}

void Core::Visualization::TerrainMesh::setVerticalScale(float targetScale)
{
	m_verticalScale = targetScale <= 0 ? 1 : targetScale;
    spdlog::debug("Vertical Scale set to: {}", m_verticalScale);
}

void Core::Visualization::TerrainMesh::clear()
{
	m_vertices.clear();
	m_indices.clear();
}

void Core::Visualization::TerrainMesh::smooth(int iterations)
{
}

void Core::Visualization::TerrainMesh::processMesh()
{
    if (!m_elev)
    {
        spdlog::warn("Process Mesh was called, but elements not assigned.");
        return;
    }
    clear();

    int width = m_elev->getWidth();
    int height = m_elev->getHeight();
    int step = 1 << m_lodLevel;

    int cols = (width - 1) / step + 1;
    int rows = (height - 1) / step + 1;

    // https://www.reddit.com/r/opengl/comments/k1gvgt/how_to_calculate_pervertex_normals_when_all_i/?tl=ru
    m_vertices.reserve(cols * rows);

    for (int row = 0; row < height; row += step) {
        for (int col = 0; col < width; col += step) {
            float z = m_elev->getElevation(col, row) * m_verticalScale;

            int d = step;

            int cx = std::clamp(col + d, 0, width - 1);
            int cy = std::clamp(row + d, 0, height - 1);

            float hx = m_elev->getElevation(cx, row) * m_verticalScale;
            float hy = m_elev->getElevation(col, cy) * m_verticalScale;

            QVector3D U = { (float)d, 0.0f,    hx - z };
            QVector3D V = { 0.0f,    (float)d, hy - z };

            QVector3D normal = QVector3D::crossProduct(U, V).normalized();

            QColor vertexColor = m_colorMapper.mapValueToColor(z);

            m_vertices.push_back(Vertex(
                QVector3D(col, row, z),
                normal,
                QVector3D(vertexColor.redF(), vertexColor.greenF(), vertexColor.blueF())
            ));
        }
    }

    m_indices.reserve((cols - 1) * (rows - 1) * 6);

    for (int row = 0; row < rows - 1; row++) {
        for (int col = 0; col < cols - 1; col++) {
            uint32_t i0 = (row)*cols + (col);
            uint32_t i1 = (row)*cols + (col + 1);
            uint32_t i2 = (row + 1) * cols + (col);
            uint32_t i3 = (row + 1) * cols + (col + 1);

            m_indices.push_back(i0);
            m_indices.push_back(i1);
            m_indices.push_back(i2);

            m_indices.push_back(i1);
            m_indices.push_back(i3);
            m_indices.push_back(i2);
        }
    }
}