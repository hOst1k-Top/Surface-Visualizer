cmake_minimum_required(VERSION 3.16)
project(GeoSurface LANGUAGES CXX)

include(qt.cmake)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

file(GLOB_RECURSE PROJECT_SOURCES CONFIGURE_DEPENDS "src/*.cpp")
file(GLOB_RECURSE HEADERS_FILES CONFIGURE_DEPENDS "src/*.h")
file(GLOB_RECURSE HPP_FILES CONFIGURE_DEPENDS "src/*.hpp")

file(GLOB_RECURSE UI_FILES CONFIGURE_DEPENDS "src/*.ui")

file(GLOB_RECURSE RESOURCES_FILES CONFIGURE_DEPENDS "resources/*.qrc")

file(GLOB_RECURSE TRANSLATION_FILES CONFIGURE_DEPENDS "translations/*.ts")

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
find_package(Qt${QT_VERSION_MAJOR}
    COMPONENTS
        Core
        Gui
        Widgets
        Charts
        3DCore 
        3DExtras 
        3DInput 
        3DRender
        LinguistTools
)
find_package(spdlog CONFIG REQUIRED)
find_package(GDAL CONFIG REQUIRED)

qt_standard_project_setup()
qt_standard_project_setup(I18N_TRANSLATED_LANGUAGES ru)

qt_add_executable(${PROJECT_NAME} ${PROJECT_SOURCES} ${HEADERS_FILES} ${RESOURCES_FILES} ${UI_FILES} ${HPP_FILES})

qt6_add_translations(${PROJECT_NAME}
    QM_FILES_OUTPUT_VARIABLE qm_files
    TS_FILES ${TRANSLATION_FILES}
)
install(FILES ${qm_files} DESTINATION ${CMAKE_BINARY_DIR}/translations)

set_target_properties(${PROJECT_NAME}
    PROPERTIES
        WIN32_EXECUTABLE TRUE
        MACOSX_BUNDLE ON
)

target_link_libraries(${PROJECT_NAME}
    PUBLIC
        Qt::Core
        Qt::Gui
        Qt::Widgets
        Qt::3DCore
        Qt::3DExtras
        Qt::3DInput
        Qt::3DRender
        Qt::Charts
        spdlog::spdlog
        GDAL::GDAL
)