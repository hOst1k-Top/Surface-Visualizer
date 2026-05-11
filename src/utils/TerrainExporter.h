#pragma once

#include <QFile>
#include <QTextStream>
#include "../core/TerrainMesh.h"

class TerrainExporter {
public:
    static bool exportOBJ(const Core::Visualization::TerrainMesh* mesh, const QString& path);
};