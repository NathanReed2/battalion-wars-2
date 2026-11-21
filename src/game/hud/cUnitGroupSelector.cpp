// Start-up: the language files and the ESRB warning / strap screens read from Data/Startup (".btf.gz").
#define CUNITGROUPSELECTOR_PAGE_SOURCE_DTORS_LATE
#include "game/cArmyPageSource.h"
#pragma sym on
#include "game/cUnitGroupSelector.h"
#include "game/startup_calls.h"
#include "game/turn_rate.h"
#include "game/cPageItem.h"
#include "game/cHUDWidgetItem.h"
#include "game/cArmyPageSource.h"
#include "game/cUnit.h"
#include "game/cHUD.h"
#include "game/net/cGame.h"
#include "game/net/cPlayerController.h"
#include "game/fastSqrt.h"
#include "game/scalar_ops.h"
#include "game/gNoObject.h"

// (cHUDUnitSelector defines the id as an int)
extern "C" cHUDWidgetItem* hudMakeWidget(cHUDUnitSelector*, cPageRef, int, s8, void*);

inline f32 Min(f32 a, f32 b) {
    return a <= b ? a : b;
}

inline f32 Max(f32 a, f32 b) {
    return a >= b ? a : b;
}

inline f32 Abs(f32 x) {
    return __fabsf(x);
}

inline f32 sign(f32 x) {
    return x < 0.0f ? -1.0f : 1.0f;
}

// turning towards the target: speed up, but never past the rate that still stops in time,
// sqrt(2 * accel * frame rate * |error|)
static inline f32 rateTowardsTarget(f32 error, f32 absError, f32 rate, f32 accel) {
    f32 frameRate = gFrameRate;
    f32 accelPerFrame = 2.0f * accel * frameRate;
    f32 stopRate = accelPerFrame * absError;
    f32 rateSq = rate * rate;
    if (rateSq >= stopRate) {
        accel = rate - accel * sign(error);
    } else {
        accel = accel * sign(error) + rate;
        if (accel * accel > stopRate) {
            accel = sign(error) * squareRoot(stopRate);
        }
    }
    return accel;
}

extern "C" f32 turnRateStep(f32 error, f32 rate, f32 accel, f32 maxRate, int snap) {
    f32 absError = Abs(error);
    if (absError > 0.017453292f && snap == 0) {
        f32 zero = 0.0f;
        if (rate * error >= zero) {
            accel = rateTowardsTarget(error, absError, rate, accel);
        } else if (Abs(rate) < accel) {
            accel = zero;
        } else {
            accel = rate - accel * sign(rate);
        }
        f32 limit = absError * gFrameRate;
        rate = maxByDifference(Min(accel, limit), -limit);
    } else if (rate) {
        if (rate < 0.0f) {
            rate = rate + minByDifference(accel, -rate);
        } else {
            rate = rate - Min(accel, rate);
        }
    }
    return clampByNamedDifferences(rate, -maxRate, maxRate);
}

cUnitGroupSelector::cUnitGroupSelector(cPlayerController* controller)
    : mpItem1(0), mSource1(), mpItem2(0), mSource2(), mPage(), mPage2(), mSelectedSlot(0) {
    mpController = controller;
    reset();
}

void cUnitGroupSelector::reset() {
    mpHUD = 0;
    mpEntity = 0;
    mBuilt = false;
    mpSelected = 0;
    mCount = 0;
    mEnabled = true;
    mScrollOffset = 0;
    mFlag276 = false;
    mFlag277 = false;
    mDirty = false;
    mPageCount = 0;
    for (u32 i = 0; i < 36; i++) {
        mSlots[i].mpItem = 0;
        mSlots[i].mBinding.clear();
        mIds[i] = -1;
    }
    mpItem1 = 0;
    mSource1.clear();
    mpItem2 = 0;
    mSource2.clear();
    mPage.release();
    mPage2.release();
}

// makes the HUD entity's widgets from the page
void cUnitGroupSelector::build() {
    cPageRef page;       // never assigned; released at both exits
    mpHUD = hudGetByPlayerIndex(mpController->mPlayerIndex);
    mpEntity = mpHUD->getUnitSelector();
    if (mpEntity == 0) {
        mBuilt = false;
        return;
    }
    int kind = hudEntityGetSelectedWidgetGroupType(mpEntity);
    s8 mode = hudGetSelectedWidgetType(mpEntity);
    hudClearWidgets(mpEntity);
    collectSlots();
    createSlotItems();
    gGame.mpPageManager->collect();
    createItem2();
    gGame.mpPageManager->collect();
    createItem1();
    gGame.mpPageManager->collect();
    hideUnusedSlots();
    mScrollOffset = 0;
    mBuilt = true;
    hudSelectItemByCursor(mpEntity);
    if (mode != 2) {
        hudSelectLastWidgetOfKind(mpEntity, kind);
    }
}

void cUnitGroupSelector::createSlotItems() {
    cPageRef page;
    for (int i = 0; i < mCount; i++) {
        page = createPage(&mSlots[i].mBinding, &mPage);
        mSlots[i].mpItem = hudMakeWidget(mpEntity, page, 0, mSlots[i].mBinding.mId, mSlots[i].mBinding.mValue);
    }
}

void cUnitGroupSelector::createItem2() {
    mPage2 = createPage(&mSource2, &mPage);
    mpItem2 = hudMakeWidget(mpEntity, mPage2, 2, -2, 0);
}

void cUnitGroupSelector::createItem1() {
    cPageRef page;
    if (mpController->mpOwnUnit) {
        page = createPage(&mSource1, &mPage);
        mpItem1 = hudMakeWidget(mpEntity, page, 1, -3, 0);
    }
}

// one slot per distinct item id of the page, sorted by id (bubble sort)
void cUnitGroupSelector::collectSlots() {
    cPageItem* item;
    void* value;
    sPageEntry* entry;
    sBindingSlot* slot;
    mCount = 0;
    slot = mSlots;
    for (u32 i = 0; i < 36; i++, slot++) {
        slot->mBinding.clear();
    }
    for (entry = mPage.mp->mSecondary.mpFirst; entry != mPage.mp->mSecondary.mpEnd;
         entry = (sPageEntry*)(sPoolRing::nodeOf(entry)->mpNext + 1)) {
        item = entry->mpItem;
        if (!hasSlot(item->getGroupType())) {
            value = item->getInfo()->mUnitSprite;
            slot = &mSlots[mCount++];
            slot->mBinding.set(item->getGroupType(), value);
        }
    }
    cUnitTypePageSource temp;
    bool swapped = true;
    for (int pass = 0; pass < mCount && swapped; pass++) {
        swapped = false;
        for (int j = 0; j < mCount - 1; j++) {
            int next = j + 1;
            if (mSlots[next].mBinding.mId < mSlots[j].mBinding.mId) {
                swapped = true;
                temp = mSlots[j].mBinding;
                mSlots[j].mBinding = mSlots[next].mBinding;
                mSlots[j + 1].mBinding = temp;
            }
        }
    }
}

void cUnitGroupSelector::hideUnusedSlots() {
    for (u32 i = 0; i < mCount; i++) {
        if (!hasId(mSlots[i].mBinding.mId)) {
            mSlots[i].mpItem->mpWidget->startFlash(1);
            hudSetSelectionActive(mpEntity, 1);
        }
    }
}

bool cUnitGroupSelector::hasId(u8 id) {
    for (u32 i = 0; i < 36; i++) {
        if (id == mIds[i]) {
            return true;
        }
    }
    return false;
}

s8 cUnitGroupSelector::findSlot(u8 id) {
    for (u32 i = 0; i < mCount; i++) {
        if (id == mSlots[i].mBinding.mId) {
            return i;
        }
    }
    return -1;
}

// once per frame for each local player
void cUnitGroupSelector::update() {
    if (mEnabled || mDirty) {
        cArmyPageSource army(mpController->mArmy);
        mPage = createPage(&army, 0);
        if (!mBuilt) {
            build();
        }
        updateItems();
        gGame.mpPageManager->collect();
    }
    if (mDirty) {
        mDirty = false;
    }
    mPageCount = mPage.mp->mSecondary.getUsed();
    mFlag276 = false;
    mFlag277 = false;
    mFlag278 = false;
}

void cUnitGroupSelector::disable() {
    mEnabled = false;
}

void cUnitGroupSelector::enable() {
    mEnabled = true;
}

void cUnitGroupSelector::updateItems() {
    updateSlotItems();
    updateItem2();
    updateItem1();
}

void cUnitGroupSelector::updateSlotItems() {
    refreshIds();
    if (mCount != 0) {
        cPageRef page;
        for (int i = 0; i < mCount; i++) {
            if (mSlots[i].mpItem->mpWidget->mFlag39 == 0 || mDirty) {
                page = createPage(&mSlots[i].mBinding, &mPage);
                hudEntityFillItemFromUnitSet(mpEntity, mSlots[i].mpItem, page);
            }
        }
    }
}

void cUnitGroupSelector::updateItem2() {
    mPage2 = createPage(&mSource2, &mPage);
    hudEntityFillItemFromUnitSet(mpEntity, mpItem2, mPage2);
}

void cUnitGroupSelector::updateItem1() {
    cPageRef page;
    if (mpController->mpOwnUnit) {
        page = createPage(&mSource1, &mPage);
        hudEntityFillItemFromUnitSet(mpEntity, mpItem1, page);
    }
}

void cUnitGroupSelector::refreshIds() {
    u32 count = mCount;
    for (int i = 0; i < 36; i++) {
        mIds[i] = mSlots[i].mBinding.mId;
    }
    collectSlots();
    if (count != mCount) {
        build();
        return;
    }
    for (u32 i = 0; i < mCount; i++) {
        if (findSlot(mIds[i]) == -1) {
            build();
        }
    }
}

void cUnitGroupSelector::shutdown() {
    if (mpEntity) {
        hudClearWidgets(mpEntity);
    }
    reset();
    mBuilt = false;
}

cObjectIdRef cUnitGroupSelector::getSelectedId() const {
    cObjectIdRef id;
    if (mpSelected) {
        id.mValue = mpSelected->mId;
    } else {
        id.mValue = gNoObject[0];
    }
    return id;
}

// passes on the position, which widgetFindNearestUnit reads as a vector
cUnit* cUnitGroupSelector::queryTarget(const void* position) {
    return widgetFindNearestUnit(mpEntity->mpHandle->mpTarget, (const sVector4*)position);
}

int cUnitGroupSelector::findPrompt(int id) {
    if (id == -2) {
        return widgetCountMarkers(mpItem2->mpWidget);
    }
    for (int i = 0; i < 36; i++) {
        if (id == mSlots[i].mBinding.mId && mSlots[i].mpItem->mpWidget) {
            return widgetCountMarkers(mSlots[i].mpItem->mpWidget);
        }
    }
    return 0;
}

void cUnitGroupSelector::setSelected(cUnit* unit, bool notify) {
    if (!unit || !unitIsActive(unit) || !unitIsCommandable(unit)) {
        return;
    }
    if (mpSelected) {
        mpSelected->mPromptSelected = 0;
    }
    mpSelected = unit;
    unit->mPromptSelected = 1;
    if (notify) {
        hudSelectWidgetOfUnitKind(mpEntity, unit);
    }
}

void cUnitGroupSelector::clearSelected() {
    if (mpSelected) {
        mpSelected->mPromptSelected = 0;
        mpSelected = 0;
    }
}

s8 cUnitGroupSelector::getKind() {
    return hudEntityGetSelectedWidgetGroupType(mpEntity);
}

s8 cUnitGroupSelector::getMode() {
    return hudGetSelectedWidgetType(mpEntity);
}

s8 cUnitGroupSelector::getTargetFlag() {
    return hudGetSelectedWidgetFlag(mpEntity);
}

void cUnitGroupSelector::startFeedback(int mode) {
    cHUD* hud = hudGetByPlayerIndex((s8)hudGetPlayerIndex(mpEntity)); // the caller sign-extends the returned word
    if (hud) {
        if (mode == 3 || mode == 4) {
            if (!findPrompt(getKind()) || getMode() == 2) {
                return;
            }
        }
        hudPlaySoundAtCamera(hud, 2, 0, 0);
    }
}

int cUnitGroupSelector::sendKind3(s8 a, s8 b, s8 c, s8 d, bool feedback) {
    if (feedback) {
        startFeedback(3);
    }
    return mpEntity->onButton(3, a, b, c, d);
}

int cUnitGroupSelector::sendKind4(s8 a, s8 b, s8 c, s8 d, bool feedback) {
    if (feedback) {
        startFeedback(4);
    }
    return mpEntity->onButton(4, a, b, c, d); // tests the result
}

// called directly with an argument that the body ignores
int cUnitGroupSelector::getZeroA(bool) {
    return 0;
}

// called directly with an argument that the body ignores
int cUnitGroupSelector::getZeroB(bool) {
    return 0;
}

void cUnitGroupSelector::sendKind1(s8 a, s8 b) {
    if (mpEntity->onButton(1, a, b, 0, 0)) {
        startFeedback(1);
    }
}

void cUnitGroupSelector::sendKind2(s8 a, s8 b) {
    if (mpEntity->onButton(2, a, b, 0, 0)) {
        startFeedback(2);
    }
}

void cUnitGroupSelector::sendKind0(s8 a, s8 b) {
    if (mpEntity->onButton(0, a, b, 0, 0)) {
        startFeedback(0);
    }
}

void cUnitGroupSelector::showCurrent() {
    cPageRef page;
    s8 index = findSlot(getKind());
    if (index > -1) {
        sBindingSlot* slot = &mSlots[index];
        page = createPage(&slot->mBinding, &mPage);
        hudEntityFillItemFromUnitSet(mpEntity, slot->mpItem, page);
    }
    startIfEnabled();
}

void cUnitGroupSelector::setFlag276(bool on) {
    mFlag276 = on;
    hudEntityFlashAttackOrder(mpEntity);
    flash__12cHUDReticuleFv(mpHUD->mpReticule);
}

void cUnitGroupSelector::setFlag277(bool on) {
    mFlag277 = on;
    hudEntityFlashCallOrder(mpEntity);
}

void cUnitGroupSelector::setFlag278(bool on) {
    mFlag278 = on;
    hudEntityFlashMoveOrder(mpEntity);
}

void cUnitGroupSelector::startIfEnabled() {
    if (!mEnabled) {
        hudEntitySelectFirstOfShownArmy(mpEntity);
        mDirty = true;
    }
}

cPageRef cUnitGroupSelector::createPage(cPageSource* source, cPageRef* parent) {
    return gGame.mpPageManager->createPage(source, parent);
}

// The inline members of the page sources, defined after their users: each copy comes out at its
// definition (the constructors name them before)
inline sBindingSlot::sBindingSlot() {
    mpItem = 0;
    mBinding.clear();
}

inline cUnitTypePageSource::~cUnitTypePageSource() {
}

inline sBindingSlot::~sBindingSlot() {
}

inline cPlayerCarrierPageSource::~cPlayerCarrierPageSource() {
}

inline void cPageSource::clear() {
}

inline cUncarriedPageSource::~cUncarriedPageSource() {
}

inline void cPageSource::prepare() {
}
