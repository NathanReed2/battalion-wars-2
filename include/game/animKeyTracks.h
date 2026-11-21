// The functions of animKeyTracks.cpp that other files call.
#ifndef GAME_ANIMKEYTRACKS_H
#define GAME_ANIMKEYTRACKS_H

#include "game/gtypes.h"

struct cAnimationData;

struct sKeyTrack;

extern "C" {
void keyTrackSamplePose(sKeyTrack* track, u32 flags, f32* rotation, f32* position, f32 time);
void keyTrackSamplePosition(sKeyTrack* track, u32, f32* out, f32 time);
void keyTrackUnpackFirstPosition(sKeyTrack* track, f32* out);
void keyTrackUnpackLastPosition(sKeyTrack* track, f32* out);
cAnimationData* animationDataSetup(void* data);  // animation from its data
int animationRelease(void*);
}

#endif
