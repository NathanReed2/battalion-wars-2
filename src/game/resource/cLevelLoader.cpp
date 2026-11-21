// The soldier animation controller's state entries (cTroopAnimationStateMachine), then the level description's accessors and the
// grow pool lists of its resource lists.
#include "game/version.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/kuju_ps.h"
#include "game/cXmlReader.h"
#include "game/cResourceRef.h"
#include "game/cLevelDescription.h"
#include "game/cLevelLoader.h"
#include "game/cNamedEntry.h"
#include "game/cPoolElement.h"
#include "game/cMemTag.h"
#include "game/cResourceManager.h"
#include "game/net/cMissionData.h"
#include "game/net/game_calls.h"
#include "game/cCompoundFileLoader.h"
#include "game/cTroopAnimationSet.h"
#include "game/cFilePath.h"
#include "game/cPoolSort.h"
#include "game/fxstring_calls.h"
#include "game/cFxString8Buf.h"
#include "game/cGameFile.h"

// The clip a variant of the first 25 animations is played as when the set has it.
struct sAnimVariant {
    int mAnim;
    int mVariant;
};
extern const sAnimVariant sAnimVariantTable[25];
extern sVector4 kPoseOriginPosition;
extern u32 gMoveSpeedMaxHalvings;                                     // how often a stopped speed halves (animSetMoveSpeed, cTroopAnimationStateMachine)

// the parameters are the troop's cTroopAnimationSet
static inline cTroopAnimationSet* animationSetOf(sAnimParams* params) {
    return reinterpret_cast<cTroopAnimationSet*>(params);
}

void cTroopAnimationStateMachine::enterState1D() {
    f32 limit = mpParams->mTurnLimit;
    if (mTurnInput >= limit) {
        animEnterClipStateBlended(this, 0x1D, 0x36, 0, 0, 0.3f, 0.3f);
    } else if (mTurnInput <= -limit) {
        animEnterClipStateBlended(this, 0x1D, 0x35, 0, 0, 0.3f, 0.3f);
    }
}

f32 sAnimParams::getTurnLimit() {
    return mTurnLimit;
}

void cTroopAnimationStateMachine::enterState20() {
    mSmoothedTwist = 0.0f;
    mChannel1.mWeight = 0.0f;
    animEnterClipStateBlended(this, 0x20, 0x99, 0, 0, 0.2f, 0.2f);
}

void cTroopAnimationStateMachine::enterState1F() {
    mChannel1.mWeight = 0.0f;
    animEnterClipStateBlended(this, 0x1F, 0x98, 0, 0, 0.2f, 0.2f);
}

int cTroopAnimationStateMachine::resolveAnim(int anim) {
    if (mbUseAnimVariants) {
        if (anim >= 0 && anim <= 0x18) {
            int variant = sAnimVariantTable[anim].mVariant;
            if (mpAnimSet->mpSlots[variant].mpClip) {
                return variant;
            }
        }
        if (anim >= 0x92 && anim <= 0x95) {
            int alt = anim + 0xB;
            if (hasBlendClips(alt)) {
                return alt;
            }
        }
    }
    return anim;
}

void cTroopAnimationStateMachine::setNextAnim1(int anim) {
    mChannel1.mNextAnim = resolveAnim(anim);
}

void cTroopAnimationStateMachine::setNextAnim0(int anim) {
    mChannel0.mNextAnim = resolveAnim(anim);
}

void cTroopAnimationStateMachine::setNextAnim2(int anim) {
    mChannel2.mNextAnim = resolveAnim(anim);
}

// enters state with clip anim on the second channel (at once when it has none: animSetState), its weight ramped
// to 1 over ramp seconds and, with fadeThird, the third channel's to 0
void animEnterClipStateBlended(cTroopAnimationStateMachine* c, int state, int anim, int flags, int fadeThird, f32 ramp, f32 blend) {
    if (c->mChannel1.mAnim == 0xA2) {
        animSetState(c, state, 1.0f);
    } else {
        c->mChannel0.clearNext();
        if (c->mChannel1.mAnim == anim) {
            c->mState = state;
        } else {
            c->setNextAnim1(anim);
            sAnimHandle* handle = c->mpHandles[c->mChannel1.mAnim];
            c->mChannel1.mNextEntryIndex = 0;
            animClipPlayInit(handle->mpEntries, flags, c->mChannel1.mNextAnim, blend, 0.0f, 1.0f);
            c->mPendingState = state;
        }
        animChannelRampWeight(&c->mChannel1, 1.0f, ramp);
        if (fadeThird) {
            animChannelRampWeight(&c->mChannel2, 0.0f, ramp);
        }
    }
}

// state 0x10 (clip 0x10, 0x11 with mbDiveRight)
void animEnterCombatDive(cTroopAnimationStateMachine* c) {
    if (c->mState == 0x10 || c->mState == 0x11 || c->mState == 0x12) {
        return;
    }
    f32 blend = c->mpParams->mCombatDiveBlendTime;
    f32 scale = c->mpParams->mRollWalkTime;
    c->mbResumeCrouch = (c->mState == 0x1C);
    if (c->mbDiveRight) {
        animEnterClipStateBlended(c, 0x10, 0x11, 0, 0, blend, blend);
        c->mTimerStart = scale * c->getAnimLength(0x11);
    } else {
        animEnterClipStateBlended(c, 0x10, 0x10, 0, 0, blend, blend);
        c->mTimerStart = scale * c->getAnimLength(0x10);
    }
}

void cTroopAnimationStateMachine::enterState52() {
    if (mState == 1 || mState == 0xA || mState == 0xB || mState == 0xE) {
        f32 blend = mpParams->mCombatDiveBlendTime;
        animEnterClipStateBlended(this, 0x52, 0x91, 0, 0, blend, blend);
        mTimerStart = getAnimLength(0x91);
    }
}

void cTroopAnimationStateMachine::enterState11() {
    if (mState == 0x10 || mState == 0x11 || mState == 0x12) {
        return;
    }
    f32 blend = mpParams->mForwardRollBlendTime;
    f32 scale = mpParams->mRollWalkTime;
    mbResumeCrouch = (mState == 0x1C);
    animEnterClipStateBlended(this, 0x11, 0xE, 0, 0, blend, blend);
    mTimerStart = scale * getAnimLength(0xE);
}

void cTroopAnimationStateMachine::enterState0E() {
    if (0.0f == mMoveSpeed) {
        animEnterClipStateBlended(this, 0xE, 0x30, 0x200, 0, 0.3f, 0.6f);
    } else if (mMoveDirZ > 0.0f) {
        animEnterClipStateBlended(this, 0xE, 0x2D, 0x200, 0, 0.3f, 0.6f);
    } else {
        animEnterClipStateBlended(this, 0xE, 0x2E, 0x200, 0, 0.3f, 0.6f);
    }
}

// state 1, walking: the direction of motion from mMoveDirX / mMoveDirZ; standing (no speed) turns (state 0xC) or idles
void animEnterWalk(cTroopAnimationStateMachine* c) {
    if (0.0f == c->mMoveSpeed) {
        f32 limit = c->mpParams->mTurnLimit;
        if (c->mTurnInput <= -limit || c->mTurnInput >= limit) {
            animEnterState(c, 0xC, 1.0f);
        } else {
            animEnterState(c, c->mIdleAnim, 1.0f);
        }
        return;
    }
    c->mChannel0.clearNext();
    int direction = c->getDirectionOfMotion();
    animChannelRampWeight(&c->mChannel1, 1.0f, 0.3f);
    if (c->mMoveDirX >= 0.5f) {
        direction = 1;
    } else if (c->mMoveDirX <= -0.5f) {
        direction = 3;
    } else if (c->mMoveDirZ >= 0.5f) {
        direction = 0;
    } else if (c->mMoveDirZ <= -0.5f) {
        direction = 2;
    }
    c->setDirection(direction);
    c->updateWalkBlend();
    c->mPendingState = 1;
    if (c->mbTwistRequested) {
        animChannelRampWeight(&c->mChannel2, 0.99f, 0.3f);
    }
}

// state 3, clip 0x96 when moving straight forward fast enough, else state 1's entry
void animEnterCharge(cTroopAnimationStateMachine* c) {
    if (c->getDirectionOfMotion() != 0 || c->mMoveSpeed < c->mChargeSpeed) {
        animEnterWalk(c);
        return;
    }
    c->mChannel0.clearNext();
    animChannelRampWeight(&c->mChannel1, 1.0f, 0.3f);
    if (c->mChannel1.mAnim == 0xA2) {
        c->startOnChannel(&c->mChannel1, 0x96, &c->mChannel1.mWeight, 0.0f);
    } else {
        c->setNextAnim1(0x96);
        sAnimHandle* handle = c->mpHandles[c->mChannel1.mAnim];
        if (!c->findEntry(handle, c->mChannel1.mNextAnim, &c->mChannel1.mNextEntryIndex)) {
            c->mChannel1.mNextEntryIndex = 0;
            int flags = 0;
            int anim = c->mChannel1.mAnim;
            if (anim <= 0xB || (anim >= 0x92 && anim <= 0x95)) {
                flags |= 0x200;
            }
            f32 blend = (anim == 0x27) ? 0.01f : 0.3f;
            animClipPlayInit(handle->mpEntries, flags, c->mChannel1.mNextAnim, blend, 0.0f, 1.0f);
        }
    }
    c->mDirection = 0;
    c->mChannel1.mWeight = 0.0f;
    c->mPendingState = 3;
    if (c->mbTwistRequested) {
        animChannelRampWeight(&c->mChannel2, 0.99f, 0.3f);
    }
}

// state 2 (clip 2), from standing only; turns (state 0xC) past the turn limit
void animEnterStandingClip(cTroopAnimationStateMachine* c) {
    if (0.0f != c->mMoveSpeed) {
        animEnterState(c, 1, 1.0f);
        return;
    }
    f32 limit = c->mpParams->mTurnLimit;
    if (c->mTurnInput <= -limit || c->mTurnInput >= limit) {
        animEnterState(c, 0xC, 1.0f);
        return;
    }
    sAnimHandle* handle;
    int anim = c->resolveAnim(2);
    if (c->mChannel1.mAnim == anim) {
        return;
    }
    c->setNextAnim1(anim);
    handle = c->mpHandles[c->mChannel1.mAnim];
    if (!c->findEntry(handle, anim, &c->mChannel1.mNextEntryIndex)) {
        c->mChannel1.mNextEntryIndex = 0;
        animClipPlayInit(handle->mpEntries, 0, anim, 0.3f, 0.0f, 1.0f);
    }
    c->mChannel1.mQueuedAnim = 0xA2;
    c->mPendingState = 2;
    c->mTimerStart = c->getAnimLength(anim) - 0.4f;
}

// The idle states: queue clip anim on the first channel (its entry started when the set has none)
static inline void queueClip0(cTroopAnimationStateMachine* c, int anim) {
    if (c->mChannel0.mAnim != anim) {
        c->setNextAnim0(anim);
        sAnimHandle* handle = c->mpHandles[c->mChannel0.mAnim];
        if (!c->findEntry(handle, anim, &c->mChannel0.mNextEntryIndex)) {
            c->mChannel0.mNextEntryIndex = 0;
            animClipPlayInit(handle->mpEntries, 0, anim, 0.5f, 0.0f, 1.0f);
        }
        c->mChannel0.mQueuedAnim = 0xA2;
    }
}

// The turn-in-place states: queue clip `anim` on the first channel, start its entry when the set has one, wait for the timer.
static inline void finishTurnClip(cTroopAnimationStateMachine* c, int anim, int tag) {
    queueClip0(c, anim);
    if (c->mState == 0xE) {
        c->setDirection(0);
    }
    c->mPendingState = tag;
    c->startTimerFromParams();
    animChannelRampWeight(&c->mChannel1, 0.0f, 0.3f);
    if (c->mbTwistRequested) {
        animChannelRampWeight(&c->mChannel2, 0.99f, 0.3f);
    }
}

static inline void startTurnClip(cTroopAnimationStateMachine* c, int anim, int tag) {
    c->mChannel1.clearNext();
    finishTurnClip(c, anim, tag);
}

// whether the idle states play the armed idle clip (0x1B)
static inline bool armedIdle(cTroopAnimationStateMachine* c) {
    return c->mbTwistRequested && c->mpParams->mFullForwardFireAnimation;
}

// state 0xA, idle (clip 0x12, the armed 0x1B)
void animEnterIdle(cTroopAnimationStateMachine* c) {
    c->mChannel1.clearNext();
    finishTurnClip(c, armedIdle(c) ? 0x1B : 0x12, 0xA);
}

void cTroopAnimationStateMachine::enterState09() {
    startTurnClip(this, 0x4A, 9);
}

// state 0x27, the victory clip (0x4D + cTroopAnimationSet::pickVictoryAnimation) for its length
void animEnterVictory(cTroopAnimationStateMachine* c) {
    c->mChannel1.clearNext();
    int anim = animationSetOf(c->mpParams)->pickVictoryAnimation() + 0x4D;
    queueClip0(c, anim);
    if (c->mState == 0xE) {
        c->setDirection(0);
    }
    c->mPendingState = 0x27;
    c->mTimer = c->getAnimLength(anim);
    animChannelRampWeight(&c->mChannel1, 0.0f, 0.3f);
}

// state 0xB, idle (clip 0x13, the armed 0x1B)
void animEnterIdleB(cTroopAnimationStateMachine* c) {
    c->mChannel1.clearNext();
    finishTurnClip(c, armedIdle(c) ? 0x1B : 0x13, 0xB);
}

// state 0xC, turning on the spot (clip 0xB right, 0xA left past the turn limit)
void animEnterTurnOnSpot(cTroopAnimationStateMachine* c) {
    if (c->mChannel1.mAnim == 0xA2) {
        c->startAnimAB();
        return;
    }
    c->mChannel0.clearNext();
    bool queued = false;
    f32 limit = c->mpParams->mTurnLimit;
    if (c->mTurnInput >= limit) {
        c->setNextAnim1(0xB);
        queued = true;
    } else if (c->mTurnInput <= -limit) {
        c->setNextAnim1(0xA);
        queued = true;
    }
    sAnimHandle* handle = c->mpHandles[c->mChannel1.mAnim];
    if (queued && !c->findEntry(handle, c->mChannel1.mNextAnim, &c->mChannel1.mNextEntryIndex)) {
        c->mChannel1.mNextEntryIndex = 0;
        animClipPlayInit(handle->mpEntries, 0x200, c->mChannel1.mNextAnim, 0.3f, 0.0f, 1.0f);
    }
    c->mPendingState = 0xC;
    animChannelRampWeight(&c->mChannel1, 1.0f, 0.3f);
    if (c->mbTwistRequested) {
        animChannelRampWeight(&c->mChannel2, 0.99f, 0.3f);
    }
}

void cTroopAnimationStateMachine::enterState0D() {
    startTurnClip(this, 0x4C, 0xD);
}

// state 0x14, stopping (clip 0x28 at walking speed, 0x29 faster), when the set has the clip
void animEnterStop(cTroopAnimationStateMachine* c) {
    int d = c->mDirection;
    f32 low = c->mWalkSpeed[d];
    f32 high = c->mRunSpeed[d];
    if (c->mMoveSpeed <= 0.5f * (low + high)) {
        if (c->mpAnimSet->mpSlots[0x28].mpClip) {
            f32 blend = c->mpParams->mWalkHopBackBlendTime;
            f32 scale = c->mpParams->mWalkHopBackWalkTime;
            animEnterClipStateBlended(c, 0x14, 0x28, 0, 0, blend, blend);
            c->mTimerStart = scale * c->getAnimLength(0x28);
        }
    } else if (c->mpAnimSet->mpSlots[0x29].mpClip) {
        f32 blend = c->mpParams->mRunHopBackBlendTime;
        f32 scale = c->mpParams->mRunHopBackWalkTime;
        animEnterClipStateBlended(c, 0x14, 0x29, 0, 0, blend, blend);
        c->mTimerStart = scale * c->getAnimLength(0x29);
    }
}

// v turned by angle about y
static inline void rotateAboutY(sVector4* v, f32 angle) {
    f32 sine = sin(angle);
    f32 cosine = cos(angle);
    f32 x = v->x;
    f32 z = v->z;
    v->z = cosine * z - sine * x;
    v->x = sine * z + cosine * x;
}

// the speed and heading of motion: the direction (0, 0, 1) turned by heading about y, normalised; without a
// speed the old one halves gMoveSpeedMaxHalvings times before it stops (as animSetMoveSpeed)
void animSetMoveSpeedAndHeading(cTroopAnimationStateMachine* c, f32 speed, f32 heading) {
    sVector4 direction;
    direction.x = 0.0f;
    direction.y = 0.0f;
    direction.z = 1.0f;
    direction.w = 1.0f;
    rotateAboutY(&direction, heading);
    c->mMoveAngle = heading;
    if (speed > 0.0f) {
        c->mMoveSpeed = c->clampMoveSpeed(speed);
        sVector4* motion = reinterpret_cast<sVector4*>(&c->mMoveDirX);
        psCopyVec4(motion, &direction);
        f32 length = psSqrtNewton(psLengthSq3(motion));
        if (length > 1e-6f) {
            f32 scale = 1.0f / length;
            motion->x *= scale;
            motion->y *= scale;
            motion->z *= scale;
        } else {
            motion->z = 0.0f;
            motion->y = 0.0f;
            motion->x = 0.0f;
        }
        c->mSpeedHalvings = 0;
    } else if (c->mSpeedHalvings < gMoveSpeedMaxHalvings && c->mMoveSpeed > 0.0f) {
        c->mSpeedHalvings++;
        c->mMoveSpeed *= 0.5f;
    } else {
        c->mMoveSpeed = 0.0f;
        c->mMoveDirX = 0.0f;
        c->mMoveDirY = 0.0f;
        c->mMoveDirZ = 1.0f;
        c->mMoveDirW = 1.0f;
    }
    c->mLeanTarget = 0.0f;
}

void animPoseSetItemVector(sAnimPose* pose, int index, const sVector4* v) {
    psCopyVec4(&pose->mpItems[index].mPosition, v);
}

// a level of levels.xml: its id, name, file and kind (a kind other than 0, 1, 2 sets mbMultiplayer); the lists empty
cLevelDescription::cLevelDescription(int id, const cFxString& name, const cFxString8& file, s32 kind, int numPlayers, s32 physEngine)
    : mpNext(0), mpPrev(0), mpBucketNext(0), mpBucketPrev(0), mName(name), mId(id), mFile(file), mbMultiplayer(0), mNumPlayers(numPlayers), mKind(kind),
      mPhysEngine(physEngine) {
    if (kind != 0 && kind != 1 && kind != 2) {
        mbMultiplayer = 1;
    }
}

extern "C" {

void levelLoaderReadAllLevels(cLevelLoader*);
void levelLoaderReadLevelsXml(cLevelLoader*);        // reads levels.xml
void levelLoaderReadLevelElements(cLevelLoader*, cXmlMarkupParser*);        // the root's level elements
}
// the tag and attribute names of the level file, set by the unit's static initialiser
extern cFxString8 kExtRes;
extern cFxString8 kExtResGz;
extern cFxString8 kExtXml;
extern cFxString8 kExtXmlGz;
extern cFxStringBuf kLevelXmlUndefined;                            // the empty value (an attribute's default)
extern cFxString kLevelXmlLevelfiles;                               // the level element
extern cFxString kLevelXmlGlobal;                               // the three pairs of resource lists
extern cFxString kLevelXmlCampaign;
extern cFxString kLevelXmlLevel;
extern cFxString kLevelXmlTerrain;                               // the element whose attribute names the terrain file (mTerrainFileName)
extern cFxString kLevelXmlStrings;                               // levelReadNameList's element
extern cFxString kLevelXmlPreload;                               // levelReadCompoundFileName's element
extern cFxString kLevelXmlResourcefiles;                               // the first list of a pair
extern cFxString kLevelXmlObjectfiles;                               // the second list of a pair (ends the pair)
extern cFxString kLevelXmlFile;                               // a list element; its file / name attribute is kLevelXmlName
extern cFxString kLevelXmlName;                               // the attribute of kLevelXmlFile
extern cFxString kLevelXmlLanguage;                               // a name list element
extern cFxString kLevelXmlLevels;                               // levels.xml's root element (ends the file)
extern cFxString kLevelXmlPhysics;                               // the second number attribute of a level (default "2")
extern cFxString kLevelXmlMeta;                               // the text elements' block (levelReadElementsUntilEnd)
extern cFxString kLevelXmlExport;
extern cFxString kLevelXmlDate;                               // the three text elements (mStrings)
extern cFxString kLevelXmlUser;
extern cFxString kLevelXmlHostname;
extern cFxString kLevelXmlFilename;                               // a level's file attribute
extern cFxString kLevelXmlPlayers;                               // the first number attribute of a level (default "1")
extern cFxString kLevelXmlGametype;                               // a level's game type attribute (classify)
extern cFxString kLevelXmlSingleplayer;                               // the game type's default
extern cFxString kLevelXmlSkirmish;
extern cFxString kLevelXmlAssault;
extern cFxString kLevelXmlCoOp;
extern cFxString kLevelXmlMiniGame;
extern cFxString kLevelXmlFrontend;
extern cFxString kLevelXmlFrontend2;
// the attribute names are cFxString objects (the static initialiser makes them with cFxString(const char*)); takes
// the name as a cFxStringBuf and the code passes the object as it is
#define ATTRIBUTE_NAME(tag) reinterpret_cast<const cFxStringBuf&>(tag)
extern "C" {

int printf(const char* format, ...);

}
extern cMemTag gResourceTag;                                // gResourceTag

static inline bool operator==(const cFxString& a, const cFxString& b) {
    return a.mpRep == b.mpRep;
}

static inline bool operator!=(const cFxString& a, const cFxString& b) {
    return !(a == b);
}

inline cNamedEntry::cNamedEntry(const cStringTemp& key, const cFxString8& name) : mKey(key), mName(name) {
}

inline void* cNamedEntry::operator new(unsigned long size, cGrowPoolListBase& list) {
    return list.alloc(size);
}

inline cResourceRef::cResourceRef(const cFxString8& name) : mName(name) {
}

inline void* cResourceRef::operator new(unsigned long size, cGrowPoolListBase& list) {
    return list.alloc(size);
}

// 37 * h + c over the bytes of the level's name (the buffer's length and characters), made positive
static inline int levelNameHash(const cFxStringBuf& name) {
    int h = 0;
    const char* chars;
    int length = name.length();
    chars = reinterpret_cast<const char*>(name.chars());
    for (int i = 0; i != length; i++) {
        h = h * 37 + chars[i];
    }
    if (h < 0) {
        h = -h;
    }
    return h;
}

// whether the parser's current element has this name
static inline int isElement(cXmlMarkupParser* parser, const cFxString& tag) {
    cFxString name = xmlParserGetElementName(parser);
    return name.mpRep == tag.mpRep;
}

void levelReadFile(cLevelDescription* level) {
    levelParseFile(level);
}

cListHead<cResourceRef>* levelGetResourceList0(cLevelDescription* level) {
    return level->mList0.head();
}

cListHead<cResourceRef>* levelGetResourceList2(cLevelDescription* level) {
    return level->mList2.head();
}

cListHead<cResourceRef>* levelGetResourceList4(cLevelDescription* level) {
    return level->mList4.head();
}

cListHead<cResourceRef>* levelGetResourceList1(cLevelDescription* level) {
    return level->mList1.head();
}

cListHead<cResourceRef>* levelGetResourceList3(cLevelDescription* level) {
    return level->mList3.head();
}

cListHead<cResourceRef>* levelGetResourceList5(cLevelDescription* level) {
    return level->mList5.head();
}

cNamedEntry* levelFindNamedEntry(cLevelDescription* level, const cFxString* key) {
    cNamedEntry* end = level->mNames.head()->mpEnd;
    cNamedEntry* first = level->mNames.head()->mpFirst;
    for (cNamedEntry* entry = first; entry != end; entry = listNext(entry)) {
        if (entry->mKey.mpRep == key->mpRep) {
            return entry;
        }
    }
    return first;
}

// reads the level's file (mFile): the element kLevelXmlLevelfiles and what is in it (levelReadChildren)
void levelParseFile(cLevelDescription* level) {
    cXmlFileStream stream;
    if (fxString8FindText(level->mFile, "_Level", 0) != -1) {
        printf("Level \"%s\" contains _Level, it really shouldn't.", level->mFile);
        return;
    }
    int opened = streamOpenFile(&stream, cFilePath(level->mFile), 1, 0, 0, 0x1000, 0x1000);
    if (!opened) {
        return;
    }
    cXmlMarkupParser parser;
    parser.open(reinterpret_cast<int>(&stream));
    bool done = false;
    while (!done) {
        parser.next();
        switch (parser.mMode) {
        case 3:
        case 6:
        case 7:
            if (isElement(&parser, kLevelXmlLevelfiles)) {
                done = true;
            }
            break;
        case 2:
            if (isElement(&parser, kLevelXmlLevelfiles)) {
                levelReadChildren(level, &parser);
                done = true;
            }
            break;
        }
    }
    stream.close();
}

cFxString xmlParserGetElementName(cXmlMarkupParser* parser) {
    return cFxString(parser->mName.mText, parser->mName.mLength);
}

void xmlParserItemDestroy(void*) {
}

// the level element's children up to its end: the lists, the mission's name, levelReadNameList's and levelReadCompoundFileName's
// elements and the text block; other elements are skipped
void levelReadChildren(cLevelDescription* level, cXmlMarkupParser* parser) {
    bool done = false;
    while (!done) {
        parser->next();
        switch (parser->mMode) {
        case 3:
        case 6:
        case 7:
            if (isElement(parser, kLevelXmlLevelfiles)) {
                done = true;
            }
            break;
        case 2:
            if (isElement(parser, kLevelXmlGlobal)) {
                levelReadResourceListPair(level, parser, &level->mList0, &level->mList1);
            } else if (isElement(parser, kLevelXmlCampaign)) {
                levelReadResourceListPair(level, parser, &level->mList2, &level->mList3);
            } else if (isElement(parser, kLevelXmlLevel)) {
                levelReadResourceListPair(level, parser, &level->mList4, &level->mList5);
            } else if (isElement(parser, kLevelXmlTerrain)) {
                levelReadMissionName(level, parser);
            } else if (isElement(parser, kLevelXmlStrings)) {
                levelReadNameList(level, parser);
            } else if (isElement(parser, kLevelXmlPreload)) {
                levelReadCompoundFileName(level, parser);
            } else if (isElement(parser, kLevelXmlMeta)) {
                levelReadElementsUntilEnd(level, parser);
            } else {
                parser->skipElement();
            }
            break;
        }
    }
}

// a pair of resource lists: the element kLevelXmlResourcefiles into first, then kLevelXmlObjectfiles into second, which ends it
void levelReadResourceListPair(cLevelDescription* level, cXmlMarkupParser* parser, cGrowPoolList<cResourceRef>* first, cGrowPoolList<cResourceRef>* second) {
    bool done = false;
    while (!done) {
        parser->next();
        switch (parser->mMode) {
        case 3:
            break;
        case 6:
        case 7:
            done = true;
            break;
        case 2:
            if (isElement(parser, kLevelXmlResourcefiles)) {
                levelReadResourceList(level, parser, first);
            }
            if (isElement(parser, kLevelXmlObjectfiles)) {
                levelReadResourceList(level, parser, second);
                done = true;
            }
            break;
        }
    }
}

// the terrain file's name (mTerrainFileName) from the attribute kLevelXmlName of the element kLevelXmlFile
void levelReadMissionName(cLevelDescription* level, cXmlMarkupParser* parser) {
    bool done = false;
    while (!done) {
        parser->next();
        switch (parser->mMode) {
        case 3:
            break;
        case 6:
        case 7:
            done = true;
            break;
        case 2:
            if (xmlParserGetElementName(parser) == kLevelXmlFile) {
                level->mTerrainFileName.assign(cFxString8(parser->getAttribute(ATTRIBUTE_NAME(kLevelXmlName), kLevelXmlUndefined)));
                done = true;
            }
            break;
        }
    }
}

// the three text elements (mStrings: each element's text) up to the block's end
void levelReadTextElements(cLevelDescription* level, cXmlMarkupParser* parser) {
    bool done = false;
    while (!done) {
        parser->next();
        switch (parser->mMode) {
        case 3:
        case 6:
        case 7:
            done = true;
            break;
        case 2:
            if (xmlParserGetElementName(parser) == kLevelXmlDate) {
                parser->next();
                if (parser->mMode == 4) {
                    level->mStrings.mExportDate.assign(cFxString8(xmlParserGetText(parser)));
                    parser->next();
                }
            } else if (xmlParserGetElementName(parser) == kLevelXmlUser) {
                parser->next();
                if (parser->mMode == 4) {
                    level->mStrings.mExportUser.assign(cFxString8(xmlParserGetText(parser)));
                    parser->next();
                }
            } else if (xmlParserGetElementName(parser) == kLevelXmlHostname) {
                parser->next();
                if (parser->mMode == 4) {
                    level->mStrings.mExportHostname.assign(cFxString8(xmlParserGetText(parser)));
                    parser->next();
                }
            } else {
                parser->skipElement();
            }
            break;
        }
    }
}

cFxStringBuf xmlParserGetText(cXmlMarkupParser* parser) {
    return cFxStringBuf(parser->mText.mText, parser->mText.mLength);
}

void levelReadElementsUntilEnd(cLevelDescription* level, cXmlMarkupParser* parser) {
    for (;;) {
        parser->next();
        switch (parser->mMode) {
        case 3:
        case 6:
        case 7:
            return;
        case 2:
            if (isElement(parser, kLevelXmlExport)) {
                levelReadTextElements(level, parser);
            }
            break;
        }
    }
}

// the compound file's name (mCompoundFileName) from the attribute kLevelXmlName of the element kLevelXmlFile
void levelReadCompoundFileName(cLevelDescription* level, cXmlMarkupParser* parser) {
    bool done = false;
    while (!done) {
        parser->next();
        switch (parser->mMode) {
        case 3:
            break;
        case 6:
        case 7:
            done = true;
            break;
        case 2:
            if (xmlParserGetElementName(parser) == kLevelXmlFile) {
                level->mCompoundFileName.assign(cFxString8(parser->getAttribute(ATTRIBUTE_NAME(kLevelXmlName), kLevelXmlUndefined)));
                done = true;
            }
            break;
        }
    }
}

// the name list: an entry (key kLevelXmlName, name kLevelXmlFile) per element kLevelXmlLanguage, up to an end that
// is not one
void levelReadNameList(cLevelDescription* level, cXmlMarkupParser* parser) {
    bool done = false;
    while (!done) {
        parser->next();
        switch (parser->mMode) {
        case 3:
        case 6:
        case 7:
            if (xmlParserGetElementName(parser) != kLevelXmlLanguage) {
                done = true;
            }
            break;
        case 2:
            if (xmlParserGetElementName(parser) == kLevelXmlLanguage) {
                new (level->mNames) cNamedEntry(cStringTemp(parser->getAttribute(ATTRIBUTE_NAME(kLevelXmlName), kLevelXmlUndefined)),
                                                cFxString8(parser->getAttribute(ATTRIBUTE_NAME(kLevelXmlFile), kLevelXmlUndefined)));
            }
            break;
        }
    }
}

cFxStringBuf xmlParserGetAttributeValue(cXmlMarkupParser* parser, int index) {
    cXmlAttribute* item = reinterpret_cast<cXmlAttribute*>(parser->mItems.mStorage[index]);
    return cFxStringBuf(item->mValue.mText, item->mValue.mLength);
}

cFxString xmlParserGetAttributeName(cXmlMarkupParser* parser, int index) {
    cXmlAttribute* item = reinterpret_cast<cXmlAttribute*>(parser->mItems.mStorage[index]);
    return cFxString(item->mName.mText, item->mName.mLength);
}

// a resource list: a cResourceRef (named by kLevelXmlName) per element kLevelXmlFile, up to an end that is not one
void levelReadResourceList(cLevelDescription* level, cXmlMarkupParser* parser, cGrowPoolList<cResourceRef>* list) {
    bool done = false;
    while (!done) {
        parser->next();
        switch (parser->mMode) {
        case 3:
        case 6:
        case 7:
            if (xmlParserGetElementName(parser) != kLevelXmlFile) {
                done = true;
            }
            break;
        case 2:
            if (xmlParserGetElementName(parser) == kLevelXmlFile) {
                new (*list) cResourceRef(cFxString8(parser->getAttribute(ATTRIBUTE_NAME(kLevelXmlName), kLevelXmlUndefined)));
            }
            break;
        }
    }
}

const cFxString8& levelGetMissionName(void* mission) {
    return static_cast<cLevelDescription*>(mission)->mTerrainFileName;
}

cFxString8* levelGetCompoundFileName(cLevelDescription* level) {
    return &level->mCompoundFileName;
}

void* levelGetFile(void* object) {
    return &static_cast<cLevelDescription*>(object)->mFile;
}

extern "C" void* memset(void* dst, int c, unsigned long n);
extern "C" void levelBucketInit(sLevelBucket* place);

inline sLevelTable::sLevelTable() : mCount(0), mUsedCount(0), mFreeCount(0), mBucketCount(0) {
    if (mBucketCount > 32) {
        mBucketCount = 32;
    } else {
        for (int i = mBucketCount; i < 32; i++) {
            levelBucketInit(&mBuckets[i]);
        }
        mBucketCount = 32;
    }
}

// the hash table, the rings and lists empty, English as the language; then levels.xml and the six languages
cLevelLoader::cLevelLoader()
    : mState(0), mpResources(0), mpSound(0), mLanguage(cStringTemp("English"), cFxString8("globeng.str")) {
    memset(mGameTypes, 0, sizeof(mGameTypes));
    levelLoaderReadLevelsXml(this);
#if BUILD_VERSION == BW2_EU
    new (mEntries) cNamedEntry(cStringTemp("UK"), cFxString8("globUK.str"));   // EU: the PAL disc's English strings
#else
    new (mEntries) cNamedEntry(cStringTemp("English"), cFxString8("globeng.str"));
#endif
    new (mEntries) cNamedEntry(cStringTemp("French"), cFxString8("globfre.str"));
    new (mEntries) cNamedEntry(cStringTemp("German"), cFxString8("globger.str"));
    new (mEntries) cNamedEntry(cStringTemp("Italian"), cFxString8("globita.str"));
    new (mEntries) cNamedEntry(cStringTemp("Spanish"), cFxString8("globspa.str"));
    new (mEntries) cNamedEntry(cStringTemp("Japanese"), cFxString8("globjap.str"));
}

template class cGrowPoolList<cNamedEntry>;

template <>
void cGrowPoolList<cNamedEntry>::sort() {
    SORT_BY_KEY(cNamedEntry, this);
}

template class cGrowPoolList<cResourceRef>;

template <>
void cGrowPoolList<cResourceRef>::sort() {
    SORT_BY_KEY(cResourceRef, this);
}

inline void cResourceRef::operator delete(void* element) {
    cGrowPoolListBase::giveBack(element);
}

cResourceRef::~cResourceRef() {
}

#pragma sym on
#include "game/cLevelLoaderImpl.h"

// --- cStreamedAudioPlayer: streamed audio player ---

// The string constants' definitions, after the code that reads them (as extern above): the static initialiser builds them in this order.
cFxString8 kExtRes("res");
cFxString8 kExtResGz("res.gz");
cFxString8 kExtXml("xml");
cFxString8 kExtXmlGz("xml.gz");
cFxStringBuf kLevelXmlUndefined("<undefined>");
cFxString kLevelXmlLevelfiles("levelfiles");
cFxString kLevelXmlGlobal("global");
cFxString kLevelXmlCampaign("campaign");
cFxString kLevelXmlLevel("level");
cFxString kLevelXmlTerrain("terrain");
cFxString kLevelXmlStrings("strings");
cFxString kLevelXmlPreload("preload");
cFxString kLevelXmlResourcefiles("resourcefiles");
cFxString kLevelXmlObjectfiles("objectfiles");
cFxString kLevelXmlFile("file");
cFxString kLevelXmlName("name");
cFxString kLevelXmlLanguage("language");
cFxString kLevelXmlLevels("levels");
cFxString kLevelXmlPhysics("physics");
cFxString kLevelXmlMeta("meta");
cFxString kLevelXmlExport("export");
cFxString kLevelXmlDate("date");
cFxString kLevelXmlUser("user");
cFxString kLevelXmlHostname("hostname");
cFxString kLevelXmlFilename("filename");
cFxString kLevelXmlPlayers("players");
cFxString kLevelXmlGametype("gametype");
cFxString kLevelXmlSingleplayer("singleplayer");
cFxString kLevelXmlSkirmish("skirmish");
cFxString kLevelXmlAssault("assault");
cFxString kLevelXmlCoOp("co-op");
cFxString kLevelXmlMiniGame("mini-game");
cFxString kLevelXmlFrontend("frontend");
cFxString kLevelXmlFrontend2("frontend2");
