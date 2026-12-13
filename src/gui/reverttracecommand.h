#ifndef REVERTTRACECOMMAND_H
#define REVERTTRACECOMMAND_H
#include <QUndoCommand>

class MainWindow;
/*!
 * \brief Reverse complement the trace.
 * It lives in the undo stack with the cut commands : undoing a cut made
 * before a revert needs the trace to be reverted back first.
 */
class RevertTraceCommand : public QUndoCommand
{
public:
    RevertTraceCommand(MainWindow * main);

    virtual void redo() override;
    virtual void undo() override;

private:
    MainWindow * mMain = nullptr;
};

#endif // REVERTTRACECOMMAND_H
