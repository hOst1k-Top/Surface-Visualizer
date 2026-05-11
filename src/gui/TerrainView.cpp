#include "TerrainView.h"

TerrainView::TerrainView(QWidget* parent)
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

    auto* camera = m_view->camera();
    camera->lens()->setPerspectiveProjection(45.0f, 16.0f / 9.0f, 0.1f, 100000.0f);
    camera->setPosition(QVector3D(0, 0, 1000));
    camera->setViewCenter(QVector3D(0, 0, 0));

    m_cameraController = new Qt3DExtras::QOrbitCameraController(m_rootEntity);
    m_cameraController->setCamera(camera);
    m_cameraController->setLinearSpeed(500.0f);
    m_cameraController->setLookSpeed(180.0f);

    setAcceptDrops(true);
    m_container->setAcceptDrops(true);
    m_container->installEventFilter(this);
}

bool TerrainView::eventFilter(QObject* obj, QEvent* event)
{
    if (obj == m_container) {
        if (event->type() == QEvent::DragEnter) {
            auto* dragEvent = static_cast<QDragEnterEvent*>(event);
            if (dragEvent->mimeData()->hasUrls()) {
                auto url = dragEvent->mimeData()->urls().first();
                if (url.toLocalFile().endsWith(".tif", Qt::CaseInsensitive)) {
                    dragEvent->acceptProposedAction();
                    return true;
                }
            }
        }
        if (event->type() == QEvent::Drop) {
            auto* dropEvent = static_cast<QDropEvent*>(event);
            QString path = dropEvent->mimeData()->urls().first().toLocalFile();
            emit fileDropped(path);
            return true;
        }
    }
    return QWidget::eventFilter(obj, event);
}

void TerrainView::setElevationData(std::weak_ptr<Core::Data::ElevationData> data)
{
    m_data.reset();
    m_data = std::move(data);
    emit elevationUpdated();
    buildScene();
}

void TerrainView::setFOV(double fieldOfView)
{
    m_view->camera()->lens()->setFieldOfView(fieldOfView);
}

void TerrainView::setOrbitLookSpeed(double speed)
{
    m_cameraController->setLookSpeed(speed);
}

void TerrainView::setOrbitLinealSpeed(double speed)
{
    m_cameraController->setLinearSpeed(speed);
}

void TerrainView::setCamera(const QVector3D position, const QVector3D viewCenter)
{
    auto* camera = m_view->camera();
    camera->setPosition(position);
    camera->setViewCenter(viewCenter);
}

void TerrainView::resetCamera()
{
    m_cameraController->setLinearSpeed(500.0f);
    m_cameraController->setLookSpeed(180.0f);
    m_cameraController->camera()->setViewCenter(QVector3D(0, 0, 0));
    m_cameraController->camera()->setPosition(QVector3D(0, 0, 0));
}

void TerrainView::setSceneLOD(int levelOfDetail)
{
    if (m_lodLevel == levelOfDetail) return;
    m_lodLevel = levelOfDetail;
    buildScene();
}

void TerrainView::setVerticalScale(double scale)
{
    if (m_verticalScale == scale) return;
    m_verticalScale = scale;
    buildScene();
}

void TerrainView::setSmoothStatus(bool enabled)
{
    if (isSmoothing == enabled) return;
    isSmoothing = enabled;
    buildScene();
}

void TerrainView::setSmoothIterations(int iteration)
{
    if (m_smoothIteration == iteration) return;
    m_smoothIteration = iteration;
    buildScene();
}

void TerrainView::rebuildScene()
{
    buildScene();
}

void TerrainView::resetLight()
{
    if (m_light) {
        setSunDirection(315.0f, 45.0f);
    }
}

void TerrainView::setIsometricView()
{
    auto* camera = m_view->camera();
    camera->setPosition(QVector3D(maxDim, maxDim, maxDim));
    camera->setViewCenter(QVector3D(0, 0, 0));
    camera->setUpVector(QVector3D(0.0f, 0.0f, 1.0f));
}

void TerrainView::setTopView()
{
    auto* camera = m_view->camera();
    camera->setPosition(QVector3D(0, 0, maxDim * 3.0f));
    camera->setViewCenter(QVector3D(0, 0, 0));
}

void TerrainView::setColorScheme(Enums::ColorScheme scheme)
{
    if (m_colorScheme == scheme) return;
    m_colorScheme = scheme;

    if (!m_mesh || !m_vertexBuffer) {
        buildScene();
        return;
    }

    m_mesh->setColorScheme(scheme);
    m_mesh->recalculateColors();
    updateVertexBuffer();
}

void TerrainView::setColorMode(Enums::ColorMode mode)
{
    if (m_colorMode == mode) return;
    m_colorMode = mode;
    buildScene();
}

void TerrainView::setSunDirection(float azimuth, float altitude)
{
    if (!m_light) return;

    float azRad = qDegreesToRadians(azimuth);
    float altRad = qDegreesToRadians(altitude);

    m_light->setWorldDirection(QVector3D(
        -std::cos(altRad) * std::sin(azRad),
        -std::cos(altRad) * std::cos(azRad),
        -std::sin(altRad)
    ));
}

void TerrainView::updateVertexBuffer()
{
    if (!m_mesh || !m_vertexBuffer) return;

    const auto& vertices = m_mesh->vertices();
    QByteArray vertexData;
    vertexData.resize(vertices.size() * sizeof(Core::Visualization::Vertex));
    memcpy(vertexData.data(), vertices.data(), vertexData.size());
    m_vertexBuffer->setData(vertexData);
}

Qt3DCore::QComponent* TerrainView::createMaterial()
{
    switch (m_colorMode)
    {
    case Enums::ColorMode::Texture:
    {
        auto* mat = new Qt3DExtras::QDiffuseMapMaterial(m_rootEntity);
        mat->setAmbient(QColor::fromRgbF(0.15f, 0.15f, 0.15f));
        mat->setShininess(0.0f);

        Core::Utils::OSMTileProvider osm;
        auto data = m_data.lock();
        QImage textureImage = osm.buildTexture(data->getBounds(), 12);

        QString path = QDir::temp().filePath("terrain_texture.png");
        textureImage.save(path);

        auto* texture = new Qt3DRender::QTexture2D(mat);
        auto* img = new Qt3DRender::QTextureImage(texture);
        img->setSource(QUrl::fromLocalFile(path));
        texture->addTextureImage(img);
        mat->setDiffuse(texture);

        return mat;
    }
    case Enums::ColorMode::Absolute:
    case Enums::ColorMode::Relative:
    default:
        return new Qt3DExtras::QPerVertexColorMaterial(m_rootEntity);
    }
}

void TerrainView::buildScene()
{
    if (is_uninitialized(m_data)) return;
    clearScene();

    auto data = m_data.lock();
    if (!data) return;

    float scale = m_verticalScale;
    if (scale <= 1.0f) {
        float elevRange = data->getMaxElevation() - data->getMinElevation();
        float spatialSize = std::max(data->getWidth(), data->getHeight());
        scale = spatialSize / elevRange * 0.3f;
        spdlog::debug("Auto vertical scale: {}", scale);
    }

    m_mesh = std::make_unique<Core::Visualization::TerrainMesh>(data, scale, m_lodLevel);
    m_mesh->setSmooth(isSmoothing);
    m_mesh->setSmoothIterations(m_smoothIteration);
    m_mesh->setColorMode(m_colorMode);
    m_mesh->setColorScheme(m_colorScheme);

    auto* geometry = Core::Visualization::TerrainGeometryBuilder::build(
        *m_mesh, m_rootEntity, &m_vertexBuffer);

    auto* geometryRenderer = new Qt3DRender::QGeometryRenderer(m_rootEntity);
    geometryRenderer->setGeometry(geometry);
    geometryRenderer->setPrimitiveType(Qt3DRender::QGeometryRenderer::Triangles);

    auto* material = createMaterial();

    if (m_colorMode == Enums::ColorMode::Texture) {
        if (!m_light) {
            auto* lightEntity = new Qt3DCore::QEntity(m_rootEntity);
            m_light = new Qt3DRender::QDirectionalLight(lightEntity);
            m_light->setIntensity(1.0f);
            m_light->setColor(Qt::white);
            lightEntity->addComponent(m_light);
        }
        setSunDirection(315.0f, 45.0f);
    }

    float cx = data->getWidth() / 2.0f;
    float cy = data->getHeight() / 2.0f;
    float cz = (data->getMinElevation() + data->getMaxElevation()) / 2.0f * scale;

    auto* transform = new Qt3DCore::QTransform(m_rootEntity);
    transform->setTranslation(QVector3D(-cx, -cy, -cz));

    m_terrainEntity = new Qt3DCore::QEntity(m_rootEntity);
    m_terrainEntity->addComponent(geometryRenderer);
    m_terrainEntity->addComponent(material);
    m_terrainEntity->addComponent(transform);

    maxDim = std::max(data->getWidth(), data->getHeight());

    setTopView();
}

void TerrainView::saveScreenshot(const QString& path)
{
    QPixmap pixmap = m_container->grab();
    pixmap.save(path);
}

void TerrainView::clearScene()
{
    if (m_terrainEntity) {
        delete m_terrainEntity;
        m_terrainEntity = nullptr;
    }
    m_light = nullptr;
    m_vertexBuffer = nullptr;
}

TerrainView::~TerrainView()
{
    delete m_rootEntity;
}