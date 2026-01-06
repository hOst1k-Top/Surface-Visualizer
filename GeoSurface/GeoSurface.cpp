#include "include/GeoSurface.h"

GeoSurface::GeoSurface(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::GeoSurfaceClass())
{
    ui->setupUi(this);
}

GeoSurface::~GeoSurface()
{
    delete ui;
}

