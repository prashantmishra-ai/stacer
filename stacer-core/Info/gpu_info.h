#ifndef GPUINFO_H
#define GPUINFO_H

#include <QString>
#include <QList>
#include <QDebug>

#include "Utils/command_util.h"
#include "Utils/file_util.h"
#include "stacer-core_global.h"

struct STACERCORESHARED_EXPORT GpuDevice
{
    QString name;
    QString driver;
    QString version;
    quint64 memoryUsed;
    quint64 memoryTotal;
    int temperature;
    int utilization;
};

class STACERCORESHARED_EXPORT GpuInfo
{
public:
    GpuInfo();

    void updateGpuInfo();
    QList<GpuDevice> getGpuDevices() const;

private:
    void detectNvidiaGpu();
    void detectAmdGpu();
    void detectIntelGpu();

    QList<GpuDevice> gpuDevices;
};

#endif // GPUINFO_H
