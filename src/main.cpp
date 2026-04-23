#include "core/Logger.hpp"
#include "gui/SurfaceVisualizer.h"

#include <iostream>
#include <QApplication>
#include <QDir>
#include <QImage>
#include <QTranslator>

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

    QTranslator translator;
    translator.load(QString("GeoSurface") + "_" + QLocale::system().name());
    app.installTranslator(&translator);
    
    try {
        SurfaceVisualizer* view = new SurfaceVisualizer();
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