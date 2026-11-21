// 32 samples and an output, cleared by reset(), plus three triangular weight kernels built once.
// Nothing reads the samples, the output or the kernels.
#ifndef GAME_CSMOOTHINGFILTER_H
#define GAME_CSMOOTHINGFILTER_H

#include "game/gtypes.h"

class cSmoothingFilter {
public:
    cSmoothingFilter();
    ~cSmoothingFilter() {}
    void reset();
    static void buildKernels();

  f32 mSamples[32];
  f32 mOutput;
  int mbEnabled;              // set to 1 by the constructor; unused
};

extern "C" cSmoothingFilter* __dt__16cSmoothingFilterFv(cSmoothingFilter* self, int deleteFlag);    // the destructor with its delete flag

#endif
