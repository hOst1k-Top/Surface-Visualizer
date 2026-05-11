#include "SurfaceVisualizer.h"

SurfaceVisualizer::SurfaceVisualizer(QWidget *parent)
	: QMainWindow(parent)
	, ui(new Ui::SurfaceVisualizerClass())
{
	ui->setupUi(this);

	m_sunController = new Core::Utils::SunController(this);

	auto elevation = ui->elevationMode;
	elevation->setId(ui->elevation_Absolute, 0);
	elevation->setId(ui->elevation_Relative, 1);
	elevation->setId(ui->elevation_Texture, 2);

	QObject::connect(elevation, &QButtonGroup::idClicked, [this](int id) {
		ui->terrain->setColorMode(static_cast<Enums::ColorMode>(id));
	});

	auto colorMode = ui->colorMode;
	colorMode->setId(ui->mode_Grayscale, 0);
	colorMode->setId(ui->mode_Terrain, 1);
	colorMode->setId(ui->mode_Atlas, 2);
	colorMode->setId(ui->mode_Hypsometric, 3);

	QObject::connect(colorMode, &QButtonGroup::idClicked, [this](int id) {
		ui->terrain->setColorScheme(static_cast<Enums::ColorScheme>(id));
	});

	QObject::connect(ui->terrain, &TerrainView::elevationUpdated, [this]() {
		QPixmap prview = QPixmap().fromImage(generatePriview(ui->renderModeSetting->currentIndex()));
		if (prview.width() > ui->dockWidgetContents->width()) prview = prview.scaled(ui->dockWidgetContents->width(), ui->dockWidgetContents->height(), Qt::KeepAspectRatio);
		ui->renderPreview->setPixmap(prview);
	});

	QObject::connect(ui->terrain, &TerrainView::fileDropped, [this](QString path) {
		if (path.isEmpty()) return;

		if (!QFileInfo::exists(path)) return;

		reader.setSource(std::make_unique<Core::Datasource::FileDataSource>(path.toStdString()));
		m_sunController->setLatitude(reader.getGeoTransform(Enums::GeoTransform::UpperLeftY));
		ui->terrain->setElevationData(reader.getElevationData());
	});

	// SUN MODE 

	connect(ui->sunModeSetting, &QComboBox::currentIndexChanged, [this](int idx) {
		m_sunController->setMode(static_cast<Core::Utils::SunController::Mode>(idx));
		ui->sunTimeSetting->setEnabled(idx == 1);
		ui->sunAzimuthSetting->setEnabled(idx == 0);
		ui->sunAltitudeSetting->setEnabled(idx == 0);
	});

	connect(ui->sunAzimuthSetting, &QSlider::valueChanged, [this](int val) {
		m_sunController->setFixedAzimuth(static_cast<float>(val));
	});
	connect(ui->sunAltitudeSetting, &QSlider::valueChanged, [this](int val) {
		m_sunController->setFixedAltitude(static_cast<float>(val));
	});

	connect(ui->sunTimeSetting, &QTimeEdit::timeChanged, [this](QTime time) {
		m_sunController->setManualTime(time);
	});

	connect(m_sunController, &Core::Utils::SunController::sunChanged, [this](float az, float alt) {
		render.hillShader().setLightDirection(az, alt);
		ui->terrain->setSunDirection(az, alt);

		int idx = ui->renderModeSetting->currentIndex();
		ui->renderPreview->setPixmap(
			QPixmap::fromImage(generatePriview(idx)));
	});

	QObject::connect(ui->terrain, &TerrainView::elevationUpdated, [this]() {
		ui->terrain->setSunDirection(m_sunController->getAzimuth(), m_sunController->getAltitude());
	});

	// ACTIONS

	QObject::connect(ui->actionMinsk, &QAction::triggered, [this]() {
		reader.setSource(std::make_unique<Core::Datasource::QtResourceDataSource>(":/sample/Minsk.tif"));
		m_sunController->setLatitude(reader.getGeoTransform(Enums::GeoTransform::UpperLeftY));
		ui->terrain->setElevationData(reader.getElevationData());
	});
	QObject::connect(ui->actionOpen, &QAction::triggered, [this]() {
		QString filePath = QFileDialog::getOpenFileName(this, tr("Open GeoTIFF"), QString(), "GeoTIFF Data (*.tif)");

		if (filePath.isEmpty()) return;

		if (!QFileInfo::exists(filePath)) return;

		reader.setSource(std::make_unique<Core::Datasource::FileDataSource>(filePath.toStdString()));
		m_sunController->setLatitude(reader.getGeoTransform(Enums::GeoTransform::UpperLeftY));
		ui->terrain->setElevationData(reader.getElevationData());
	});
	QObject::connect(ui->actionReload, &QAction::triggered, [this]() {
		ui->terrain->setElevationData(reader.getElevationData());
	});
	QObject::connect(ui->actionExit, &QAction::triggered, []() {
		QApplication::exit(0);
	});
	QObject::connect(ui->actionFullscreen, &QAction::triggered, [this]() {
		if (isFullScreen()) {
			setWindowState(Qt::WindowMaximized);
		}
		else {
			setWindowState(Qt::WindowFullScreen);
		}
	});

	QObject::connect(ui->actionRebuild_Mesh, &QAction::triggered, ui->terrain, &TerrainView::rebuildScene);
	
	QObject::connect(ui->actionTop_View, &QAction::triggered, ui->terrain, &TerrainView::setTopView);
	QObject::connect(ui->actionIsometric_View, &QAction::triggered, ui->terrain, &TerrainView::setIsometricView);
	QObject::connect(ui->actionReset, &QAction::triggered, ui->terrain, &TerrainView::resetCamera);

	QObject::connect(ui->actionStatistics, &QAction::triggered, [this]() {
		auto dlg = new ElevationStatsDialog(reader.getElevationData(), this);
		dlg->setAttribute(Qt::WA_DeleteOnClose);
		dlg->show();
		});

	connect(ui->actionScreenshot, &QAction::triggered, [this]() {
		QString path = QFileDialog::getSaveFileName(
			this, tr("Save Screenshot"), "", tr("Images (*.png *.jpg)"));
		if (!path.isEmpty())
			ui->terrain->saveScreenshot(path);
		});

	connect(ui->actionOBJ, &QAction::triggered, [this]() {
		QString path = QFileDialog::getSaveFileName(
			this, "Export OBJ", "", "Wavefront OBJ (*.obj)");
		if (!path.isEmpty())
			TerrainExporter::exportOBJ(ui->terrain->mesh(), path);
		});

	// DOCK PANEL

	QObject::connect(ui->lodSettings, &QSlider::valueChanged, ui->terrain, &TerrainView::setSceneLOD);
	QObject::connect(ui->vercticalScaleSetting, &QDoubleSpinBox::valueChanged, ui->terrain, &TerrainView::setVerticalScale);
	QObject::connect(ui->smothSetting, &QCheckBox::clicked, ui->terrain, &TerrainView::setSmoothStatus);
	QObject::connect(ui->smoothIteration, &QSpinBox::valueChanged, ui->terrain, &TerrainView::setSmoothIterations);
	QObject::connect(ui->fovSetting, &QDoubleSpinBox::valueChanged, ui->terrain, &TerrainView::setFOV);
	QObject::connect(ui->moveSpeedSetting, &QDoubleSpinBox::valueChanged, ui->terrain, &TerrainView::setOrbitLinealSpeed);
	QObject::connect(ui->lookSpeedSetting, &QDoubleSpinBox::valueChanged, ui->terrain, &TerrainView::setOrbitLookSpeed);
	QObject::connect(ui->resetCameraButton, &QAbstractButton::clicked, ui->terrain, &TerrainView::resetCamera);
	QObject::connect(ui->renderModeSetting, &QComboBox::currentIndexChanged, [this](int indx) {
		ui->renderPreview->setPixmap(QPixmap().fromImage(generatePriview(indx)));
	});

}

SurfaceVisualizer::~SurfaceVisualizer()
{
	delete ui;
}

QImage SurfaceVisualizer::generatePriview(int index)
{
	switch (index)
	{
	case 0:
		return render.render(reader.getElevationData(), Processing::RenderMode::ColorMap);
	case 1:
		return render.render(reader.getElevationData(), Processing::RenderMode::Hillshade);
	case 2:
		return render.render(reader.getElevationData(), Processing::RenderMode::HillshadeColor);
	default:
		return QImage();
	}
	
}

