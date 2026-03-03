#include "core/Logger.hpp"
#include "core/GeoTiffReader.h"
#include "core/ElevationData.h"
#include "processing/TerrainRenderer.h"
#include "core/TerrainMesh.h"
#include "core/TerrainGeometryBuilder.h"
#include "core/FileDataSource.hpp"
#include "core/QtResourceDataSource.hpp"
#include "gui/TerrainView.h"

#include <iostream>
#include <QApplication>
#include <QDir>
#include <QImage>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    Core::Logging::Logger::init("terrain_app.log");
#ifdef _DEBUG
    spdlog::set_level(spdlog::level::debug);
#else
    spdlog::set_level(spdlog::level::info);
#endif
    app.setWindowIcon(QIcon(":/icon/256px.png"));
    app.setStyle("fusion");
    
    try {
        std::unique_ptr<Core::Datasource::IDataSource> source;

        if (argc > 1) source = std::make_unique<Core::Datasource::FileDataSource>(argv[1]);
        else source = std::make_unique<Core::Datasource::QtResourceDataSource>(":/sample/Minsk.tif");
        
        Core::Data::GeoTiffReader reader(std::move(source));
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

        TerrainView* view = new TerrainView();
        view->setElevationData(elevData);
        view->resize(1280, 720);
        view->show();

        return app.exec();

    }
    catch (const std::exception& e) {
        spdlog::critical("Fatal error: {}", e.what());
        std::cerr << e.what() << std::endl;
        return 1;
    }
}