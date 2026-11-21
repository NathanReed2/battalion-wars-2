#ifndef GAME_CPOOLVISITOR_H
#define GAME_CPOOLVISITOR_H

// The visitor the pool lists' and the object lists' forEach / accept hand to every element (the elements call it back with
// themselves or one of their parts).
class cPoolVisitor {
public:
    virtual void visitItem(void* element) {}               // cPoolItem::acceptVisitor calls it with the element
    virtual void visit(void* part) {}                   // empty; sPageEntry::acceptVisitor calls it
    virtual void visitPoolList(void* element);
};

#endif
