// cSurfaceVehicleSounds, the surface vehicles' sound object.
#include "game/cSurfaceVehicleSounds.h"
#include "game/cWaterVehicleSounds.h"
#include "game/cSurfaceVehicleSoundBase.h"
#include "game/cGroundVehicleEngineSoundBase.h"
#include "game/cSoundBase.h"
#include "game/cGroundProbe.h"
#include "game/cWorld.h"
#include "game/frame_time.h"
#include "game/vec_ops.h"
#include "game/soundEngine.h"

cSurfaceVehicleSounds::cSurfaceVehicleSounds(void* owner) {
    mpBase = static_cast<cSurfaceVehicleSoundBase*>(owner);   // the derived classes pass their owner untyped
    mHandle08 = 0;
    mHandle0C = 0;
    mHandle10 = 0;
    mTurretHandle = 0;
    mBarrelHandle = 0;
    mTrackHandle = 0;
    mPower = 0.0f;
    mSpeed = 0.0f;
    mLastPower = 0.0f;
    mLastSpeed = 0.0f;
    mIdleHandle = 0;
    mEngineLoop1Handle = 0;
    mEngineLoop2Handle = 0;
    mHandle3C = 0;
    mRumbleHandle = 0;
    mWakeHandle = 0;
    mFadeIdleHandle = 0;
    mFadeEngineLoop1Handle = 0;
    mFadeEngineLoop2Handle = 0;
    mFadeWakeHandle = 0;
    mFadeTimer = 0.0f;
    mFadeTime = 0.0f;
    mIdleVolume = 0.0f;
    mIdlePitch = 1.0f;
    mEngineLoop1Volume = 0.0f;
    mEngineLoop1Pitch = 1.0f;
    mEngineLoop2Volume = 0.0f;
    mEngineLoop2Pitch = 1.0f;
    mRumbleVolume = 0.0f;
    mRumblePitch = 1.0f;
    mLastSkidTime = 0.0f;
    mRumbleSurface = -1;
    mbSkidding = 0;
    mKeepBarrel = 0;
    mTurretSpeed = 0.0f;
    mBarrelSpeed = 0.0f;
    mUnderwater = 0;
    mWake = 0.0f;
    mpPosition = 0;
}

cSurfaceVehicleSounds::~cSurfaceVehicleSounds() {
    stopSounds();
}

void cSurfaceVehicleSounds::setPower(f32 power) {
    cGroundVehicleEngineSoundBase* engine;
    if (mpBase && (engine = mpBase->mGroundVehicleEngineSoundBase) != 0) {
        power = power >= 0.0f ? power : power * -engine->mReversePowerMultiplier;
        f32 rate;
        f32 frame;
        f32 change = power - mPower;
        if (change > 0.0f) {
            rate = engine->mMaxPowerIncreasePerSecond;
            frame = gFrameTime;
            if (change > frame * rate) {
                change = frame * rate;
            }
        } else {
            rate = engine->mMaxPowerDecreasePerSecond;
            frame = gFrameTime;
            f32 limit = frame * rate;
            change = -change > limit ? -limit : change;
        }
        mPower += change;
        return;
    }
    mPower = power;
}

void cSurfaceVehicleSounds::setSpeed(f32 speed) {
    mSpeed = __fabsf(speed);
}

void cSurfaceVehicleSounds::stopSounds() {
    soundHandleMuteLoopOrLetPlayOut(&mIdleHandle);
    soundHandleMuteLoopOrLetPlayOut(&mEngineLoop1Handle);
    soundHandleMuteLoopOrLetPlayOut(&mEngineLoop2Handle);
    soundHandleMuteLoopOrLetPlayOut(&mHandle3C);
    soundHandleMuteLoopOrLetPlayOut(&mRumbleHandle);
    soundHandleMuteLoopOrLetPlayOut(&mWakeHandle);
    soundHandleMuteLoopOrLetPlayOut(&mHandle08);
    soundHandleMuteLoopOrLetPlayOut(&mHandle10);
    soundHandleMuteLoopOrLetPlayOut(&mHandle0C);
    soundHandleMuteLoopOrLetPlayOut(&mFadeIdleHandle);
    soundHandleMuteLoopOrLetPlayOut(&mFadeEngineLoop1Handle);
    soundHandleMuteLoopOrLetPlayOut(&mFadeEngineLoop2Handle);
    soundHandleMuteLoopOrLetPlayOut(&mFadeWakeHandle);
}

void cSurfaceVehicleSounds::playKilled(const sVector4* position) {
    if (!mpBase) {
        return;
    }
    cSoundBase* killed = mpBase->mKilledSoundBase;
    if (!killed) {
        return;
    }
    soundPlay(killed, 'SVE0', 0, position, soundClearOwnerHandle, 0, 0, 0);
}

extern "C" void surfaceSoundPlaySpring(cSurfaceVehicleSounds* sound, f32 strength, const sVector4* position) {
    cSoundBase* spring;
    if (sound->mpBase && (spring = sound->mpBase->mSuspensionSpringSoundBase) != 0) {
        u32 voice = soundPlay(spring, 'SVE1', 0, position, soundClearOwnerHandle, 0, 0, 0);
        if (voice) {
            soundSetVoiceVolume(voice, surfaceVehicleSoundGetSpringVolume(sound->mpBase, strength));
        }
    }
}

extern "C" void surfaceSoundPlayRattle(cSurfaceVehicleSounds* sound, f32 strength, const sVector4* position) {
    cSoundBase* rattle;
    if (sound->mpBase && (rattle = sound->mpBase->mRattleSoundBase) != 0) {
        u32 voice = soundPlay(rattle, 'SVE2', 0, position, soundClearOwnerHandle, 0, 0, 0);
        if (voice) {
            soundSetVoiceVolume(voice, surfaceVehicleSoundGetRattleVolume(sound->mpBase, strength));
        }
    }
}

extern "C" void surfaceSoundPlaySkid(cSurfaceVehicleSounds* sound, f32 volume, const sVector4* position) {
    cSurfaceVehicleSoundBase* base = sound->mpBase;
    if (base && base->mSkidSoundBase) {
        f32 last;
        f32 frequency = base->mSkidFrequency;
        last = sound->mLastSkidTime;
        f32 now = gGameTime;
        if (now > last + frequency) {
            u32 voice = soundPlay(base->mSkidSoundBase, 'SVE3', 0, position, soundClearOwnerHandle, 0, 0, 0);
            if (voice) {
                soundSetVoiceVolume(voice, volume);
            }
            sound->mLastSkidTime = gGameTime;
        }
    }
}

inline void cSurfaceVehicleSounds::stopFade() {
    soundHandleMuteLoopOrLetPlayOut(&mFadeIdleHandle);
    soundHandleMuteLoopOrLetPlayOut(&mFadeEngineLoop1Handle);
    soundHandleMuteLoopOrLetPlayOut(&mFadeEngineLoop2Handle);
    soundHandleMuteLoopOrLetPlayOut(&mFadeWakeHandle);
    mFadeTimer = 0.0f;
    mFadeTime = 0.0f;
}

// the hit's height, read where it is used
static inline f32 hitHeightOf(const cProbeHit& hit) {
    return hit.mPosition.y;
}

void cSurfaceVehicleSounds::updateSounds(const sVector4* position) {
    if (mpBase) {
        updateTurret(position);
        updateBarrel(position);
        cGroundVehicleEngineSoundBase* engine = mpBase->mGroundVehicleEngineSoundBase;
        if (engine) {
            cSoundBase* wake;
            cSoundBase* gear;
            cSoundBase* rumble;
            s8 surface;
            cGroundProbe probe;
            probe.mStart.x = position->x;
            probe.mStart.z = position->z;
            probe.trace(0);
            if (gWorldInstance->mWaterLevel > probe.mStart.y) {
                surface = 4;
            } else {
                bool onGround = probe.mHit.isHit() && !(probe.mHit.mFlags & 0x10);
                surface = onGround ? probe.mHit.getSurface() : -1;
            }
            wake = engine->mWakeLoopSoundBase;
            gear = engine->mGearChangeSoundBase;
            if (surface == -1) {
                rumble = 0;
            } else {
                rumble = groundEngineSoundGetRumbleLoop(engine, surface);
            }

            cSoundBase* idle;
            cSoundBase* loop1;
            cSoundBase* loop2;
            u8 wasUnderwater = mUnderwater;
            updateUnderwater(position);
            if (mUnderwater != wasUnderwater) {
                if (mFadeTimer > 0.0f) {
                    soundHandleMuteLoopOrLetPlayOut(&mFadeIdleHandle);
                    soundHandleMuteLoopOrLetPlayOut(&mFadeEngineLoop1Handle);
                    soundHandleMuteLoopOrLetPlayOut(&mFadeEngineLoop2Handle);
                    soundHandleMuteLoopOrLetPlayOut(&mFadeWakeHandle);
                    stopFade();
                }
                mFadeIdleHandle = mIdleHandle;
                mFadeEngineLoop1Handle = mEngineLoop1Handle;
                mFadeEngineLoop2Handle = mEngineLoop2Handle;
                mFadeWakeHandle = mWakeHandle;
                mIdleHandle = 0;
                mEngineLoop1Handle = 0;
                mEngineLoop2Handle = 0;
                mWakeHandle = 0;
                mFadeTimer = mFadeTime = engine->mUnderwaterFadeTime;
            }
            f32 fade = 1.0f;
            if (mFadeTime > 0.0f) {
                if (mFadeTimer <= 0.0f) {
                    stopFade();
                } else {
                    fade = mFadeTimer / mFadeTime;
                    f32 dt = gFrameTime;
                    mFadeTimer = mFadeTimer - dt;
                }
            }

            if (mUnderwater) {
                idle = engine->mIdleLoopSoundBaseUnderwater;
                loop1 = engine->mEngineLoop1SoundBaseUnderwater;
                loop2 = engine->mEngineLoop2SoundBaseUnderwater;
            } else {
                idle = engine->mIdleLoopSoundBase;
                loop1 = engine->mEngineLoop1SoundBase;
                loop2 = engine->mEngineLoop2SoundBase;
            }

            if (idle) {
                mIdleVolume = groundEngineSoundGetIdleLoopVolume(engine, mPower, mSpeed);
                mIdlePitch = groundEngineSoundGetIdleLoopPitch(engine, mPower, mSpeed);
                if (mIdleVolume > 0.0f && !mIdleHandle) {
                    if (idle && idle->mHasLoop) {
                        mIdleHandle = soundPlay(idle, 'SVE5', 0, position, 0, 0, 0, 0);
                    }
                } else if (mIdleVolume <= 0.0f && mIdleHandle) {
                    soundHandleRelease(&mIdleHandle);
                }
                if (mIdleHandle) {
                    soundSetVoiceVolume(mIdleHandle, mIdleVolume);
                    soundVoiceSetPitch(mIdleHandle, mIdlePitch);
                }
                if (mFadeIdleHandle) {
                    soundSetVoiceVolume(mFadeIdleHandle, mIdleVolume * fade);
                    soundVoiceSetPitch(mFadeIdleHandle, mIdlePitch);
                }
            }
            if (loop1) {
                mEngineLoop1Volume = groundEngineSoundGetEngineLoop1Volume(engine, mPower, mSpeed);
                mEngineLoop1Pitch = groundEngineSoundGetEngineLoop1Pitch(engine, mPower, mSpeed);
                if (mEngineLoop1Volume > 0.0f && !mEngineLoop1Handle) {
                    if (loop1 && loop1->mHasLoop) {
                        mEngineLoop1Handle = soundPlay(loop1, 'SVE6', 0, position, 0, 0, 0, 0);
                    }
                } else if (mEngineLoop1Volume <= 0.0f && mEngineLoop1Handle) {
                    soundHandleRelease(&mEngineLoop1Handle);
                }
                if (mEngineLoop1Handle) {
                    soundSetVoiceVolume(mEngineLoop1Handle, mEngineLoop1Volume);
                    f32 ground = hitHeightOf(probe.mHit);
                    ground = probe.mHit.isHit() ? ground : -1.0f;
                    if (position->y > ground + engine->mEngineLoop1OffGroundHeight) {
                        f32 modifier = engine->mEngineLoop1OffGroundPitchModifier;
                        mEngineLoop1Pitch += modifier;
                    }
                    soundVoiceSetPitch(mEngineLoop1Handle, mEngineLoop1Pitch);
                }
                if (mFadeEngineLoop1Handle) {
                    soundSetVoiceVolume(mFadeEngineLoop1Handle, mEngineLoop1Volume * fade);
                    soundVoiceSetPitch(mFadeEngineLoop1Handle, mEngineLoop1Pitch);
                }
            }
            if (loop2) {
                mEngineLoop2Volume = groundEngineSoundGetEngineLoop2Volume(engine, mPower, mSpeed);
                mEngineLoop2Pitch = groundEngineSoundGetEngineLoop2Pitch(engine, mPower, mSpeed);
                if (mEngineLoop2Volume > 0.0f && !mEngineLoop2Handle) {
                    if (loop2 && loop2->mHasLoop) {
                        mEngineLoop2Handle = soundPlay(loop2, 'SVE7', 0, position, 0, 0, 0, 0);
                    }
                } else if (mEngineLoop2Volume <= 0.0f && mEngineLoop2Handle) {
                    soundHandleRelease(&mEngineLoop2Handle);
                }
                if (mEngineLoop2Handle) {
                    soundSetVoiceVolume(mEngineLoop2Handle, mEngineLoop2Volume);
                    f32 ground = hitHeightOf(probe.mHit);
                    ground = probe.mHit.isHit() ? ground : -1.0f;
                    if (position->y > ground + engine->mEngineLoop2OffGroundHeight) {
                        f32 modifier = engine->mEngineLoop2OffGroundPitchModifier;
                        mEngineLoop1Pitch += modifier;   // loop 1's pitch
                    }
                    soundVoiceSetPitch(mEngineLoop2Handle, mEngineLoop2Pitch);
                }
                if (mFadeEngineLoop2Handle) {
                    soundSetVoiceVolume(mFadeEngineLoop2Handle, mEngineLoop2Volume * fade);
                    soundVoiceSetPitch(mFadeEngineLoop2Handle, mEngineLoop2Pitch);
                }
            }
            if (groundEngineSoundHasCrossedGearChange(engine, mPower, mSpeed, mLastPower, mLastSpeed) && gear &&
                !gear->mHasLoop) {
                soundPlay(gear, 'SVE8', 0, position, 0, 0, 0, 0);
            }
            if (rumble) {
                mRumbleVolume = groundEngineSoundGetRumbleLoopVolume(engine, mPower, mSpeed);
                mRumblePitch = groundEngineSoundGetRumbleLoopPitch(engine, mPower, mSpeed);
                if (mRumbleSurface != -1) {
                    mRumbleVolume *= groundEngineSoundGetRumbleLoop(engine, mRumbleSurface)->mVolume;
                }
                if (mRumbleVolume > 0.0f) {
                    if (mRumbleSurface != surface && mRumbleHandle) {
                        soundHandleRelease(&mRumbleHandle);
                        mRumbleHandle = 0;
                        mRumbleSurface = -1;
                    }
                    if (!mRumbleHandle) {
                        if (rumble && rumble->mHasLoop) {
                            mRumbleHandle = soundPlay(rumble, 'SVE9', 0, position, 0, 0, 0, 0);
                        }
                        mRumbleSurface = surface;
                    }
                } else if (mRumbleHandle) {
                    soundHandleRelease(&mRumbleHandle);
                    mRumbleSurface = -1;
                }
                if (mRumbleHandle) {
                    if (position->y > 0.1f + probe.mHit.mPosition.y) {
                        soundSetVoiceVolume(mRumbleHandle, 0.0f);
                    } else {
                        soundSetVoiceVolume(mRumbleHandle, mRumbleVolume);
                    }
                    soundVoiceSetPitch(mRumbleHandle, mRumblePitch);
                }
            }
            if (wake) {
                if (!mWakeHandle && wake && wake->mHasLoop) {
                    mWakeHandle = soundPlay(wake, 'SVE:', 0, position, 0, 0, 0, 0);
                }
                f32 volume = 0.0f;
                if (mWakeHandle) {
                    f32 target = mUnderwater ? volume : mSpeed;
                    f32 delay = engine->mWakeDelayFactor;
                    mWake = target * (1.0f - delay) + mSpeed * delay;
                    f32 maxWake = engine->mSpeedForMaxWake;
                    volume = mWake / maxWake;
                    volume = clampByOd(volume, 0.0f, 1.0f);
                    soundSetVoiceVolume(mWakeHandle, volume);
                }
                if (mFadeWakeHandle) {
                    soundSetVoiceVolume(mFadeWakeHandle, volume * fade);
                }
            }
        }
    }
    mLastPower = mPower;
    mLastSpeed = mSpeed;
}

void cSurfaceVehicleSounds::updateTurret(const sVector4* position) {
    cSoundBase* turret;
    if (mpBase && (turret = mpBase->mTurretMovingSoundBase) != 0) {
        if (mTurretSpeed > 0.0f) {
            if (!mTurretHandle && turret && turret->mHasLoop) {
                mTurretHandle = soundPlay(turret, 'SVE;', 0, position, 0, 0, 0, 0);
            }
            if (mTurretHandle) {
                soundSetVoiceVolume(mTurretHandle, movingVolume(mTurretSpeed));
            }
        } else if (mTurretHandle) {
            soundHandleRelease(&mTurretHandle);
            mTurretHandle = 0;
        }
    }
}

void cSurfaceVehicleSounds::updateBarrel(const sVector4* position) {
    cSoundBase* barrel;
    if (mpBase && (barrel = mpBase->mBarrelMovingSoundBase) != 0) {
        if (mBarrelSpeed > 0.0f) {
            if (!mBarrelHandle && barrel && barrel->mHasLoop) {
                mBarrelHandle = soundPlay(barrel, 'SVE<', 0, position, 0, 0, 0, 0);
            }
            if (mBarrelHandle) {
                soundSetVoiceVolume(mBarrelHandle, movingVolume(mBarrelSpeed));
            }
        } else if (!mKeepBarrel && mBarrelHandle) {
            soundHandleRelease(&mBarrelHandle);
            mBarrelHandle = 0;
        }
    }
}

// an ease-out of five times the speed, clamped to 0..1
f32 cSurfaceVehicleSounds::movingVolume(f32 speed) {
    f32 t = speed * 5.0f;
    t = clampByOd(t, 0.0f, 1.0f);
    return 2.0f * t - t * t;
}

bool cSurfaceVehicleSounds::updateUnderwater(const sVector4* position) {
    if (position) {
        f32 water = gWorld->mWaterLevel;
        if (position->y < water - 2.0f) {
            mUnderwater = 1;
            return true;
        }
    }
    mUnderwater = 0;
    return false;
}
