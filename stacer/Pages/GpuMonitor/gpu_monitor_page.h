#ifndef GPUMONITORPAGE_H
#define GPUMONITORPAGE_H

#include <QWidget>
#include <QTimer>
#include <QStandardItemModel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QGroupBox>
#include <QTableWidget>

#include "Managers/info_manager.h"
#include "history_chart.h"

namespace Ui {
    class GpuMonitorPage;
}

class GpuMonitorPage : public QWidget
{
    Q_OBJECT

public:
    explicit GpuMonitorPage(QWidget *parent = 0);
    ~GpuMonitorPage();

private slots:
    void init();
    void updateGpuInfo();
    void updateGpuProcesses();

private:
    void createGpuWidgets();
    void updateGpuWidget(int index, const GpuDevice &gpu);
    QStringList getGpuProcesses(int gpuIndex);

private:
    Ui::GpuMonitorPage *ui;
    InfoManager *im;
    QTimer *mTimer;
    
    QList<QWidget*> mGpuWidgets;
    QList<QLabel*> mGpuNameLabels;
    QList<QLabel*> mGpuDriverLabels;
    QList<QProgressBar*> mGpuMemoryBars;
    QList<QLabel*> mGpuMemoryLabels;
    QList<QProgressBar*> mGpuUtilizationBars;
    QList<QLabel*> mGpuUtilizationLabels;
    QList<QLabel*> mGpuTempLabels;
    QList<QTableWidget*> mGpuProcessTables;
    QList<HistoryChart*> mGpuMemoryCharts;
    QList<HistoryChart*> mGpuUtilizationCharts;
    
    QVBoxLayout *mMainLayout;
};

#endif // GPUMONITORPAGE_H
