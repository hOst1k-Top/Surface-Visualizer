#include "core/Logger.hpp"
#include "core/GeoTiffReader.h"
#include "core/ElevationData.h"
#include <iostream>
#include <QCoreApplication>
#include <QDir>
#include <QImage>
#include "processing/TerrainRenderer.h"

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);

    Core::Logging::Logger::init("terrain_app.log");

#ifdef _DEBUG
    spdlog::set_level(spdlog::level::debug);
#else
    spdlog::set_level(spdlog::level::info);
#endif

    try {
        std::string filePath = "terrain.tif";
        if (argc > 1)
            filePath = argv[1];

        Core::Data::GeoTiffReader reader(filePath);
        auto elevData = reader.getElevationData();

        Processing::TerrainRenderer renderer;

        QDir().mkpath("output");

        auto saveImage = [](const QImage& img,
            const QString& name)
            {
                img.save("output/" + name);
            };

        saveImage(
            renderer.render(elevData,
                Processing::RenderMode::ColorMap),
            "colormap.png");

        saveImage(
            renderer.render(elevData,
                Processing::RenderMode::Hillshade),
            "hillshade.png");

        saveImage(
            renderer.render(elevData,
                Processing::RenderMode::HillshadeColor),
            "hillshade_color.png");

        spdlog::info("All render modes generated successfully.");
        return 0;
    }
    catch (const std::exception& e) {
        spdlog::critical("Fatal error: {}", e.what());
        std::cerr << e.what() << std::endl;
        return 1;
    }
}
