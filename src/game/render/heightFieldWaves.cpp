// The height field's wave coefficients, read by heightFieldStepWaves.
#include "game/gtypes.h"

f32 gWaterSimTimeStep = 0.1f;   // the time step
f32 gWaterSimCellSize = 0.5f;   // the cell size
f32 gWaterSimDamping = 0.1f;   // the damping
f32 gWaterSimWaveSpeed = 0.3f;   // the wave speed
f32 gWaterSimNeighbourSkew = 0.1f;   // the skew of the up / down neighbours' weights
f32 gWaterSimNeighbourWeight = 0.575f; // their weight
