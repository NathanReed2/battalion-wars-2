// The contact tests (segment against a contact tree, shape against shape, and their parts).
#ifndef GAME_COLLISION_TESTS_H
#define GAME_COLLISION_TESTS_H

#include "game/sVector4.h"
#include "game/sBounds.h"
#include "game/sSegment.h"
#include "game/sSphere.h"
#include "game/sCapsule.h"

struct sMatrix;
struct sContact;
struct sContactNode;
struct sContactInfo;
struct sCollisionShape;
struct sSegmentQuery;

extern sVector4 gContactHitPoint;       // the world point the last test hit
extern sContactNode* gContactHitNode;  // the node it belongs to
extern f32 gSegmentTolerance;            // the segment tests' tolerance
extern u8 gContactShapeHasTree;

bool collisionSegmentHighestHit(const sSegment*, sContact*, sContactNode*, f32);  // segment, contact, node, maxHeight
bool collisionSegmentFirstHit(const sSegment*, sContact*, sContactNode*);  // segment, contact, node
bool collisionSegmentVsShape(const sSegment*, sCollisionShape*, sContact*, f32);  // segment, shape, contact, maxHeight
bool isContactBodyKind(u8);  // kind
void collisionBoxSphere(const sBounds*, const sMatrix*, sSphere*);  // box, matrix, sphere
void collisionBoxCapsule(const sBounds*, sCapsule*);  // box, capsule
void collisionBoxPlacedCapsule(const sBounds*, const sMatrix*, sCapsule*);  // box, matrix, capsule
bool collisionShapeVsShape(sCollisionShape*, sContact*, sCollisionShape*, int);  // shape, contact, other, isCluster
bool collisionBoxVsRecords(u8, const sBounds*, const sMatrix*, sContact*, sContactNode*, sContactInfo*);  // kindA, boxA, matrixA, contact, other, info
bool collisionBoxVsNodes(u8, const sBounds*, const sMatrix*, sContact*, sContactNode*);  // kindA, boxA, matrixA, contact, node
bool collisionBodyVsBody(u8, const sBounds*, const sMatrix*, sContact*, u8, const sBounds*, const sMatrix*);  // kindA, boxA, matrixA, contact, kindB, boxB, matrixB
bool collisionBoxVsShape(const sBounds*, const sMatrix*, sCollisionShape*, sContact*);  // box, matrix, shape, contact
void collisionSegmentWalkCallback(sContactNode*, sContactNode*, sSegmentQuery*);  // node, parent, query
extern "C" void sphereConstruct(sSphere*);  // the sphere's empty constructor

#endif
