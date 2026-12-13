#include "nucleotidalphabet.h"

NucleotidAlphabet *NucleotidAlphabet::mInstance = nullptr;

NucleotidAlphabet::NucleotidAlphabet()
{
    initNames();
    initComplements();
}

QString NucleotidAlphabet::name(unsigned char iupac)
{
    if ( i()->mNames.contains(iupac))
        return i()->mNames.value(iupac,QString());

    return QString();
}

unsigned char NucleotidAlphabet::complement(unsigned char iupac)
{
    // mTables has one entry for each possible byte
    return i()->mTables.at(iupac);
}

QChar NucleotidAlphabet::complement(const QChar &iupac)
{
    return QChar(complement(iupac.toLatin1()));
}

bool NucleotidAlphabet::isGorC(char nuc)
{
    return nuc == 'G' || nuc == 'C' || nuc == 'c' || nuc == 'g';
}

bool NucleotidAlphabet::isGorC(QChar nuc)
{
    return NucleotidAlphabet::isGorC(nuc.toLatin1());
}

NucleotidAlphabet *NucleotidAlphabet::i()
{
    // use QMutex to protected thread
    if (!NucleotidAlphabet::mInstance){
        NucleotidAlphabet::mInstance = new NucleotidAlphabet;
    }

    return NucleotidAlphabet::mInstance;

}
void NucleotidAlphabet::initNames()
{
    mNames = {
        {'-',"gap"},
        {'.',"gap"},
        {'A',"Adenine"},
        {'B',"C or G or T"},
        {'C',"Cytosine"},
        {'D',"A or G or T"},
        {'G',"Guanine"},
        {'H',"A or C or T"},
        {'K',"G or T"},
        {'M',"A or C"},
        {'N',"any base"},
        {'R',"A or G"},
        {'S',"G or C"},
        {'T',"Thymine"},
        {'U',"Uracil"},
        {'V',"A or C or G"},
        {'W',"A or T"},
        {'Y',"C or T"}
    };
}

void NucleotidAlphabet::initComplements()
{
    // One entry per byte : bases are read from binary files, any value can show up
    mTables = QVector<unsigned char> (256);
    mTables.fill('?');

    // IUPAC code and its complement
    const char * pairs[] = {
        "--",   // gap
        "..",   // gap
        "AT",   // Adenine
        "TA",   // Thymine
        "UA",   // Uracil
        "CG",   // Cytosine
        "GC",   // Guanine
        "RY",   // A or G      <-> C or T
        "YR",   // C or T      <-> A or G
        "KM",   // G or T      <-> A or C
        "MK",   // A or C      <-> G or T
        "BV",   // C or G or T <-> A or C or G
        "VB",   // A or C or G <-> C or G or T
        "DH",   // A or G or T <-> A or C or T
        "HD",   // A or C or T <-> A or G or T
        "SS",   // G or C
        "WW",   // A or T
        "NN"    // any base
    };

    for (const char * pair : pairs)
    {
        const unsigned char base       = pair[0];
        const unsigned char complement = pair[1];

        mTables[base] = complement;
        // lower case
        if (base >= 'A' && base <= 'Z')
            mTables[base + ('a' - 'A')] = complement + ('a' - 'A');
    }
}
