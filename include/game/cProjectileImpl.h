// Small functions of other classes included by cProjectile.cpp.
#ifndef GAME_CPROJECTILEIMPL_H
#define GAME_CPROJECTILEIMPL_H

extern "C" const cClassDescriptor* unitGetClassDescriptor() {
    return &cUnit::sClass;
}

extern "C" bool unitIsRemote(cUnit* unit) {
    return unit->mRemote;
}

extern "C" int unitIsInvisible(cUnit* unit) {
    return unit->mbInvisible;
}

extern "C" cTimedUnitList* unitGetTimedEntryTable(cUnit* unit) {
    return &unit->mAttackers;
}

sProjectileScanResult::sProjectileScanResult() {
    mpHitObject = 0;
    mpOwner = 0;
    mpShot = 0;
    mHitPart = 0;
    mDistance = 1000000.0f;
    mpSegment = 0;
    mpContact = 0;
    mPosition = gOrigin;
    mbScanning = 0;
}

// bit 1 of the model's visible flags (set while the shot is under water)
extern "C" void modelSetUnderwaterVisibleFlag(cAnimatedModel* model, u8 on) {
    if (on) {
        model->mVisibleFlags |= 2;
    } else {
        model->mVisibleFlags &= ~2;
    }
}

inline cGroundProbe::cGroundProbe(const cGroundProbe& other)
    : mStart(other.mStart), mAim(other.mAim), mHit(other.mHit), mEnd(other.mEnd), mObjectId(other.mObjectId),
      mScale(other.mScale), mFlag(other.mFlag), mpOwner(other.mpOwner), mSurface(other.mSurface) {
}

extern "C" int gameIsNetworkGame(cGame* game) {
    return game->mIsNetworkGame;
}

extern "C" cHUD* playerGetHUD(cPlayerController* controller) {
    return controller->mpHUD;
}

// Dispatches the two projectile messages.
#pragma dont_inline on
extern "C" void projectileDispatchIncomingAndDodge(cProjectileDodgeMessage* dodge, cIncomingProjectileMessage* incoming, void* queue) {
    incoming->cIncomingProjectileMessage::dispatch(queue);
    dodge->cProjectileDodgeMessage::dispatch(queue);
}
#pragma dont_inline reset

sProjectileBase::~sProjectileBase() {
}

#endif
