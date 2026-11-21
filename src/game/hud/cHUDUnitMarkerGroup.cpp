// The HUD widgets that mark groups of units: the manager of their marker lists, the widget base (cHUDUnitMarkerGroup) with its two
// subclasses (cHUDUncarriedMarkerGroup, cHUDPlayerUnitMarkerGroup), and the marker (cHUDUnitMarker) with its pool list (cHUDUnitMarkerPoolList). The target markers
// and army colours are in their own file.
#include "game/cHUDUnitMarkerManager.h"
#include "game/cHUDPlayerUnitMarkerGroup.h"
#include "game/cHUDUncarriedMarkerGroup.h"
#include "game/cUnit.h"
#include "game/cBuildingImp.h"
#include "game/cUnitBase.h"
#include "game/cHUD.h"
#include "game/cSprite.h"
#include "game/cUnitGroupSelector.h"
#include "game/sU8Color.h"
#include "game/frame_time.h"
#include "game/net/placement_new.h"
#include "game/net/cGame.h"
#include "game/net/cPlayerController.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cMissionData.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cOrderUnit.h"
#include "game/net/lobby_calls.h"
#include "game/msl_math_calls.h"
#include "game/kuju_ps.h"
#include "game/sHeapArena.h"
#include "game/fastSqrt.h"
#include "game/startup_calls.h"
#include "game/cFontTable.h"
#include "game/engine_unit_calls.h"
#include "game/cCapturePoint.h"
#include "game/cHUDTutorial.h"
#include "game/cSeatList.h"
#include "game/cUnitHolder.h"
#include "game/gNoObject.h"
#include "game/cWaterVehicle.h"
#include "game/cWaterVehicleBase.h"
#include "game/cBuildingImpBase.h"
#include "game/cDestroyableMaterial.h"
#include "game/net/cNetObject.h"
#include "game/cViewer.h"
#include "game/vec_ops.h"
#include "game/scalar_ops.h"
#include "MSL/cmath"
#include "game/hudTargetMarker.h"
#include "game/cHUDUnitMarkerGroup.h"
#include "game/cHUDControllerScreenPage.h"
#include "game/hudUnitIcons.h"
#include "game/cFont.h"

#pragma explicit_zero_data on

f32 gMarkerBlinkScale = 1.0f;    // the blink's scale (slot 39)
f32 gPlayerIconBlinkScale = 1.0f;    // the scale of the blink over the player's icon
f32 gMissileWarningFlashAngle = 0.0f;    // the angle of the missile warning flash
f32 gHitFlashAngle = 0.0f;    // and of the hit flash
f32 gOwnUnitElementAngle = 0.0f;    // the angle of the own unit's element
f32 gMarkerBuildingScale = 0.6f;    // the scale of the building's sprite

class cStrategicInstallation;

extern "C" {
int unitFindFirstActionAnswer(void* unit, int* out, int flag);
int unitIsCommandedByLocalPlayer(cPlayerControllers* root, cUnit* unit);
int sprintf(char* buffer, const char* format, ...);
}

extern s32 gDrawLayerCount;                                // number of draw layers

extern s32 gViewSplitMode;                                // split mode of the views

extern f32 gBarColourScaleR, gBarColourScaleG, gBarColourScaleB, gBarColourScaleA;   // cHUDControllerScreenPage: the health bar's colour scale

extern f32 gGameTime;                                // game time (seconds)

extern u8 kColourByteRed[4];                              // the missile warning flash's colour at warning fraction 0

extern u8 kColourByteYellow[4];                              // and at none

extern const sVec2 kVec2Zero;

// where the two arrows sit from the box (slots 48, 49: x to either side, y below)
extern const sVec2 sArrowOffset;

const sVec2 sArrowOffset = {17.0f, -25.0f};

// the HUD sprites of the army markers
extern const int sHudMarkerWidgetIds[8];

const int sHudMarkerWidgetIds[8] = {0xDA, 0xDB, 0xDC, 0xDD, 0xDE, 0xE5, 0xDF, 0};

// the manager of the marker lists
cHUDUnitMarkerManager* gHUDUnitMarkerManager;

static inline f32 clampLow(f32 x, f32 lo) {
    f32 d = x - lo;
    return d >= 0.0f ? x : lo;
}

// the next / previous element of a pool list (the node sits in front of the element)
static inline cHUDUnitMarker* nextMarker(cHUDUnitMarker* marker) {
    return (cHUDUnitMarker*)(sPoolRing::nodeOf(marker)->mpNext + 1);
}

static inline cHUDUnitMarker* prevMarker(cHUDUnitMarker* marker) {
    return (cHUDUnitMarker*)(sPoolRing::nodeOf(marker)->mpPrev + 1);
}

// the controller of the local player of a HUD (both players collapse to 0 in a network game)
static inline cPlayerController* localController(cHUDUnitMarkerGroup* widget) {
    return (cPlayerController*)gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : widget->mpHUD->mHUDNumber];
}

// the cursor state of the local player of a HUD (both players collapse to 0 in a network game)
static inline cUnitGroupSelector* localCursor(cHUDUnitMarkerGroup* widget) {
    cPlayerController* controller = (cPlayerController*)gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : widget->mpHUD->mHUDNumber];
    return reinterpret_cast<cUnitGroupSelector*>(controller->mpCursorState);
}

// ---- cHUDUnitMarkerManager: the manager of the marker lists ----

// slot size rounded up to the list's alignment; read through the base class
static inline u32 strideOf(cFixedPoolListBase* list, u32 size) {
    return (size + list->mAlignment) & ~list->mAlignment;
}

// the element behind a node (the rings' begin / end pointers are elements)
static inline void* elementOf(sPoolNode* node) {
    return node + 1;
}

// cFixedPoolListBase::create (inline in cPageManager) with the HUD's memory tag: count nodes of size bytes, all free.
static inline void markerPoolCreate(cHUDUnitMarkerPoolList* list, int count, u32 size) {
    u32 stride;
    sPoolNode* freeRing;
    sPoolNode* first;
    sPoolNode* used;
    list->mAlignment = 0x10;
    list->mElementSize = strideOf(list, sizeof(sPoolNode) + size);
    u32 bytes = count * list->mElementSize;
    heapAlignTop(0x10, gLevelTag.mValue, 10);
    list->mpNodes = (sPoolNode*)operator new[](bytes, gLevelTag, 1);
    char* block = (char*)list->mpNodes;
    int i = 0;
    sPoolNode* node = 0;
    while (i < count) {
        node = (sPoolNode*)block;
        if (node) {
            stride = list->mElementSize;
            node->mpNext = (sPoolNode*)(block + stride);
            node->mpPrev = (sPoolNode*)(block - stride);
            node->mpOwner = list;
            node->mSize = size;
        }
        i++;
        block += list->getElementSize();
    }
    freeRing = &list->mRing.mFree;
    first = list->mpNodes;
    list->mRing.mFree.mpNext = first;
    list->mRing.mFree.mpPrev = node;
    first->mpPrev = freeRing;
    list->mRing.mFree.mpPrev->mpNext = freeRing;
    used = &list->mRing.mUsed;
    used->mpNext = used;
    used->mpPrev = used;
    void* begin = elementOf(used);
    list->mRing.mpBegin = begin;
    list->mRing.mpEnd = begin;
    list->mTotal = count;
    list->mCount = 0;
}

// 36 lists of 50 markers, none taken
cHUDUnitMarkerManager::cHUDUnitMarkerManager() {
    gHUDUnitMarkerManager = this;
    for (int i = 0; i < 36; i++) {
        markerPoolCreate(&mLists[i], 50, sizeof(cHUDUnitMarker));
        mUsed[i] = 0;
    }
}

// ---- cHUDUnitMarkerPoolList: the pool list of the markers, and the manager's lists ----

cHUDUnitMarkerPoolList::cHUDUnitMarkerPoolList() {
    clear();
}

cHUDUnitMarkerPoolList::~cHUDUnitMarkerPoolList() {
    if (mpNodes) {
        deleteAll();
    }
}

void cHUDUnitMarkerPoolList::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        cHUDUnitMarker* element = (cHUDUnitMarker*)mRing.mpBegin;
        delete element;
    }
}

cHUDUnitMarker::~cHUDUnitMarker() {
}

u32 cHUDUnitMarkerPoolList::getElementSize() {
    return mElementSize;
}

cHUDUnitMarkerManager::~cHUDUnitMarkerManager() {
    for (int i = 0; i < 36; i++) {
        mLists[i].deleteAll();
        mUsed[i] = 0;
    }
    gHUDUnitMarkerManager = 0;
}

void cHUDUnitMarkerManager::create() {
    if (!gHUDUnitMarkerManager) {
        gHUDUnitMarkerManager = new cHUDUnitMarkerManager;
    }
}

void cHUDUnitMarkerManager::destroy() {
    if (gHUDUnitMarkerManager) {
        delete gHUDUnitMarkerManager;
        gHUDUnitMarkerManager = 0;
    }
}

extern "C" int markerManagerFindFreeIndex(cHUDUnitMarkerManager* manager) {
    for (int i = 0; i < 36; i++) {
        if (!manager->mUsed[i]) {
            return i;
        }
    }
    return -1;
}

extern "C" int markerManagerFindListIndex(cHUDUnitMarkerManager* manager, cHUDUnitMarkerPoolList* list) {
    for (int i = 0; i < 36; i++) {
        if (&manager->mLists[i] == list) {
            return i;
        }
    }
    return -1;
}

extern "C" cHUDUnitMarkerPoolList* markerManagerTakeList(cHUDUnitMarkerManager* manager) {
    int index = markerManagerFindFreeIndex(manager);
    if (index != -1) {
        manager->mUsed[index] = 1;
        return &manager->mLists[index];
    }
    return 0;
}

extern "C" void markerManagerGiveBackList(cHUDUnitMarkerManager* manager, cHUDUnitMarkerPoolList* list) {
    int index = markerManagerFindListIndex(manager, list);
    if (index != -1) {
        manager->mLists[index].deleteAll();
        manager->mUsed[index] = 0;
    }
}

// ---- cHUDUnitMarkerGroup: the widget base ----

// takes a marker list from the manager; hudMakeWidget makes the widgets
cHUDUnitMarkerGroup::cHUDUnitMarkerGroup(sWidgetLayout* layout, cHUD* hud, int a, int b)
    : mpSelected(0), mFrameBounds(0), mFrameBoundsMin(kVec2Zero), mFrameBoundsMax(kVec2Zero), mbFrameHovered(0) {
    mpList = 0;
    mpList = markerManagerTakeList(gHUDUnitMarkerManager);
    mFlag39 = 0;
    mpLayout = layout;
    mpHUD = hud;
    mbKeepOnScreen = 0;
    mbSelected = 0;
    mTimer = 0.0f;
    mCount = 0;
    mKind = a;
    mbHidden = 0;
    mWidgetKind = 0;
    mpBoxSprite = b;
    mShakeTimer = 0.0f;
    mShakeOffsetY = 0.0f;
    mPulseTimer = 0.0f;
    mPulseScale = 1.0f;
    mState = 0;
    mBlinkTimer = 1.5f;
    mpOwnUnit = 0;
    mbFlashAttackOrder = 0;
    mbFlashCallOrder = 0;
    mbFlashMoveOrder = 0;
    mpEntity = hud->getUnitSelector();
    mSelectFade = 0.0f;
    mArrowScale = 0.6f;
    mFrameAlpha = 255.0f;
    mColumn = -1;
    mPrevColumn = -1;
    mScaleFactor = 1.0f;
    mpSkipSprite = 0;
}

cHUDUnitMarkerGroup::~cHUDUnitMarkerGroup() {
    markerManagerGiveBackList(gHUDUnitMarkerManager, mpList);
}

// the units a widget marks: a set that holds a ring of nodes whose elements each hold a unit
struct sUnitNode {
  u8 pad_0[4];
  cUnit* mpUnit;
};

struct sUnitRing {
  u8 pad_0[8];
  sUnitNode* mpBegin;
    sUnitNode* mpEnd;
};

struct sUnitSet {
  sUnitRing* mpRing;
};

static inline sUnitNode* nextNode(sUnitNode* node) {
    return (sUnitNode*)(sPoolRing::nodeOf(node)->mpNext + 1);
}

extern "C" cHUDUnitMarkerGroup* markerWidgetFillFromUnitSet(cHUDUnitMarkerGroup* widget, sUnitSet* set) {
    widget->mpList->deleteAll();
    widget->mCount = 0;
    if (set->mpRing) {
        for (sUnitNode* node = set->mpRing->mpBegin; node != set->mpRing->mpEnd; node = nextNode(node)) {
            if (!unitIsCommandedByLocalPlayer(gPlayerControllers, node->mpUnit)) {
                new (widget->mpList->alloc(0x80)) cHUDUnitMarker(node->mpUnit, widget->mpLayout, widget->mpHUD);
                widget->mCount++;
            }
        }
    }
    widget->mpSelected = (cHUDUnitMarker*)widget->mpList->mRing.mpBegin;
    return widget;
}

void cHUDUnitMarkerGroup::update() {
    copyMarkerLayout();
    updateMarkers();
    updateAnimations();
    updateHideTimer();
    markerGroupPostUpdate(this);
}

extern "C" void markerGroupPostUpdate(cHUDUnitMarkerGroup*) {
}

void cHUDUnitMarkerGroup::updateMarkers() {
    layoutMarkers(0);
    for (cHUDUnitMarker* marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        marker->mPromptSelected = marker->mpUnit->mPromptSelected;
        marker->step();
    }
}

extern "C" cUnit* widgetFindNearestUnit(cHUDUnitMarkerGroup* widget, const sVector4* position) {
    cHUDUnitMarker* marker;
    cUnit* nearest = 0;
    f32 best = 3.402823466e+38f;
    for (marker = (cHUDUnitMarker*)widget->mpList->mRing.mpBegin; marker != ((volatile sPoolRing*)&widget->mpList->mRing)->mpEnd; marker = nextMarker(marker)) {
        cUnit* unit = marker->mpUnit;
        sVector4 diff = psSub3Pairs(unit->mPosition, *position);
        f32 distance = psLengthSq3(&diff);
        if (!nearest || distance < best) {
            nearest = unit;
            best = distance;
        }
    }
    return nearest;
}

void cHUDUnitMarkerGroup::updateAnimations() {
    slidePosition();
    updateShake();
    updatePulse();
    updateFlash();
    updateSelectTimer();
    updateFrameScale();
}

// the 2D steps of the widgets' screen positions, by value
static inline sVec2 vec2Sub(const sVec2& a, const sVec2& b) {
    sVec2 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    return r;
}

static inline sVec2 vec2Add(const sVec2& a, const sVec2& b) {
    sVec2 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}

// vec2Add with b by value (copied by words into the parameter)
static inline sVec2 vec2AddCopy(const sVec2& a, sVec2 b) {
    sVec2 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}

static inline sVec2 vec2Scale(const sVec2& v, f32 s) {
    sVec2 r;
    r.x = v.x * s;
    r.y = v.y * s;
    return r;
}

static inline f32 vec2LengthSq(const sVec2& v) {
    return v.x * v.x + v.y * v.y;
}

static inline f32 vec2Length(const sVec2& v) {
    return squareRoot(v.x * v.x + v.y * v.y);
}

// the shown position moves towards the wanted one at ten times the distance a second,
// kept by slot 42 from passing it
void cHUDUnitMarkerGroup::slidePosition() {
    sVec2 pos = *getShownPosition();
    sVec2 target = *getTargetPosition();
    sVec2 diff = vec2Sub(target, pos);
    f32 distance = vec2Length(diff);
    f32 speed = distance / 0.1f;
    f32 zero = 0.0f;
    f32 dt = gFrameTime;
    f32 step = speed * dt;
    if (zero != distance) {
        f32 lengthSq = diff.x * diff.x + diff.y * diff.y;
        f32 length = psSqrtNewton(lengthSq);
        if (length > 1e-6f) {
            f32 inverse = 1.0f / length;
            diff.x *= inverse;
            diff.y *= inverse;
        } else {
            diff.y = 0.0f;
            diff.x = 0.0f;
        }
        diff = vec2Scale(diff, step);
        pos.x += diff.x;
        pos.y += diff.y;
        clampToLimit(&pos, &target, &diff);
        mPosB = pos;
    }
}

void cHUDUnitMarkerGroup::updateFrameScale() {
    if (mColumn == mpEntity->mColumnCount - 1) {
        mScaleFactor = 1.1f;
    } else {
        mScaleFactor = 1.0f;
    }
}

// moves pos back to limit on the axes where it passed it in the direction of dir
void cHUDUnitMarkerGroup::clampToLimit(sVec2* pos, const sVec2* limit, const sVec2* dir) {
    if (dir->x > 0.0f) {
        if (pos->x > limit->x) {
            pos->x = limit->x;
        }
    } else if (pos->x < limit->x) {
        pos->x = limit->x;
    }
    if (dir->y > 0.0f) {
        if (pos->y > limit->y) {
            pos->y = limit->y;
        }
    } else if (pos->y < limit->y) {
        pos->y = limit->y;
    }
}

void cHUDUnitMarkerGroup::updateHideTimer() {
    if (mFlag39) {
        f32 step = gFrameTime;
        mTimer -= step;
        if (mTimer < 0.0f) {
            hide();
            mTimer = 0.0f;
        }
    }
}

// every marker gets the layout's eight pairs
void cHUDUnitMarkerGroup::copyMarkerLayout() {
    for (cHUDUnitMarker* marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        sVec2 pair0 = mpLayout->mMarkerPairs[0];
        marker->mLayoutPairs[0] = pair0;
        sVec2 pair1 = mpLayout->mMarkerPairs[1];
        marker->mLayoutPairs[1] = pair1;
        sVec2 pair2 = mpLayout->mMarkerPairs[2];
        marker->mLayoutPairs[2] = pair2;
        sVec2 pair3 = mpLayout->mMarkerPairs[3];
        marker->mLayoutPairs[3] = pair3;
        sVec2 pair4 = mpLayout->mMarkerPairs[4];
        marker->mLayoutPairs[4] = pair4;
        sVec2 pair5 = mpLayout->mMarkerPairs[5];
        marker->mLayoutPairs[5] = pair5;
        sVec2 pair6 = mpLayout->mMarkerPairs[6];
        marker->mLayoutPairs[6] = pair6;
        sVec2 pair7 = mpLayout->mMarkerPairs[7];
        marker->mLayoutPairs[7] = pair7;
    }
}

void cHUDUnitMarkerGroup::render() {
    drawBox();
    drawName();
    if (mFlag39) {
        renderMarkers();
    } else {
        drawSharedStateIcon();
        drawLeftArrow();
        drawRightArrow();
        if (mState == 2) {
            drawBlink();
        }
    }
}

// an army's colour (armyGetColour returns it as a word)
static inline sU8Color colourOfWord(u32 word) {
    union {
        u32 word;
        sU8Color colour;
    } colour;
    colour.word = word;
    return colour.colour;
}

static inline sU8Color armyColourOf(int army) {
    union {
        u32 word;
        sU8Color colour;
    } colour;
    colour.word = armyGetColour(army);
    return colour.colour;
}

// the colour of a layout word (copied as a word first)
static inline sU8Color colourOf(sGUIColour colour) {
    return colour.rgba;
}

// a layout pair (copied as words first)
static inline sVec2 vec2Of(sVec2 v) {
    return v;
}

// the box (mBoxSize) and the count of the shown army's markers ("count" or "count/all")
// the size scaled in place by each factor in turn
void cHUDUnitMarkerGroup::drawBox() {
    drawFrame();
    sVec2 size;
    if (!mbSelected) {
        size = vec2Of(mpLayout->mBoxSize);
    } else {
        size = vec2Of(mpLayout->mBoxSizeShown);
    }
    sGUIColour colour;
    if (!mbSelected) {
        colour.rgba = colourOf(mpLayout->mBoxColour);
    } else {
        colour.rgba = colourOf(mpLayout->mBoxColourShown);
    }
    if (markerWidgetHasNoMarkerOfArmy(this, mpEntity->mArmy)) {
        colour.rgba = colourOf(mpLayout->mColourEmpty);
    }
    colour.rgba.a = (u8)(colour.rgba.a * mAlphaScale);
    const sVec2* at = getShownPosition();
    sVec2 pos;
    pos.x = at->x;
    pos.y = at->y + mShakeOffsetY;
    f32 grow = mPulseScale;
    f32 factor = mScaleFactor;
    size.x *= grow;
    size.y *= grow;
    size.x *= factor;
    size.y *= factor;
    drawSprite(reinterpret_cast<cSprite*>(mpBoxSprite), pos, size, colour, 0);
    int count = widgetCountMarkers(this);
    char text[4];
    if (mpEntity->mArmy == 0) {
        sprintf(text, "%d", count);
    } else {
        sprintf(text, "%d/%d", count, mCount);
    }
    sVec2 textPos;
    textPos.x = pos.x - 23.0f * mScaleFactor;
    textPos.y = 20.0f * mScaleFactor + pos.y;
    if (gViewSplitMode == 2) {
        textPos.y *= 0.5f;
    }
    colour.rgba.r = gProbeColour[0];
    colour.rgba.g = gProbeColour[1];
    colour.rgba.b = gProbeColour[2];
    colour.rgba.a = gProbeColour[3];
    if (count == 0) {
        colour.rgba.a = 0x5A;
    }
    colour.rgba.a = (u8)(colour.rgba.a * mAlphaScale);
    textDrawNarrow(gFontTable.mpFonts[3], text, &textPos, &colour.rgba, 0, (u16)(gDrawLayerCount - 5), 0);
}

int cHUDUnitMarkerGroup::getArmyWidgetId(int base) {
    int army = mpHUD->mpController->mArmy;
    cUnit* unit = unitFindOfArmy(army, getGroupType(), 0);
    if (unit) {
        int kind = unit->getInfo()->mGhostArmy;
        if (kind == 6) {
            kind--;
        }
        base += kind + 1;
    }
    return base;
}

// scales v in place by s (read once, through the reference)
static inline void scaleInPlace(sVec2& v, const f32& s) {
    f32 k = s;
    v.x *= k;
    v.y *= k;
}

// the frame (slot 53 of 0x42, 0x54 when shown) and, for the selected group of a player whose target the own
// unit cannot reach (unitArmiesAreEqualOrArmy5), the marker 0xD8 in orange
void cHUDUnitMarkerGroup::drawFrame() {
    bool aiming;
    sVec2 scale;
    sVec2 pos;
    f32 offset = 23.0f * mScaleFactor;
    sVec2 size = mpLayout->mFrameSize;
    scale = size;
    scaleInPlace(scale, mScaleFactor);
    sGUIColour colour;
    getFrameColour(&colour.rgba);
    const sVec2* at = getShownPosition();
    pos.x = at->x;
    pos.y = at->y + offset;
    cSprite* frame;
    if (mbSelected) {
        frame = mpHUD->getWidget(getArmyWidgetId(0x54));
    } else {
        frame = mpHUD->getWidget(getArmyWidgetId(0x42));
    }
    drawSprite(frame, pos, scale, colour, reinterpret_cast<sSpriteBounds*>(&mFrameBounds));
    cHUD* hud = mpHUD;
    aiming = false;
    cOrderUnit* target = hud->mpController->mTimer.mpTarget;
    if (target && hud->mpController->mActive) {
        aiming = true;
    }
    if (aiming) {
        bool selected = false;
        if (mbSelected || (mpEntity->mpHandle->mpTarget && mpEntity->mpHandle->mpTarget->mWidgetKind == 2)) {
            selected = true;
        }
        if (selected && !unitArmiesAreEqualOrArmy5(target, hud->mpOwnUnit, 0)) {
            colour.rgba.r = 0xFF;
            colour.rgba.g = 0x7D;
            colour.rgba.b = 0x28;
            drawSprite(mpHUD->getWidget(0xD8), pos, scale, colour, 0);
        }
    }
}

// the arrow to the left (widget 0x21) while slot 23 holds; its position the widget's copied, then moved (the
void cHUDUnitMarkerGroup::drawLeftArrow() {
    sGUIColour colour;
    colour.rgba.r = gProbeColour[0];
    colour.rgba.g = gProbeColour[1];
    colour.rgba.b = gProbeColour[2];
    colour.rgba.a = gProbeColour[3];
    cSprite* arrow = mpHUD->getWidget(0x21);
    colour.rgba.a = (u8)(colour.rgba.a * mAlphaScale);
    if (needsLeftArrow() && mpSkipSprite != arrow) {
        const sVec2* at = getShownPosition();
        sVec2 pos;
        sVec2 scale;
        pos.x = at->x;
        pos.y = at->y;
        pos.x -= sArrowOffset.x * mScaleFactor;
        pos.y += sArrowOffset.y * mScaleFactor;
        scale.y = mArrowScale;
        scale.x = mArrowScale;
        drawSprite(arrow, pos, scale, colour, 0);
    }
}

// the arrow to the right (widget 0x24) while slot 24 holds (as slot 48)
void cHUDUnitMarkerGroup::drawRightArrow() {
    sGUIColour colour;
    colour.rgba.r = gProbeColour[0];
    colour.rgba.g = gProbeColour[1];
    colour.rgba.b = gProbeColour[2];
    colour.rgba.a = gProbeColour[3];
    cSprite* arrow = mpHUD->getWidget(0x24);
    colour.rgba.a = (u8)(colour.rgba.a * mAlphaScale);
    if (needsRightArrow() && mpSkipSprite != arrow) {
        const sVec2* at = getShownPosition();
        sVec2 pos;
        sVec2 scale;
        pos.x = at->x;
        pos.y = at->y;
        pos.x += sArrowOffset.x * mScaleFactor;
        pos.y += sArrowOffset.y * mScaleFactor;
        scale.y = mArrowScale;
        scale.x = mArrowScale;
        drawSprite(arrow, pos, scale, colour, 0);
    }
}

// the blink (widget 0x9B) in the player's army colour, coming down from 80 above while mBlinkFraction runs to 1, its
// alpha a sine of it
void cHUDUnitMarkerGroup::drawBlink() {
    sGUIColour colour;
    colour.rgba = armyColourOf(mpHUD->mpController->mArmy);
    sVec2 pos = *getShownPosition();
    cSprite* blink = mpHUD->getWidget(0x9B);
    sVec2 offset = {0.0f, -80.0f};
    f32 rest = 1.0f - mBlinkFraction;
    pos.x = rest * offset.x + pos.x;
    pos.y = rest * offset.y + pos.y;
    colour.rgba.a = (u8)(255.0f * (f32)sin(3.1415927f * mBlinkFraction));
    blink->setPos(pos);
    blink->setScale(gMarkerBlinkScale);
    blink->setColour(colourOf(colour));
    blink->draw(1, 1, 0);
}

f32 markerShrinkScale(f32 value) {
    return value * 0.45f;
}

void cHUDUnitMarkerGroup::drawSharedStateIcon() {
    hudDrawSharedStateMarker(this);
    mbFlashAttackOrder = 0;
    mbFlashCallOrder = 0;
    mbFlashMoveOrder = 0;
    mSelectFade = 0.0f;
}

// while shown, the name of the first marker's unit (of the own unit without one) centred below the widget
void cHUDUnitMarkerGroup::drawName() {
    sVec2 pos = *getShownPosition();
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    colour.a = (u8)(colour.a * mAlphaScale);
    if (mbSelected) {
        cUnit* unit;
        if (markerWidgetHasNoMarkerOfArmy(this, mpEntity->mArmy)) {
            unit = reinterpret_cast<cUnit*>(mpHUD->mpOwnUnit);
        } else {
            unit = ((cHUDUnitMarker*)mpList->mRing.mpBegin)->mpUnit;
        }
        if (unit && unit->getInfo()) {
            const wchar_t* name = getUnitName(unit);
            pos.x = pos.x - 0.5f * textMeasureWidth(gFontTable.mpFonts[3], name);
            pos.y += 47.0f;
            if (name) {
                textDrawWide(gFontTable.mpFonts[3], name, &pos, &colour, 0, (u16)(gDrawLayerCount - 5), 0);
            }
        }
    }
}

// the name of the unit
const wchar_t* cHUDUnitMarkerGroup::getUnitName(cUnit* unit) {
    if (unit->getInfo()->mDisplayNameStringID != -1) {
        cMissionData* texts = gMissionData;
        return texts->getTextAux(unit->getInfo()->mDisplayNameStringID)->mpText;
    }
    return 0;
}

int cHUDUnitMarkerGroup::isSelectFadeActive() {
    if (mbSelected && mSelectFade > 0.0f) {
        return 1;
    }
    return 0;
}

extern "C" void markerWidgetSetSelected(cHUDUnitMarkerGroup* widget, u8 on) {
    if (!widget->mbSelected && on) {
        widget->mSelectFade = 1.0f;
    }
    widget->mbSelected = on;
}

// with slot 51 (all the shown units in one state), the HUD element of the first marker's unit drawn 35 above the
// widget (mpSkipSprite: the arrows leave it out); without, none
extern "C" void hudDrawSharedStateMarker(cHUDUnitMarkerGroup* widget) {
    if (!widget->areUnitsInSameState()) {
        widget->mpSkipSprite = 0;
        return;
    }
    cSprite* icon = (cSprite*)markerWidgetFindFirstUnitElement(widget);
    widget->mpSkipSprite = icon;
    if (icon) {
        sGUIColour colour;
        sVec2 pos = {0.0f, -35.0f};
        colour.rgba.r = 0xFF;
        colour.rgba.g = 0xFF;
        colour.rgba.b = 0xFF;
        colour.rgba.a = 0xFF;
        colour.rgba.a = (u8)(colour.rgba.a * widget->mAlphaScale);
        pos.x = pos.x * widget->mScaleFactor + widget->getShownPosition()->x;
        pos.y = pos.y * widget->mScaleFactor + widget->getShownPosition()->y;
        sVec2 scale;
        if (widget->mbSelected) {
            pos.y -= 3.0f;
            scale.x = 0.7f * vec2Of(widget->mpLayout->mBoxSizeShown).x;
            scale.y = 0.7f * vec2Of(widget->mpLayout->mBoxSizeShown).y;
        } else {
            scale.y = 0.6f;
            scale.x = 0.6f;
        }
        scale.x *= widget->mScaleFactor;
        scale.y *= widget->mScaleFactor;
        icon->setColour(colourOf(colour));
        icon->setPos(pos);
        icon->setScale(scale);
        icon->mOrder = (u16)(gDrawLayerCount - 5) - 1;
        icon->draw(1, 1, 0);
    }
}

extern "C" void* markerWidgetFindFirstUnitElement(cHUDUnitMarkerGroup* widget) {
    if (markerWidgetHasNoMarkerOfArmy(widget, widget->mpEntity->mArmy) == 0) {
        return hudGetUnitElement(((cHUDUnitMarker*)widget->mpList->mRing.mpBegin)->mpUnit, widget->mpHUD);
    } else {
        return 0;
    }
}

// all the shown units are in the same state
int cHUDUnitMarkerGroup::areUnitsInSameState() {
    cHUDUnitMarker* marker;
    int first = -1;
    int out = 0;
    if (markerWidgetHasNoMarkerOfArmy(this, mpEntity->mArmy)) {
        return 0;
    }
    for (marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        cUnit* unit = marker->mpUnit;
        if (markerWidgetIsUnitOfShownArmy(this, unit)) {
            int state = unitFindFirstActionAnswer(unit, &out, 1);
            if (state == 0x11 || state == 0x12 || state == 0xf) {
                continue;
            }
            if (first == -1) {
                first = unitFindFirstActionAnswer(unit, &out, 1);
            }
            if (state != first) {
                return 0;
            }
        }
    }
    return 1;
}

int cHUDUnitMarkerGroup::areUnitsFollowing() {
    cHUDUnitMarker* marker;
    int out = 0;
    int found = 0;
    if (markerWidgetHasNoMarkerOfArmy(this, mpEntity->mArmy)) {
        return 0;
    }
    for (marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        if (markerWidgetIsUnitOfShownArmy(this, marker->mpUnit)) {
            int state = unitFindFirstActionAnswer(marker->mpUnit, &out, 1);
            if (state == 2) {
                found = 1;
            }
            if (state != 2 && state != 0xd) {
                return 0;
            }
        }
    }
    return found;
}

int cHUDUnitMarkerGroup::areUnitsInactive() {
    int out = 0;
    if (markerWidgetHasNoMarkerOfArmy(this, mpEntity->mArmy)) {
        return 0;
    }
    for (cHUDUnitMarker* marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        if (markerWidgetIsUnitOfShownArmy(this, marker->mpUnit)) {
            int state = unitFindFirstActionAnswer(marker->mpUnit, &out, 0);
            if (state != 0x11 && state != 0x12 && state != 0xf) {
                return 0;
            }
        }
    }
    return 1;
}

int cHUDUnitMarkerGroup::areUnitsAttacking() {
    int out = 0;
    if (markerWidgetHasNoMarkerOfArmy(this, mpEntity->mArmy)) {
        return 0;
    }
    for (cHUDUnitMarker* marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        if (markerWidgetIsUnitOfShownArmy(this, marker->mpUnit)) {
            int state = unitFindFirstActionAnswer(marker->mpUnit, &out, 0);
            if (state != 9 && state != 0xd) {
                return 0;
            }
        }
    }
    return 1;
}

int cHUDUnitMarkerGroup::needsLeftArrow() {
    return markerWidgetHasMixedUnitState(this, 0x11);
}

int cHUDUnitMarkerGroup::needsRightArrow() {
    int result = 0;
    if (markerWidgetHasMixedUnitState(this, 0x12) || markerWidgetHasMixedUnitState(this, 0xf)) {
        result = 1;
    }
    return result;
}

extern "C" int markerWidgetHasMixedUnitState(cHUDUnitMarkerGroup* widget, int wanted) {
    cHUDUnitMarker* marker;
    int out = 0;
    int other = 0;
    int hit = 0;
    if (markerWidgetHasNoMarkerOfArmy(widget, widget->mpEntity->mArmy)) {
        return 0;
    }
    for (marker = (cHUDUnitMarker*)widget->mpList->mRing.mpBegin; marker != widget->mpList->mRing.mpEnd;
         marker = nextMarker(marker)) {
        if (markerWidgetIsUnitOfShownArmy(widget, marker->mpUnit)) {
            int state = unitFindFirstActionAnswer(marker->mpUnit, &out, 0);
            if (state != wanted) {
                other = 1;
            }
            if (state == wanted) {
                hit = 1;
            }
        }
    }
    return hit && other;
}

extern "C" u8 markerWidgetHasNoMarkerOfArmy(cHUDUnitMarkerGroup* widget, int army) {
    cHUDUnitMarkerPoolList* list = widget->mpList;
    cHUDUnitMarker* marker;
    cHUDUnitMarker* end;
    end = (cHUDUnitMarker*)list->mRing.mpEnd;
    marker = (cHUDUnitMarker*)list->mRing.mpBegin;
    if (marker == end) {
        return 1;
    }
    if (army == 0) {
        return 0;
    }
    int count = 0;
    for (; marker != end; marker = nextMarker(marker)) {
        if (army == marker->mpUnit->mArmy) {
            count++;
        }
    }
    return count == 0;
}

void cHUDUnitMarkerGroup::getFrameColour(sU8Color* colour) {
    if (markerWidgetHasNoMarkerOfArmy(this, mpEntity->mArmy) == 0) {
        if (mbSelected) {
            *colour = colourOf(mpLayout->mFrameColourShown);
        } else {
            *colour = colourOf(mpLayout->mFrameColour);
        }
    } else {
        *colour = colourOf(mpLayout->mColourEmpty);
    }
    colour->a = (u8)(colour->a * mAlphaScale);
}

void cHUDUnitMarkerGroup::renderMarkers() {
    for (cHUDUnitMarker* marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        if (markerWidgetIsUnitOfShownArmy(this, marker->mpUnit)) {
            marker->render();
        }
    }
}

// The selected marker, read again for the empty test
static inline cHUDUnitMarker* selectedOf(const cHUDUnitMarkerGroup* widget) { return widget->mpSelected; }

// moves the selection one marker back (dir 0) or on (dir 1; wrap lets it go round). With keepApart a move from a
// unit not in state 0x12 onto one in it is undone; a move that went off the end hides the widget (back) or fails (on, without
// wrap). The cursor follows the selection. 0 when nothing moved.
int cHUDUnitMarkerGroup::moveSelection(int dir, s8 keepApart, s8 wrap) {
    cHUDUnitMarker* old = mpSelected;
    int moved = 1;
    cUnit* before;
    if (mpList->mRing.mpEnd == mpList->mRing.mpBegin) {
        return 0;
    }
    if (!selectedOf(this)) {
        mpSelected = (cHUDUnitMarker*)mpList->mRing.mpBegin;
    } else if (dir == 0) {
        if (markerWidgetSelectPrevious(this, 0)) {
            moved = 0;
            hide();
        } else {
            bool keep = true;
            before = old->mpUnit;
            if (mpSelected->mpUnit && before && keepApart) {
                int now = unitFindFirstActionAnswer(mpSelected->mpUnit, 0, 0);
                int was = unitFindFirstActionAnswer(before, 0, 0);
                if (now == 0x12 && was != 0x12) {
                    markerWidgetSelectNext(this, 0);
                    keep = false;
                    moved = 0;
                }
            }
            if (keep && mFlag39) {
                startPulse();
            }
        }
    } else if (dir == 1) {
        if (markerWidgetSelectNext(this, wrap != 0)) {
            if (!wrap) {
                moved = 0;
            }
        } else {
            bool keep = true;
            before = old->mpUnit;
            if (mpSelected->mpUnit && before && keepApart) {
                int now = unitFindFirstActionAnswer(mpSelected->mpUnit, 0, 0);
                int was = unitFindFirstActionAnswer(before, 0, 0);
                if (now == 0x12 && was != 0x12) {
                    markerWidgetSelectPrevious(this, 0);
                    keep = false;
                    moved = 0;
                }
            }
            if (keep && mFlag39) {
                startPulse();
            }
        }
    }
    if (mpList->mRing.mpBegin != mpList->mRing.mpEnd && mpSelected) {
        localCursor(this)->setSelected(mpSelected->mpUnit, false);
    }
    mTimer = mpLayout->mHoldTime;
    return moved;
}

extern "C" int markerWidgetSelectNext(cHUDUnitMarkerGroup* widget, int wrap) {
    int moved = 0;
    if (widgetCountMarkers(widget) == 0) {
        return 0;
    }
    do {
        widget->mpSelected = nextMarker(widget->mpSelected);
        if (widget->mpSelected == widget->mpList->mRing.mpEnd) {
            if (wrap) {
                widget->mpSelected = nextMarker(widget->mpSelected);
            } else {
                markerWidgetSelectPrevious(widget, wrap);
            }
            moved = 1;
        }
    } while (widget->mpSelected->mpUnit->mArmy != widget->mpEntity->mArmy && widget->mpEntity->mArmy != 0);
    return moved;
}

extern "C" int markerWidgetSelectPrevious(cHUDUnitMarkerGroup* widget, int wrap) {
    int moved = 0;
    if (widgetCountMarkers(widget) == 0) {
        return 0;
    }
    do {
        widget->mpSelected = prevMarker(widget->mpSelected);
        if (widget->mpSelected == widget->mpList->mRing.mpEnd) {
            if (wrap) {
                widget->mpSelected = prevMarker(widget->mpSelected);
            } else {
                markerWidgetSelectNext(widget, wrap);
            }
            moved = 1;
        }
    } while (widget->mpSelected->mpUnit->mArmy != widget->mpEntity->mArmy && widget->mpEntity->mArmy != 0);
    return moved;
}

void cHUDUnitMarkerGroup::drawSprite(cSprite* sprite, sVec2 pos, sVec2 scale, sGUIColour colour, sSpriteBounds* bounds) {
    if (sprite) {
        if (mState == 2) {
            colour.rgba.r = 0xFF;
            colour.rgba.g = (u8)(colour.rgba.g * mBlinkBrightness);
            colour.rgba.b = (u8)(colour.rgba.b * mBlinkBrightness);
        } else if (mState == 1) {
            colour.rgba.a = (u8)(colour.rgba.a * mBlinkBrightness);
            sprite->mFlags |= 0x40;
        } else if (mState == 3) {
            colour.rgba.r = (u8)(colour.rgba.r * mBlinkBrightness);
            colour.rgba.g = (u8)(colour.rgba.g * mBlinkBrightness);
            colour.rgba.b = 0xFF;
        } else {
            sprite->mFlags &= ~0x40;
        }
        sprite->setPos(pos);
        sprite->setScale(scale);
        sprite->setColour(colourOf(colour));
        sprite->mOrder = (u16)(gDrawLayerCount - 5) - 1;
        sprite->draw(1, 1, bounds);
    }
}

void cHUDUnitMarkerGroup::show() {
    if (!markerWidgetHasNoMarkerOfArmy(this, mpEntity->mArmy)) {
        if (!mFlag39) {
            hudPlaySoundAtCamera(mpHUD, 0x15, 0, 0);
        }
        mFlag39 = 1;
        mTimer = mpLayout->mHoldTime;
        layoutMarkers(1);
        markerWidgetSelectFirstOfShownArmy(this);
        localCursor(this)->disable();
    }
}

void cHUDUnitMarkerGroup::startFlash(int state) {
    mState = state;
    if (mBlinkTimer == 0.0f) {
        mBlinkTimer = 1.5f;
    }
}

// p += d in place
static inline void vec2AddTo(sVec2& p, const sVec2& d) {
    p.x += d.x;
    p.y += d.y;
}

// lines the markers of the shown army up from the widget's position plus slot 45, slot 44 apart (mPosA; with both
// the start position goes to mPosB too)
void cHUDUnitMarkerGroup::layoutMarkers(int both) {
    const sVec2* at = getShownPosition();
    sVec2 pos = vec2Add(getMarkerStartOffset(), *at);
    sVec2 start = pos;
    for (cHUDUnitMarker* marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        if (markerWidgetIsUnitOfShownArmy(this, marker->mpUnit)) {
            marker->mPosA = pos;
            if (both) {
                marker->mPosB = start;
            }
            vec2AddTo(pos, getMarkerStep());
        }
    }
}

sVec2 cHUDUnitMarkerGroup::getMarkerStartOffset() {
    return mpLayout->mCBStackPos;
}

sVec2 cHUDUnitMarkerGroup::getMarkerStep() {
    return mpLayout->mCBStackSpacing;
}

void cHUDUnitMarkerGroup::selectPromptedMarker() {
    for (cHUDUnitMarker* marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        if (marker->mpUnit->mPromptSelected) {
            mpSelected = marker;
        }
    }
}

// hides the widget (sound 0x16 if it was shown), puts every marker back at the widget's position plus slot 45,
// drops the selection and gives the cursor back
void cHUDUnitMarkerGroup::hide() {
    if (mFlag39 && !hudIsPauseFrameActive(mpHUD)) {
        hudPlaySoundAtCamera(mpHUD, 0x16, 0, 0);
    }
    mFlag39 = 0;
    const sVec2* at = getShownPosition();
    sVec2 home = vec2Add(getMarkerStartOffset(), *at);
    for (cHUDUnitMarker* marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        marker->mPosA = home;
    }
    mpSelected = 0;
    localCursor(this)->clearSelected();
    localCursor(this)->enable();
}

// selects the first marker of the shown army and tells the cursor
extern "C" void markerWidgetSelectFirstOfShownArmy(cHUDUnitMarkerGroup* widget) {
    if (widgetCountMarkers(widget) > 0) {
        widget->mpSelected = (cHUDUnitMarker*)widget->mpList->mRing.mpBegin;
        while (!markerWidgetIsUnitOfShownArmy(widget, widget->mpSelected->mpUnit) && widget->mpSelected != widget->mpList->mRing.mpEnd) {
            widget->mpSelected = nextMarker(widget->mpSelected);
        }
        cHUDUnitMarker* selected = widget->mpSelected;
        localCursor(widget)->setSelected(selected->mpUnit, false);
    }
}

s8 cHUDUnitMarkerGroup::getGroupType() {
    return mKind;
}

extern "C" void hudUnitMarkerGroupStartShake(cHUDUnitMarkerGroup* widget) {
    widget->mShakeTimer = 0.1f;
}

void cHUDUnitMarkerGroup::startPulse() {
    mPulseTimer = 0.2f;
}

void cHUDUnitMarkerGroup::updateShake() {
    f32 step = gFrameTime;
    mShakeTimer -= step;
    if (mShakeTimer < 0.0f) {
        mShakeTimer = 0.0f;
    }
    mShakeOffsetY = 2.5f * (f32)sin(10.0f * (6.2831855f * mShakeTimer));
}

void cHUDUnitMarkerGroup::updatePulse() {
    f32 step = gFrameTime;
    mPulseTimer -= step;
    if (mPulseTimer < 0.0f) {
        mPulseTimer = 0.0f;
    }
    mPulseScale = 1.0f + 0.25f * (f32)sin(5.0f * (3.1415927f * mPulseTimer));
}

void cHUDUnitMarkerGroup::updateSelectTimer() {
    f32 step = gFrameTime;
    mSelectFade = clampByOd(mSelectFade - step, 0.0f, 1.0f);
}

void cHUDUnitMarkerGroup::updateFlash() {
    f32 step = gFrameTime;
    f32 lo = 0.0f;
    f32 x = mBlinkTimer - step;
    f32 above = x - lo;
    if (above < 0.0f) { x = lo; }
    mBlinkTimer = x;
    f32 value = mBlinkTimer;
    mBlinkFraction = value / 1.5f;
    f32 wave = (f32)cos(2.0f * (6.2831855f * value));
    mBlinkBrightness = std::fabs(wave);
    if (mBlinkTimer <= 0.0f) {
        mState = 0;
    }
}

extern "C" void markerWidgetStartFade(cHUDUnitMarkerGroup* widget, f32 time, int mode, int reset) {
    widget->cHUDComponent::startFade(mode, time, reset);
    for (cHUDUnitMarker* marker = (cHUDUnitMarker*)widget->mpList->mRing.mpBegin; marker != widget->mpList->mRing.mpEnd;
         marker = nextMarker(marker)) {
        marker->startFade(mode, time, reset);
    }
}

extern "C" int markerWidgetIsUnitOfShownArmy(cHUDUnitMarkerGroup* widget, cUnit* unit) {
    int army = widget->mpEntity->mArmy;
    int result = 1;
    if (unit->mArmy != army && army != 0) {
        result = 0;
    }
    return result;
}

extern "C" int widgetCountMarkers(cHUDUnitMarkerGroup* widget) {
    cHUDUnitMarker* marker;
    int count = 0;
    for (marker = (cHUDUnitMarker*)widget->mpList->mRing.mpBegin; marker != widget->mpList->mRing.mpEnd;
         marker = nextMarker(marker)) {
        if (markerWidgetIsUnitOfShownArmy(widget, marker->mpUnit)) {
            count++;
        }
    }
    return count;
}

cUnit* cHUDUnitMarkerGroup::getUnitOfArmy(int army) {
    cHUDUnitMarker* marker = (cHUDUnitMarker*)mpList->mRing.mpBegin;
    cHUDUnitMarker* end = (cHUDUnitMarker*)mpList->mRing.mpEnd;
    for (; marker != end; marker = nextMarker(marker)) {
        if (army == marker->mpUnit->mArmy) {
            return marker->mpUnit;
        }
    }
    return 0;
}

static inline bool unitIsOfArmy(const cUnit* unit, eArmy army) {
    eArmy own = unit->getArmy();
    return own == army;
}

// the building a widget stands for (the HUD's own unit, or the building it sits in)
void cHUDPlayerUnitMarkerGroup::update() {
    mpOwnUnit = mpHUD->mpOwnUnit;
    if (mpOwnUnit) {
        if (((cOrderUnit*)mpOwnUnit)->isKindOf(&cBuildingImp::sClass)) {
            cBuildingImp* building = (cBuildingImp*)mpOwnUnit;
            cUnit* owner = building->mpPlayerPassenger;
            if (owner && unitIsOfArmy(owner, building->getArmy())) {
                mpOwnUnit = owner;
            } else {
                mpOwnUnit = 0;
            }
        }
    }
    copyMarkerLayout();
    hudMarkerGroupSyncShown(this);
    updateMarkers();
    updateAnimations();
    if (!mbSelected) {
        updateHideTimer();
    }
}

extern "C" void hudMarkerGroupSyncShown(cHUDUnitMarkerGroup* widget) {
    sWidgetLayout* layout = widget->mpLayout;
    u8 shown = widget->mbSelected;
    sVec2 pos = layout->mPos;
    widget->mPosA = pos;
    widget->mPosB = pos;
    if (shown && !widget->mFlag39) {
        widget->show();
    } else if (!shown && widget->mFlag39) {
        widget->hide();
    }
}

void cHUDPlayerUnitMarkerGroup::show() {
}

void cHUDPlayerUnitMarkerGroup::updateMarkers() {
    layoutMarkers(0);
    for (cHUDUnitMarker* marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        if (markerWidgetIsUnitOfShownArmy(this, marker->mpUnit)) {
            marker->step();
        }
    }
}

// slot 43 with the layout's second set of pairs; clears the markers' mbDrawUnitIcon
void cHUDPlayerUnitMarkerGroup::copyMarkerLayout() {
    for (cHUDUnitMarker* marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        sVec2 pair0 = mpLayout->mPlayerMarkerPairs[0];
        marker->mLayoutPairs[0] = pair0;
        sVec2 pair1 = mpLayout->mPlayerMarkerPairs[1];
        marker->mLayoutPairs[1] = pair1;
        sVec2 pair2 = mpLayout->mPlayerMarkerPairs[2];
        marker->mLayoutPairs[2] = pair2;
        sVec2 pair3 = mpLayout->mPlayerMarkerPairs[3];
        marker->mLayoutPairs[3] = pair3;
        sVec2 pair4 = mpLayout->mPlayerMarkerPairs[4];
        marker->mLayoutPairs[4] = pair4;
        sVec2 pair5 = mpLayout->mPlayerMarkerPairs[5];
        marker->mLayoutPairs[5] = pair5;
        sVec2 pair6 = mpLayout->mPlayerMarkerPairs[6];
        marker->mLayoutPairs[6] = pair6;
        sVec2 pair7 = mpLayout->mPlayerMarkerPairs[7];
        marker->mLayoutPairs[7] = pair7;
        marker->mbDrawUnitIcon = 0;
    }
}

void cHUDPlayerUnitMarkerGroup::render() {
    hudDrawPlayerHealthBar(this);
    hudDrawPlayerUnitName(this);
    hudDrawPlayerUnitElement(this);
    cHUDUnitMarkerGroup::render();
    hudDrawPlayerPanelFlashes(this);
}

// the player's own panel (HUD 0): the health bar in the army's colours at mCBPlayerScreenPos lowered by
// mCBPlayerHealthPos, the army's icon (widget hudOwnArmyWidgetId(0x4D)) 34 below the position and the blink (0x9B) on it
extern "C" void hudDrawPlayerPanel() {
    cHUD* hud = hudGetByPlayerIndex(0);
    sVec2 pos = hud->mVariables->mCBPlayerScreenPos;
    sVec2 scale = {1.0f, 1.0f};
    sGUIColour colour;
    union {
        u32 word;
        sU8Color c;
    } army;
    army.word = armyGetColour(hud->mpController->mArmy);
    colour.rgba = army.c;
    sVec2 offset = hud->mVariables->mCBPlayerHealthPos;
    pos.y += offset.y;
    sVec2 healthScale = hud->mVariables->mCBPlayerHealthScale;
    u32 bar;
    u32 back = armyGetColour(hud->mpController->mArmy);
    bar = armyGetBarColour(hud->mpController->mArmy);
    hudDrawBar(&pos, 0.0f, hud->getWidget(0x3C), healthScale.x, hud->getWidget(0x3D), (u8*)&bar, (u8*)&back, 1, 1);

    sVec2 at = hud->mVariables->mCBPlayerScreenPos;
    pos.x = at.x;
    pos.y = at.y;
    pos.y += 34.0f;
    scale.y = 1.3f;
    scale.x = 1.3f;
    cSprite* icon = hud->getWidget(hudOwnArmyWidgetId(0x4D));
    icon->setScale(scale);
    icon->setColour(colourOf(colour));
    icon->setPos(pos);
    icon->draw(1, 1, 0);

    pos = vec2Of(hud->mVariables->mCBPlayerScreenPos);
    cSprite* blink = hud->getWidget(0x9B);
    blink->setPos(pos);
    blink->setScale(gPlayerIconBlinkScale);
    blink->setColour(colourOf(colour));
    blink->draw(1, 1, 0);
}

// the health bar of the player's own unit (of a capture point: of its occupant) at the widget's position plus
// mHealthPos, its alpha the widget's (getAlphaScale)
extern "C" void hudDrawPlayerHealthBar(cHUDPlayerUnitMarkerGroup* widget) {
    cPlayerController* controller = localController(widget);
    cUnit* unit = (cUnit*)controller->mpOwnUnit;
    sVec2 pos = vec2AddCopy(*widget->getShownPosition(), widget->mpLayout->mHealthPos);
    if (unit) {
        gBarColourScaleA = widget->getAlphaScale();
        gBarColourScaleR = 1.0f;
        gBarColourScaleG = 1.0f;
        gBarColourScaleB = 1.0f;
        if (unit->isKindOf(&cCapturePoint::sClass)) {
            cCapturePoint* point = (cCapturePoint*)unit;
            cUnit* occupant = point->getSeatUnit(point->findOccupiedSeat(0));
            if (occupant) {
                hudDrawUnitHealthBar(unit, &pos, occupant, vec2Of(widget->mpLayout->mHealthScale).x, widget->mpHUD, 1, 1);
            }
        } else {
            hudDrawUnitHealthBar(unit, &pos, unit, vec2Of(widget->mpLayout->mHealthScale).x, widget->mpHUD, 1, 1);
        }
    }
}

extern const f32 sMissileWarningAlphaLow;                          // the flashes' alphas, defined after hudDrawPlayerPanelFlashes (read from memory)

extern const f32 sMissileWarningAlphaHigh;

extern const f32 sHitFlashAlphaHigh;

extern const f32 sHitFlashAlphaLow;

extern const f32 kPlayerFlashOffsetX;

extern const f32 sCommandBarRowOffset[2];

// the flashes over the player's panel (36 right of and 64 above the health bar), each timed by the HUD: the
// incoming missile's warning flash (widget 0x134, its colour from kColourByteRed to kColourByteYellow with the HUD's warning
// fraction) while the unit lives and no guided hit flash runs, the missile-gone flash (0x134, green, half a second) and the
// launch flash (0x135, 0x136 for a lock-on missile; an eighth of a second);
// a flash past its time is ended
extern "C" void hudDrawPlayerPanelFlashes(cHUDPlayerUnitMarkerGroup* widget) {
    f32 scale;
    cPlayerController* controller = localController(widget);
    cUnit* unit = (cUnit*)controller->mpOwnUnit;
    sVec2 base = vec2AddCopy(*widget->getShownPosition(), widget->mpLayout->mHealthPos);
    sU8Color colour;
    u8 kind;
    u8 flagB;
    f32 extra;
    f32 launchTime = hudGetMissileLaunchFlash(widget->mpHUD, &kind, &flagB);
    f32 guidedHitTime = hudGetGuidedHitFlash(widget->mpHUD, &kind);
    f32 goneTime = hudGetMissileGoneFlash(widget->mpHUD, &kind, &extra);
    f32 warning = hudGetMissileWarningFraction(widget->mpHUD);
    if (guidedHitTime > 0.0) {
        hudClearGuidedHitFlash(widget->mpHUD);
    }
    sVec2 pos;
    if (0.0f == guidedHitTime && objectIsLive((cObject*)unit) && warning <= 1.0f) {
        cSprite* sprite = widget->mpHUD->getWidget(0x134);
        if (sprite) {
            psLerpColour(&colour.r, &colour.b, kColourByteRed, kColourByteRed + 2, kColourByteYellow, kColourByteYellow + 2, warning);
            colour.a = (u8)lerpf(sMissileWarningAlphaHigh, sMissileWarningAlphaLow, warning);
            f32 scale = lerpf(0.5f, 1.25f, warning);
            pos = base;
            pos.x += kPlayerFlashOffsetX;
            pos.y += sCommandBarRowOffset[0];
            sprite->setScale(scale);
            sprite->setRotation(gMissileWarningFlashAngle);
            sprite->setColour(colour);
            sprite->setPos(pos);
            sprite->draw(1, 1, 0);
        }
    }
    if (goneTime > 0.0 && 0.0f == guidedHitTime) {
        f32 t = (gGameTime - goneTime) / 0.5f;
        if (t <= 1.0f) {
            cSprite* sprite = widget->mpHUD->getWidget(0x134);
            if (sprite) {
                u8 alpha = (u8)(255.0f - 200.0f * t);
                scale = lerpf(0.75f, 2.0f, t);
                colour.r = 0xAF;
                colour.g = 0xFF;
                colour.b = 0xAF;
                colour.a = alpha;
                pos = base;
                pos.x += kPlayerFlashOffsetX;
                pos.y += sCommandBarRowOffset[0];
                sprite->setScale(scale);
                f32 angle = 6.2831855f * t;
                sprite->setRotation(angle);
                sprite->setColour(colour);
                sprite->setPos(pos);
                sprite->draw(1, 1, 0);
            }
        } else {
            hudClearMissileGoneFlash(widget->mpHUD);
        }
    }
    if (launchTime > 0.0) {
        f32 t = (gGameTime - launchTime) / 0.125f;
        if (t <= 1.0f) {
            cHUD* hud = widget->mpHUD;
            int id = 0x135;
            if (kind) {
                id = 0x136;
            }
            cSprite* sprite = hud->getWidget(id);
            if (sprite) {
                colour.r = gProbeColour[0];
                colour.g = gProbeColour[1];
                colour.b = gProbeColour[2];
                colour.a = (u8)lerpf(sHitFlashAlphaHigh, sHitFlashAlphaLow, t);
                f32 scale = lerpf(1.1f, 1.1f, t);
                pos = base;
                pos.x += kPlayerFlashOffsetX;
                pos.y += sCommandBarRowOffset[0];
                sprite->setScale(scale);
                sprite->setRotation(gHitFlashAngle);
                sprite->setColour(colour);
                sprite->setPos(pos);
                sprite->draw(1, 1, 0);
            }
        } else {
            hudClearMissileLaunchFlash(widget->mpHUD);
        }
    }
}

// the flashes' alphas (read from memory, so not folded) and their offset from the health bar
const f32 sMissileWarningAlphaLow = 192.0f;

const f32 sMissileWarningAlphaHigh = 255.0f;

const f32 sHitFlashAlphaHigh = 255.0f;

const f32 sHitFlashAlphaLow = 128.0f;

const f32 kPlayerFlashOffsetX = 36.0f;

const f32 sCommandBarRowOffset[2] = {-64.0f, 0.0f};

// the name of the player's own unit centred 76 below the widget's position
extern "C" void hudDrawPlayerUnitName(cHUDPlayerUnitMarkerGroup* widget) {
    sVec2 offset = {0.0f, 76.0f};
    sVec2 pos = vec2Add(*widget->getShownPosition(), offset);
    sVec2 at = pos;
    cUnit* unit = (cUnit*)localController(widget)->mpOwnUnit;
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    colour.a = (u8)(colour.a * widget->mAlphaScale);
    const wchar_t* name = widget->getUnitName(unit);
    at.x = at.x - 0.5f * textMeasureWidth(gFontTable.mpFonts[3], name);
    if (name) {
        textDrawWide(gFontTable.mpFonts[3], name, &at, &colour, 0, (u16)(gDrawLayerCount - 5), 0);
    }
}

static inline void turnByElementAngle(cSprite* sprite) {
    sVec2 rotation;
    f32 angle = gOwnUnitElementAngle;
    rotation.x = (f32)sin(angle);
    rotation.y = (f32)cos(gOwnUnitElementAngle);
    sprite->setRotation(rotation);
}

// the HUD element of the HUD's own unit (kept in mpUnitElement) 20 left of and 40 above the widget, turned by
// gOwnUnitElementAngle, in mFrameColourShown faded with the widget, drawn by slot 40
extern "C" void hudDrawPlayerUnitElement(cHUDPlayerUnitMarkerGroup* widget) {
    sGUIColour colour;
    colour.rgba = colourOf(widget->mpLayout->mFrameColourShown);
    sVec2 scale = {1.0f, 1.0f};
    sVec2 pos = *widget->getShownPosition();
    cSprite* icon = (cSprite*)hudGetUnitElement((cUnit*)widget->mpHUD->mpOwnUnit, widget->mpHUD);
    widget->mpUnitElement = icon;
    if (icon) {
        colour.rgba.a = (u8)(colour.rgba.a * widget->mAlphaScale);
        pos.x -= 20.0f;
        pos.y -= 40.0f;
        turnByElementAngle(icon);
        widget->drawSprite(widget->mpUnitElement, pos, scale, colour, 0);
    }
}

// the army's icon (widget getArmyWidgetId(0x4D)) in mFrameColourShown 34 below the widget (times mScaleFactor), the sprite of the
// widget's unit (mpUnitSprite) in mBoxColourShown on it, both faded and drawn by slot 40; for a building also the HUD unit's sprite
void cHUDPlayerUnitMarkerGroup::drawBox() {
    const sVec2* at = getShownPosition();
    sVec2 scale;
    sGUIColour colour;
    f32 lift = 34.0f * mScaleFactor;
    sVec2 pos = *at;
    pos.y += lift;
    scale = vec2Of(mpLayout->mIconScale);
    colour.rgba = colourOf(mpLayout->mFrameColourShown);
    colour.rgba.a = (u8)(colour.rgba.a * mAlphaScale);
    cSprite* icon = mpHUD->getWidget(getArmyWidgetId(0x4D));
    drawSprite(icon, pos, scale, colour, 0);
    scale = vec2Of(mpLayout->mOwnSpriteScale);
    colour.rgba = colourOf(mpLayout->mBoxColourShown);
    colour.rgba.a = (u8)(colour.rgba.a * mAlphaScale);
    if (mpOwnUnit) {
        mpUnitSprite = unitGetSprite((cUnit*)mpOwnUnit);
    }
    drawSprite(mpUnitSprite, *getShownPosition(), scale, colour, 0);
    if (((cOrderUnit*)mpHUD->mpOwnUnit)->isKindOf(&cBuildingImp::sClass)) {
        sVec2 at2 = pos;
        at2.x += 32.0f;
        at2.y -= 75.0f;
        cSprite* sprite = unitGetSprite((cUnit*)mpHUD->mpOwnUnit);
        sprite->setScale(gMarkerBuildingScale);
        sprite->setColour(colourOfWord(*(u32*)gProbeColour));
        sprite->setPos(at2);
        sprite->draw(1, 1, 0);
    }
}

int cHUDPlayerUnitMarkerGroup::getArmyWidgetId(int base) {
    return hudOwnArmyWidgetId(base);
}

extern "C" int hudOwnArmyWidgetId(int base) {
    cOrderUnit* unit = hudGetByPlayerIndex(0)->mpOwnUnit;
    if (unit) {
        int kind = unit->getInfo()->mGhostArmy;
        if (kind == 6) {
            kind--;
        }
        base += kind + 1;
    }
    return base;
}

// ---- cHUDUncarriedMarkerGroup ----

void cHUDUncarriedMarkerGroup::update() {
    hudUnitMarkerGroupUpdateKind(this);
    cHUDUnitMarkerGroup::update();
}

void cHUDUncarriedMarkerGroup::render() {
    if (isSelectable()) {
        cHUDUnitMarkerGroup::render();
    }
}

// the frame (slot 47), then the sprite of the HUD's own unit (the army's marker, widget 0xE0 with several player
// armies) in the box colour at 0.7 of the box size, drawn by slot 40; without one "-A-" / "-B-" / " " by the shown army
void cHUDUncarriedMarkerGroup::drawBox() {
    drawFrame();
    sVec2 size;
    sGUIColour colour;
    if (mbSelected) {
        size = vec2Scale(vec2Of(mpLayout->mBoxSizeShown), 0.7f);
        colour.rgba = colourOf(mpLayout->mBoxColourShown);
    } else {
        size = vec2Scale(vec2Of(mpLayout->mBoxSize), 0.7f);
        colour.rgba = colourOf(mpLayout->mBoxColour);
    }
    colour.rgba.a = (u8)(colour.rgba.a * mAlphaScale);
    cHUD* hud = mpHUD;
    if (hud->mpOwnUnit) {
        cSprite* sprite;
        if (!hud->mMultiplePlayerArmies) {
            sprite = hudGetMarkerSpriteOfHud(hud, ((cUnit*)hud->mpOwnUnit)->mOwnerArmy);
        } else {
            sprite = hud->getWidget(0xE0);
        }
        const sVec2* at = getShownPosition();
        sVec2 pos;
        pos.x = at->x;
        pos.y = at->y + mShakeOffsetY;
        f32 grow = mPulseScale;
        size.x *= grow;
        size.y *= grow;
        drawSprite(sprite, pos, size, colour, 0);
        if (!sprite) {
            char text[4];
            if (mpEntity->mArmy == 1) {
                sprintf(text, "-A-");
            } else if (mpEntity->mArmy == 2) {
                sprintf(text, "-B-");
            } else {
                sprintf(text, " ");
            }
            sVec2 textPos = pos;
            textPos.x -= 10.0f;
            textPos.y -= 10.0f;
            textDrawNarrow(gFontTable.mpFonts[3], text, &textPos, (sU8Color*)gProbeColour, 0, (u16)(gDrawLayerCount - 5), 0);
        }
    }
}

extern "C" cSprite* hudGetMarkerSpriteOfHud(cHUD* hud, int index) {
    return hud->getWidget(sHudMarkerWidgetIds[index]);
}

void cHUDUncarriedMarkerGroup::getFrameColour(sU8Color* colour) {
    cHUDUnitMarkerGroup::getFrameColour(colour);
}

void cHUDUncarriedMarkerGroup::startPulse() {
    mPulseTimer = 0.5f;
}

void cHUDUncarriedMarkerGroup::updatePulse() {
    mPulseScale = 1.0f + 0.5f * std::fabs((f32)sin(6.2831855f * (mPulseTimer / 0.5f)));
    f32 step = gFrameTime;
    mPulseTimer = clampLow(mPulseTimer - step, 0.0f);
}

const wchar_t* cHUDUncarriedMarkerGroup::getUnitName(cUnit*) {
    return gMissionData->getTextAux(0x6b)->mpText;
}

int cHUDUncarriedMarkerGroup::isSelectable() {
    return mpEntity->mWidgetCount > 3;
}

s8 cHUDUncarriedMarkerGroup::getGroupType() {
    return mKind;
}

extern "C" void hudUnitMarkerGroupUpdateKind(cHUDUnitMarkerGroup* widget) {
    for (cHUDUnitMarker* marker = (cHUDUnitMarker*)widget->mpList->mRing.mpBegin; marker != widget->mpList->mRing.mpEnd;
         marker = nextMarker(marker)) {
        int kind = marker->mpUnit->getInfo()->mUnitSubType;
        widget->mKind = kind;
        if (kind >= 0x12 && kind <= 0x18) {
            break;
        }
    }
}

int cHUDUncarriedMarkerGroup::getArmyWidgetId(int base) {
    if (mpHUD->mMultiplePlayerArmies) {
        int id = 0xe2;
        if (mbSelected) {
            id = 0xe1;
        }
        return id;
    }
    return base;
}

int cHUDUncarriedMarkerGroup::areUnitsFollowing() {
    cHUDUnitMarker* marker;
    int out = 0;
    int found = 0;
    if (markerWidgetHasNoMarkerOfArmy(this, mpEntity->mArmy)) {
        return 0;
    }
    for (marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        if (markerWidgetIsUnitOfShownArmy(this, marker->mpUnit)) {
            int state = unitFindFirstActionAnswer(marker->mpUnit, &out, 1);
            if (state == 2) {
                found = 1;
            }
            if (state != 0x11 && state != 2 && state != 0xd) {
                return 0;
            }
        }
    }
    return found;
}

int cHUDUncarriedMarkerGroup::areUnitsInSameState() {
    cHUDUnitMarker* marker;
    int first = -1;
    int out = 0;
    if (markerWidgetHasNoMarkerOfArmy(this, mpEntity->mArmy)) {
        return 0;
    }
    for (marker = (cHUDUnitMarker*)mpList->mRing.mpBegin; marker != mpList->mRing.mpEnd; marker = nextMarker(marker)) {
        cUnit* unit = marker->mpUnit;
        if (markerWidgetIsUnitOfShownArmy(this, unit)) {
            int state = unitFindFirstActionAnswer(unit, &out, 1);
            if (state == 0x12 || state == 0xf) {
                continue;
            }
            if (first == -1) {
                first = unitFindFirstActionAnswer(unit, &out, 1);
            }
            if (state != first) {
                return 0;
            }
        }
    }
    return 1;
}

// the controller state sets' slot 3 states (cControllerStateSets builds them): each has its own empty function
class cMarkerState { public: virtual void updateMarkers(); };
class cControllerSet1MarkerState : public cMarkerState { public: virtual void updateMarkers(); };
class cControllerSet2MarkerState : public cMarkerState { public: virtual void updateMarkers(); };
class cPointerMarkerState : public cMarkerState { public: virtual void updateMarkers(); };
class cStickMarkerState : public cMarkerState { public: virtual void updateMarkers(); };

void cControllerSet1MarkerState::updateMarkers() {
}

void cControllerSet2MarkerState::updateMarkers() {
}

void cPointerMarkerState::updateMarkers() {
}

void cStickMarkerState::updateMarkers() {
}

void cHUDUncarriedMarkerGroup::drawRightArrow() {
}

void cHUDUncarriedMarkerGroup::drawLeftArrow() {
}

void cHUDUncarriedMarkerGroup::startFlash(int) {
}

void cHUDUncarriedMarkerGroup::drawBlink() {
}

int cHUDUncarriedMarkerGroup::isSelectFadeActive() {
    return 0;
}

cUnit* cHUDUncarriedMarkerGroup::getUnitOfArmy(int) {
    return 0;
}

void cHUDUncarriedMarkerGroup::show() {
}

sVec2 cHUDPlayerUnitMarkerGroup::getMarkerStartOffset() {
    return mpLayout->mCBPlayerStackPos;
}

sVec2 cHUDPlayerUnitMarkerGroup::getMarkerStep() {
    return mpLayout->mCBPlayerStackSpacing;
}

void cHUDPlayerUnitMarkerGroup::drawName() {
}

void cHUDPlayerUnitMarkerGroup::drawSharedStateIcon() {
}

int cHUDPlayerUnitMarkerGroup::isSelectFadeActive() {
    return 0;
}

cUnit* cHUDPlayerUnitMarkerGroup::getUnitOfArmy(int) {
    return 0;
}

int cHUDPlayerUnitMarkerGroup::isSelectable() {
    return 0;
}

void cHUDPlayerUnitMarkerGroup::drawOwnUnitPanel() {
}

// the template code of the marker list
template class cFixedPoolList<cHUDUnitMarker>;

cHUDUnitMarker::cHUDUnitMarker(cUnit* unit, sWidgetLayout* layout, cHUD* hud) {
    mpUnit = unit;
    mpLayout = layout;
    mpHUD = hud;
    mbShowHealthBar = 1;
    mbDrawUnitIcon = 1;
    mbDrawName = 1;
    mbHighlighted = 0;
}

// the marker's shown position starts at the wanted one and moves from where it was towards it
// at 1500 a second, kept by vec2ClampToLimit from passing it
void cHUDUnitMarker::update() {
    mPosB = *getTargetPosition();
    sVec2 pos = *getShownPosition();
    sVec2 target = *getTargetPosition();
    sVec2 diff = vec2Sub(target, pos);
    f32 dt = gFrameTime;
    f32 step = 1500.0f * dt;
    if (squareRoot(vec2LengthSq(diff)) != 0.0f) {
        f32 length = psSqrtNewton(vec2LengthSq(diff));
        if (length > 1e-6f) {
            f32 inverse = 1.0f / length;
            diff.x *= inverse;
            diff.y *= inverse;
        } else {
            diff.y = 0.0f;
            diff.x = 0.0f;
        }
        diff = vec2Scale(diff, step);
        pos.x += diff.x;
        pos.y += diff.y;
        vec2ClampToLimit(this, &pos, &target, &diff);
        mPosB = pos;
    }
}

extern "C" void vec2ClampToLimit(void*, sVec2* pos, const sVec2* limit, const sVec2* dir) {
    if (dir->x > 0.0f) {
        if (pos->x > limit->x) {
            pos->x = limit->x;
        }
    } else if (pos->x < limit->x) {
        pos->x = limit->x;
    }
    if (dir->y > 0.0f) {
        if (pos->y > limit->y) {
            pos->y = limit->y;
        }
    } else if (pos->y < limit->y) {
        pos->y = limit->y;
    }
}

void cHUDUnitMarker::render() {
    markerDrawHealthBar(this);
    markerDrawUnitIcon(this);
}

// the health bar's colour scale
static inline void setBarColour(f32 r, f32 g, f32 b, f32 a) {
    gBarColourScaleR = r;
    gBarColourScaleG = g;
    gBarColourScaleB = b;
    gBarColourScaleA = a;
}

// a colour byte as a fraction of 255
static inline f32 unitOf(u8 value) {
    f32 fraction = value / 255.0f;
    return fraction;
}

// a colour byte faded with the marker
static inline u8 fadeOf(u8 value, cHUDUnitMarker* marker) {
    value = (u8)(value * marker->mAlphaScale);
    return value;
}

// the marker's health bar at its position plus mLayoutPairs[2], scaled by mLayoutPairs[3] (mLayoutPairs[4] while selected),
// the layout's bar colour faded with the marker; a unit flashing red (mRecentHitTimer) pulses the bar red instead
extern "C" void markerDrawHealthBar(cHUDUnitMarker* marker) {
    if (!marker->mbShowHealthBar) {
        return;
    }
    sVec2 pos = vec2Add(*marker->getShownPosition(), marker->mLayoutPairs[2]);
    f32 scale;
    if (marker->mPromptSelected) {
        scale = marker->mLayoutPairs[4].x;
    } else {
        scale = marker->mLayoutPairs[3].x;
    }
    if (!marker->mPromptSelected) {
        sGUIColour colour = marker->mpLayout->mMarkerBarColour;
        setBarColour(unitOf(colourOf(colour).r), unitOf(colourOf(colour).g), unitOf(colourOf(colour).b),
                     unitOf(fadeOf(colour.rgba.a, marker)));
    } else {
        u8 alpha = fadeOf(colourOf(marker->mpLayout->mMarkerBarColour).a, marker);
        setBarColour(unitOf(colourOf(marker->mpLayout->mMarkerBarColourSelected).r), unitOf(colourOf(marker->mpLayout->mMarkerBarColourSelected).g), unitOf(colourOf(marker->mpLayout->mMarkerBarColourSelected).b),
                     unitOf(alpha));
    }
    if (marker->mpUnit->mRecentHitTimer > 0.0f) {
        f32 pulse = sin(6.2831855f * (marker->mpUnit->mRecentHitTimer / 0.5f));
        gBarColourScaleG = 0.0f;
        gBarColourScaleB = 0.0f;
        gBarColourScaleA = 1.0f;
        gBarColourScaleR = std::fabs(pulse);
    }
    cPlayerController* controller = (cPlayerController*)gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : marker->mpHUD->mHUDNumber];
    hudDrawUnitHealthBar(controller->mpOwnUnit, &pos, marker->mpUnit, scale, marker->mpHUD, 1, 1);
}

// the marker's unit icon at its position plus mLayoutPairs[5]: scaled by mLayoutPairs[6] at alpha 100, or twice mLayoutPairs[7]
// opaque while the unit is selected, faded with the marker
extern "C" void markerDrawUnitIcon(cHUDUnitMarker* marker) {
    if (!marker->mbDrawUnitIcon) {
        return;
    }
    sGUIColour colour;
    colour.rgba.r = 0xFF;
    colour.rgba.g = 0xFF;
    colour.rgba.b = 0xFF;
    colour.rgba.a = 0xFF;
    sVec2 scale;
    sVec2 pos = vec2Add(*marker->getShownPosition(), marker->mLayoutPairs[5]);
    cSprite* icon = (cSprite*)hudGetUnitElement(marker->mpUnit, marker->mpHUD);
    if (marker->mPromptSelected) {
        scale = vec2Of(vec2Scale(marker->mLayoutPairs[7], 2.0f));
        colour.rgba.a = 0xFF;
    } else {
        scale = marker->mLayoutPairs[6];
        colour.rgba.a = 100;
    }
    if (icon) {
        colour.rgba.a = (u8)(colour.rgba.a * marker->mAlphaScale);
        icon->setScale(scale);
        icon->setPos(pos);
        icon->setColour(colourOf(colour));
        icon->mOrder = gDrawLayerCount - 5;
        icon->draw(1, 1, 0);
    }
}

void cHUDUnitMarker::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(mpUnit);
}
