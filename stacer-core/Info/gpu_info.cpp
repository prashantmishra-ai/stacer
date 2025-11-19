#include "gpu_info.h"
#include <QRegExp>

GpuInfo::GpuInfo()
{
    updateGpuInfo();
}

void GpuInfo::updateGpuInfo()
{
    gpuDevices.clear();
    
    detectNvidiaGpu();
    detectAmdGpu();
    detectIntelGpu();
}

QList<GpuDevice> GpuInfo::getGpuDevices() const
{
    return gpuDevices;
}

void GpuInfo::detectNvidiaGpu()
{
    // Check if nvidia-smi is available
    if (!CommandUtil::isExecutable("nvidia-smi")) {
        return;
    }

    try {
        // Get GPU count
        QString output = CommandUtil::exec("nvidia-smi", {"--query-gpu=count", "--format=csv,noheader"});
        
        // Query GPU information
        QString query = "name,driver_version,memory.used,memory.total,temperature.gpu,utilization.gpu";
        output = CommandUtil::exec("nvidia-smi", {"--query-gpu=" + query, "--format=csv,noheader,nounits"});
        
        QStringList lines = output.split('\n', QString::SkipEmptyParts);
        
        for (const QString &line : lines) {
            QStringList fields = line.split(',');
            
            if (fields.size() >= 6) {
                GpuDevice gpu;
                gpu.name = fields[0].trimmed();
                gpu.driver = "NVIDIA";
                gpu.version = fields[1].trimmed();
                gpu.memoryUsed = fields[2].trimmed().toULongLong() * 1024 * 1024; // Convert MiB to bytes
                gpu.memoryTotal = fields[3].trimmed().toULongLong() * 1024 * 1024; // Convert MiB to bytes
                gpu.temperature = fields[4].trimmed().toInt();
                gpu.utilization = fields[5].trimmed().toInt();
                
                gpuDevices.append(gpu);
            }
        }
    } catch (const QString &ex) {
        qDebug() << "NVIDIA GPU detection error:" << ex;
    }
}

void GpuInfo::detectAmdGpu()
{
    // Check if rocm-smi is available
    if (!CommandUtil::isExecutable("rocm-smi")) {
        return;
    }

    try {
        QString output = CommandUtil::exec("rocm-smi", {"--showproductname", "--showmeminfo", "vram"});
        
        // Parse rocm-smi output
        QStringList lines = output.split('\n', QString::SkipEmptyParts);
        
        GpuDevice gpu;
        gpu.driver = "AMD";
        gpu.version = "Unknown";
        gpu.memoryUsed = 0;
        gpu.memoryTotal = 0;
        gpu.temperature = 0;
        gpu.utilization = 0;
        
        for (const QString &line : lines) {
            if (line.contains("GPU") && line.contains("Card series")) {
                QRegExp rx("Card series:\\s+(.+)");
                if (rx.indexIn(line) != -1) {
                    gpu.name = rx.cap(1).trimmed();
                }
            }
            else if (line.contains("VRAM Total Memory")) {
                QRegExp rx("(\\d+)");
                if (rx.indexIn(line) != -1) {
                    gpu.memoryTotal = rx.cap(1).toULongLong();
                }
            }
            else if (line.contains("VRAM Total Used Memory")) {
                QRegExp rx("(\\d+)");
                if (rx.indexIn(line) != -1) {
                    gpu.memoryUsed = rx.cap(1).toULongLong();
                }
            }
        }
        
        if (!gpu.name.isEmpty()) {
            gpuDevices.append(gpu);
        }
    } catch (const QString &ex) {
        qDebug() << "AMD GPU detection error:" << ex;
    }
}

void GpuInfo::detectIntelGpu()
{
    // Use lspci to detect Intel GPU
    if (!CommandUtil::isExecutable("lspci")) {
        return;
    }

    try {
        QString output = CommandUtil::exec("lspci", {"-v"});
        QStringList lines = output.split('\n');
        
        bool inVgaSection = false;
        GpuDevice gpu;
        gpu.driver = "Intel";
        gpu.version = "Unknown";
        gpu.memoryUsed = 0;
        gpu.memoryTotal = 0;
        gpu.temperature = 0;
        gpu.utilization = 0;
        
        for (const QString &line : lines) {
            if (line.contains("VGA compatible controller") && line.contains("Intel", Qt::CaseInsensitive)) {
                inVgaSection = true;
                QRegExp rx("VGA compatible controller:\\s+(.+)");
                if (rx.indexIn(line) != -1) {
                    gpu.name = rx.cap(1).trimmed();
                }
            }
            else if (inVgaSection && line.contains("Kernel driver in use:")) {
                QRegExp rx("Kernel driver in use:\\s+(.+)");
                if (rx.indexIn(line) != -1) {
                    gpu.version = rx.cap(1).trimmed();
                }
            }
            else if (inVgaSection && line.isEmpty()) {
                if (!gpu.name.isEmpty()) {
                    gpuDevices.append(gpu);
                }
                inVgaSection = false;
                gpu = GpuDevice();
                gpu.driver = "Intel";
                gpu.version = "Unknown";
                gpu.memoryUsed = 0;
                gpu.memoryTotal = 0;
                gpu.temperature = 0;
                gpu.utilization = 0;
            }
        }
        
        // Add last GPU if exists
        if (inVgaSection && !gpu.name.isEmpty()) {
            gpuDevices.append(gpu);
        }
    } catch (const QString &ex) {
        qDebug() << "Intel GPU detection error:" << ex;
    }
    
    // Fallback to general GPU detection if no specific GPUs found
    if (gpuDevices.isEmpty()) {
        try {
            QString output = CommandUtil::exec("lspci", {});
            QStringList lines = output.split('\n');
            
            for (const QString &line : lines) {
                if (line.contains("VGA compatible controller") || line.contains("3D controller")) {
                    QRegExp rx("(?:VGA compatible controller|3D controller):\\s+(.+)");
                    if (rx.indexIn(line) != -1) {
                        GpuDevice gpu;
                        gpu.name = rx.cap(1).trimmed();
                        gpu.driver = "Generic";
                        gpu.version = "Unknown";
                        gpu.memoryUsed = 0;
                        gpu.memoryTotal = 0;
                        gpu.temperature = 0;
                        gpu.utilization = 0;
                        gpuDevices.append(gpu);
                    }
                }
            }
        } catch (const QString &ex) {
            qDebug() << "Generic GPU detection error:" << ex;
        }
    }
}
