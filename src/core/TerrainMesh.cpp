#include "TerrainMesh.h"

using Core::Data::ElevationData;

Core::Visualization::TerrainMesh::TerrainMesh(float verticalScale, int lodLevel, Enums::ColorScheme scheme) :
    m_smoothIterations(2),
    isSmooth(false),
    m_currentMode(Enums::ColorMode::Relative)
{
    setVerticalScale(verticalScale);
    setLodLevel(lodLevel);
    setColorScheme(scheme);
}


Core::Visualization::TerrainMesh::TerrainMesh(const std::shared_ptr<ElevationData>& elevData, float verticalScale, int lodLevel, Enums::ColorScheme scheme) :
    m_smoothIterations(2),
    isSmooth(false),
    m_currentMode(Enums::ColorMode::Relative)
{
    setVerticalScale(verticalScale);
    setLodLevel(lodLevel);
    setColorScheme(scheme);
    setData(elevData);
}

void Core::Visualization::TerrainMesh::setData(const std::shared_ptr<ElevationData>& elevData)
{
    m_elev.reset();
    m_elev = elevData;

    if (m_currentMode == Enums::ColorMode::Relative) {
        m_colorMapper.setRange(elevData->getMinElevation(),
            elevData->getMaxElevation());
    }
    else if (m_currentMode == Enums::ColorMode::Absolute) m_colorMapper.setRange(-500, 8849);
	processMesh();
}

void Core::Visualization::TerrainMesh::setLodLevel(int targerReduction)
{
    if (m_lodLevel == targerReduction) return;
	m_lodLevel = targerReduction < 0 ? 0 : targerReduction;
    spdlog::debug("LOD Level set to: {}", m_lodLevel);
    processMesh();
}

void Core::Visualization::TerrainMesh::setVerticalScale(float targetScale)
{
	m_verticalScale = targetScale <= 0 ? 1 : targetScale;
    spdlog::debug("Vertical Scale set to: {}", m_verticalScale);
}

void Core::Visualization::TerrainMesh::setSmooth(bool enabled)
{
    if (isSmooth == enabled)
    {
        spdlog::warn("Trying to set smooth status to current. Current state: {}", isSmooth);
        return;
    }
    isSmooth = enabled;
    processMesh();
}

void Core::Visualization::TerrainMesh::setSmoothIterations(int iteration)
{
    if (m_smoothIterations == iteration) return;
    m_smoothIterations = iteration < 0 ? 0 : iteration;
    spdlog::debug("Set smooth iteration count to: {}", m_smoothIterations);
    processMesh();
}

void Core::Visualization::TerrainMesh::setColorMode(Enums::ColorMode mode)
{
    switch (mode)
    {
    case Enums::ColorMode::Absolute:
        m_colorMapper.setRange(-500, 8849);
        break;
    case Enums::ColorMode::Relative:
    default:
        m_colorMapper.setRange(m_elev->getMinElevation(), m_elev->getMaxElevation());
        break;
    }
    processMesh();
}

void Core::Visualization::TerrainMesh::setColorScheme(Enums::ColorScheme scheme)
{
    m_colorMapper.setColorScheme(scheme);
    processMesh();
}

void Core::Visualization::TerrainMesh::clear()
{
	m_vertices.clear();
	m_indices.clear();
}

void Core::Visualization::TerrainMesh::recalculateColors()
{
    if (!m_elev) return;

    int width = m_elev->getWidth();
    int height = m_elev->getHeight();
    int step = 1 << m_lodLevel;
    int idx = 0;

    for (int row = 0; row < height; row += step) {
        for (int col = 0; col < width; col += step) {
            float elevation = m_elev->getElevation(col, row);
            QColor color = m_colorMapper.mapValueToColor(elevation);
            m_vertices[idx].color = QVector3D(
                color.redF(), color.greenF(), color.blueF());
            idx++;
        }
    }
}

void Core::Visualization::TerrainMesh::smooth(int iterations)
{
    if (m_vertices.empty())
        return;

    int width = m_elev->getWidth();
    int height = m_elev->getHeight();
    int step = 1 << m_lodLevel;

    int cols = (width - 1) / step + 1;
    int rows = (height - 1) / step + 1;

    std::vector<float> newZ(m_vertices.size());

    for (int it = 0; it < iterations; ++it)
    {
        for (int r = 0; r < rows; ++r)
        {
            for (int c = 0; c < cols; ++c)
            {
                int idx = r * cols + c;

                float sum = m_vertices[idx].position.z();
                int count = 1;

                auto add = [&](int rr, int cc)
                    {
                        if (rr >= 0 && rr < rows && cc >= 0 && cc < cols)
                        {
                            sum += m_vertices[rr * cols + cc].position.z();
                            count++;
                        }
                    };

                add(r - 1, c);
                add(r + 1, c);
                add(r, c - 1);
                add(r, c + 1);

                newZ[idx] = sum / count;
            }
        }

        for (size_t i = 0; i < m_vertices.size(); ++i)
            m_vertices[i].position.setZ(newZ[i]);
    }
}

void Core::Visualization::TerrainMesh::recalculateNormals()
{
    if (m_vertices.empty() || m_indices.empty())
        return;

    for (auto& v : m_vertices)
        v.normal = QVector3D(0, 0, 0);

    for (size_t i = 0; i < m_indices.size(); i += 3)
    {
        unsigned int i0 = m_indices[i];
        unsigned int i1 = m_indices[i + 1];
        unsigned int i2 = m_indices[i + 2];

        const QVector3D& p0 = m_vertices[i0].position;
        const QVector3D& p1 = m_vertices[i1].position;
        const QVector3D& p2 = m_vertices[i2].position;

        QVector3D e1 = p1 - p0;
        QVector3D e2 = p2 - p0;

        QVector3D faceNormal = QVector3D::crossProduct(e1, e2);

        m_vertices[i0].normal += faceNormal;
        m_vertices[i1].normal += faceNormal;
        m_vertices[i2].normal += faceNormal;
    }

    for (auto& v : m_vertices)
        v.normal.normalize();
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

    m_vertices.reserve(cols * rows);

    for (int row = 0; row < height; row += step) {
        for (int col = 0; col < width; col += step) {
            float u = static_cast<float>(col) / (width - 1);
            float v = static_cast<float>(row) / (height - 1);

            float z = m_elev->getElevation(col, row);
            QColor vertexColor = m_colorMapper.mapValueToColor(z);
            z *= m_verticalScale;

            m_vertices.push_back(Vertex(
                QVector3D(col, row, z),
                QVector3D(0,1,0),
                QVector3D(vertexColor.redF(), vertexColor.greenF(), vertexColor.blueF()),
                QVector2D(u, v)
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

    if(isSmooth) smooth(m_smoothIterations);
    recalculateNormals();
}