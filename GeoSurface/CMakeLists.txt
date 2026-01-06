cmake_minimum_required(VERSION 3.16)
project(GeoSurface LANGUAGES CXX)

include(qt.cmake)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core)
find_package(Qt${QT_VERSION_MAJOR}
    COMPONENTS
        Core
        Gui
        Widgets
        3DCore 
        3DExtras 
        3DInput 
        3DRender
        LinguistTools
)
qt_standard_project_setup()
qt_standard_project_setup(I18N_TRANSLATED_LANGUAGES ru)

set(HEADERS_FILES
    include/GeoSurface.h
)

set(PROJECT_SOURCES
    main.cpp
    GeoSurface.cpp
)

set(UI_FILES
    ui/GeoSurface.ui
)

set(RESOURCES_FILES

)

set (TRANSLATION_FILES
    
)

qt_add_executable(${PROJECT_NAME} ${PROJECT_SOURCES} ${HEADERS_FILES} ${RESOURCES_FILES} ${UI_FILES})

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
)

