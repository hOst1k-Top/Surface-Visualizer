#include "ElevationStatsDialog.h"
#include "ElevationStatsDialog.h"

ElevationStatsDialog::ElevationStatsDialog(std::shared_ptr<Core::Data::ElevationData> data, QWidget *parent)
	: QDialog(parent)
	, ui(new Ui::ElevationStatsDialog())
{
	ui->setupUi(this);

	ui->statsLabel->setText(
        tr("Min: %1 m\nMax: %2 m\nMean: %3 m\nStdDev: %4 mStdDev: %4 m\nTotal points: %5")
        .arg(data->getMinElevation(), 0, 'f', 2)
        .arg(data->getMaxElevation(), 0, 'f', 2)
        .arg(data->getMean(), 0, 'f', 2)
        .arg(data->getStdDev(), 0, 'f', 2)
        .arg(data->getWidth() * data->getHeight()));

    buildHistogram(std::move(data));
}

ElevationStatsDialog::~ElevationStatsDialog()
{
	delete ui;
}

void ElevationStatsDialog::buildHistogram(const std::shared_ptr<Core::Data::ElevationData>& data)
{
    constexpr int BINS = 64;
    float minE = data->getMinElevation();
    float maxE = data->getMaxElevation();
    float range = maxE - minE;

    std::vector<int> bins(BINS, 0);

    for (int y = 0; y < data->getHeight(); ++y) {
        for (int x = 0; x < data->getWidth(); ++x) {
            float val = data->getElevation(x, y);
            if (std::isnan(val)) continue;
            int bin = static_cast<int>((val - minE) / range * (BINS - 1));
            bin = std::clamp(bin, 0, BINS - 1);
            bins[bin]++;
        }
    }
    
    auto* series = new QBarSeries();
    auto* barSet = new QBarSet(tr("Points"));

    QStringList labels;
    for (int i = 0; i < BINS; ++i) {
        *barSet << bins[i];
        if (i % 8 == 0)
            labels << QString::number((int)(minE + range * i / BINS));
        else
            labels << "";
    }

    auto* chart = ui->chartView->chart();

    series->append(barSet);
    chart->addSeries(series);
    chart->setTitle(tr("Elevation Distribution"));

    auto* axisX = new QBarCategoryAxis();
    axisX->append(labels);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    auto* axisY = new QValueAxis();
    axisY->setTitleText(tr("Points"));
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    chart->legend()->hide();
}
