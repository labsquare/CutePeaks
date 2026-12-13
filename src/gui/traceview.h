#ifndef TESTVIEW_H
#define TESTVIEW_H
#include <QtWidgets>
#include <QScroller>
#include <QSvgGenerator>
#include <QPropertyAnimation>
#include "tracefactory.h"
#include "abifsequencetrace.h"
#include "tracecolor.h"
#include "cuttracecommand.h"


struct Selection
{
    int pos;
    int length;
};

class TraceView : public QAbstractScrollArea
{
    Q_OBJECT
public:
    TraceView(QWidget * parent = 0);
    ~TraceView();
    /*!
     * \brief setFilename
     * \param filename
     * Load a trace file
     * \return false if the file cannot be read. The current trace is kept
     */
    bool setFilename(const QString& filename);

    /*!
     * \brief setTrace
     * \param trace
     * Replace the current trace. The view takes ownership of the trace
     * \return false if the trace is null or invalid. It is deleted and the current trace is kept
     */
    bool setTrace(Trace * trace);

    /*!
     * \brief trace
     * \return the trace sequence object
     */
    const Trace * trace() const;

    /*!
     * \brief isValid
     * \return true is the sequence is valid and has been loaded
     */
    bool isValid() const;

    /*!
     * \brief toSvg
     * \param filename
     * save current view as svg
     * \return true if success
     */
    bool toSvg(const QString& filename) const;
    /*!
     * \brief toPng
     * \param filename
     * save current view as png
     * \return true if success
     */
    bool toPng(const QString& filename) const;

    bool toCsv(const QString& filename) const;

    bool toFasta(const QString& filename, Sequence::Type type = Sequence::Dna) const;

    /*!
     * \brief traceToView
     * \param x
     * Convert trace coordinate to view coordinate
     * \return
     */
    int traceToView(int x) const;
    int traceFromView(int x) const;
    int locationFromView(int x) const;

    void scrollTo(int pos, bool animate = true);

    int matchCount() const;

    const Selection& currentSelection() const;


    Sequence::ReadFame frameShift() const;
    void setFrameShift(Sequence::ReadFame frameShift);

    void showAminoAcid(bool show);

    void showQuality(bool show);

    float yFactor() const;

    float xFactor() const;

public Q_SLOTS:
    void setAmplitudeFactor(float factor);
    void setScaleFactor(float factor);
    void setSelection(int pos, int length = 1);
    void selectAll();
    void clearSelection();

    Trace * cutTrace(int pos, int length);
    void pasteTrace( Trace * trace);

    void revert();

    void copySequence() const;

    void search(const QString& expression);

    void selectNextSearch();
    void selectPreviousSearch();



protected :
    void paintEvent(QPaintEvent * event)  override;
    void scrollContentsBy(int dx, int dy) override;
    void resizeEvent(QResizeEvent * event)override;
    void mouseMoveEvent(QMouseEvent * event) override;
    void mousePressEvent(QMouseEvent * event) override;
    bool viewportEvent(QEvent * event) override;
    void wheelEvent(QWheelEvent * event) override;

    void dragEnterEvent(QDragEnterEvent * event) override;
    void dropEvent(QDropEvent * event) override;

    void keyPressEvent(QKeyEvent * event) override;

    void setupViewportDummy();



    /*!
     * \brief inView
     * \param pos
     * \param margin
     * \return true if the position is in the viewport according margin
     */
    bool inView(int pos, int margin = 0) const;

    void updateScrollbar();

    void drawAll(QPainter& painter) const;

    /*!
     * \brief drawConfident
     * \param painter
     * Draw confident score as a rect blue path
     */
    void drawConfident(QPainter& painter) const;
    /*!
     * \brief drawBases
     * \param painter
     * draw nucleotid text on the top of the trace
     */
    void drawBases(QPainter& painter) const;
    /*!
     * \brief drawAminoAcid
     * \param painter
     * draw amino acid text on the top of the trace
     */
    void drawAminoAcid(QPainter& painter) const;
    /*!
     * \brief drawTraces
     * \param painter
     * Draw all traces from AbstractSequenceTrace
     */
    void drawTraces(QPainter& painter) const;
    /*!
     * \brief drawSelection
     * \param painter
     * Draw selection
     */
    void drawSelection(QPainter& painter) const;

    void drawPositions(QPainter& painter) const;

    void drawEmpty(QPainter& painter) const;

    void drawAxis(QPainter& painter) const;





signals:
    void selectionChanged(int pos, int length);
    void changed();
    /*!
     * \brief fileDropped
     * A trace file has been dropped on the view. The view does not load it by itself
     */
    void fileDropped(const QString& filename);
    void matchCountChanged(int count);

private:
    QString mFilename;
    Trace * mTrace = nullptr;


    // data
    QHash< QString, QVector<QPointF>> mLineSeries;

    // scaling
    float mYFactor = 0.1;
    float mXFactor = 2;

    // scrolling
    int mXStart = 0;

    // qc bar
    float mQCHeightFactor = 1.4;
    int mQCWidth = 10;

    // base height
    int mHeaderHeight = 25;

    // trace colors
    QScroller * mScroller;

    Selection mCurrentSelection = { 0, 0};

    // show amino acid
    bool mShowAminoAcid = true;

    // show quality
    bool mShowQuality = true;

    QPropertyAnimation * mScrollAnimation;
    QPointF mMousePos;
    Sequence::ReadFame mReadFrame = Sequence::Frame1;

    QList<QRegularExpressionMatch> mMatchList;
    int mMatchIndex = 0;

};

#endif // TESTVIEW_H
