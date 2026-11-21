// The quantised key tracks of the animation data and the animation file's setup.
#include "game/cFreelist.h"
#include "game/sFreelistSlot.h"
#include "game/cLog.h"
#include "game/cTroopAnimationStateMachine.h"
#include "game/cAnimChannel.h"
#include "game/sLight.h"
#include "game/skinning_calls.h"
#include "game/msl_math_calls.h"
#include "game/net/libc.h"
#include "game/sprite_calls.h"
#include "game/texture_layer_calls.h"
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "game/cRenderTarget.h"
#include "game/cFrustum.h"
#include "game/cTextureRenderTarget.h"
#include "game/cTextureCopy.h"
#include "game/kuju_ps.h"
#include "game/fastSqrt.h"
#include "game/cMatrix4x4.h"
#include "game/tree_walks.h"
#include "game/cPolynode.h"
#include "game/cSkydome.h"
#include "game/cSurfaceVehiclePhysics.h"
#include "game/cJoint.h"
#include "game/cCollisionMesh.h"
#include "game/sDrawFlags.h"
#include "game/cAnimatedModel.h"
#include "game/sPointLight.h"
#include "game/sVector4.h"
#include "game/cCompoundFileLoader.h"
#include "game/gx_fifo.h"
#include "game/sLockedCache.h"
#include "game/sprite_unit_calls.h"
#include "revolution/OS.h"
#include "game/net/sVec2.h"
#include "game/sQuatInterp.h"
#include "game/cBucketSortQueue.h"
#include "game/sHeapArena.h"
#include "game/vec_ops.h"
#include "MSL/cmath"
#include "game/sKeyTrack.h"
#include "game/cAnimJoint.h"
#include "game/cModelInstance.h"
#include "game/animKeyTracks.h"
#include "game/cAnimationStretchBlend.h"

extern cLog* gActiveLog;                  // active log

extern "C" void keyTrackUnpackPositionKey(sKeyTrack* __restrict track, const u32* key, f32* out) {
    u32 bits = *key;
    out[0] = (f32)(u16)(bits >> 21) * track->mScale[0] + track->mOffset[0];
    out[1] = (f32)(u16)((bits >> 10) & 0x7FF) * track->mScale[1] + track->mOffset[1];
    out[2] = (f32)(u16)(bits & 0x3FF) * track->mScale[2] + track->mOffset[2];
    out[3] = 1.0f;
}

// x and y keep their sign in bit 14 (14-bit magnitudes), z and w in bit 15; y's bit 15 is the returned flag
extern "C" bool keyTrackUnpackRotationKey(void*, const s16* v, f32* out) {
    s16 a = v[0] << 1;
    s16 b = v[1];
    s16 c = v[2];
    s16 d = v[3];
    int flag = (b >> 15) & 1;
    b <<= 1;
    f32 x = (f32)(a & 0x7FFF);
    f32 y = (f32)(b & 0x7FFF);
    f32 z = (f32)(c & 0x7FFF);
    f32 w = (f32)(d & 0x7FFF);
    x *= 1.0f / 32768.0f;
    y *= 1.0f / 32768.0f;
    z *= 1.0f / 32768.0f;
    w *= 1.0f / 32768.0f;
    if (a & 0x8000) {
        x = -x;
    }
    if (b & 0x8000) {
        y = -y;
    }
    if (c & 0x8000) {
        z = -z;
    }
    if (d & 0x8000) {
        w = -w;
    }
    out[0] = x;
    out[1] = y;
    out[2] = z;
    out[3] = w;
    return flag;
}

extern "C" void keyTrackUnpackFirstPosition(sKeyTrack* track, f32* out) {
    keyTrackUnpackPositionKey(track, track->mpKeys, out);
}

extern "C" void keyTrackUnpackLastPosition(sKeyTrack* track, f32* out) {
    keyTrackUnpackPositionKey(track, track->mpKeys + (track->mCount - 1), out);
}

// the quaternion, negated when the key's sign says so
static inline void storeSigned(f32* out, const f32* q, bool negate) {
    if (negate) {
        out[0] = -q[0];
        out[1] = -q[1];
        out[2] = -q[2];
        out[3] = -q[3];
    } else {
        out[0] = q[0];
        out[1] = q[1];
        out[2] = q[2];
        out[3] = q[3];
    }
}

extern "C" void keyTrackSamplePosition(sKeyTrack* track, u32, f32* out, f32 time) {
    f32 scaled = time * (f32)(u16)(track->mRateAndTag >> 16);
    u16 index = (u16)scaled;
    f32 fraction = scaled - (f32)index;
    if (1.0f - fraction < 0.001f) {
        fraction = 0.0f;
        index++;
    }
    if (track->mCount == 1) {
        keyTrackUnpackPositionKey(track, track->mpKeys, out);
    } else {
        f32 b[4];
        f32 a[4];
        keyTrackUnpackPositionKey(track, &track->mpKeys[index], a);
        if (fraction < 0.001f || index > track->mCount - 2) {
            psCopyVec4(out, a);
        } else {
            f32 inverse = 1.0f - fraction;
            keyTrackUnpackPositionKey(track, &track->mpKeys[index + 1], b);
            out[0] = inverse * a[0] + fraction * b[0];
            out[1] = inverse * a[1] + fraction * b[1];
            out[2] = inverse * a[2] + fraction * b[2];
            out[3] = 1.0f;
        }
    }
}

extern "C" void keyTrackSamplePose(sKeyTrack* track, u32 flags, f32* rotation, f32* position, f32 time) {
    f32 r[4];
    f32 q[4];
    f32 b[4];
    f32 a[4];
    f32 scaled = time * (f32)(u16)(track->mRateAndTag >> 16);
    u16 index = (u16)scaled;
    f32 fraction = scaled - (f32)index;
    if (1.0f - fraction < 0.001f) {
        fraction = 0.0f;
        index++;
    }
    if (track->mCount == 1) {
        keyTrackUnpackPositionKey(track, track->mpKeys, position);
    } else if (flags & 2) {
        if (fraction > 0.5f && index < track->mRotCount - 1) {
            keyTrackUnpackPositionKey(track, &track->mpKeys[index + 1], position);
        } else {
            keyTrackUnpackPositionKey(track, &track->mpKeys[index], position);
        }
    } else {
        keyTrackUnpackPositionKey(track, &track->mpKeys[index], a);
        if (fraction < 0.001f || index > track->mCount - 2) {
            psCopyVec4(position, a);
        } else {
            f32 inverse = 1.0f - fraction;
            keyTrackUnpackPositionKey(track, &track->mpKeys[index + 1], b);
            position[0] = inverse * a[0] + fraction * b[0];
            position[1] = inverse * a[1] + fraction * b[1];
            position[2] = inverse * a[2] + fraction * b[2];
            position[3] = 1.0f;
        }
    }
    if (track->mRotCount == 1) {
        bool negate = keyTrackUnpackRotationKey(track, track->mpRotKeys[0].v, q);
        storeSigned(rotation, q, negate);
    } else if (flags & 1) {
        bool negate;
        if (fraction > 0.5f && index < track->mRotCount - 1) {
            negate = keyTrackUnpackRotationKey(track, track->mpRotKeys[index + 1].v, q);
        } else {
            negate = keyTrackUnpackRotationKey(track, track->mpRotKeys[index].v, q);
        }
        storeSigned(rotation, q, negate);
    } else {
        bool negate = keyTrackUnpackRotationKey(track, track->mpRotKeys[index].v, q);
        if (fraction < 0.001f || index > track->mRotCount - 2) {
            storeSigned(rotation, q, negate);
        } else {
            f32 inverse = 1.0f - fraction;
            keyTrackUnpackRotationKey(track, track->mpRotKeys[index + 1].v, r);
            if (negate) {
                inverse = -inverse;
            }
            rotation[0] = inverse * q[0] + fraction * r[0];
            rotation[1] = inverse * q[1] + fraction * r[1];
            rotation[2] = inverse * q[2] + fraction * r[2];
            rotation[3] = inverse * q[3] + fraction * r[3];
        }
    }
    rotation[0] = -rotation[0];
    rotation[1] = -rotation[1];
    rotation[2] = -rotation[2];
}

extern "C" int animationRelease(void*) {
    return 0;
}

extern "C" void keySourceStoreKeySet(u32* source, const void* keys) {
    if (*source == 1) {
        *source = (u32)keySetCreateFromData((const u8*)keys);
    } else {
        *source = 0;
    }
}

extern "C" s16 tagFindIdByName(char* name, int, u8* flags);   // s16: the caller compares a sign-extended copy

// The file as it is read: the version, then the animation (its name at +4, the track list from +0x58 on).
struct sAnimFile {
    f32 mVersion;
    cAnimationData mAnimation;
    u32 mReserved;                   // the header is 0x58 bytes (the track list follows)
};

// the key lists start right after the file header
extern "C" cAnimationData* animationDataSetup(void* data) {
    sAnimFile* file = (sAnimFile*)data;
    f32 version = file->mVersion;
    if (version != 0.4f) {
        gActiveLog->print("Out of date anim export, please re-export");
    }
    u8* cursor = (u8*)(file + 1);
    cAnimationData* animation = &file->mAnimation;
    u32 count = animation->mTrackCount;
    animation->mpTracks = (sKeyTrack*)cursor;
    cursor += count * sizeof(sKeyTrack);
    for (u32 i = 0; i < animation->mTrackCount; i++) {
        sKeyTrack* track = animation->mpTracks + i;
        f32 rate = (f32)(u16)(track->mRateAndTag >> 16);
        if (!rate) {
            track->mRateAndTag |= 30 << 16;
        }
        track->mpKeys = (u32*)cursor;
        cursor += track->mCount * 4;
        track->mpRotKeys = (sRotKey*)cursor;
        cursor += track->mRotCount * 8;
        u8 flags;
        s16 tag = tagFindIdByName(animation->mpTracks[(s16)i].mName, 0x10, &flags);
        if (tag == 10000) {
            tag = animation->mpTracks[(s16)i].mRateAndTag & 0xFFFF;
        }
        animation->mpTracks[(s16)i].mRateAndTag &= 0xFFFF0000;
        animation->mpTracks[(s16)i].mRateAndTag |= (u16)tag;
    }
    keySourceStoreKeySet(&animation->mKeySource, cursor);
    return animation;
}
