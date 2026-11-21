// The table of the four controller state sets (cControllerStateSets) and the set in use: the index is chosen on the first request
// (the default 3, or 0 when the first player's flag is clear).
#include "game/net/cPlayerControllers.h"
#include "game/net/cPlayerControllerViewClass.h"
#include "game/cControllerStateSets.h"
#include "game/cControllerSetTable.h"

// the object behind the table (no member is touched); its constructor sets the two statics below
class cControllerStateTable {
public:
    cControllerStateTable();
    ~cControllerStateTable();

  u32 mReserved;
};

s32 gDefaultControllerSetIndex = 3;                   // the index a controller starts with
f32 gBindingHighRangeFrom = 100.0f;              // read through a pointer by cNetGame's tables
f32 gBindingHighRangeTo = 75.0f;               // and the rest of those tables' words (cSaveData's binding rows)
f32 gBindingLowRangeTo = 25.0f;
f32 gBindingHighWideRangeFrom = 100.0f;
char gBindingLowWideRangeTo[] = "B ";
void* gControllerStateSets[4] = {controllerStateSetGet0(), controllerStateSetGet1(), controllerStateSetGet2(), controllerStateSetGet3()};   // the sets by index
cControllerStateTable sControllerStateTable;
s32 gControllerStateSetIndex;                       // the index in use, -1 until the first request
s32 gControllerStateSetCount[2];                    // [0] is 4 after the constructor
u32 gBindingLowRangeFrom;                       // two more words the binding rows point to
u32 gBindingLowWideRangeFrom;

cControllerStateTable::cControllerStateTable() {
    gControllerStateSetCount[0] = 4;
    gControllerStateSetIndex = -1;
}

cControllerStateTable::~cControllerStateTable() {
}

extern "C" cControllerStateTable* controllerStateTableGetInstance() {
    return &sControllerStateTable;
}

extern "C" void* controllerStateSetGetCurrent() {
    if (gControllerStateSetIndex < 0) {
        gControllerStateSetIndex = gDefaultControllerSetIndex;
        if (!gPlayerControllers->mpPlayer[0]->mbCanUseCursor) {
            gControllerStateSetIndex = 0;
        }
    }
    controllerStateTableGetInstance();                      // result unused
    return controllerStateSetGetByIndex(gControllerStateSetIndex);
}

extern "C" void* controllerStateSetGetByIndex(int index) {
    return gControllerStateSets[index];
}
