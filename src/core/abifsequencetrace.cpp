#include "abifsequencetrace.h"
#include <QDebug>

AbifSequenceTrace::AbifSequenceTrace(QIODevice *device)
    :AbstractTraceReader(device)
{
    loadData();
}

const QHash<QChar, QVector<int>>& AbifSequenceTrace::datas() const
{
    return mTraces;
}
const Sequence& AbifSequenceTrace::sequence()const
{
    return mBaseCalls;
}
const QVector<int>& AbifSequenceTrace::baseLocations()const
{
    return mBaseLocations;
}
const QVector<int>& AbifSequenceTrace::baseScores()const
{
    return mConfScores;
}

const QHash<QString, QVariant> &AbifSequenceTrace::metadatas() const
{
    return mMetadatas;
}

int AbifSequenceTrace::version() const
{
    return mVersion;
}

QStringList AbifSequenceTrace::keys() const
{
    return mDirs.keys();
}

QVariant AbifSequenceTrace::data(const QString &key)
{
    if (!mDirs.contains(key))
        return QVariant();

    return fromDir(mDirs[key]);
}

bool AbifSequenceTrace::readDictionnaries()
{
    mDirs.clear();
    mReadError = false;

    // reset device
    device()->seek(0);
    // read magic
    QByteArray magic  = device()->read(4);

    if (magic.toUpper() != "ABIF")
    {
        qCritical()<<QObject::tr("Not an ABIF FILE");
        return false;
    }

    // read version
    mVersion = readInt<qint16>();

    // Load Root dictionnarie
    mRootDir = dirFromOffset(6);

    if (mReadError)
        return false;

    // The directory must fit in the file : these fields come from the file
    const qint64 count  = mRootDir.numElements;
    const qint64 offset = mRootDir.dataOffset;

    if (count <= 0 || offset < 0 || offset + count * 28 > device()->size())
        return false;

    // Load all dictionnaries
    for (int i = 0; i < mRootDir.numElements; ++i) {
        AbifDir dir = dirFromOffset(mRootDir.dataOffset + i * 28);
        QString key = QString("%1.%2").arg(dir.name).arg(dir.number);
        mDirs.insert(key, dir);
    }

    return !mReadError;
}

template <typename T>
T AbifSequenceTrace::readInt()
{
    // a truncated file returns less bytes than asked
    const QByteArray bytes = device()->read(sizeof(T));
    if (bytes.size() != int(sizeof(T)))
    {
        mReadError = true;
        return 0;
    }
    return qFromBigEndian<T>(bytes.constData());
}

QByteArray AbifSequenceTrace::bytes(const QString &key)
{
    if (!mDirs.contains(key))
        return QByteArray();

    return bytesFromDir(mDirs[key]);
}

QByteArray AbifSequenceTrace::bytesFromDir(const AbifDir &dir)
{
    if (dir.dataSize < 0)
        return QByteArray();

    // 4 bytes or less : data are stored in the offset field itself, left justified
    if (dir.dataSize<=4)
    {
        QByteArray part;
        QDataStream stream(&part, QIODevice::WriteOnly);
        stream<<dir.dataOffset;
        return part.left(dir.dataSize);
    }

    if (dir.dataOffset < 0 || qint64(dir.dataOffset) + dir.dataSize > device()->size())
        return QByteArray();

    device()->seek(dir.dataOffset);
    return device()->read(dir.dataSize);
}

void AbifSequenceTrace::readTraces()
{
    // read base order
    QByteArray baseorder = data("FWO_.1").toByteArray();

    // read traces
    // DATA between 9-12 will contain the processed data.
    int start = 9;
    for (int i=start; i< start + baseorder.size()  ; ++i)
    {
        QString key = QString("DATA.%1").arg(i);
        QVector<int> trace;
        for ( QVariant val : data(key).toList())
            trace.append(val.toInt());

        mTraces[baseorder.at(i-start)] =  trace;
    }
}

void AbifSequenceTrace::readBaseCalls()
{
    mBaseCalls = Sequence(data("PBAS.1").toByteArray(), Sequence::Forward, Sequence::Dna);
}

void AbifSequenceTrace::readBaseLocations()
{
    mBaseLocations.clear();
    for ( QVariant v : data("PLOC.1").toList())
        mBaseLocations.append(v.toInt());

}

void AbifSequenceTrace::readConfScores()
{
    // one byte per base. Read raw bytes : a score can be 0, it is not a text
    mConfScores.clear();
    for (char score : bytes("PCON.1"))
        mConfScores.append(static_cast<unsigned char>(score));
}

bool AbifSequenceTrace::loadData()
{
    mTraces.clear();
    mMetadatas.clear();
    mBaseLocations.clear();
    mConfScores.clear();
    mBaseCalls = Sequence();

    if (!device()->open(QIODevice::ReadOnly))
        return false;

    if (!readDictionnaries())
    {
        mDirs.clear();
        device()->close();
        return false;
    }

    readTraces();
    readBaseCalls();
    readBaseLocations();
    readConfScores();

    //save data as metadata
    mMetadatas.clear();
    for (QString key : keys())
    {
        QVariant val = data(key);
        if (val.typeId() != QMetaType::QVariantList)
            mMetadatas.insert(key, data(key));
    }

    device()->close();
    return true;
}


AbifDir AbifSequenceTrace::dirFromOffset(int offset)
{
    AbifDir dir;
    device()->seek(offset);
    dir.name = device()->read(4);

    dir.number      = readInt<qint32>();
    dir.elementType = readInt<qint16>();
    dir.elementsize = readInt<qint16>();
    dir.numElements = readInt<qint32>();
    dir.dataSize    = readInt<qint32>();
    dir.dataOffset  = readInt<qint32>();
    dir.dataHandle  = readInt<qint32>();

    // my custom
    dir.offset      = offset;

    return dir;

}

// Qt5's QString(QByteArray) stopped at the first NUL byte, Qt6 keeps the whole array.
// ABIF text fields are NUL padded, so keep the Qt5 behaviour explicitly.
static QString stringFromBytes(const QByteArray &bytes)
{
    return QString::fromUtf8(bytes.constData(), qstrnlen(bytes.constData(), bytes.size()));
}

QVariant AbifSequenceTrace::fromDir(const AbifDir &dir)
{
    // Try to unserialize all data ! Not sure if all is working
    // Check specification from http://www6.appliedbiosystems.com/support/software_community/ABIF_File_Format.pdf

    QByteArray part = bytesFromDir(dir);

    QDataStream stream(part);
    stream.setFloatingPointPrecision(QDataStream::SinglePrecision);
    stream.setByteOrder(QDataStream::BigEndian);

    //-----------------------------------------------
    if (Type(dir.elementType) == CString ) // 19
    {
        part.chop(1);
        return stringFromBytes(part);
    }
    //-----------------------------------------------

    if (Type(dir.elementType) == PString ) // 18
    {
        part.remove(0,1);
        return stringFromBytes(part);
    }
    //-----------------------------------------------

    if (Type(dir.elementType) == Word ) // 3
        return stringFromBytes(part);
    //-----------------------------------------------

    if (Type(dir.elementType) == Char ) // 2
        return stringFromBytes(part);
    //-----------------------------------------------

    if (Type(dir.elementType) == Short ) // 4
    {
        QVariantList list;
        qint16 v;
        while (!stream.atEnd())
        {
            stream >> v;
            list.append(v);
        }
        return reduce(list);
    }
    //-----------------------------------------------

    if (Type(dir.elementType) == Date ) // 10
    {
        QVariantList list;
        while (!stream.atEnd())
        {
            qint16 year;
            quint8 month;
            quint8 day;

            stream >> year;
            stream >> month;
            stream >> day;

            QDate date = QDate();
            date.setDate(year,month,day);
            list.append(date);
        }

        return reduce(list);
    }
    //-----------------------------------------------

    if (Type(dir.elementType) == Time ) // 11
    {
        QVariantList list;
        while (!stream.atEnd())
        {
            quint8 hour    = 0;
            quint8 minute  = 0;
            quint8 second  = 0;
            quint8 hsecond = 0;

            stream>>hour;
            stream>>minute;
            stream>>second;
            stream>>hsecond;
            // qDebug()<<hour; // HUGE BUG... IF I remove this, QTime won't be set
            QTime time(hour,minute,second,hsecond);
            list.append(time);
        }
        return reduce(list);
    }
    //-----------------------------------------------
    if (Type(dir.elementType) == Float ) // 7
    {
        QVariantList list;
        float v;
        while (!stream.atEnd())
        {
            stream >> v;
            list.append(v);
        }
        return reduce(list);
    }
    //-----------------------------------------------
    if (Type(dir.elementType) == Long ) // 5
    {
        QVariantList list;
        qint32 v;

        while (!stream.atEnd())
        {
            stream >> v;
            list.append(v);
        }
        return reduce(list);
    }

    return QVariant();
}

QVariant AbifSequenceTrace::reduce(QVariantList &list)
{
    if (list.count() == 1)
        return list.first();
    else return QVariant::fromValue(list);
}



