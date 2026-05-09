#pragma once

#include <Qt3DCore/QGeometry>
#include <Qt3DCore/QAttribute>
#include <Qt3DCore/QBuffer>
#include "TerrainMesh.h"

namespace Core::Visualization {
    using Core::Visualization::TerrainMesh;
    using Core::Visualization::Vertex;

    class TerrainGeometryBuilder {
    public:
        static Qt3DCore::QGeometry* build(const TerrainMesh& mesh, Qt3DCore::QNode* parent = nullptr, Qt3DCore::QBuffer** outVertexBuffer = nullptr);
    };
}