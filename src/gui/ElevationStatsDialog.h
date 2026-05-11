#pragma once

#include <QDialog>
#include <QChartView>
#include <QBarSeries>
#include <QBarSet>
#include <QBarCategoryAxis>
#include <QValueAxis>
#include "../core/ElevationData.h"
#include "ui_ElevationStatsDialog.h"

QT_BEGIN_NAMESPACE
namespace Ui { class ElevationStatsDialog; };
QT_END_NAMESPACE

class ElevationStatsDialog : public QDialog
{
	Q_OBJECT

public:
	ElevationStatsDialog(std::shared_ptr<Core::Data::ElevationData> data, QWidget *parent = nullptr);
	~ElevationStatsDialog();

private:
	Ui::ElevationStatsDialog *ui;

	void buildHistogram(const std::shared_ptr<Core::Data::ElevationData>& data);
};
