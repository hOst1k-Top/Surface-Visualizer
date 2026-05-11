#include "TerrainGeometryBuilder.h"

Qt3DCore::QGeometry* Core::Visualization::TerrainGeometryBuilder::build(const Core::Visualization::TerrainMesh& mesh, Qt3DCore::QNode* parent, Qt3DCore::QBuffer** outVertexBuffer)
{
    const auto& vertices = mesh.vertices();
    const auto& indices = mesh.indices();

    QByteArray vertexData;
    vertexData.resize(vertices.size() * sizeof(Vertex));
    memcpy(vertexData.data(), vertices.data(), vertexData.size());

    auto* vertexBuffer = new Qt3DCore::QBuffer(parent);
    vertexBuffer->setData(vertexData);

    if (outVertexBuffer)
        *outVertexBuffer = vertexBuffer;

    QByteArray indexData;
    indexData.resize(indices.size() * sizeof(unsigned int));
    memcpy(indexData.data(), indices.data(), indexData.size());

    auto* indexBuffer = new Qt3DCore::QBuffer(parent);
    indexBuffer->setData(indexData);

    auto* geometry = new Qt3DCore::QGeometry(parent);
    const int stride = sizeof(Vertex);

    auto* posAttr = new Qt3DCore::QAttribute(geometry);
    posAttr->setAttributeType(Qt3DCore::QAttribute::VertexAttribute);
    posAttr->setName(Qt3DCore::QAttribute::defaultPositionAttributeName());
    posAttr->setVertexBaseType(Qt3DCore::QAttribute::Float);
    posAttr->setVertexSize(3);
    posAttr->setByteOffset(offsetof(Vertex, position));
    posAttr->setByteStride(stride);
    posAttr->setCount(vertices.size());
    posAttr->setBuffer(vertexBuffer);
    geometry->addAttribute(posAttr);

    auto* normAttr = new Qt3DCore::QAttribute(geometry);
    normAttr->setAttributeType(Qt3DCore::QAttribute::VertexAttribute);
    normAttr->setName(Qt3DCore::QAttribute::defaultNormalAttributeName());
    normAttr->setVertexBaseType(Qt3DCore::QAttribute::Float);
    normAttr->setVertexSize(3);
    normAttr->setByteOffset(offsetof(Vertex, normal));
    normAttr->setByteStride(stride);
    normAttr->setCount(vertices.size());
    normAttr->setBuffer(vertexBuffer);
    geometry->addAttribute(normAttr);

    auto* colorAttr = new Qt3DCore::QAttribute(geometry);
    colorAttr->setAttributeType(Qt3DCore::QAttribute::VertexAttribute);
    colorAttr->setName(Qt3DCore::QAttribute::defaultColorAttributeName());
    colorAttr->setVertexBaseType(Qt3DCore::QAttribute::Float);
    colorAttr->setVertexSize(3);
    colorAttr->setByteOffset(offsetof(Vertex, color));
    colorAttr->setByteStride(stride);
    colorAttr->setCount(vertices.size());
    colorAttr->setBuffer(vertexBuffer);
    geometry->addAttribute(colorAttr);

    auto* uvAttr = new Qt3DCore::QAttribute(geometry);
    uvAttr->setName(Qt3DCore::QAttribute::defaultTextureCoordinateAttributeName());
    uvAttr->setVertexBaseType(Qt3DCore::QAttribute::Float);
    uvAttr->setVertexSize(2);
    uvAttr->setByteOffset(offsetof(Vertex, uv));
    uvAttr->setByteStride(stride);
    uvAttr->setCount(vertices.size());
    uvAttr->setBuffer(vertexBuffer);
    geometry->addAttribute(uvAttr);

    auto* indexAttr = new Qt3DCore::QAttribute(geometry);
    indexAttr->setAttributeType(Qt3DCore::QAttribute::IndexAttribute);
    indexAttr->setVertexBaseType(Qt3DCore::QAttribute::UnsignedInt);
    indexAttr->setCount(indices.size());
    indexAttr->setBuffer(indexBuffer);
    geometry->addAttribute(indexAttr);

    return geometry;
}
