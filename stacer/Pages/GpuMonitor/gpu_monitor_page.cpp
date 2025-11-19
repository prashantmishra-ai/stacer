#include "gpu_monitor_page.h"
#include "ui_gpu_monitor_page.h"
#include "utilities.h"

#include <QHeaderView>
#include <QScrollArea>
#include <Utils/command_util.h>
#include <Utils/format_util.h>

GpuMonitorPage::GpuMonitorPage(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::GpuMonitorPage),
    im(InfoManager::ins()),
    mTimer(new QTimer(this))
{
    ui->setupUi(this);
    init();
}

GpuMonitorPage::~GpuMonitorPage()
{
    delete ui;
}

void GpuMonitorPage::init()
{
    // Create main layout
    mMainLayout = new QVBoxLayout();
    
    // Create scroll area for GPU widgets
    QScrollArea *scrollArea = new QScrollArea(this);
    scrollArea->setWidgetResizable(true);
    scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    
    QWidget *scrollWidget = new QWidget();
    QVBoxLayout *scrollLayout = new QVBoxLayout(scrollWidget);
    
    // Get initial GPU info
    im->updateGpuInfo();
    QList<GpuDevice> gpus = im->getGpuDevices();
    
    if (gpus.isEmpty()) {
        QLabel *noGpuLabel = new QLabel(tr("No GPU detected or GPU monitoring tools not available."), this);
        noGpuLabel->setAlignment(Qt::AlignCenter);
        noGpuLabel->setStyleSheet("font-size: 14pt; color: #888; margin: 50px;");
        scrollLayout->addWidget(noGpuLabel);
    } else {
        // Create widget for each GPU
        for (int i = 0; i < gpus.size(); ++i) {
            QGroupBox *gpuGroup = new QGroupBox(tr("GPU %1").arg(i + 1), scrollWidget);
            QVBoxLayout *gpuLayout = new QVBoxLayout(gpuGroup);
            
            // GPU Name and Driver
            QLabel *nameLabel = new QLabel(gpus[i].name, gpuGroup);
            nameLabel->setStyleSheet("font-size: 12pt; font-weight: bold;");
            QLabel *driverLabel = new QLabel(tr("Driver: %1 %2").arg(gpus[i].driver).arg(gpus[i].version), gpuGroup);
            
            mGpuNameLabels.append(nameLabel);
            mGpuDriverLabels.append(driverLabel);
            
            gpuLayout->addWidget(nameLabel);
            gpuLayout->addWidget(driverLabel);
            
            // Memory usage section
            QWidget *memoryWidget = new QWidget(gpuGroup);
            QVBoxLayout *memoryLayout = new QVBoxLayout(memoryWidget);
            
            QLabel *memoryTitleLabel = new QLabel(tr("Memory Usage"), memoryWidget);
            memoryTitleLabel->setStyleSheet("font-weight: bold;");
            QProgressBar *memoryBar = new QProgressBar(memoryWidget);
            memoryBar->setMinimum(0);
            memoryBar->setMaximum(100);
            memoryBar->setTextVisible(true);
            memoryBar->setStyleSheet(
                "QProgressBar { border: 2px solid grey; border-radius: 5px; text-align: center; }"
                "QProgressBar::chunk { background-color: #4CAF50; }"
            );
            
            QLabel *memoryLabel = new QLabel(tr("0 MB / 0 MB"), memoryWidget);
            
            mGpuMemoryBars.append(memoryBar);
            mGpuMemoryLabels.append(memoryLabel);
            
            memoryLayout->addWidget(memoryTitleLabel);
            memoryLayout->addWidget(memoryBar);
            memoryLayout->addWidget(memoryLabel);
            
            // Memory history chart
            HistoryChart *memoryChart = new HistoryChart(tr("Memory History"), 1, nullptr, memoryWidget);
            memoryChart->setFixedHeight(150);
            mGpuMemoryCharts.append(memoryChart);
            memoryLayout->addWidget(memoryChart);
            
            gpuLayout->addWidget(memoryWidget);
            
            // Utilization section
            QWidget *utilizationWidget = new QWidget(gpuGroup);
            QVBoxLayout *utilizationLayout = new QVBoxLayout(utilizationWidget);
            
            QLabel *utilizationTitleLabel = new QLabel(tr("GPU Utilization"), utilizationWidget);
            utilizationTitleLabel->setStyleSheet("font-weight: bold;");
            QProgressBar *utilizationBar = new QProgressBar(utilizationWidget);
            utilizationBar->setMinimum(0);
            utilizationBar->setMaximum(100);
            utilizationBar->setTextVisible(true);
            utilizationBar->setStyleSheet(
                "QProgressBar { border: 2px solid grey; border-radius: 5px; text-align: center; }"
                "QProgressBar::chunk { background-color: #2196F3; }"
            );
            
            QLabel *utilizationLabel = new QLabel(tr("0%"), utilizationWidget);
            
            mGpuUtilizationBars.append(utilizationBar);
            mGpuUtilizationLabels.append(utilizationLabel);
            
            utilizationLayout->addWidget(utilizationTitleLabel);
            utilizationLayout->addWidget(utilizationBar);
            utilizationLayout->addWidget(utilizationLabel);
            
            // Utilization history chart
            HistoryChart *utilizationChart = new HistoryChart(tr("Utilization History"), 1, nullptr, utilizationWidget);
            utilizationChart->setFixedHeight(150);
            mGpuUtilizationCharts.append(utilizationChart);
            utilizationLayout->addWidget(utilizationChart);
            
            gpuLayout->addWidget(utilizationWidget);
            
            // Temperature (if available)
            QLabel *tempLabel = new QLabel(tr("Temperature: N/A"), gpuGroup);
            mGpuTempLabels.append(tempLabel);
            gpuLayout->addWidget(tempLabel);
            
            // GPU Processes table
            QLabel *processesLabel = new QLabel(tr("GPU Processes"), gpuGroup);
            processesLabel->setStyleSheet("font-weight: bold; margin-top: 10px;");
            gpuLayout->addWidget(processesLabel);
            
            QTableWidget *processTable = new QTableWidget(gpuGroup);
            processTable->setColumnCount(3);
            processTable->setHorizontalHeaderLabels({tr("PID"), tr("Process Name"), tr("Memory")});
            processTable->horizontalHeader()->setStretchLastSection(true);
            processTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
            processTable->setSelectionBehavior(QAbstractItemView::SelectRows);
            processTable->setAlternatingRowColors(true);
            processTable->setMaximumHeight(200);
            
            mGpuProcessTables.append(processTable);
            gpuLayout->addWidget(processTable);
            
            mGpuWidgets.append(gpuGroup);
            scrollLayout->addWidget(gpuGroup);
            
            Utilities::addDropShadow(gpuGroup, 40);
        }
    }
    
    scrollLayout->addStretch();
    scrollWidget->setLayout(scrollLayout);
    scrollArea->setWidget(scrollWidget);
    
    mMainLayout->addWidget(scrollArea);
    ui->mainWidget->setLayout(mMainLayout);
    
    // Setup timer for updates
    connect(mTimer, &QTimer::timeout, this, &GpuMonitorPage::updateGpuInfo);
    connect(mTimer, &QTimer::timeout, this, &GpuMonitorPage::updateGpuProcesses);
    mTimer->start(1000); // Update every second
}

void GpuMonitorPage::updateGpuInfo()
{
    im->updateGpuInfo();
    QList<GpuDevice> gpus = im->getGpuDevices();
    
    for (int i = 0; i < gpus.size() && i < mGpuWidgets.size(); ++i) {
        updateGpuWidget(i, gpus[i]);
    }
}

void GpuMonitorPage::updateGpuWidget(int index, const GpuDevice &gpu)
{
    static int second = 0;
    
    // Update memory usage
    if (index < mGpuMemoryBars.size() && gpu.memoryTotal > 0) {
        int memPercent = ((double)gpu.memoryUsed / (double)gpu.memoryTotal) * 100.0;
        mGpuMemoryBars[index]->setValue(memPercent);
        
        QString memUsed = FormatUtil::formatBytes(gpu.memoryUsed);
        QString memTotal = FormatUtil::formatBytes(gpu.memoryTotal);
        mGpuMemoryLabels[index]->setText(tr("%1 / %2 (%3%)").arg(memUsed).arg(memTotal).arg(memPercent));
        
        // Update memory chart
        if (index < mGpuMemoryCharts.size()) {
            QVector<QSplineSeries *> seriesList = mGpuMemoryCharts[index]->getSeriesList();
            if (!seriesList.isEmpty()) {
                QSplineSeries *series = seriesList.at(0);
                
                int pointCount = series->count();
                for (int i = 0; i < pointCount && i < 61; i++)
                    series->replace(i, (i+1), series->at(i).y());
                
                series->insert(0, QPointF(0, memPercent));
                
                if(pointCount > 61) series->removePoints(61, 1);
                
                mGpuMemoryCharts[index]->setSeriesList(seriesList);
            }
        }
    }
    
    // Update utilization
    if (index < mGpuUtilizationBars.size() && gpu.utilization >= 0) {
        mGpuUtilizationBars[index]->setValue(gpu.utilization);
        mGpuUtilizationLabels[index]->setText(tr("%1%").arg(gpu.utilization));
        
        // Update utilization chart
        if (index < mGpuUtilizationCharts.size()) {
            QVector<QSplineSeries *> seriesList = mGpuUtilizationCharts[index]->getSeriesList();
            if (!seriesList.isEmpty()) {
                QSplineSeries *series = seriesList.at(0);
                
                int pointCount = series->count();
                for (int i = 0; i < pointCount && i < 61; i++)
                    series->replace(i, (i+1), series->at(i).y());
                
                series->insert(0, QPointF(0, gpu.utilization));
                
                if(pointCount > 61) series->removePoints(61, 1);
                
                mGpuUtilizationCharts[index]->setSeriesList(seriesList);
            }
        }
    }
    
    // Update temperature
    if (index < mGpuTempLabels.size()) {
        if (gpu.temperature > 0) {
            mGpuTempLabels[index]->setText(tr("Temperature: %1°C").arg(gpu.temperature));
        } else {
            mGpuTempLabels[index]->setText(tr("Temperature: N/A"));
        }
    }
    
    second++;
}

void GpuMonitorPage::updateGpuProcesses()
{
    for (int i = 0; i < mGpuProcessTables.size(); ++i) {
        QStringList processes = getGpuProcesses(i);
        QTableWidget *table = mGpuProcessTables[i];
        
        table->setRowCount(processes.size());
        
        for (int row = 0; row < processes.size(); ++row) {
            QStringList fields = processes[row].split('\t');
            
            if (fields.size() >= 3) {
                table->setItem(row, 0, new QTableWidgetItem(fields[0])); // PID
                table->setItem(row, 1, new QTableWidgetItem(fields[1])); // Name
                table->setItem(row, 2, new QTableWidgetItem(fields[2])); // Memory
            }
        }
    }
}

QStringList GpuMonitorPage::getGpuProcesses(int gpuIndex)
{
    QStringList processes;
    
    // Try nvidia-smi for NVIDIA GPUs
    if (CommandUtil::isExecutable("nvidia-smi")) {
        try {
            QString output = CommandUtil::exec("nvidia-smi", {
                "--query-compute-apps=pid,name,used_memory",
                "--format=csv,noheader,nounits",
                "-i", QString::number(gpuIndex)
            });
            
            QStringList lines = output.split('\n', Qt::SkipEmptyParts);
            
            for (const QString &line : lines) {
                QStringList fields = line.split(',');
                if (fields.size() >= 3) {
                    QString pid = fields[0].trimmed();
                    QString name = fields[1].trimmed();
                    QString memory = fields[2].trimmed() + " MB";
                    processes.append(QString("%1\t%2\t%3").arg(pid).arg(name).arg(memory));
                }
            }
        } catch (const QString &ex) {
            // Silently ignore errors
        }
    }
    
    // Try rocm-smi for AMD GPUs
    if (processes.isEmpty() && CommandUtil::isExecutable("rocm-smi")) {
        try {
            QString output = CommandUtil::exec("rocm-smi", {"--showpids"});
            // Parse rocm-smi output (implementation depends on output format)
            // This is a placeholder - actual parsing would need to be implemented
        } catch (const QString &ex) {
            // Silently ignore errors
        }
    }
    
    return processes;
}
