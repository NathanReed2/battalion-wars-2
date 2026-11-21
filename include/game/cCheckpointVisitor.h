// The checkpoint visitors of cWorldObject's checkpointSave / checkpointRestore: each listed object answers
// saveCheckpoint or restoreCheckpoint and the answers are and-ed.
#ifndef GAME_CCHECKPOINTVISITOR_H
#define GAME_CCHECKPOINTVISITOR_H

#include "game/gtypes.h"
#include "game/cPoolVisitor.h"

class cCheckpointVisitor : public cPoolVisitor {
public:
    cCheckpointVisitor(s8 checkpoint) : mCheckpoint(checkpoint), mResult(true) {}

  s8 mCheckpoint;
  bool mResult;
};

// the save visitor (saveCheckpoint)
class cCheckpointSaveVisitor : public cCheckpointVisitor {
public:
    cCheckpointSaveVisitor(s8 checkpoint) : cCheckpointVisitor(checkpoint) {}
    virtual void visit(void* part);
};

// the restore visitor (restoreCheckpoint)
class cCheckpointRestoreVisitor : public cCheckpointVisitor {
public:
    cCheckpointRestoreVisitor(s8 checkpoint) : cCheckpointVisitor(checkpoint) {}
    virtual void visit(void* part);
};

#endif
