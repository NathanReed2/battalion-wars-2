// Radio messages: units report events (hits, losses) by voice; the lines wait in a priority queue, are spoken one at a
// time and a marker sprite is drawn over the speaker. A kind that was spoken may not repeat until its cooldown ends.
#include "game/radio_messages.h"
#include "game/sRadioNode.h"
#include "game/sRadioKind.h"
#include "game/sRadioSettings.h"
#include "game/cSample.h"
#include "game/sprite_calls.h"
#include "game/cSprite.h"
#include "game/cPhysicsObject.h"
#include "game/findObject.h"
#include "game/fastSqrt.h"
#include "game/kuju_ps.h"
#include "game/net/sVec2.h"
#include "game/scalar_ops.h"
#include "game/frame_time.h"
#include "game/cHUD.h"
#include "game/soundEngine.h"
#include "game/cSceneRenderer.h"
#include "game/cShoreGrids.h"
#include "game/cCubicCurve.h"

extern s16 gRadioSuppressCount;
extern f32 gGameTime;                            // game time (seconds)
extern f32 gFrameTime;                            // time of one frame
extern cViewer* gCurrentView;                  // the current view
extern sPlayerManager* gPlayerControllers;                // the local players

#define RADIO_TAG 0x524D5347                        // 'RMSG'

sRadioNode gRadioQueuePool[8];                         // queue pool
sRadioNode gRadioRecentLinePool[64];                        // recent-line pool
sRadioNode* gRadioRecentLinesByKind[8];                        // recent lines per kind
cSprite gRadioMarkerSprite;                               // the marker
sVector4 gRadioMarkerPosition;                              // the speaker's marker position in the world

const sVec2 kRadioMarkerScale = {3.0f, 3.0f};             // the marker's scale at close range

u8 gRadioEnabled = 1;                                // radio on

struct sRadioSettingsPtr {
    sRadioSettings* mpPlayers;                      // set by nobody in the code we have
    u32 mPlayerCount;
};
sRadioSettingsPtr gRadioSettings;
sRadioNode* gRadioQueue;                           // queue, lowest priority value first
sRadioNode* gRadioQueueFreeNodes;                           // free nodes of the queue pool
sRadioNode* gRadioRecentFreeNodes;                           // free nodes of the recent-line pool
u8 gRadioSpeakingAllowed;                                    // speaking allowed
u32 gRadioVoice;                                   // the voice speaking now
f32 gRadioLineDelay;                                   // seconds until the next line may start
f32 gRadioQueueCheckDelay;                                   // seconds until the queue is checked for expired lines
f32 gRadioRecentCheckDelay;                                   // seconds until the next list of recent lines is checked
u8 gRadioRecentListIndex;                                    // that list
sRadioId gRadioSpeaker;                              // the speaker
u8 gRadioMarkerVisible;                                    // the marker is placed this frame
u8 gRadioMarkerReady;                                    // the marker sprite is set up

// the node every pool node is reset to
sRadioNode sEmptyRadioNode = {sRadioId(), -1, 0, 0, 0.0f, 0, 0};

bool radioQueueRandomLine(s8 player, s32 kind, sRadioId speaker) {
    sRadioSettings* settings;
    sRadioKind* entry;
    u32 i;
    if (gRadioSuppressCount > 0 || !gRadioEnabled) {
        return false;
    }
    for (i = 0; i < gNumLocalViews; i++) {
        hudGetMessageBoxFlag(i);
    }
    settings = gRadioSettings.mpPlayers + player;
    entry = &settings->mKinds[kind];
    if (!entry->mNumLines) {
        return false;
    }
    if (entry->mChance < 1.0f) {
        if (randomFloatBelow(1.0f) > entry->mChance) {
            return false;
        }
    }
    cSample* sample = settings->mLines[kind][entry->mNumLines > 1 ? randomByteBelow(entry->mNumLines) : (u8)0];
    if (!sample) {
        return false;
    }
    return radioQueueLine(speaker, kind, entry, sample);
}

int radioSpeakQueuedLine(sRadioNode* node) {
    cPhysicsObject* listener;
    cPhysicsObject* speaker;
    f32 volume;
    if (node->mpSample) {
        u32 voice = (u32)freelistTake(gVoiceFreelist, kVoicePoolNoReserve ? 0 : 2);
        if (voice) {
            voice = soundStartVoice((sVoice*)voice, RADIO_TAG, &gRadioVoice, node->mpSample, 0, 0, 0, soundClearOwnerHandle, 0, 0, 100.0f, 0.0f,
                                1.0f, 0.5f);
        }
        gRadioVoice = voice;
        listener = gPlayerControllers->mpPlayers->mpUnit;
        if (listener) {
            gRadioSpeaker = node->mSpeaker;
            speaker = static_cast<cPhysicsObject*>(findObject(gRadioSpeaker));
            volume = 1.0f;
            if (speaker) {
                sVector4 offset = psSub3(speaker->getBody()->mMatrix.mRow[3], listener->getBody()->mMatrix.mRow[3]);
                f32 distance = fastSqrt(vecLengthSq(&offset));
                volume = (1000.0f - distance) / 1000.0f;
                volume = clampInPlace(volume, 0.0f, 1.0f);
            }
            if (gRadioVoice) {
                soundVoiceSetPitch(gRadioVoice, 1.0f);
                soundSetVoiceVolume(gRadioVoice, volume);
                radioRememberSpokenLine(node);
                return 1;
            }
        }
    }
    return 0;
}

void radioReset() {
    u8 i;
    sRadioNode* prev;
    gRadioQueueFreeNodes = gRadioQueuePool;
    prev = 0;
    for (i = 0; i < 8; i++) {
        gRadioQueuePool[i] = sEmptyRadioNode;
        if (prev) {
            gRadioQueuePool[i].mpPrev = prev;
            prev->mpNext = &gRadioQueuePool[i];
        }
        prev = &gRadioQueuePool[i];
    }
    gRadioRecentFreeNodes = gRadioRecentLinePool;
    prev = 0;
    for (i = 0; i < 64; i++) {
        gRadioRecentLinePool[i] = sEmptyRadioNode;
        if (prev) {
            gRadioRecentLinePool[i].mpPrev = prev;
            prev->mpNext = &gRadioRecentLinePool[i];
        }
        prev = &gRadioRecentLinePool[i];
    }
    for (int j = 0; j < 8; j++) {
        gRadioRecentLinesByKind[j] = 0;
    }
    gRadioSpeakingAllowed = 1;
    gRadioQueue = 0;
    gRadioVoice = 0;
    gRadioLineDelay = 0.0f;
    gRadioQueueCheckDelay = 0.0f;
    gRadioRecentCheckDelay = 0.0f;
    gRadioRecentListIndex = 0;
    gRadioMarkerReady = 0;
    gRadioMarkerSprite.mpSprite = 0;
    gRadioSpeaker = sRadioId();
}

// the marker's recentring: half its scaled size
static inline void addHalfWidth(f32& x, sVec2 size, sVec2 scale) { x = x + size.x / 2.0f * scale.x; }
static inline void subHalfHeight(f32& y, sVec2 size, sVec2 scale) { y = y - size.y / 2.0f * scale.y; }

void radioUpdate() {
    sShapeBody* body;
    sRadioNode* node;
    gRadioMarkerVisible = 0;
    f32 now = gGameTime;
    gRadioQueueCheckDelay = gRadioQueueCheckDelay - frameTime();
    if (gRadioQueueCheckDelay < 0.0f) {
        node = gRadioQueue;
        gRadioQueueCheckDelay = 0.2f;
        if (node) {
            sRadioNode* next;
            for (; node; node = next) {
                next = node->mpNext;
                if (node->mTime < now) {
                    radioReleaseQueuedNode(node);
                }
            }
        }
    }
    gRadioRecentCheckDelay = gRadioRecentCheckDelay - frameTime();
    if (gRadioRecentCheckDelay < 0.0f) {
        gRadioRecentCheckDelay = 0.1f;
        u8 slot = gRadioRecentListIndex + 1;
        gRadioRecentListIndex = slot % 8;
        node = gRadioRecentLinesByKind[gRadioRecentListIndex];
        if (node) {
            sRadioNode* next;
            for (; node; node = next) {
                next = node->mpNext;
                if (node->mTime < now) {
                    radioForgetSpokenLine(node);
                }
            }
        }
    }
    if (!gRadioVoice) {
        if (gRadioLineDelay < 0.0f) {
            if (gRadioSpeakingAllowed) {
                sRadioNode* const& queue = gRadioQueue;
                sRadioNode* head = queue;
                if (head) {
                    radioSpeakQueuedLine(head);
                    radioReleaseQueuedNode(head);
                    gRadioLineDelay = 1.0f + randomFloatBelow(1.0f);
                }
            }
        } else {
            gRadioLineDelay = gRadioLineDelay - frameTime();
        }
    }
    if (gRadioVoice) {
        cPhysicsObject* speaker = static_cast<cPhysicsObject*>(findObject(gRadioSpeaker));
        if (speaker->getRenderable()->getShape()->mModelFlags & 0x3C) {
            gRadioMarkerVisible = 1;
            if (!gRadioMarkerReady) {
                gRadioMarkerSprite.setBase(12);
                sVec2 scale = kRadioMarkerScale;
                gRadioMarkerSprite.setScale(scale);
                // gProbeColour copied as one sU8Color word; sU8Color.h declares it u8[4] for its other users
                u32 packed = *(u32*)gProbeColour;
                gRadioMarkerReady = 1;
                gRadioMarkerSprite.setColour(*(sU8Color*)&packed);
            }
            sVector4 position = speaker->getBody()->mMatrix.mRow[3];
            body = speaker->getRenderable()->getShape()->mpBody;
            f32 height = speaker->getRenderable()->getShape()->mpBody->mBounds.mMax.y - body->mBounds.mMin.y;
            position.y += height;
            gRadioMarkerSprite.setPosition2D(position, 0);
            cPhysicsObject* player = gPlayerControllers->mpPlayers->mpUnit;
            if (player) {
                sVector4 v;
                sVector4 offset;
                psSubVec3(&offset, &position, &player->getBody()->mMatrix.mRow[3]);
                offset.w = position.w;
                v.x = offset.x;
                v.y = offset.y;
                v.z = offset.z;
                v.w = offset.w;
                f32 distance = fastSqrt(vecLengthSq(&v));
                f32 scale;
                if (distance > 100.0f) {
                    scale = 300.0f / distance;
                } else {
                    scale = 3.0f;
                }
                sVec2 uniform;
                uniform.y = scale;
                uniform.x = scale;
                gRadioMarkerSprite.setScale(uniform);
                sVec2 pos = gRadioMarkerSprite.mPos;
                addHalfWidth(pos.x, gRadioMarkerSprite.mSize, gRadioMarkerSprite.mScale);
                subHalfHeight(pos.y, gRadioMarkerSprite.mSize, gRadioMarkerSprite.mScale);
                gRadioMarkerSprite.mPos = pos;
                psCopyVec4(&gRadioMarkerPosition, &position);
            }
        }
    }
}

bool radioQueueLine(sRadioId speaker, s32 kind, sRadioKind* entry, cSample* sample) {
    if ((s32)speaker.mValue != gNoObject[0]) {
        if (radioIsKindBlocked(speaker, kind, entry->mFlags)) {
            return false;
        }
        sRadioNode* queued = radioFindQueuedNodeOfSpeaker(speaker);
        if (queued) {
            if (entry->mPriority < queued->mpKind->mPriority) {
                radioReleaseQueuedNode(queued);
            } else {
                return false;
            }
        }
    }
    sRadioNode* node = gRadioQueueFreeNodes;
    sRadioNode* next;
    sRadioNode* prev;
    if (node) {
        gRadioQueueFreeNodes = node->mpNext;
        if (gRadioQueueFreeNodes) {
            gRadioQueueFreeNodes->mpPrev = 0;
        }
        sRadioId who = speaker;
        f32 wait = entry->mWait;
        node->mSpeaker = who;
        node->mKind = kind;
        node->mpKind = entry;
        node->mpSample = sample;
        f32 now = gGameTime;
        node->mTime = wait + now;
        prev = 0;
        next = gRadioQueue;
        while (next) {
            if (next->mpKind->mPriority > entry->mPriority) {
                break;
            }
            prev = next;
            next = next->mpNext;
        }
        node->mpPrev = prev;
        node->mpNext = next;
        if (prev) {
            prev->mpNext = node;
        } else {
            gRadioQueue = node;
        }
        if (next) {
            next->mpPrev = node;
        }
        return true;
    }
    return false;
}

void radioReleaseQueuedNode(sRadioNode* node) {
    if (node->mpPrev) {
        node->mpPrev->mpNext = node->mpNext;
    } else {
        gRadioQueue = gRadioQueue->mpNext;
    }
    if (node->mpNext) {
        node->mpNext->mpPrev = node->mpPrev;
    }
    if (gRadioQueueFreeNodes) {
        gRadioQueueFreeNodes->mpPrev = node;
    }
    *node = sEmptyRadioNode;
    node->mpNext = gRadioQueueFreeNodes;
    node->mpPrev = 0;
    gRadioQueueFreeNodes = node;
}

sRadioNode* radioFindQueuedNodeOfSpeaker(sRadioId speaker) {
    for (sRadioNode* node = gRadioQueue; node; node = node->mpNext) {
        if ((s32)node->mSpeaker.mValue == (s32)speaker.mValue) {
            return node;
        }
    }
    return 0;
}

void radioRememberSpokenLine(sRadioNode* __restrict spoken) {
    sRadioNode* node = gRadioRecentFreeNodes;
    if (!node) {
        return;
    }
    gRadioRecentFreeNodes = node->mpNext;
    gRadioRecentFreeNodes->mpPrev = 0;
    node->mSpeaker = spoken->mSpeaker;
    node->mKind = spoken->mKind;
    node->mpKind = spoken->mpKind;
    node->mpSample = 0;
    f32 now = gGameTime;
    node->mTime = node->mpKind->mCooldown + now;
    if (gRadioRecentLinesByKind[spoken->mKind]) {
        gRadioRecentLinesByKind[spoken->mKind]->mpPrev = node;
    }
    sRadioNode*& first = gRadioRecentLinesByKind[spoken->mKind];
    node->mpNext = first;
    node->mpPrev = 0;
    first = node;
}

void radioForgetSpokenLine(sRadioNode* node) {
    if (node->mpPrev) {
        node->mpPrev->mpNext = node->mpNext;
    } else {
        gRadioRecentLinesByKind[node->mKind] = gRadioRecentLinesByKind[node->mKind]->mpNext;
    }
    if (node->mpNext) {
        node->mpNext->mpPrev = node->mpPrev;
    }
    if (gRadioRecentFreeNodes) {
        gRadioRecentFreeNodes->mpPrev = node;
    }
    *node = sEmptyRadioNode;
    node->mpNext = gRadioRecentFreeNodes;
    node->mpPrev = 0;
    gRadioRecentFreeNodes = node;
}

bool radioIsKindBlocked(sRadioId speaker, s32 kind, u16 flags) {
    sRadioNode* node = gRadioRecentLinesByKind[kind];
    if (node) {
        if (flags & 1) {
            return node != 0;
        }
        for (; node; node = node->mpNext) {
            if ((s32)node->mSpeaker.mValue == (s32)speaker.mValue && node->mKind == kind) {
                return true;
            }
        }
    }
    return false;
}

void radioDrawMarker() {
    if (gRadioMarkerVisible && gRadioMarkerReady) {
        viewProjectPointToScreen(gCurrentView, &gRadioMarkerPosition);
        gRadioMarkerSprite.mOrder = (u16)gRadioMarkerPosition.z;
        gRadioMarkerSprite.draw(1, 1, 0);
    }
}
