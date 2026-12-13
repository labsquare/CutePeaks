#include <QtTest>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <algorithm>

#include "abifsequencetrace.h"
#include "nucleotidalphabet.h"
#include "sequence.h"
#include "trace.h"
#include "tracefactory.h"

class CutePeaks : public QObject
{
    Q_OBJECT

private:
    static QString example(const QString& name);
    static QByteArray readExample(const QString& name);
    QString writeTemp(const QString& name, const QByteArray& content);
    static Trace smallTrace();
    static void compareTraces(const Trace& a, const Trace& b);

    QTemporaryDir mTempDir;

private slots:
    void initTestCase();

    void test_abif();

    void test_factory_data();
    void test_factory();

    void test_unsupported_data();
    void test_unsupported();
    void test_scf_without_comments();
    void test_abif_score_zero();

    void test_complement_data();
    void test_complement();
    void test_complement_any_byte();
    void test_sequence_complement();
    void test_gc();

    void test_revert();
    void test_revert_twice_is_identity();

    void test_cut_paste_is_identity();
    void test_cut_out_of_range();
    void test_trim();

    void test_translate();
    void test_fasta();
};

//-----------------------------------------------------------------
QString CutePeaks::example(const QString &name)
{
    QDir dir = QDir(PROJECT_PATH);
    dir.cd("..");
    dir.cd("examples");
    return dir.absoluteFilePath(name);
}

QByteArray CutePeaks::readExample(const QString &name)
{
    QFile file(example(name));
    if (!file.open(QIODevice::ReadOnly))
        return QByteArray();
    return file.readAll();
}

QString CutePeaks::writeTemp(const QString &name, const QByteArray &content)
{
    QString path = mTempDir.filePath(name);
    QFile file(path);
    if (file.open(QIODevice::WriteOnly))
        file.write(content);
    return path;
}

// 10 samples, 3 bases. 'M' (A or C) is an ambiguous base : its complement is 'K' (G or T)
Trace CutePeaks::smallTrace()
{
    QHash<QChar, QVector<int>> datas;
    datas['A'] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9};
    datas['C'] = {10,11,12,13,14,15,16,17,18,19};
    datas['G'] = {20,21,22,23,24,25,26,27,28,29};
    datas['T'] = {30,31,32,33,34,35,36,37,38,39};

    return Trace(datas, {2,5,8}, {10,20,30}, Sequence("AMG"));
}

void CutePeaks::compareTraces(const Trace &a, const Trace &b)
{
    QCOMPARE(a.sequence().byteArray(), b.sequence().byteArray());
    QCOMPARE(a.baseLocations(), b.baseLocations());
    QCOMPARE(a.shiftBaseLocations(), b.shiftBaseLocations());
    QCOMPARE(a.baseScores(), b.baseScores());
    QCOMPARE(a.datas(), b.datas());
}

//-----------------------------------------------------------------
void CutePeaks::initTestCase()
{
    QVERIFY(mTempDir.isValid());
    QVERIFY2(QFile::exists(example("A_reverse.ab1")), "examples directory not found");
}

//-----------------------------------------------------------------
void CutePeaks::test_abif()
{
    QFile file(example("A_reverse.ab1"));
    AbifSequenceTrace trace(&file);

    QCOMPARE(trace.version(), 101);

    QCOMPARE(trace.sequence().toString(), QString("TAGGGGCAGCGCCTMACCCTCCGTMTGTGCTGTGACTGCTTGTAGATGGCMTGGCGCGGACGCGGGTGCCGGGCGGGGGTGTGGAATCAACCCACAGCTGCACAGGGCAGGTCTTGGCCAGTTGGCAAAACATCTTGTTGAGGGCAGGGGAGTACGTGCAAGTCACAGACTTGGCTGTCCCAGAATGCAAGAAGCCCAGACGGAAACCGTAGCTGCCCTGGTAGGTTTTCTGGGAAGGGACAGAAGATGACAGGGGCCAGGAGGGGGCTGGTGCAGGGGCCGCCGGTGTAGGAGCTGCTGGTGCAGGGGCCACGCGGGGAGCAGCCTCTGGCATTCTGGGAGCTTCATCTGGACCTGGGTCTTCAGTGAACCATTGTTCAATATCGTCCGGGGACAGCATCATATCATCCATTGCTTGGGACGGCAAGGGGGACAGAACGTTGTTTTCAGGAAGTAGTTTCCATAGGTCTGAAAATGTTTCCTGACTCAGAGGGGGCTCGACGCTAGGATCTGACTGCGGCTCCTCCATAGATCTGAGTCCGGCCGGACTTGTACAGCTCGTCCATGCCGAGAGTGATCCCGGCGGCGGTCACGAACTCCAGCAGGACCATGTGATCGCGCTTCTCGTTGGGGTCTTTGCTCAGGGCGGACTGGGTGCTCAGTAGTGGTTGTCGGGCAGCAGCACGGGGCCGTCGCCGATGGGGGTGTTCTGCTGGTAGTGGTCGGCGAGCTGCACGCTGCCGTCTCGATGTGTGCGATCTTGAAGTTCACCTTGATGCCGTTCTTYKGCTTKTCGG"));
}

//-----------------------------------------------------------------
void CutePeaks::test_factory_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<int>("type");

    QTest::newRow("A_forward.ab1") << "A_forward.ab1" << int(TraceFactory::ABIF);
    QTest::newRow("A_reverse.ab1") << "A_reverse.ab1" << int(TraceFactory::ABIF);
    QTest::newRow("B_forward.ab1") << "B_forward.ab1" << int(TraceFactory::ABIF);
    QTest::newRow("B_reverse.ab1") << "B_reverse.ab1" << int(TraceFactory::ABIF);
    QTest::newRow("abcZ_F.scf")    << "abcZ_F.scf"    << int(TraceFactory::SCF);
    QTest::newRow("abcZ_R.scf")    << "abcZ_R.scf"    << int(TraceFactory::SCF);
}

void CutePeaks::test_factory()
{
    QFETCH(QString, name);
    QFETCH(int, type);

    QCOMPARE(int(TraceFactory::filetype(example(name))), type);

    QScopedPointer<Trace> trace(TraceFactory::createTrace(example(name)));
    QVERIFY(trace);
    QVERIFY(trace->isValid());

    // 4 channels with the same length
    QCOMPARE(trace->datas().size(), 4);
    for (QChar base : {'A','C','G','T'})
        QCOMPARE(trace->data(base).size(), trace->length());

    // one location and one score for each base
    QVERIFY(trace->baseCount() > 100);
    QCOMPARE(trace->baseLocations().size(), trace->baseCount());
    QCOMPARE(trace->baseScores().size(), trace->baseCount());
    QCOMPARE(trace->shiftBaseLocations().size(), trace->baseCount() + 1);

    // locations are inside the trace
    for (int location : trace->baseLocations())
        QVERIFY(location >= 0 && location < trace->length());

    // scores are real phred scores (the scf examples have no score at all)
    const QVector<int>& scores = trace->baseScores();
    QVERIFY(*std::min_element(scores.begin(), scores.end()) >= 0);
    QVERIFY(*std::max_element(scores.begin(), scores.end()) <= 100);
    if (type == int(TraceFactory::ABIF))
        QVERIFY(*std::max_element(scores.begin(), scores.end()) > 0);
}

//-----------------------------------------------------------------
void CutePeaks::test_unsupported_data()
{
    QTest::addColumn<QString>("path");

    QByteArray abif = readExample("A_forward.ab1");
    QByteArray scf  = readExample("abcZ_F.scf");

    QTest::newRow("missing file")   << mTempDir.filePath("does_not_exist.ab1");
    QTest::newRow("empty file")     << writeTemp("empty.ab1", QByteArray());
    QTest::newRow("unknown magic")  << writeTemp("text.ab1", QByteArray("this is not a trace file at all, just some text\n").repeated(50));
    QTest::newRow("abif magic only")<< writeTemp("magic.ab1", abif.left(4));
    QTest::newRow("abif header cut")<< writeTemp("header.ab1", abif.left(20));
    QTest::newRow("abif truncated") << writeTemp("truncated.ab1", abif.left(abif.size()/2));
    QTest::newRow("scf magic only") << writeTemp("magic.scf", scf.left(4));
    QTest::newRow("scf header cut") << writeTemp("header.scf", scf.left(60));
    QTest::newRow("scf truncated")  << writeTemp("truncated.scf", scf.left(scf.size()/2));
}

void CutePeaks::test_unsupported()
{
    QFETCH(QString, path);

    // must not crash nor hang : either no trace, or an invalid one
    QScopedPointer<Trace> trace(TraceFactory::createTrace(path));
    QVERIFY(trace.isNull() || !trace->isValid());
}

void CutePeaks::test_scf_without_comments()
{
    // comments_size is the 8th quint32 of the header
    QByteArray scf = readExample("abcZ_F.scf");
    QVERIFY(scf.size() > 128);
    for (int i = 28; i < 32; ++i)
        scf[i] = 0;

    QScopedPointer<Trace> trace(TraceFactory::createTrace(writeTemp("nocomment.scf", scf)));
    QVERIFY(trace);
    QVERIFY(trace->isValid());
}

void CutePeaks::test_abif_score_zero()
{
    // Scores are bytes, not a text : a score of 0 must not hide the following ones
    QByteArray abif = readExample("A_forward.ab1");

    // directory entry : name(4) number(4) type(2) size(2) count(4) dataSize(4) dataOffset(4)
    const int entry = abif.indexOf(QByteArray("PCON\0\0\0\1", 8));
    QVERIFY(entry > 0);
    const int offset = qFromBigEndian<qint32>(abif.constData() + entry + 20);
    QVERIFY(offset > 0 && offset + 10 < abif.size());

    const int next = static_cast<unsigned char>(abif[offset + 6]);
    QVERIFY(next > 0);
    abif[offset + 5] = 0;

    QScopedPointer<Trace> trace(TraceFactory::createTrace(writeTemp("zero.ab1", abif)));
    QVERIFY(trace);
    QVERIFY(trace->isValid());
    QCOMPARE(trace->baseScores().size(), trace->baseCount());
    QCOMPARE(trace->baseScores().at(5), 0);
    QCOMPARE(trace->baseScores().at(6), next);
}

//-----------------------------------------------------------------
void CutePeaks::test_complement_data()
{
    QTest::addColumn<char>("base");
    QTest::addColumn<char>("expected");

    const char * pairs[] = {"AT","TA","CG","GC","UA",
                            "RY","YR","KM","MK","BV","VB","DH","HD",
                            "SS","WW","NN","--","..",
                            "at","cg","ry","km","bv","dh","nn"};
    for (const char * pair : pairs)
        QTest::newRow(pair) << pair[0] << pair[1];
}

void CutePeaks::test_complement()
{
    QFETCH(char, base);
    QFETCH(char, expected);

    QCOMPARE(char(NucleotidAlphabet::complement(static_cast<unsigned char>(base))), expected);
    QCOMPARE(NucleotidAlphabet::complement(QChar(base)), QChar(expected));
}

void CutePeaks::test_complement_any_byte()
{
    // bases come from a binary file : any byte must be accepted
    for (int byte = 0; byte < 256; ++byte)
        NucleotidAlphabet::complement(static_cast<unsigned char>(byte));

    QCOMPARE(char(NucleotidAlphabet::complement(static_cast<unsigned char>('z'))), '?');
    QCOMPARE(char(NucleotidAlphabet::complement(static_cast<unsigned char>(200))), '?');
}

void CutePeaks::test_sequence_complement()
{
    Sequence seq("ACGTRYKM");
    Sequence complement = seq.complement();

    QCOMPARE(complement.length(), seq.length());
    QCOMPARE(complement.byteArray(), QByteArray("TGCAYRMK"));
}

void CutePeaks::test_gc()
{
    QVERIFY(NucleotidAlphabet::isGorC('G'));
    QVERIFY(NucleotidAlphabet::isGorC(QChar('G')));
    QVERIFY(NucleotidAlphabet::isGorC(QChar('c')));
    QVERIFY(!NucleotidAlphabet::isGorC(QChar('A')));

    QCOMPARE(Sequence("GGCCAATT").gcPercent(), 0.5f);
}

//-----------------------------------------------------------------
void CutePeaks::test_revert()
{
    Trace trace = smallTrace();
    QVERIFY(trace.isValid());

    trace.revert();

    // reverse complement of AMG
    QCOMPARE(trace.sequence().byteArray(), QByteArray("CKT"));
    QCOMPARE(trace.sequence().strand(), Sequence::Reverse);

    // scores follow their base
    QCOMPARE(trace.baseScores(), QVector<int>({30,20,10}));

    // sample x becomes sample (size-1-x)
    QCOMPARE(trace.baseLocations(), QVector<int>({1,4,7}));

    // channels are reversed and swapped with their complement
    QCOMPARE(trace.data('A'), QVector<int>({39,38,37,36,35,34,33,32,31,30}));
    QCOMPARE(trace.data('T'), QVector<int>({ 9, 8, 7, 6, 5, 4, 3, 2, 1, 0}));
    QCOMPARE(trace.data('C'), QVector<int>({29,28,27,26,25,24,23,22,21,20}));
    QCOMPARE(trace.data('G'), QVector<int>({19,18,17,16,15,14,13,12,11,10}));
}

void CutePeaks::test_revert_twice_is_identity()
{
    QScopedPointer<Trace> trace(TraceFactory::createTrace(example("A_reverse.ab1")));
    QVERIFY(trace);
    const Trace original = *trace;

    trace->revert();
    QVERIFY(trace->sequence().byteArray() != original.sequence().byteArray());
    trace->revert();

    compareTraces(*trace, original);
}

//-----------------------------------------------------------------
void CutePeaks::test_cut_paste_is_identity()
{
    QScopedPointer<Trace> trace(TraceFactory::createTrace(example("A_forward.ab1")));
    QVERIFY(trace);
    const Trace original = *trace;

    QScopedPointer<Trace> part(trace->cut(100, 20));
    QVERIFY(part);

    QCOMPARE(part->baseCount(), 20);
    QCOMPARE(part->sequence().byteArray(), original.sequence().byteArray().mid(100, 20));
    QCOMPARE(part->baseScores(), original.baseScores().mid(100, 20));
    QCOMPARE(part->baseLocations().size(), 20);

    QCOMPARE(trace->baseCount(), original.baseCount() - 20);
    QCOMPARE(trace->baseLocations().size(), trace->baseCount());
    QCOMPARE(trace->baseScores().size(), trace->baseCount());
    QCOMPARE(trace->length() + part->length(), original.length());
    QVERIFY(trace->isValid());

    trace->paste(part.data());

    compareTraces(*trace, original);
}

void CutePeaks::test_cut_out_of_range()
{
    QScopedPointer<Trace> trace(TraceFactory::createTrace(example("A_forward.ab1")));
    QVERIFY(trace);
    const int count = trace->baseCount();

    // nothing to cut
    QScopedPointer<Trace> nothing(trace->cut(10, 0));
    QVERIFY(nothing.isNull());
    QScopedPointer<Trace> outside(trace->cut(count + 10, 5));
    QVERIFY(outside.isNull());
    QCOMPARE(trace->baseCount(), count);

    // length is clamped to the end of the trace
    QScopedPointer<Trace> tail(trace->cut(count - 5, 100));
    QVERIFY(tail);
    QCOMPARE(tail->baseCount(), 5);
    QCOMPARE(trace->baseCount(), count - 5);
    QVERIFY(trace->isValid());
}

void CutePeaks::test_trim()
{
    QScopedPointer<Trace> trace(TraceFactory::createTrace(example("A_forward.ab1")));
    QVERIFY(trace);
    const QByteArray sequence = trace->sequence().byteArray();

    trace->trimLeft(10);
    QCOMPARE(trace->sequence().byteArray(), sequence.mid(10));
    QVERIFY(trace->isValid());

    trace->trimRight(10);
    QCOMPARE(trace->sequence().byteArray(), sequence.mid(10, sequence.size() - 20));
    QVERIFY(trace->isValid());
}

//-----------------------------------------------------------------
void CutePeaks::test_translate()
{
    Sequence dna("ATGGCCTAA");

    QCOMPARE(dna.translate(Sequence::Frame1).byteArray(), QByteArray("MA."));
    QCOMPARE(dna.translate(Sequence::Frame2).byteArray(), QByteArray("WP"));
    QCOMPARE(dna.translate(Sequence::Frame3).byteArray(), QByteArray("GL"));
    QCOMPARE(dna.translate().type(), Sequence::Protein);
}

void CutePeaks::test_fasta()
{
    QCOMPARE(Sequence("ACGT").toFasta("name"), QString(">name\nACGT"));

    // 70 bases per line
    QStringList lines = Sequence(QByteArray(150, 'A')).toFasta("long").split('\n');
    QCOMPARE(lines.size(), 4);
    QCOMPARE(lines[0], QString(">long"));
    QCOMPARE(lines[1].size(), 70);
    QCOMPARE(lines[2].size(), 70);
    QCOMPARE(lines[3].size(), 10);
}

QTEST_GUILESS_MAIN(CutePeaks)

#include "tst_cutepeaks.moc"
