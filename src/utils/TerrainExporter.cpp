#include "TerrainExporter.h"

bool TerrainExporter::exportOBJ(const Core::Visualization::TerrainMesh* mesh, const QString& path) {
    if (!mesh) return false;

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream out(&file);
    out << "# Exported by SurfaceVisualizer\n";
    out << "# Vertices: " << mesh->vertexCount() << "\n\n";

    for (const auto& v : mesh->vertices()) {
        out << QString("v %1 %2 %3\n")
            .arg(v.position.x(), 0, 'f', 4)
            .arg(v.position.y(), 0, 'f', 4)
            .arg(v.position.z(), 0, 'f', 4);
    }

    out << "\n";
    for (const auto& v : mesh->vertices()) {
        out << QString("vn %1 %2 %3\n")
            .arg(v.normal.x(), 0, 'f', 4)
            .arg(v.normal.y(), 0, 'f', 4)
            .arg(v.normal.z(), 0, 'f', 4);
    }

    out << "\n";
    for (const auto& v : mesh->vertices()) {
        out << QString("vt %1 %2\n")
            .arg(v.uv.x(), 0, 'f', 4)
            .arg(v.uv.y(), 0, 'f', 4);
    }

    out << "\n";
    const auto& idx = mesh->indices();
    for (size_t i = 0; i < idx.size(); i += 3) {
        uint32_t i0 = idx[i] + 1;
        uint32_t i1 = idx[i + 1] + 1;
        uint32_t i2 = idx[i + 2] + 1;
        out << QString("f %1/%1/%1 %2/%2/%2 %3/%3/%3\n")
            .arg(i0).arg(i1).arg(i2);
    }

    spdlog::info("Exported OBJ: {} vertices, {} faces",
        mesh->vertexCount(), idx.size() / 3);
    return true;
}