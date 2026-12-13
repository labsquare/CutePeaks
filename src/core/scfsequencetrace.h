#ifndef SCFSEQUENCETRACE_H
#define SCFSEQUENCETRACE_H
#include "abstracttracereader.h"
#include <limits>
struct ScfHeader
{
        quint32 magic_number;
        quint32 samples;          /* Number of elements in Samples matrix */
        quint32 samples_offset;   /* Byte offset from start of file */
        quint32 bases;            /* Number of bases in Bases matrix */
        quint32 bases_left_clip;  /* OBSOLETE: No. bases in left clip (vector) */
        quint32 bases_right_clip; /* OBSOLETE: No. bases in right clip (qual) */
        quint32 bases_offset;     /* Byte offset from start of file */
        quint32 comments_size;    /* Number of bytes in Comment section */
        quint32 comments_offset;  /* Byte offset from start of file */
        char version[4];         /* "version.revision", eg '3' '.' '0' '0' */
        quint32 sample_size;      /* Size of samples in bytes 1=8bits, 2=16bits*/
        quint32 code_set;         /* code set used (may be ignored) */
        quint32 private_size;     /* No. of bytes of Private data, 0 if none */
        quint32 private_offset;   /* Byte offset from start of file */
        quint32 spare[18];        /* Unused */
};



class ScfSequenceTrace : public AbstractTraceReader
{
public:
    ScfSequenceTrace(QIODevice * device);

    const QHash<QChar, QVector<int>>& datas() const override;
    const Sequence& sequence()const  override;
    const QVector<int>& baseLocations()const  override;
    const QVector<int>& baseScores()const  override;
    const QHash<QString, QVariant>& metadatas() const override;

    QByteArray version() const;

protected:
    bool load();
    void clear();

    bool readHeader();
    bool checkHeader() const;
    void readMetadatas();
    bool readBases();
    template <typename T>
    bool readTraces();
    template<typename T>
    void decodeDelta(QVector<T>& data);



private:
    ScfHeader mHeader;
    // store data
    QHash<QChar, QVector<int>> mTraces;
    QHash<QString, QVariant> mMetadatas;
    QVector<int> mBaseLocations;
    QVector<int> mConfScores;
    Sequence mBaseCalls;
//    QIODevice * mDevice;

    QHash<QChar, QList<quint8>> mTempProba;

};

#endif // SCFSEQUENCETRACE_H
