#pragma once

#include <QMainWindow>
#include <memory>
#include <QFileDialog>

#include "ui_SurfaceVisualizer.h"
#include "../core/QtResourceDataSource.hpp"
#include "../processing/TerrainRenderer.h"
#include "../core/GeoTiffReader.h"
#include "../core/FileDataSource.hpp"
#include "../utils/TerrainExporter.h"
#include "../utils/SunController.h"

#include "ElevationStatsDialog.h"

QT_BEGIN_NAMESPACE
namespace Ui { class SurfaceVisualizerClass; };
QT_END_NAMESPACE

class SurfaceVisualizer : public QMainWindow
{
	Q_OBJECT

public:
	SurfaceVisualizer(QWidget *parent = nullptr);
	~SurfaceVisualizer();

private:
	Core::Data::GeoTiffReader reader;
	Processing::TerrainRenderer render;
	Core::Utils::SunController* m_sunController = nullptr;
	Ui::SurfaceVisualizerClass *ui;

	QImage generatePriview(int index);
};

