#pragma once

#include <QtWidgets/QMainWindow>
#include "../ui/ui_GeoSurface.h"

QT_BEGIN_NAMESPACE
namespace Ui { class GeoSurfaceClass; };
QT_END_NAMESPACE

class GeoSurface : public QMainWindow
{
    Q_OBJECT

public:
    GeoSurface(QWidget *parent = nullptr);
    ~GeoSurface();

private:
    Ui::GeoSurfaceClass *ui;
};

