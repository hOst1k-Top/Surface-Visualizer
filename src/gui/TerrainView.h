#pragma once

#include <memory>
#include <QWidget>
#include <QVBoxLayout>
#include <QUrl>
#include <QTimer>

#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DExtras/QOrbitCameraController>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DExtras/QForwardRenderer>
#include <Qt3DExtras/QPerVertexColorMaterial>
#include <Qt3DCore/QEntity>
#include <Qt3DCore/QTransform>
#include <Qt3DRender/QGeometryRenderer>
#include <Qt3DRender/QCamera>
#include <Qt3DRender/QShaderProgram>
#include <Qt3DRender/QRenderPass>
#include <Qt3DRender/QTechnique>
#include <Qt3DRender/QGraphicsApiFilter>
#include <Qt3DRender/QParameter>

#include "../core/ElevationData.h"
#include "../core/TerrainMesh.h"
#include "../core/TerrainGeometryBuilder.h"

namespace Qt3DExtras {
    class Qt3DWindow;
    class QOrbitCameraController;
}

namespace Qt3DCore {
    class QEntity;
}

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

signals:
    void elevationUpdated();

private:
    void buildScene();
    void clearScene();

private:
    float m_verticalScale = 0, maxDim = 0.0;
    int m_smoothIteration, m_lodLevel = 1;
    bool isSmoothing;
    std::weak_ptr<Core::Data::ElevationData> m_data;

    Qt3DExtras::Qt3DWindow* m_view = nullptr;
    QWidget* m_container = nullptr;

    Qt3DCore::QEntity* m_rootEntity = nullptr;
    Qt3DCore::QEntity* m_terrainEntity = nullptr;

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

