#pragma once

#include <memory>
#include <QDirectionalLight>
#include <QWidget>
#include <QVBoxLayout>
#include <QUrl>
#include <QTimer>
#include <QDir>
#include <QDragEnterEvent>
#include <QDropEvent>
#include <QMimeData>

#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DExtras/QOrbitCameraController>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DExtras/QForwardRenderer>
#include <Qt3DExtras/QPerVertexColorMaterial>
#include <Qt3DExtras/qdiffusemapmaterial>
#include <Qt3DCore/QEntity>
#include <Qt3DCore/QTransform>
#include <Qt3DRender/QGeometryRenderer>
#include <Qt3DRender/QCamera>
#include <Qt3DRender/QCullFace>
#include <Qt3DRender/QRenderStateSet>
#include <Qt3DRender/QTexture>

#include "../core/ElevationData.h"
#include "../core/TerrainMesh.h"
#include "../core/TerrainGeometryBuilder.h"
#include "../utils/ElevationCoordMapper.hpp"
#include "../utils/OSMTileProvider.h"

namespace Core::Data {
    class ElevationData;
}

namespace Core::Visualization {
    class TerrainMesh;
}

class TerrainView : public QWidget
{
	Q_OBJECT

public:
    explicit TerrainView(QWidget* parent = nullptr);
    ~TerrainView();

    void setElevationData(std::weak_ptr<Core::Data::ElevationData> data);
    void saveScreenshot(const QString& path);

    Core::Visualization::TerrainMesh* mesh()
    {
        return m_mesh.get();
    }

public slots:
    void setFOV(double fieldOfView);
    void setOrbitLookSpeed(double speed);
    void setOrbitLinealSpeed(double speed);
    void setCamera(const QVector3D position, const QVector3D viewCenter = QVector3D(0, 0, 0));
    void resetCamera();
    void setSceneLOD(int levelOfDetail);
    void setVerticalScale(double scale);
    void setSmoothStatus(bool enabled);
    void setSmoothIterations(int iteration);
    void rebuildScene();
    void resetLight();
    void setIsometricView();
    void setTopView();
    void setColorScheme(Enums::ColorScheme scheme);
    void setColorMode(Enums::ColorMode mode);
    void setSunDirection(float azimuth, float altitude);

signals:
    void elevationUpdated();
    void fileDropped(QString);

protected:
    bool eventFilter(QObject* obj, QEvent* event) override;

private:
    void buildScene();
    void clearScene();
    void updateVertexBuffer();
    Qt3DCore::QComponent* createMaterial();

private:
    float m_verticalScale = 1.0f, maxDim = 0.0;
    int m_smoothIteration = 2, m_lodLevel = 1;
    bool isSmoothing = false;
    std::weak_ptr<Core::Data::ElevationData> m_data;
    std::unique_ptr<Core::Visualization::TerrainMesh> m_mesh;
    Enums::ColorMode m_colorMode = Enums::ColorMode::Relative;
    Enums::ColorScheme m_colorScheme = Enums::ColorScheme::Terrain;

    Qt3DExtras::Qt3DWindow* m_view = nullptr;
    QWidget* m_container = nullptr;

    Qt3DCore::QEntity* m_rootEntity = nullptr;
    Qt3DCore::QEntity* m_terrainEntity = nullptr;

    Qt3DCore::QBuffer* m_vertexBuffer = nullptr;
    Qt3DRender::QDirectionalLight* m_light = nullptr;

    Qt3DExtras::QOrbitCameraController* m_cameraController = nullptr;
    
    // Source - https://stackoverflow.com/a/45507610
    // Posted by Holt, modified by community. See post 'Timeline' for change history
    // Retrieved 2026-03-08, License - CC BY-SA 3.0
    template <typename T>
    bool is_uninitialized(std::weak_ptr<T> const& weak) {
        using wt = std::weak_ptr<T>;
        return !weak.owner_before(wt{}) && !wt{}.owner_before(weak);
    }

};

