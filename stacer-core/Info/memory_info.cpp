#include "memory_info.h"
#include <QDebug>

MemoryInfo::MemoryInfo():
    memTotal(0),
    memFree(0),
    memUsed(0),
    memAvailable(0)
{ }

/* https://access.redhat.com/solutions/406773
 *
 * https://stackoverflow.com/questions/41224738/
 *   Total used memory = MemTotal - MemFree
 *   Non cache/buffer memory (green) = Total used memory - (Buffers + Cached memory)
 *   Buffers (blue) = Buffers
 *   Cached memory (yellow) = Cached + SReclaimable - Shmem
 *   Swap = SwapTotal - SwapFree
*/
void MemoryInfo::updateMemoryInfo()
{
    QStringList lines = FileUtil::readListFromFile(PROC_MEMINFO)
            .filter(QRegExp("^MemTotal|^MemFree|^MemAvailable|^Buffers|^Cached|^SwapTotal|^SwapFree|^Shmem|^SReclaimable"));
    QRegExp sep("\\s+");

#define getValue(l) lines.at(l).split(sep).at(1).toLong() << 10;
    memTotal = getValue(0);
    memFree = getValue(1);
    memAvailable = getValue(2);
    buffers = getValue(3);
    cached = getValue(4);
    swapTotal = getValue(5);
    swapFree = getValue(6);
    sreclaimable = getValue(7);
    shmem = getValue(8);
#undef getValue

    cached = (cached + sreclaimable - shmem);
    memUsed = (memTotal - (memFree + buffers + cached));
    swapUsed = (swapTotal - swapFree);
}

quint64 MemoryInfo::getSwapUsed() const
{
    return swapUsed;
}

quint64 MemoryInfo::getSwapFree() const
{
    return swapFree;
}

quint64 MemoryInfo::getSwapTotal() const
{
    return swapTotal;
}

quint64 MemoryInfo::getMemUsed() const
{
    return memUsed;
}

quint64 MemoryInfo::getMemFree() const
{
    return memFree;
}

quint64 MemoryInfo::getMemTotal() const
{
    return memTotal;
}

quint64 MemoryInfo::getBuffers() const
{
    return buffers;
}

quint64 MemoryInfo::getCached() const
{
    return cached;
}

quint64 MemoryInfo::getAvailable() const
{
    return memAvailable;
}
