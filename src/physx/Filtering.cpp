// Filtering.cpp: the scene's pair filter (needContacts / needPairContacts) and the group mask operators.

#include "physx/NxQuatOps.h"
#include "physx/PhysicsCoreShared.h"
#include "physx/NxVecOps.h"
#include "physx/JointRows.h"
#include "physx/NxMatInline.h"
#include "physx/NxVecInline.h"

// The scene's groups-mask operations (AND, OR, XOR, NAND, NOR, NXOR, SWAP_AND ...), by the scene's filter operations
typedef NxGroupsMask (*sPxGroupsMaskOp)(const NxGroupsMask& a, const NxGroupsMask& b);
extern "C" void gAND__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
    const NxGroupsMask& b);
extern "C" void gOR__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
    const NxGroupsMask& b);
extern "C" void gXOR__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
    const NxGroupsMask& b);
extern "C" void gNAND__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
    const NxGroupsMask& b);
extern "C" void gNOR__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
    const NxGroupsMask& b);
extern "C" void gNXOR__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
    const NxGroupsMask& b);
extern "C" void gSWAP_AND__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
    const NxGroupsMask& b);
extern const sPxGroupsMaskOp gTable[8] = {
    (sPxGroupsMaskOp)gAND__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask,
    (sPxGroupsMaskOp)gOR__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask,
    (sPxGroupsMaskOp)gXOR__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask,
    (sPxGroupsMaskOp)gNAND__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask,
    (sPxGroupsMaskOp)gNOR__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask,
    (sPxGroupsMaskOp)gNXOR__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask,
    (sPxGroupsMaskOp)gSWAP_AND__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask,
    0,
};
extern "C" sPxPairManagerEntry* findPair__11PairManagerCFUsUs(PairManager* self, u32 id0, u32 id1); // Observable.cpp

// The groups masks' filter equation (the scene's three mask operations) is non-zero
static inline bool groupsFilterNonZero(Scene* scene, Shape* a, Shape* b)
{
    const NxGroupsMask& maskA = gTable[scene->mFilterOp0](a->mGroupsMask, scene->mFilterConstant0);
    const NxGroupsMask& maskB = gTable[scene->mFilterOp1](b->mGroupsMask, scene->mFilterConstant1);
    const NxGroupsMask& result = gTable[scene->mFilterOp2](maskA, maskB);
    return result.bits0 || result.bits1 || result.bits2 || result.bits3;
}
class Body; // the body, in these members' signatures only

// whether the scene lets two shapes collide: neither disabled (flag 0x10), their groups' pair bit, the groups
// masks' filter equation against the scene's filter bool, a dynamic actor or a reporting shape on either side, and the
// shape pair's own flags (bit 0: ignore)
extern "C" bool needContacts__5SceneCFRC5ShapeRC5Shape(Scene* scene, Shape* a, Shape* b)
{
    if ((a->mShapeFlags & 0x10) || (b->mShapeFlags & 0x10)) {
        return false;
    }
    u32 groupA = a->mGroup;
    u32 groupB = b->mGroup;
    int collide;
    if (groupA == 0xFFFF || groupB == 0xFFFF) {
        collide = 1;
    } else {
        collide = (1 << groupB) & scene->mGroupCollisionFlags[groupA];
    }
    if (!collide) {
        return false;
    }
    bool nonZero = groupsFilterNonZero(scene, a, b);
    if (nonZero != scene->mFilterBool) {
        return false;
    }
    Body* actorA = a->mBody;
    Body* actorB = b->mBody;
    bool dynamicA = false;
    if (actorA && !(actorA->getPublicFlags() & 0x80)) {
        dynamicA = true;
    }
    bool dynamicB = false;
    if (actorB && !(actorB->getPublicFlags() & 0x80)) {
        dynamicB = true;
    }
    if (!dynamicA && !dynamicB && !(a->mShapeFlags & 7) && !(b->mShapeFlags & 7)) {
        return false;
    }
    sPxPairManagerEntry* entry = findPair__11PairManagerCFUsUs(&scene->mPairManager, (u16)a->mId, (u16)b->mId);
    if (entry) {
        return (entry->mValue & 1) == 0;
    }
    return true;
}

// whether the scene lets two shapes collide (the pair filter of the near phase): not when a joint attaches
// their actors and the SDK's parameter 0x35 is set; unless either shape is of type 9, a dynamic actor or a reporting
// shape on either side; their groups' pair bit; for two grouped shapes the groups masks' filter equation; neither shape
// with the disable flag; the shape pair's own flags (bit 0: ignore)
extern "C" bool needPairContacts__5SceneFP5ShapeP5ShapeUi(Scene* scene, Shape* a, Shape* b)
{
    Body* actorA = a->mBody;
    Body* actorB = b->mBody;
    if (actorA && actorB && ((NvPhysicsSDK*)gPhysicsSDK)->getParameter(NX_PARAM_35) != 0.0f &&
        actorA->isAttachedByJoint(*actorB)) {
        return false;
    }
    if (a->mType != 9 && b->mType != 9) {
        bool dynamicA = false;
        if (actorA && !(actorA->getPublicFlags() & 0x80)) {
            dynamicA = true;
        }
        bool dynamicB = false;
        if (actorB && !(actorB->getPublicFlags() & 0x80)) {
            dynamicB = true;
        }
        if (!dynamicA && !dynamicB && !(a->mShapeFlags & 7) && !(b->mShapeFlags & 7)) {
            return false;
        }
    }
    u32 groupA = a->mGroup;
    u32 groupB = b->mGroup;
    int collide;
    if (groupA == 0xFFFF || groupB == 0xFFFF) {
        collide = 1;
    } else {
        collide = (1 << groupB) & scene->mGroupCollisionFlags[groupA];
    }
    if (!collide) {
        return false;
    }
    if (groupA != 0xFFFF && groupB != 0xFFFF) {
        bool nonZero = groupsFilterNonZero(scene, a, b);
        if (nonZero != scene->mFilterBool) {
            return false;
        }
    }
    if ((a->mActorPublicFlags & 1) || (b->mActorPublicFlags & 1)) {
        return false;
    }
    sPxPairManagerEntry* entry = findPair__11PairManagerCFUsUs(&scene->mPairManager, (u16)a->mId, (u16)b->mId);
    if (entry && (entry->mValue & 1)) {
        return false;
    }
    return true;
}

// the SDK's group mask operators (NxGroupsMask)
extern "C" void gAND__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
                                                                     const NxGroupsMask& b)
{
    c.bits0 = a.bits0 & b.bits0;
    c.bits1 = a.bits1 & b.bits1;
    c.bits2 = a.bits2 & b.bits2;
    c.bits3 = a.bits3 & b.bits3;
}

extern "C" void gOR__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
                                                                    const NxGroupsMask& b)
{
    c.bits0 = a.bits0 | b.bits0;
    c.bits1 = a.bits1 | b.bits1;
    c.bits2 = a.bits2 | b.bits2;
    c.bits3 = a.bits3 | b.bits3;
}

extern "C" void gXOR__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
                                                                     const NxGroupsMask& b)
{
    c.bits0 = a.bits0 ^ b.bits0;
    c.bits1 = a.bits1 ^ b.bits1;
    c.bits2 = a.bits2 ^ b.bits2;
    c.bits3 = a.bits3 ^ b.bits3;
}

extern "C" void gNAND__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
                                                                      const NxGroupsMask& b)
{
    c.bits0 = ~(a.bits0 & b.bits0);
    c.bits1 = ~(a.bits1 & b.bits1);
    c.bits2 = ~(a.bits2 & b.bits2);
    c.bits3 = ~(a.bits3 & b.bits3);
}

extern "C" void gNOR__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
                                                                     const NxGroupsMask& b)
{
    c.bits0 = ~(a.bits0 | b.bits0);
    c.bits1 = ~(a.bits1 | b.bits1);
    c.bits2 = ~(a.bits2 | b.bits2);
    c.bits3 = ~(a.bits3 | b.bits3);
}

extern "C" void gNXOR__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
                                                                      const NxGroupsMask& b)
{
    c.bits0 = ~(a.bits0 ^ b.bits0);
    c.bits1 = ~(a.bits1 ^ b.bits1);
    c.bits2 = ~(a.bits2 ^ b.bits2);
    c.bits3 = ~(a.bits3 ^ b.bits3);
}

extern "C" void gSWAP_AND__FR12NxGroupsMaskRC12NxGroupsMaskRC12NxGroupsMask(NxGroupsMask& c, const NxGroupsMask& a,
                                                                          const NxGroupsMask& b)
{
    c.bits0 = a.bits0 & b.bits2;
    c.bits1 = a.bits1 & b.bits3;
    c.bits2 = a.bits2 & b.bits0;
    c.bits3 = a.bits3 & b.bits1;
}
