#include "TerrainView.h"

TerrainView::TerrainView(QWidget *parent)
	: QWidget(parent),
    m_view(new Qt3DExtras::Qt3DWindow()),
    m_rootEntity(new Qt3DCore::QEntity())
{
    m_view->defaultFrameGraph()->setClearColor(QColor(30, 30, 30));

    m_container = QWidget::createWindowContainer(m_view, this);
    m_container->setFocusPolicy(Qt::StrongFocus);

    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_container);

    m_view->setRootEntity(m_rootEntity);

    auto m_camera = m_view->camera();
    m_camera->lens()->setPerspectiveProjection(
        45.0f, 16.0f / 9.0f, 0.1f, 100000.0f);
    m_camera->setPosition(QVector3D(0, 0, 1000));
    m_camera->setViewCenter(QVector3D(0, 0, 0));

    m_cameraController =
        new Qt3DExtras::QOrbitCameraController(m_rootEntity);
    m_cameraController->setCamera(m_camera);
    m_cameraController->setLinearSpeed(500.0f);
    m_cameraController->setLookSpeed(180.0f);
}

void TerrainView::setElevationData(std::weak_ptr<Core::Data::ElevationData> data)
{
    m_data = std::move(data);
    buildScene();
    emit elevationUpdated();
}

void TerrainView::setFOV(float fieldOfView)
{
    m_view->camera()->lens()->setFieldOfView(fieldOfView);
}

void TerrainView::setOrbitLookSpeed(float speed)
{
    m_cameraController->setLookSpeed(speed);
}

void TerrainView::setOrbitLinealSpeed(float speed)
{
    m_cameraController->setLinearSpeed(speed);
}

void TerrainView::setCamera(const QVector3D position, const QVector3D viewCenter)
{
    auto m_camera = m_view->camera();
    m_camera->setPosition(position);
    m_camera->setViewCenter(viewCenter);
}

void TerrainView::setSceneLOD(float levelOfDetail)
{
    m_lodLevel = levelOfDetail;
}

void TerrainView::setVerticalScale(float scale)
{
    m_verticalScale - scale;
}

void TerrainView::buildScene()
{
    clearScene();

    auto data = m_data.lock();
    if (!data)
        return;

    Core::Visualization::TerrainMesh mesh(data, m_verticalScale, m_lodLevel);

    auto* geometry = Core::Visualization::TerrainGeometryBuilder::build(mesh, m_rootEntity);

    auto* geometryRenderer = new Qt3DRender::QGeometryRenderer(m_rootEntity);
    geometryRenderer->setGeometry(geometry);
    geometryRenderer->setPrimitiveType(Qt3DRender::QGeometryRenderer::Triangles);

    auto* material = new Qt3DExtras::QPhongMaterial(m_rootEntity);
    material->setDiffuse(QColor(100, 160, 100));

    float cx = data->getWidth() / 2.0f;
    float cy = data->getHeight() / 2.0f;

    auto* transform = new Qt3DCore::QTransform(m_rootEntity);
    transform->setTranslation(QVector3D(-cx, -cy, 0.0f));

    m_terrainEntity = new Qt3DCore::QEntity(m_rootEntity);
    m_terrainEntity->addComponent(geometryRenderer);
    m_terrainEntity->addComponent(material);
    m_terrainEntity->addComponent(transform);

    float maxDim = std::max(data->getWidth(), data->getHeight());

    auto m_camera = m_view->camera();
    m_camera->setPosition(QVector3D(0, 0, maxDim * 0.8f));
    m_camera->setViewCenter(QVector3D(0, 0, 0));
}

void TerrainView::clearScene()
{
    if (m_terrainEntity)
    {
        delete m_terrainEntity;
        m_terrainEntity = nullptr;
    }
}

TerrainView::~TerrainView()
{
	delete m_rootEntity;
}

