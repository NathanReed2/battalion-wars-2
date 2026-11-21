// Chain of operations that turns the raw reading of a controller input into a control's value (0..100).
// One chain runs per binding: begin, up to five operations, end.
#ifndef GAME_CCONTROLFILTER_H
#define GAME_CCONTROLFILTER_H

#include "game/gtypes.h"
#include "game/sControlSlot.h"

class cControlFilter {
public:
    cControlFilter();
    ~cControlFilter();
    void begin(void*, sControlSlot*, int);                  // controller state, the control's slot, input code
    void end();
    void toAmount();
    void toInverseAmount();
    void toSquare();
    void toCube();
    void toInverseSquare();
    void maxIfInputAbove(int);
    void setIfInputZero(int, f32);
    void setOneIfInputBelow(int);
    void setIfInputAbove(int, f32);
    void average(int);
    void takeMax(int);
    void takeMin(int);
    void multiply(int);
    void multiplyInverse(int);
    void setRange(f32, f32);
    void rescale(f32, f32);
    void requireRelease();

    f32 normalised();
    void markChanged(f32);                                  // flags the slot when the value differs from its last output

  void* mpController;
  sControlSlot* mpSlot;
  f32 mValue;
  f32 mLow;
  f32 mHigh;
  u8 mbRequireRelease;
};

#endif
