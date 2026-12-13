#include "tracefactory.h"


TraceFactory::FileType TraceFactory::filetype(QIODevice *device)
{
    // leave the device as we found it
    const bool wasOpen = device->isOpen();

    if (!wasOpen && !device->open(QIODevice::ReadOnly))
    {
        qCritical()<<QObject::tr("Cannot open file");
        return Unknown;
    }

    device->seek(0);
    const QByteArray magic = device->read(4).toUpper();

    if (!wasOpen)
        device->close();

    if (magic == "ABIF")
        return ABIF;

    if (magic == ".SCF")
        return SCF;

    return Unknown;
}

TraceFactory::FileType TraceFactory::filetype(const QString &filename)
{
    QFile file(filename);
    return TraceFactory::filetype(&file);
}

Trace * TraceFactory::createTrace(const QString &filename)
{
    QFile file(filename);

    QScopedPointer<AbstractTraceReader> reader;

    const FileType type = TraceFactory::filetype(&file);

    if (type == ABIF)
        reader.reset(new AbifSequenceTrace(&file));

    if (type == SCF)
        reader.reset(new ScfSequenceTrace(&file));

    if (reader == nullptr)
        return nullptr;

    return reader->createTrace();
}

