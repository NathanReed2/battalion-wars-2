// OPCODE's AABB tree as the static pruner builds and walks it.
#ifndef PHYSX_OPCODEAABBTREE_H
#define PHYSX_OPCODEAABBTREE_H

#include "physx/IceCore.h"
#include "physx/IceMaths.h"

namespace Opcode {

class AABBTreeBuilder;

// The leaves a plane walk reaches: nbPrims indices, partial when the leaf's box crosses a plane of the mask.
typedef void (*AABBTreeCullCallback)(udword nbPrims, const udword* primitives, BOOL partial, void* userData);

// Its box, the children (the first at mPos & ~1, the second right after it; bit 0 set
// when they are not this node's to delete), its primitives.
class AABBTreeNode : public IceCore::Allocateable {
public:
    AABBTreeNode();
    ~AABBTreeNode();
    // Moves the primitives above the builder's splitting value to the front; returns their number.
    udword Split(udword axis, AABBTreeBuilder* builder);
    // Splits by the builder's rules into a pair of children (new, or from the builder's pool).
    bool Subdivide(AABBTreeBuilder* builder);
    void _BuildHierarchy(AABBTreeBuilder* builder);

    const AABBTreeNode* GetPos() const { return (const AABBTreeNode*)(mPos & ~1); }
    const AABBTreeNode* GetNeg() const
    {
        const AABBTreeNode* pos = GetPos();
        return pos ? pos + 1 : 0;
    }
    // Walks the nodes against the planes of clipMask.
    void TestAgainstPlanes(const IceMaths::Plane* planes, udword clipMask, AABBTreeCullCallback callback,
                           void* userData) const;

  IceMaths::AABB mBV;
  udword mPos;
  udword* mNodePrimitives;
  udword mNbPrimitives;
};

// Its root node first.
class AABBTree : public AABBTreeNode {
public:
    AABBTree();
    ~AABBTree();
    void Release();
    bool Build(AABBTreeBuilder* builder);
    bool Refit(AABBTreeBuilder* builder); // the boxes again from the builder's

  udword* mIndices;
  AABBTreeNode* mPool; // complete trees: all the nodes
  udword mTotalNbNodes;
};

} // namespace Opcode

#endif
