#ifndef GAME_CREFLECTVISITOR_H
#define GAME_CREFLECTVISITOR_H

class cReflect;

// What cReflectionManager::visitObjects and cClassDescriptor's chain walk show every object to; the
// visitors (cEntityLevelStartVisitor, cEntityPostLoadVisitor) have visit as their first virtual.
class cReflectVisitor {
public:
    virtual void visit(cReflect*) = 0;
};

#endif
