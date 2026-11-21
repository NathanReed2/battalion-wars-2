// cRegroupOrder: the regroup order that moves a unit behind an object, away from a threat.
#include "game/cLevelSettings.h"
#include "game/cAnimatedModel.h"
#include "game/cNodeHierarchy.h"
#include "game/net/cRegroupOrder.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"

extern "C" {
void* unitGetMovement(cOrderUnit* unit);                     // (the movement command)
void unitStopMovement(void* block, int value);
int unitHeadForPosition(void* block, const sVector4* position, f32 reach, f32 other, int c);   // 1 or 2 when there
}

cRegroupOrder::cRegroupOrder(cOrderUnit* owner, cOrderUnit* object, cOrderUnit* threat) : cOrder(owner, 0, 0) {
    mpObject = object;
    mpThreat = threat;
    mfPhaseEnd = 30.0f + orderGetTime(this);
}

// heads for the point beyond the object on the line from the threat, 5 units plus both models' sizes off it
bool cRegroupOrder::update(f32) {
    bool timeUp = mfPhaseEnd <= orderGetTime(this);
    if (timeUp) {
        unitStopMovement(unitGetMovement(mpOwner), 0);
        return true;
    }
    sVector4 target = mpObject->mPosition;
    sVector4 away = psSub3(mpObject->mPosition, mpThreat->mPosition);
    cNodeHierarchy* objectModel = mpObject->getModel()->mpResource;
    cNodeHierarchy* ownerModel = mpOwner->getModel()->mpResource;
    f32 sizes = ownerModel->mSize + objectModel->mSize;
    f32 length = psSqrtNewton(psLengthSq3(&away));
    if (length > 0.000001f) {
        f32 inverse = 1.0f / length;
        away.x = away.x * inverse;
        away.y = away.y * inverse;
        away.z = away.z * inverse;
    } else {
        away.z = 0.0f;
        away.y = 0.0f;
        away.x = 0.0f;
    }
    sVector4 offset = psScale4(away, 5.0f + sizes);
    psAddVec3ToPairs(&target, &offset);
    int result = unitHeadForPosition(unitGetMovement(mpOwner), &target, 5.0f, -1.0f, 0);
    if (result == 1 || result == 2) {
        unitStopMovement(unitGetMovement(mpOwner), 0);
        return true;
    }
    return false;
}

sActionData* cRegroupOrder::getActionData() const {
    return gLevelSettings->getActionData(3, 1);
}

int cRegroupOrder::sendOrderTo(cWorldObject*) const {
    return 1;
}

cRegroupOrder::~cRegroupOrder() {}

int cRegroupOrder::getOrderType() const {
    return 3;
}

int cRegroupOrder::getLinkGroup() {
    return 0;
}
