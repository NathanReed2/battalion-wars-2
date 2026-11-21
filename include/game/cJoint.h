// A joint of the model tree: an sContactNode allocated from a freelist.
#ifndef GAME_CJOINT_H
#define GAME_CJOINT_H

#include "game/cSurfaceVehiclePhysics.h"

class cAnimatedModel;
struct sContactInfo;
struct sContactNode;
struct sJointQuery;

class cJoint : public sContactNode {
public:
    cJoint(sContactInfo* def);
    cJoint(cJoint& other);
    virtual ~cJoint();
    virtual void placeAgainstParent(const void* parent);
    static void* operator new(unsigned long);
    static void operator delete(void*);

    cJoint* next() const { return static_cast<cJoint*>(mpFirst); }
    cJoint* child() const { return static_cast<cJoint*>(mpSecond); }

  u32 mUserWord;
};

// skip = matches in the child subtrees to pass first
extern "C" cJoint* jointFindByKind(cJoint* joint, u32 kind, u8 skip);
extern "C" cJoint* jointFindChildByKind(cJoint* parent, u32 kind);

extern "C" {
cJoint* jointTreeCreateFromDefinition(sContactInfo* def, int follow);
sContactNode* contactNodeFindFirstJoint(sContactNode* root, u16* kind);
void jointSubmit(cJoint* joint, const sJointQuery* query, u32 mode, const cAnimatedModel* model);
void jointTreePlace(cJoint* joint, const void* parent);
void jointTreePlaceLimited(cJoint* joint, const void* parent, u32 limit, u32* counter);
void jointTreePlaceScaled(cJoint* joint, const void* parent, f32 scale);
void jointTreeSubmit(cJoint* joint, const sJointQuery* query, u32 mode, const cAnimatedModel* model);
void jointTreeUnlinkAndDelete(cJoint* joint, cJoint* parent);
void jointUpdateWorldSphere(cJoint* joint);
void jointTreeSetVisible(cJoint* head, int show, int recurse);  // cJoint: shows (or hides) the joint, with recurse its subtree
sContactInfo* jointReplaceByDefinition(cJoint* joint, cJoint* parent, sContactInfo* def);
void jointPlaceAgainstParent(cJoint* joint, const void* parent);
cJoint* jointTreeFindByKind(cJoint* joint, u32 kind, u32 count, u8* counter);
int jointCreateFreelist(u32 count);
void jointDestroyFreelist();
}

#endif
