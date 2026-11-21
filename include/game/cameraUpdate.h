// The functions of cameraUpdate.cpp that other files call.
#ifndef GAME_CAMERAUPDATE_H
#define GAME_CAMERAUPDATE_H

#include "game/gtypes.h"

class cCamera;
class cClassDescriptor;
class cUnit;
struct sMatrix;
struct sVector4;

extern "C" {
const cClassDescriptor* unitCarrierGetClassDescriptor();
f32 cameraGetFirstFollowFraction(cCamera* camera);
f32 cameraGetSecondFollowFraction(cCamera* camera);
f32 cameraGetThirdFollowFraction(cCamera* camera);
f32 mathAcosFloat(f32 x);
sVector4* unitGetAimAngles(cUnit* unit);
u16 cameraGetFlags(cCamera* camera);
void cameraChaseAirVehicle(cCamera* camera, cUnit* unit);
void cameraChaseBuilding(cCamera* camera, cUnit* unit);
void cameraChaseCharacter(cCamera* camera, cUnit* unit);
void cameraChaseSurfaceVehicle(cCamera* camera, cUnit* unit);
void cameraSetSpeed(cCamera* camera, const sVector4* speed);
void cameraSetViewPlacement(cCamera* camera, const sMatrix* placement);
void cameraChaseCharacterAlt(cCamera* camera, cUnit* unit);
void cameraChaseOtherUnit(cCamera* camera, cUnit* unit);
void cameraChaseOtherUnitAlt(cCamera* camera, cUnit* unit);
f32 driverGetFrameRate();
void matrixCopy(sMatrix* dst, const sMatrix* src);
}

#endif
