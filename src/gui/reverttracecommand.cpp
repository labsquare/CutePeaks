#include "reverttracecommand.h"
#include "mainwindow.h"

RevertTraceCommand::RevertTraceCommand(MainWindow * main)
    :QUndoCommand(), mMain(main)
{
    setText(QStringLiteral("Revert sequence"));
}

void RevertTraceCommand::redo()
{
    mMain->view()->revert();
    mMain->panel()->setText(mMain->view()->trace()->sequence().toString());
}

void RevertTraceCommand::undo()
{
    // reverse complement twice gives the original trace
    redo();
}
