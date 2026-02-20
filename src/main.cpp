#include "core/Logger.hpp"
#include "core/GeoTiffReader.h"
#include "core/ElevationData.h"
#include "processing/TerrainRenderer.h"
#include "core/TerrainMesh.h"
#include "core/TerrainGeometryBuilder.h"

#include <iostream>
#include <QApplication>
#include <QDir>
#include <QImage>

#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DExtras/QOrbitCameraController>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DCore/QEntity>
#include <Qt3DCore/QTransform>
#include <Qt3DRender/QGeometryRenderer>
#include <Qt3DRender/QCamera>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    Core::Logging::Logger::init("terrain_app.log");

#ifdef _DEBUG
    spdlog::set_level(spdlog::level::debug);
#else
    spdlog::set_level(spdlog::level::info);
#endif

    try {
        std::string filePath = "C:\\Users\\hOst1k\\Downloads\\Minsk.tif";
        if (argc > 1)
            filePath = argv[1];

        Core::Data::GeoTiffReader reader(filePath);
        auto elevData = reader.getElevationData();

        Processing::TerrainRenderer renderer;
        QDir().mkpath("output");

        auto saveImage = [&](const QImage& img, const QString& name) {
            img.save("output/" + name);
            };

        saveImage(renderer.render(elevData, Processing::RenderMode::ColorMap), "colormap.png");
        saveImage(renderer.render(elevData, Processing::RenderMode::Hillshade), "hillshade.png");
        saveImage(renderer.render(elevData, Processing::RenderMode::HillshadeColor), "hillshade_color.png");
        spdlog::info("All render modes generated successfully.");

        Core::Visualization::TerrainMesh mesh(elevData, 1.0f, 0);

        Qt3DExtras::Qt3DWindow* view = new Qt3DExtras::Qt3DWindow();
        view->setTitle("Terrain Viewer");
        view->resize(1280, 720);

        auto* rootEntity = new Qt3DCore::QEntity();

        auto* geometry = Core::Visualization::TerrainGeometryBuilder::build(mesh, rootEntity);

        auto* geometryRenderer = new Qt3DRender::QGeometryRenderer(rootEntity);
        geometryRenderer->setGeometry(geometry);
        geometryRenderer->setPrimitiveType(Qt3DRender::QGeometryRenderer::Triangles);

        auto* material = new Qt3DExtras::QPhongMaterial(rootEntity);
        material->setDiffuse(QColor(100, 160, 100));

        float cx = elevData->getWidth() / 2.0f;
        float cy = elevData->getHeight() / 2.0f;

        auto* transform = new Qt3DCore::QTransform(rootEntity);
        transform->setTranslation(QVector3D(-cx, -cy, 0.0f));

        auto* terrainEntity = new Qt3DCore::QEntity(rootEntity);
        terrainEntity->addComponent(geometryRenderer);
        terrainEntity->addComponent(material);
        terrainEntity->addComponent(transform);

        Qt3DRender::QCamera* camera = view->camera();
        camera->lens()->setPerspectiveProjection(45.0f, 16.0f / 9.0f, 0.1f, 100000.0f);
        camera->setPosition(QVector3D(0, 0, std::max(elevData->getWidth(), elevData->getHeight()) * 0.8f));
        camera->setViewCenter(QVector3D(0, 0, 0));

        auto* camController = new Qt3DExtras::QOrbitCameraController(rootEntity);
        camController->setCamera(camera);
        camController->setLinearSpeed(500.0f);
        camController->setLookSpeed(180.0f);

        view->setRootEntity(rootEntity);
        view->show();

        return app.exec();

    }
    catch (const std::exception& e) {
        spdlog::critical("Fatal error: {}", e.what());
        std::cerr << e.what() << std::endl;
        return 1;
    }
}