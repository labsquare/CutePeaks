#include "scfsequencetrace.h"

ScfSequenceTrace::ScfSequenceTrace(QIODevice * device)
    :AbstractTraceReader(device)
{
    load();
}
//-------------------------------------------------------------------

const QHash<QChar, QVector<int>>&ScfSequenceTrace::datas() const
{
    return mTraces;
}
//-------------------------------------------------------------------

const Sequence& ScfSequenceTrace::sequence() const
{
    return mBaseCalls;

}
//-------------------------------------------------------------------

const QVector<int>& ScfSequenceTrace::baseLocations() const
{
    return mBaseLocations;
}
//-------------------------------------------------------------------

const QVector<int>& ScfSequenceTrace::baseScores() const
{
    return mConfScores;
}
//-------------------------------------------------------------------
const QHash<QString, QVariant> &ScfSequenceTrace::metadatas() const
{
    return mMetadatas;
}
//-------------------------------------------------------------------

bool ScfSequenceTrace::load()
{
    // See specification
    // http://staden.sourceforge.net/scf-rfc.html

    mHeader = ScfHeader{};
    clear();

    if (!device()->open(QIODevice::ReadOnly))
        return false;

    bool success = readHeader() && checkHeader();

    if (success)
    {
        readMetadatas();
        success = readBases();
    }

    if (success)
    {
        // Traces can be encoded as 1 bytes or 2 bytes
        if (mHeader.sample_size == 1)
            success = readTraces<quint8>();
        else
            success = readTraces<quint16>();
    }

    // never keep half a trace
    if (!success)
        clear();

    device()->close();
    return success;
}
//-------------------------------------------------------------------
void ScfSequenceTrace::clear()
{
    mTraces.clear();
    mMetadatas.clear();
    mBaseLocations.clear();
    mConfScores.clear();
    mBaseCalls = Sequence();
    mTempProba.clear();
}
//-------------------------------------------------------------------
bool ScfSequenceTrace::checkHeader() const
{
    // ".scf"
    if (mHeader.magic_number != 0x2E736366)
        return false;

    if (mHeader.sample_size != 1 && mHeader.sample_size != 2)
        return false;

    // every section must fit in the file. Compute in 64 bits : fields come from the file
    const quint64 size        = device()->size();
    const quint64 samplesSize = quint64(mHeader.samples) * mHeader.sample_size * 4;
    // 4 bytes location + 4 probabilities + base + 3 spare bytes
    const quint64 basesSize   = quint64(mHeader.bases) * 12;

    if (mHeader.samples == 0 || mHeader.bases == 0)
        return false;

    if (quint64(mHeader.samples_offset) + samplesSize > size)
        return false;

    if (quint64(mHeader.bases_offset) + basesSize > size)
        return false;

    return true;
}
//-------------------------------------------------------------------
bool ScfSequenceTrace::readBases()
{
    // Reads base location
    mBaseLocations.clear();
    mTempProba.clear();
    device()->seek(mHeader.bases_offset);
    QDataStream stream(device());
    for (quint32 i=0; i< mHeader.bases; ++i)
    {
        quint32 pos;
        stream >> pos;
        mBaseLocations.append(pos);
    }

    // Reads probability
    for (QChar base : {'A','C','G','T'} )
    {
        for (quint32 i=0; i< mHeader.bases; ++i)
        {
            quint8 pos;
            stream >> pos;
            mTempProba[base].append(pos);
        }
    }

    if (stream.status() != QDataStream::Ok)
        return false;

    // Reads bases
    QByteArray bases = device()->read(mHeader.bases);
    if (quint32(bases.size()) != mHeader.bases)
        return false;

    mBaseCalls = Sequence(bases, Sequence::Forward, Sequence::Dna);

    // build the confidence scores list
    mConfScores.clear();
    for (quint32 i=0; i< mHeader.bases; ++i)
    {
        QChar base = mBaseCalls.at(i);
        mConfScores.append(mTempProba.value(base).value(i));
    }

    return true;
}
//-------------------------------------------------------------------
void ScfSequenceTrace::readMetadatas()
{
    // comments are optional : KEY=value lines
    mMetadatas.clear();

    if (mHeader.comments_size == 0 || !device()->seek(mHeader.comments_offset))
        return;

    const QByteArray comments = device()->read(mHeader.comments_size);

    for (const QByteArray& line : comments.split('\n'))
    {
        QList<QByteArray> rows = line.split('=');
        if (rows.size() == 2)
            mMetadatas.insert(rows[0],rows[1].simplified());
    }
}
//-------------------------------------------------------------------
bool ScfSequenceTrace::readHeader()
{
    // Read Header
    device()->seek(0);
    QDataStream stream(device());
    stream >>mHeader.magic_number;
    stream >>mHeader.samples;
    stream >>mHeader.samples_offset;
    stream >>mHeader.bases;
    stream >>mHeader.bases_left_clip;
    stream >>mHeader.bases_right_clip;
    stream >>mHeader.bases_offset;
    stream >>mHeader.comments_size;
    stream >>mHeader.comments_offset;
    stream.readRawData((char*)mHeader.version, 4);
    stream >>mHeader.sample_size;
    stream >>mHeader.code_set;
    stream >>mHeader.private_size;
    stream >>mHeader.private_offset;

    return stream.status() == QDataStream::Ok;
}
//-------------------------------------------------------------------
template <typename T>
bool ScfSequenceTrace::readTraces()
{
    mTraces.clear();
    QDataStream stream(device());
    device()->seek(mHeader.samples_offset);
    for (QChar base : {'A','C','G','T'})
    {
        QVector<T> data;
        data.reserve(mHeader.samples);
        for (quint32 i=0; i<mHeader.samples; ++i)
        {
            T value;
            stream >> value;
            data.append(value);
        }

        if (stream.status() != QDataStream::Ok)
            return false;

        // convert on place
        decodeDelta<T>(data);

        // add values in trace hash
        QVector<int>& trace = mTraces[base];
        trace.reserve(data.size());
        for (int i : data)
            trace.append(i);
    }

    return true;
}
//-------------------------------------------------------------------
template<typename T>
void ScfSequenceTrace::decodeDelta(QVector<T>& data)
{

    //std::numeric_limits<T>::max();
    // this function returns the max value for the T int value.
    // Copy paste from seqtrace.. Don't understand
    for (int i=0; i<2 ; ++i)
    {
        int prev = 0;
        for (int cnt =0; cnt< data.length(); ++cnt)
        {
            int actual = data[cnt] + prev;
            if (actual > std::numeric_limits<T>::max())
                actual -=std::numeric_limits<T>::max() + 1;
            prev = actual;
            data[cnt] = actual;
        }
    }
}
//-------------------------------------------------------------------
QByteArray ScfSequenceTrace::version() const
{
    return QByteArray::fromRawData(mHeader.version,4);
}



