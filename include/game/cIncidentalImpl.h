// cIncidental's out-of-line members. Included by cIncidental.cpp at its end.
#ifndef GAME_CINCIDENTALIMPL_H
#define GAME_CINCIDENTALIMPL_H

const cIncidentalBase* cIncidental::getBase() {
    return mpDef;
}

bool cIncidental::isFlagsB8Bit2() {
    return (mFlagsB8 >> 2) & 1;
}

u8 cIncidental::getFlagsB8() {
    return mFlagsB8;
}

void cIncidental::addFlagsB8(int flags) {
    mFlagsB8 |= flags;
}

u8 cIncidental::getLifeState() {
    return mState;
}

// the velocity interface (null stays null)
void* cIncidental::getVelocityInterface() {
    return static_cast<cVelocityInterface*>(this);
}

extern "C" f32 physicsGetGravityStep() {
    return gGravityStep;
}

#endif
