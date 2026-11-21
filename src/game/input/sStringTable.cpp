// The string table (text entries loaded from a file) and its empty entry, with the static initialiser.
#include "game/cObject.h"
#include "game/net/cPlayerController.h"
#include "game/net/cOrderUnit.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/net/sVec2.h"
#include "game/cUnitGroupSelector.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/startup_calls.h"
#include "game/net/cObjectPoolList.h"
#include "game/net/cPlayerInput.h"
#include "game/findObject.h"
#include "game/cPlayerAim.h"
#include "game/cForwardToBottomActionVisitor.h"
#include "game/cStickInteractionState.h"
#include "game/cPointerInteractionState.h"
#include "game/cInteractionState.h"
#include "game/cStickAimGate.h"
#include "game/cPointerAimGate.h"
#include "game/cControllerSet2AimGate.h"
#include "game/cControllerSet1AimGate.h"
#include "game/cClearPickedMarksVisitor.h"
#include "game/cBoardRequestMessage.h"
#include "game/cAimPointerVisitor.h"
#include "game/cAimSearchVisitor.h"
#include "game/net/event_ids.h"
#include "game/net/cNetObjectMessage.h"
#include "game/cUnit.h"
#include "game/sPlayerSettingsValues.h"
#include "game/cBuildingImp.h"
#include "game/cAnimatedModel.h"
#include "game/cControlFilter.h"
#include "game/net/cControllerSlots.h"
#include "game/sU8Color.h"
#include "game/net/cAttackTargetOrderMessage.h"
#include "game/net/placement_new.h"
#include "game/sUnitGroup.h"
#include "game/kuju_ps.h"
#include "game/vec_ops.h"
#include "game/cWorld.h"
#include "game/sControlSlot.h"
#include "game/sAngleFollower.h"
#include "game/sAngleHistory.h"
#include "game/sChecksum.h"
#include "game/sWorldQueryRecord.h"
#include "game/sCollideGroups.h"
#include "game/cLevelSettings.h"
#include "game/gNoObject.h"
#include "game/cProbeHit.h"
#include "game/fastSqrt.h"
#include "game/sGUIState.h"
#include "game/net/sVec2.h"
#include "game/net/cGame.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cMissionData.h"
#include "game/cSmoothingFilter.h"
#include "game/physics_calls.h"
#include "game/net/cNetObject.h"
#include "game/cPhysicsObject.h"
#include "game/cFreelist.h"
#include "game/cUnitBase.h"
#include "game/net/relation_calls.h"
#include "game/sprite_calls.h"
#include "game/cGameFile.h"
#include "game/msl_math_calls.h"
#include "game/frame_time.h"
#include "revolution/WPAD.h"
#include "game/cTroop.h"
#include "game/sControllerStateSet.h"
#include "game/cCapturePoint.h"
#include "game/cSurfaceVehicle.h"
#include "game/cAirVehicle.h"
#include "game/cUnitGroupManager.h"
#include "game/net/cExitCarrierMessage.h"
#include "game/cSKUSpecificData.h"
#include "game/net/cCarrierAttackOrderMessage.h"
#include "game/cUnitCarrier.h"
#include "game/cBuilding.h"
#include "game/net/cStopAndGuardOrderMessage.h"
#include "game/net/cLandOrderMessage.h"
#include "game/net/cFollowObjectOrderMessage.h"
#include "game/net/cEnterCapturePointOrderMessage.h"
#include "game/net/cEnterVehicleOrderMessage.h"
#include "game/sFreelistSlot.h"
#include "game/cMemTag.h"
#include "game/cSprite.h"
#include "game/sSpriteBasetype.h"
#include "game/net/cWaitOrderMessage.h"
#include "game/sWorldEntry.h"
#include "game/cWeapon.h"
#include "game/cCamera.h"
#include "game/cGroundProbe.h"
#include "game/sWaterHit.h"
#include "game/cWaterVehicle.h"
#include "game/cDestroyableObject.h"
#include "game/sQuad.h"
#include "game/cOwnedDecal.h"
#include "game/cKeptDecal.h"
#include "game/ground_height_calls.h"
#include "game/cReflect.h"
#include "game/net/sProbe.h"
#include "game/scalar_ops.h"
#include "game/sStringTable.h"
#include "game/cHardwarePad.h"

sStringTable::sStringTable() {
    mpEntries = 0;
    mCount = 0;
    mFlag = 0;
}

sStringTable::~sStringTable() {
    stringTableFree(this);
}

extern "C" void stringTableFree(sStringTable* table) {
    if (table->mFlag) {
        arenaPopBlock(table->mFlag, 10);
        table->mFlag = 0;
        table->mpEntries = 0;
        table->mCount = 0;
    }
}

// the next word of a file, through a reader of its own
static inline u32 readWordOf(int file) {
    int reader = file;
    return chunkReadWordValue(&reader);
}

// a halfword stored little-endian, put in the machine's order
static inline void swapHalf(u16* p) {
    u8* c = reinterpret_cast<u8*>(p);
    *p = (c[1] << 8) | c[0];
}

// loads a string table file: the entry count and the data size from its header, the entries and their text
// (in the arena when the table has one, else from the heap) read in one block after a NUL; each entry's words are
// swapped, its text and name offsets made pointers into the block and its text's halfwords swapped. Zero when the
// file is missing
extern "C" int stringTableLoad(sStringTable* table, const char* directory, const char* name, u32 arena) {
    int done = 1;
    table->mFlag = arena;
    int file = openGameFile(directory, name, 1);
    if (file >= 0) {
        readWordOf(file);
        u32 count = readWordOf(file);
        u32 size = readWordOf(file) - 12;
        u8* data = static_cast<u8*>(table->mpEntries);
        if (!data) {
            u32 bytes = size + 1;
            if (table->mFlag) {
                data = static_cast<u8*>(arenaPushBlock(table->mFlag, bytes, 10));
            } else {
                data = static_cast<u8*>(heapAlloc(bytes, 1, 4));
            }
            table->mpEntries = data;
        }
        readGameFile(file, data, size);
        u32 base = reinterpret_cast<u32>(data) - 12;
        data[size] = 0;
        for (u32 i = 0; i < count; i++) {
            gameFileSwap14Words(&static_cast<sTextEntry*>(table->mpEntries)[i]);
            *reinterpret_cast<u32*>(&static_cast<sTextEntry*>(table->mpEntries)[i].mpText) += base;
            u16* c;
            for (int j = 0; *(c = (u16*)&static_cast<sTextEntry*>(table->mpEntries)[i].mpText[j]) != 0; j++) {
                swapHalf(c);
            }
            static_cast<sTextEntry*>(table->mpEntries)[i].mpVoiceBank += base;
            static_cast<sTextEntry*>(table->mpEntries)[i].mpVoiceFile += base;
            static_cast<sTextEntry*>(table->mpEntries)[i].mpSampleName += base;
        }
        closeGameFile(file);
        table->mCount = count;
    } else {
        done = 0;
    }
    return done;
}

#if BUILD_VERSION >= BW2_JP
// JP: an out-of-range index gives an empty text, not null
static inline const wchar_t* emptyText() { return L""; }
struct sEmptyText : sTextEntry {
    sEmptyText() { mpText = emptyText(); }
};
static sEmptyText sEmptyTextEntry;
#else
static sTextEntry sEmptyTextEntry;
#endif

extern "C" const wchar_t* stringTableGetEntryText(sStringTable* table, u32 index) {
    if (index < table->mCount) {
        return static_cast<sTextEntry*>(table->mpEntries)[index].mpText;
    }
    return sEmptyTextEntry.mpText;
}

extern "C" const sTextEntry* stringTableGetEntry(sStringTable* table, u32 index) {
    if (index < table->mCount) {
        return &static_cast<sTextEntry*>(table->mpEntries)[index];
    }
    return &sEmptyTextEntry;
}

extern "C" f32 textEntryGetShownSeconds(const sTextEntry* entry, s32 language) {
    switch (language) {
    case 0:
        return entry->mDurationEnglish;
    case 1:
        return entry->mDurationFrench;
    case 2:
        return entry->mDurationGerman;
    case 4:
        return entry->mDurationItalian;
    case 3:
        return entry->mDurationSpanish;
    case 5:
        return entry->mDurationJapanese;
    default:
        return entry->mDurationEnglish;
    }
}

// the static initialiser of the empty entry above
