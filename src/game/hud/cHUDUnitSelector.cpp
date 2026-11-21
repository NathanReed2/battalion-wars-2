// The HUD entity of the command icons (cHUDUnitSelector): four fixed pool lists of widgets, the icon that is selected and the
// functions that step through the icons, and small helper functions.
#include "game/cObject.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/cHUDUnitSelectorLists.h"
#include "game/startup_calls.h"
#include "game/net/cPlayerControllers.h"
#include "game/net/cPlayerController.h"
#include "game/net/cGame.h"
#include "game/cHUD.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cPlayerController.h"
#include "game/net/sVec2.h"
#include "game/cUnit.h"
#include "game/cUnitBase.h"
#include "game/cSprite.h"
#include "game/net/cNetGame.h"
#include "game/net/cNetPlayerUnits.h"
#include "game/sControllerStateSet.h"
#include "game/cEnumDescriptor.h"
#include "game/net/placement_new.h"
#include "game/cMemTag.h"
#include "game/gNoObject.h"
#include "game/cHUDMessageBox.h"
#include "game/msl_math_calls.h"
#include "game/sHeapArena.h"
#include "game/drawState.h"
#include "game/cHUDUnitMarkerGroup.h"
#include "game/hudUnitIcons.h"

extern "C" {
void markerWidgetFillFromUnitSet(cHUDUnitMarkerGroup* widget, const cPageRef& page);
bool unitIsCommandedByLocalPlayer(cPlayerControllers* players, cUnit* unit);
int unitFindFirstActionAnswer(cUnit* unit, cUnit** other, int);
void hudDrawUnitMarker(cUnit* unit, int, f32 scale, sVec2* pos, cHUD* hud);
}

extern u32 gGameFrame;                // frame counter
extern s8 gAlphaTestMode;
extern u8 gAlphaCompareReference;
extern cMemTag gLevelTag;            // heap tag of the HUD pools
extern s32 gDrawLayerCount;                // number of draw layers
extern f32 gFrameTime;                // time of one frame

// the angle of the unit marker, zero-initialised
#pragma push
#pragma explicit_zero_data on
f32 gMarkerSpinAngle = 0.0f;
#pragma pop

// The four lists of the entity (their storage is byte arrays in the shared header)
static inline cFixedPoolListBase& itemList(cHUDUnitSelector* e) {
    return e->mItemList;
}
static inline cFixedPoolListBase& widgetList(cHUDUnitSelector* e) {
    return e->mWidgetList;
}
static inline cFixedPoolListBase& list3(cHUDUnitSelector* e) {
    return e->mList3;
}
static inline cFixedPoolListBase& list4(cHUDUnitSelector* e) {
    return e->mList4;
}
// the HUD (in the base)
static inline cHUD* hudOf(cHUDUnitSelector* e) {
    return (cHUD*)e->mpHUD;
}
// the selected item (mpHandle is the list item; the shared header calls it a handle)
static inline cHUDWidgetItem* selected(cHUDUnitSelector* e) {
    return (cHUDWidgetItem*)e->mpHandle;
}
// the ring neighbours of an item's node
static inline sPoolNode* prevNode(cHUDWidgetItem* item) {
    return sPoolRing::nodeOf(item)->mpPrev;
}
static inline sPoolNode* nextNode(cHUDWidgetItem* item) {
    return sPoolRing::nodeOf(item)->mpNext;
}
static inline cHUDWidgetItem* prevItem(cHUDWidgetItem* item) {
    return (cHUDWidgetItem*)(prevNode(item) + 1);
}
static inline cHUDWidgetItem* nextItem(cHUDWidgetItem* item) {
    return (cHUDWidgetItem*)(nextNode(item) + 1);
}

// the pools of the HUD: a fixed count of nodes made up front
static inline u32 slotStride(u32 size, u32 alignment) {
    return (size + alignment) & ~alignment;
}

static inline void createPool(cFixedPoolListBase& list, int count, u32 size) {
    list.mAlignment = 0x10;
    list.mElementSize = slotStride(sizeof(sPoolNode) + size, list.mAlignment);
    u32 bytes = count * list.mElementSize;
    heapAlignTop(list.mAlignment, gLevelTag.mValue, 10);
    list.mpNodes = (sPoolNode*)operator new[](bytes, gLevelTag, 0);
    char* block = (char*)list.mpNodes;
    int i = 0;
    sPoolNode* node = 0;
    while (i < count) {
        node = (sPoolNode*)block;
        if (node) {
            u32 stride = list.mElementSize;
            node->mpNext = (sPoolNode*)(block + stride);
            node->mpPrev = (sPoolNode*)(block - stride);
            node->mpOwner = &list;
            node->mSize = size;
        }
        i++;
        block += list.getElementSize();
    }
    sPoolNode* first = list.mpNodes;
    sPoolNode* freeRing = &list.mRing.mFree;
    list.mRing.mFree.mpPrev = node;
    list.mRing.mFree.mpNext = first;
    first->mpPrev = freeRing;
    list.mRing.mFree.mpPrev->mpNext = freeRing;
    list.mRing.mUsed.mpNext = &list.mRing.mUsed;
    list.mRing.mUsed.mpPrev = &list.mRing.mUsed;
    list.mRing.mpBegin = freeRing;
    list.mRing.mpEnd = freeRing;
    list.mTotal = count;
    list.mCount = 0;
}

inline cHUDWidgetItemPoolList::cHUDWidgetItemPoolList() {
    clear();
}

inline cHUDUnitMarkerGroupPoolList::cHUDUnitMarkerGroupPoolList() {
    clear();
}

inline cHUDPlayerUnitMarkerGroupPoolList::cHUDPlayerUnitMarkerGroupPoolList() {
    clear();
}

inline cHUDUncarriedMarkerGroupPoolList::cHUDUncarriedMarkerGroupPoolList() {
    clear();
}

// the pool's block read back from mpNodes
cHUDUnitSelector::cHUDUnitSelector(cHUD* hud, cHUDVariables* config) : mpHandle(0), mSelectedIndex(0) {
    mpHUD = hud;
    mpVariables = config;
    hudSetSelectionActive(this, 0);
    createPool(mItemList, 0x24, sizeof(cHUDWidgetItem));
    createPool(mWidgetList, 0x24, sizeof(cHUDUnitMarkerGroupItem));
    createPool(mList3, 1, sizeof(cHUDPlayerUnitMarkerGroup));
    createPool(mList4, 1, sizeof(cHUDUncarriedMarkerGroup));
    mSelectionTimer = 0.0f;
    mbInitialised = 0;
    sVec2 icons = mpVariables->mCBOffScreenPos;
    mPosB.x = icons.x;
    mPosB.y = icons.y;
    sVec2 icons2 = mpVariables->mCBOffScreenPos;
    mPosA.x = icons2.x;
    mPosA.y = icons2.y;
    mWidgetCount = 0;
    mColumnCount = 0;
    mArmy = 0;
    mbHasTarget = 0;
    mbShown = 0;
    mTotalWidth = hudEntityGetTotalWidth(this);
    mbCommandIssued = 0;
    mbCyclingWidgets = 0;
    sVec2 home = mpVariables->mCBScreenPos;
    mScreenPos.x = home.x;
    mScreenPos.y = home.y;
}

inline cHUDWidgetItemPoolList::~cHUDWidgetItemPoolList() {
    if (mpNodes) {
        deleteAll();
    }
}

void cHUDWidgetItemPoolList::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        cHUDWidgetItem* element = (cHUDWidgetItem*)mRing.mpBegin;
        delete element;
    }
}

cHUDWidgetItem::~cHUDWidgetItem() {
    delete mpWidget;
}

inline cHUDUnitMarkerGroupPoolList::~cHUDUnitMarkerGroupPoolList() {
    if (mpNodes) {
        deleteAll();
    }
}

void cHUDUnitMarkerGroupPoolList::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        cHUDUnitMarkerGroupItem* element = (cHUDUnitMarkerGroupItem*)mRing.mpBegin;
        delete element;
    }
}

inline cHUDPlayerUnitMarkerGroupPoolList::~cHUDPlayerUnitMarkerGroupPoolList() {
    if (mpNodes) {
        deleteAll();
    }
}

void cHUDPlayerUnitMarkerGroupPoolList::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        cHUDPlayerUnitMarkerGroup* element = (cHUDPlayerUnitMarkerGroup*)mRing.mpBegin;
        delete element;
    }
}

inline cHUDUncarriedMarkerGroupPoolList::~cHUDUncarriedMarkerGroupPoolList() {
    if (mpNodes) {
        deleteAll();
    }
}

void cHUDUncarriedMarkerGroupPoolList::deleteAll() {
    while (mRing.mpBegin != mRing.mpEnd) {
        cHUDUncarriedMarkerGroup* element = (cHUDUncarriedMarkerGroup*)mRing.mpBegin;
        delete element;
    }
}

u32 cHUDWidgetItemPoolList::getElementSize() {
    return mElementSize;
}

u32 cHUDUnitMarkerGroupPoolList::getElementSize() {
    return mElementSize;
}

u32 cHUDPlayerUnitMarkerGroupPoolList::getElementSize() {
    return mElementSize;
}

u32 cHUDUncarriedMarkerGroupPoolList::getElementSize() {
    return mElementSize;
}

cHUDUnitSelector::~cHUDUnitSelector() {
    hudClearWidgets(this);
}

// (vtable slot 12): takes the layout's position, and the same position for every item's widget
void cHUDUnitSelector::init() {
    sVec2 position = this->mpVariables->mCBOffScreenPos;
    this->mPosB.x = position.x;
    this->mPosB.y = position.y;
    const sVec2* start = this->getShownPosition();
    this->mPosA.x = start->x;
    this->mPosA.y = start->y;
    for (cHUDWidgetItem* item = (cHUDWidgetItem*)itemList(this).mRing.mpBegin; item != (cHUDWidgetItem*)itemList(this).mRing.mpEnd;
         item = nextItem(item)) {
        const sVec2* at = item->mpWidget->getTargetPosition();
        cHUDUnitMarkerGroup* widget = item->mpWidget;
        widget->mPosB.x = at->x;
        widget->mPosB.y = at->y;
    }
    this->mbInitialised = 1;
    hudEntityHasSelectionElseActivate(this);
}

// (vtable slot 11): per frame
void cHUDUnitSelector::update() {
    if (this->mWidgetCount > 8) {
        this->mbCyclingWidgets = 1;
    } else {
        this->mbCyclingWidgets = 0;
    }
    if (this->mbCommandIssued == 0) {
        this->mbHasTarget = 0;
    }
    if (this->mbInitialised == 0) {
        init();
    }
    hudEntityUpdateSelectedWidgets(this);
    hudEntityCountDownTimer(this);
    this->mTotalWidth = hudEntityGetTotalWidth(this);
    hudEntityFollowSelection(this);
}

void hudEntityUpdateSelectedWidgets(cHUDUnitSelector* self) {
    hudEntityPlaceWidgets(self);
    if (selected(self)->mpWidget->mCount == 0) {
        self->onButton(0, 1, 0, 0, 0);
    }
    for (cHUDWidgetItem* item = (cHUDWidgetItem*)itemList(self).mRing.mpBegin; item != (cHUDWidgetItem*)itemList(self).mRing.mpEnd;
         item = nextItem(item)) {
        if (item == selected(self)) {
            markerWidgetSetSelected(item->mpWidget, 1);
        } else {
            markerWidgetSetSelected(item->mpWidget, 0);
        }
        item->mpWidget->step();
    }
}

// sVec2 sums / differences returned by value, and a component read through a by-value copy
static inline sVec2 vecSub(sVec2 a, sVec2 b) {
    sVec2 result;
    result.x = a.x - b.x;
    result.y = a.y - b.y;
    return result;
}
static inline sVec2 vecAdd(const sVec2& a, const sVec2& b) {
    sVec2 result;
    result.x = a.x + b.x;
    result.y = a.y + b.y;
    return result;
}
static inline sVec2 vec2Of(sVec2 v) {
    return v;
}

void hudEntityPlaceWidgets(cHUDUnitSelector* self) {
    cHUDUnitMarkerGroup* widget;
    cHUDWidgetItem* item = 0;
    sVec2 offset = {0.0f, 0.0f};
    sVec2 pos;
    sVec2 start = self->mpVariables->mCBScreenPos;
    self->mIconStartPos = start;
    cHUDUnitMarkerGroup* current = !self->mpHandle ? 0 : selected(self)->mpWidget;
    if (!self->mActive) {
        sVec2 off = self->mpVariables->mCBOffScreenPos;
        self->mIconStartPos = off;
    }
    pos.x = self->mIconStartPos.x;
    pos.y = self->mIconStartPos.y;
    for (item = (cHUDWidgetItem*)itemList(self).mRing.mpBegin; item != (cHUDWidgetItem*)itemList(self).mRing.mpEnd; item = nextItem(item)) {
        widget = item->mpWidget;
        if (widget->mWidgetKind == 1) {
            continue;
        }
        offset.x = 0.0f;
        offset.y = 0.0f;
        if (controllerStateSetGetCurrent()->hudItemState()->isItemKeptOnScreen(self, &item, current)) {
            if (!self->mActive) {
                sVec2 delta = vecSub(self->mpVariables->mCBScreenPos, self->mpVariables->mCBOffScreenPos);
                offset = delta;
            }
        } else if (widget->mFlag39) {
            widget->hide();
        }
        int last = self->mColumnCount - 1;
        int frame = widget->mColumn;
        f32 cbSpacingX = vec2Of(self->mpVariables->mCBSpacing).x;
        f32 steps = (f32)(last - frame);
        pos.x = cbSpacingX * steps + self->mIconStartPos.x;
        pos.y = self->mIconStartPos.y + vec2Of(self->mpVariables->mCBSpacing).y;
        if (self->mbCyclingWidgets) {
            if (last == frame) {
                pos.y = pos.y - 16.0f;
            }
        } else if (widget->mbSelected) {
            pos.y = pos.y - 16.0f;
        }
        widget->mPosA = vecAdd(pos, offset);
        if ((widget->mColumn == 0 && widget->mPrevColumn == self->mColumnCount - 1) || (widget->mColumn == self->mColumnCount - 1 && widget->mPrevColumn == 0)) {
            const sVec2* at = widget->getTargetPosition();
            widget->mPosB.x = at->x;
            widget->mPosB.y = at->y;
            markerWidgetStartFade(widget, 0.5f, 0, 0);
        }
    }
}

void hudEntityCountDownTimer(cHUDUnitSelector* self) {
    if (self->mActive) {
        f32 dt = gFrameTime;
        self->mSelectionTimer = self->mSelectionTimer - dt;
        if (self->mSelectionTimer < 0.0f) {
            hudSetSelectionActive(self, 0);
            self->mSelectionTimer = 0.0f;
        }
    }
}

// (vtable slot 5, render): draws the widgets that are on show
void cHUDUnitSelector::render() {
    if (gAlphaTestMode != 1 || gAlphaCompareReference != 1) {
        gxSetAlphaCompareMode(1, 1);
    }
    for (cHUDWidgetItem* item = (cHUDWidgetItem*)itemList(this).mRing.mpBegin; item != (cHUDWidgetItem*)itemList(this).mRing.mpEnd;
         item = nextItem(item)) {
        if (item->mpWidget->mWidgetKind == 1 || this->mMode != 1) {
            item->mpWidget->render();
        }
    }
}

// a position moved by an offset
static inline void offsetBy(sVec2* pos, sVec2 offset) {
    pos->x = pos->x + offset.x;
    pos->y = pos->y + offset.y;
}

// the marker's spin: the sprite turned by the angle gMarkerSpinAngle
static inline void turnMarker(cSprite* sprite) {
    sVec2 turn;
    turn.x = (f32)sin(gMarkerSpinAngle);
    turn.y = (f32)cos(gMarkerSpinAngle);
    sprite->setRotation(turn);
}

void hudDrawUnitMarker(cUnit* unit, int, f32 scale, sVec2* __restrict pos, cHUD* hud) {
    offsetBy(pos, hud->mVariables->mOverHeadSpriteOffset);
    pos->y = pos->y + hudCalcUnitSwing(unit, 5.0f);
    cSprite* sprite = hudGetUnitElement(unit, hud);
    if (sprite) {
        sVec2 size = hud->mVariables->mOverHeadSpriteScale;
        f32 sx = size.x;
        f32 sy = size.y;
        f32 dx = sx - 0.5f;
        f32 dy = sy - 0.5f;
        size.x = dx >= 0.0f ? sx : 0.5f;
        size.y = dy >= 0.0f ? sy : 0.5f;
        if (scale < 1.0f && scale > 0.0f && (unitIsCommandedByLocalPlayer(gPlayerControllers, unit) || gGame.mpSession->mpPlayerUnits->isPlayerObject((cNetObject*)unit))) {
            size.x = size.y = 1.0f;
        } else if (scale > 0.0f) {
            size.x = scale;
            size.y = scale;
        }
        sprite->setScale(size);
        sprite->mOrder = gDrawLayerCount - 5;
        sprite->setPos(*pos);
        sU8Color old;
        turnMarker(sprite);
        sU8Color colour;
        u32 oldWord = *reinterpret_cast<const u32*>(&sprite->mColour);
        old = *reinterpret_cast<const sU8Color*>(&oldWord);
        colour.r = gProbeColour[0];
        colour.g = gProbeColour[1];
        colour.b = gProbeColour[2];
        colour.a = gProbeColour[3];
        sprite->setColour(colour);
        if ((int)(u8)gAlphaTestMode != 1 || gAlphaCompareReference != 1) {
            gxSetAlphaCompareMode(1, 1);
        }
        sprite->draw(1, 1, 0);
        sprite->setColour(old);
    }
}

// (vtable slot 13): a button on the icons; returns whether the selection changed
#pragma opt_propagation off
int cHUDUnitSelector::onButton(int button, s8 a, s8 b, s8 c, s8 d) {
    cHUDWidgetItem* startSlot;
    cHUDWidgetItem* end = (cHUDWidgetItem*)mItemList.mRing.mpEnd;
    bool moved;
    int changed = 0;
    if (a) {
        hudSetSelectionActive(this, 1);
    }
    if (!hudEntityHasSelectionElseActivate(this)) {
        return 0;
    }
    cHUDWidgetItem* start = selected(this);
    if (button == 5) {
        hudEntityAssignArmyToSelectedUnit(this);
        return 0;
    }
    if (button == 1 || (button == 2 && !start->mpWidget->mFlag39)) {
        do {
            mpHandle = (sTargetHandle*)nextItem(selected(this));
            if (selected(this) == end) {
                mpHandle = (sTargetHandle*)nextItem(selected(this));
            }
            if (!selected(this)->mpWidget) {
                break;
            }
            if (selected(this)->mpWidget->isSelectable()) {
                break;
            }
        } while (selected(this) != start);
        moved = selected(this) != start;
        changed = moved;
        if (mpHandle && moved) {
            hudUnitMarkerGroupStartShake(selected(this)->mpWidget);
        }
        hudEntityStepWidgetFrames(this);
    } else if (button == 0) {
        do {
            mpHandle = (sTargetHandle*)prevItem(selected(this));
            if (selected(this) == end) {
                mpHandle = (sTargetHandle*)prevItem(selected(this));
            }
            if (!selected(this)->mpWidget) {
                break;
            }
            if (selected(this)->mpWidget->isSelectable()) {
                break;
            }
        } while (selected(this) != start);
        moved = selected(this) != start;
        changed = moved;
        if (mpHandle && moved) {
            hudUnitMarkerGroupStartShake(selected(this)->mpWidget);
        }
        hudEntityStepWidgetFramesBackwards(this);
    }
    cHUDUnitMarkerGroup* widget = selected(this)->mpWidget;
    if (b) {
        cHUDWidgetItem* now = selected(this);
        startSlot = start;
        if ((s8)hudEntityHandleItemButton(this, &startSlot, &now, button)) {
            if (mpHandle) {
                markerWidgetSelectFirstOfShownArmy(selected(this)->mpWidget);
            }
            return changed;
        }
    }
    if (mActive && mpHandle && widget) {
        if (button == 3) {
            changed = widget->moveSelection(0, 0, d);
        } else if (button == 4) {
            changed = widget->moveSelection(1, c, d);
        }
    }
    hudEntityResetTimerFromConfig(this);
    return changed;
}
#pragma opt_propagation reset

// the base widget's slot 16: whether it made markers
int cHUDUnitMarkerGroup::isSelectable() {
    return mCount != 0;
}

void hudEntityStepWidgetFrames(cHUDUnitSelector* self) {
    if (self->mbCyclingWidgets) {
        cHUDUnitMarkerGroup* widget;
        for (cHUDWidgetItem* item = (cHUDWidgetItem*)itemList(self).mRing.mpBegin;
             item != (cHUDWidgetItem*)itemList(self).mRing.mpEnd; item = nextItem(item)) {
            widget = item->mpWidget;
            int frame = widget->mColumn;
            if (widget->mWidgetKind != 1) {
                frame++;
                if (frame == self->mColumnCount) {
                    frame = 0;
                    markerWidgetStartFade(widget, 0.05f, 1, 1);
                }
                widget->mPrevColumn = widget->mColumn;
                widget->mColumn = frame;
            }
        }
    }
}

void hudEntityStepWidgetFramesBackwards(cHUDUnitSelector* self) {
    if (self->mbCyclingWidgets) {
        cHUDUnitMarkerGroup* widget;
        for (cHUDWidgetItem* item = (cHUDWidgetItem*)itemList(self).mRing.mpBegin;
             item != (cHUDWidgetItem*)itemList(self).mRing.mpEnd; item = nextItem(item)) {
            widget = item->mpWidget;
            int frame = widget->mColumn;
            if (widget->mWidgetKind != 1) {
                frame--;
                if (frame < 0) {
                    frame = self->mColumnCount - 1;
                    markerWidgetStartFade(widget, 0.05f, 1, 1);
                }
                widget->mPrevColumn = widget->mColumn;
                widget->mColumn = frame;
            }
        }
    }
}

bool hudEntityHasSelectionElseActivate(cHUDUnitSelector* self) {
    bool hasSelection = true;
    if (self->mpHandle == 0) {
        hudSelectItemByCursor(self);
        hudSetSelectionActive(self, 1);
        hasSelection = false;
    }
    return hasSelection;
}

int hudEntityHandleItemButton(cHUDUnitSelector* self, cHUDWidgetItem** __restrict pItem, cHUDWidgetItem**, int button) {
    if (*pItem != selected(self)) {
        if ((*pItem)->mpWidget->mFlag39) {
            (*pItem)->mpWidget->hide();
            if (self->mActive) {
                selected(self)->mpWidget->show();
                return 1;
            }
        }
    } else if (button == 4) {
        if (!selected(self)->mpWidget->mFlag39 && self->mActive) {
            selected(self)->mpWidget->show();
            return 1;
        }
    }
    return 0;
}

void hudEntityFillItemFromUnitSet(cHUDUnitSelector*, cHUDWidgetItem* item, cPageRef page) {
    markerWidgetFillFromUnitSet(item->mpWidget, page);
}

inline cHUDPlayerUnitMarkerGroup::cHUDPlayerUnitMarkerGroup(sWidgetLayout* layout, cHUD* hud, int a, int b) : cHUDUnitMarkerGroup(layout, hud, a, b) {
    mWidgetKind = 1;
    mpUnitElement = 0;
    mpUnitSprite = 0;
}

inline cHUDUncarriedMarkerGroup::cHUDUncarriedMarkerGroup(sWidgetLayout* layout, cHUD* hud, int a, int b) : cHUDUnitMarkerGroup(layout, hud, a, b) {
    mWidgetKind = 2;
}

// kind 0 = the second list, 1 = the third, 2 = the fourth; the item goes in the first
extern "C" cHUDWidgetItem* hudMakeWidget(cHUDUnitSelector* self, cPageRef page, int kind, int id, void* value) {
    cHUDWidgetItem* item = 0;
    cHUDUnitMarkerGroup* widget = 0;
    if (kind == 0) {
        void* memory = self->mWidgetList.alloc(0xB4);
        widget = new (memory) cHUDUnitMarkerGroup((sWidgetLayout*)self->mpVariables, hudOf(self), id, (int)value);
    } else if (kind == 1) {
        void* memory = self->mList3.alloc(0xBC);
        widget = new (memory) cHUDPlayerUnitMarkerGroup((sWidgetLayout*)self->mpVariables, hudOf(self), id, 0);
    } else if (kind == 2) {
        void* memory = self->mList4.alloc(0xB4);
        widget = new (memory) cHUDUncarriedMarkerGroup((sWidgetLayout*)self->mpVariables, hudOf(self), id, 0);
    }
    if (widget) {
        const sVec2* a = self->getTargetPosition();
        widget->mPosA.x = a->x;
        widget->mPosA.y = a->y;
        const sVec2* b = self->getShownPosition();
        widget->mPosB.x = b->x;
        widget->mPosB.y = b->y;
        widget->layoutMarkers(1);
        if (widget->mWidgetKind != 1) {
            int n = self->mColumnCount++;
            widget->mPrevColumn = widget->mColumn;
            widget->mColumn = n;
        }
        item = new (self->mItemList.alloc(8)) cHUDWidgetItem(widget);
        markerWidgetFillFromUnitSet(widget, page);
        self->mWidgetCount++;
    }
    return item;
}

void hudClearWidgets(cHUDUnitSelector* self) {
    itemList(self).deleteAll();
    widgetList(self).deleteAll();
    list3(self).deleteAll();
    list4(self).deleteAll();
    self->mpHandle = 0;
    self->mWidgetCount = 0;
    self->mColumnCount = 0;
}

// the time is read from the layout
void hudSetSelectionActive(cHUDUnitSelector* self, int on) {
    if (on) {
        hudEntityResetTimerFromConfig(self);
        if (!self->mbShown) {
            self->mbShown = 1;
        }
        hudEntityClampX(self);
    } else {
        f32 time = -0.1f;
        self->mbCommandIssued = 0;
        self->mSelectionTimer = time;
        if (self->mpHandle && selected(self)->mpWidget) {
            selected(self)->mpWidget->hide();
        }
        if (self->mbShown) {
            self->mbShown = 0;
        }
    }
    self->mActive = on;
}

s8 hudEntityGetSelectedWidgetGroupType(cHUDUnitSelector* self) {
    if (self->mpHandle == 0) {
        return -1;
    } else {
        return selected(self)->mpWidget->getGroupType();
    }
}

s8 hudGetSelectedWidgetType(cHUDUnitSelector* self) {
    if (!self->mpHandle) {
        return -1;
    }
    return selected(self)->mpWidget->mWidgetKind;
}

s8 hudGetSelectedWidgetFlag(cHUDUnitSelector* self) {
    if (self->mpHandle == 0) {
        return 0;
    } else {
        return selected(self)->mpWidget->mFlag39;
    }
}

void hudSelectWidgetOfUnitKind(cHUDUnitSelector* self, cUnit* unit) {
    if (unit) {
        hudSelectLastWidgetOfKind(self, unit->getGroupType());
    }
}

void hudSelectLastWidgetOfKind(cHUDUnitSelector* self, int kind) {
    for (cHUDWidgetItem* item = (cHUDWidgetItem*)itemList(self).mRing.mpBegin; item != (cHUDWidgetItem*)itemList(self).mRing.mpEnd;
         item = nextItem(item)) {
        if (item->mpWidget && item->mpWidget->mWidgetKind == 0 && item->mpWidget->getGroupType() == kind && selected(self) != item) {
            markerWidgetSetSelected(selected(self)->mpWidget, 0);
            self->mpHandle = (sTargetHandle*)item;
            markerWidgetSetSelected(item->mpWidget, 1);
        }
    }
    hudEntityFollowSelection(self);
}

void hudEntityFollowSelection(cHUDUnitSelector* self) {
    cHUDUnitMarkerGroup* other;
    if (!self->mbCyclingWidgets) {
        return;
    }
    cHUDUnitMarkerGroup* widget = selected(self)->mpWidget;
    if (!widget) {
        return;
    }
    int last = self->mColumnCount - 1;
    widget->mPrevColumn = last;
    widget->mColumn = last;
    int frame = selected(self)->mpWidget->mColumn;
    cHUDWidgetItem* item = nextItem(selected(self));
    if (item != selected(self)) {
        for (; item != selected(self); item = nextItem(item)) {
            if (item != (cHUDWidgetItem*)itemList(self).mRing.mpEnd) {
                other = item->mpWidget;
                if (other->mWidgetKind != 1) {
                    frame--;
                    if (frame < 0) {
                        frame = self->mColumnCount - 1;
                    }
                    other->mPrevColumn = frame;
                    other->mColumn = frame;
                }
            }
        }
    }
    for (cHUDUncarriedMarkerGroup* element = (cHUDUncarriedMarkerGroup*)list4(self).mRing.mpBegin; element != (cHUDUncarriedMarkerGroup*)list4(self).mRing.mpEnd;
         element = (cHUDUncarriedMarkerGroup*)(sPoolRing::nodeOf(element)->mpNext + 1)) {
        if (element->mColumn < 1) {
            hudOf(self)->mpController->mpCursorState->mbBuilt = 0;
        }
    }
}

void hudEntityResetTimerFromConfig(cHUDUnitSelector* self) {
    self->mSelectionTimer = self->mpVariables->mCBTime;
}

// the player the HUD belongs to (0 in a network game)
static inline int hudPlayer(cHUDUnitSelector* self) {
    return gGame.mIsNetworkGame ? 0 : hudOf(self)->mHUDNumber;
}

void hudSelectItemByCursor(cHUDUnitSelector* self) {
    self->mpHandle = (sTargetHandle*)itemList(self).mRing.mpBegin;
    cPlayerControllers* players = gPlayerControllers;
    if ((s8)players->mpPlayer[hudPlayer(self)]->mpCursorState->mCount <= 0) {
        return;
    }
    self->mpHandle = (sTargetHandle*)nextItem(selected(self));
    if ((s8)gPlayerControllers->mpPlayer[hudPlayer(self)]->mpCursorState->mCount != 1) {
        return;
    }
    self->mpHandle = (sTargetHandle*)nextItem(selected(self));
}

void hudEntitySetList3Mode(cHUDUnitSelector* self, f32 time, int a, int b) {
    for (cHUDPlayerUnitMarkerGroup* widget = (cHUDPlayerUnitMarkerGroup*)list3(self).mRing.mpBegin; widget != (cHUDPlayerUnitMarkerGroup*)list3(self).mRing.mpEnd;
         widget = (cHUDPlayerUnitMarkerGroup*)(sPoolRing::nodeOf(widget)->mpNext + 1)) {
        markerWidgetStartFade(widget, time, a, b);
    }
}

s32 hudEntityGetList3Mode(cHUDUnitSelector* self) {
    cHUDComponent* first = (cHUDPlayerUnitMarkerGroup*)list3(self).mRing.mpBegin;     // the base's mMode
    return first->mMode;
}

void hudEntitySelectFirstOfShownArmy(cHUDUnitSelector* self) {
    if (self->mpHandle) {
        markerWidgetSelectFirstOfShownArmy(selected(self)->mpWidget);
    }
}

int hudEntityIsSelectedGroupFollowing(cHUDUnitSelector* self) {
    if (self->mpHandle == 0) {
        return 0;
    } else {
        return selected(self)->mpWidget->areUnitsFollowing();
    }
}

void hudEntityFlashAttackOrder(cHUDUnitSelector* self) {
    if (self->mpHandle) {
        cHUDUnitMarkerGroup* widget = selected(self)->mpWidget;
        if (!widget->mFlag39) {
            widget->mbFlashAttackOrder = 1;
            widget->mSelectFade = 0.0f;
        }
    }
}

void hudEntityFlashCallOrder(cHUDUnitSelector* self) {
    if (self->mpHandle) {
        cHUDUnitMarkerGroup* widget = selected(self)->mpWidget;
        widget->mbFlashCallOrder = 1;
        widget->mSelectFade = 0.0f;
    }
}

void hudEntityFlashMoveOrder(cHUDUnitSelector* self) {
    if (self->mpHandle) {
        cHUDUnitMarkerGroup* widget = selected(self)->mpWidget;
        if (!widget->mFlag39) {
            widget->mbFlashMoveOrder = 1;
            widget->mSelectFade = 0.0f;
        }
    }
}
// the widget's kind read into an s8 local (the kind compare); the unit's tests an early return
void hudEntitySetStateOfMultiCountWidgets(cHUDUnitSelector* self, cUnit* unit) {
    cHUDUnitMarkerGroup* widget;
    if (!unit || unit->mbRemovedFromPage || unit->mbPOW) {
        return;
    }
    if (hudOf(self)->mbComponentsVisible) {
        for (cHUDWidgetItem* item = (cHUDWidgetItem*)itemList(self).mRing.mpBegin; item != (cHUDWidgetItem*)itemList(self).mRing.mpEnd;
             item = nextItem(item)) {
            widget = item->mpWidget;
            int kind = unit->getGroupType();
            s8 widgetKind = widget->getGroupType();
            if (widgetKind == kind && item->mpWidget && item->mpWidget->mCount > 1) {
                item->mpWidget->startFlash(2);
                hudSetSelectionActive(self, 1);
                hudPlaySoundAtCamera(hudOf(self), 0x25, 0, 0);
            }
        }
    }
}

void hudEntitySetStateOfWidgetsOfUnitGroup(cHUDUnitSelector* self, cUnit* unit) {
    cHUDUnitMarkerGroup* widget;
    for (cHUDWidgetItem* item = (cHUDWidgetItem*)itemList(self).mRing.mpBegin; item != (cHUDWidgetItem*)itemList(self).mRing.mpEnd;
         item = nextItem(item)) {
        widget = item->mpWidget;
        if (widget) {
            if (widget->getGroupType() == unit->getGroupType()) {
                widget->startFlash(3);
                hudSetSelectionActive(self, 1);
            }
        }
    }
}

// the object the widget stands for gets the entity's army value
struct sUnitArmyView {
    u8 pad_000[0x370];
    s32 mArmy;
};

void hudEntityAssignArmyToSelectedUnit(cHUDUnitSelector* self) {
    if (self->mArmy != 0) {
        sUnitArmyView* object = (sUnitArmyView*)selected(self)->mpWidget->getUnitOfArmy(0);
        if (!object) {
            int kind = 0;
            if (self->mArmy == 1) {
                kind = 2;
            } else if (self->mArmy == 2) {
                kind = 1;
            }
            object = (sUnitArmyView*)selected(self)->mpWidget->getUnitOfArmy(kind);
        }
        if (object) {
            object->mArmy = self->mArmy;
        }
    }
}

void hudEntityClearKeepOnScreen(cHUDUnitSelector* self) {
    for (cHUDWidgetItem* item = (cHUDWidgetItem*)itemList(self).mRing.mpBegin; item != (cHUDWidgetItem*)itemList(self).mRing.mpEnd;
         item = nextItem(item)) {
        if (item->mpWidget) {
            item->mpWidget->mbKeepOnScreen = 0;
        }
    }
}

int hudGetPlayerIndex(cHUDUnitSelector* self) {
    return hudOf(self)->mHUDNumber;
}

f32 hudEntityGetTotalWidth(cHUDUnitSelector* self) {
    cHUDUnitMarkerGroupItem* widget = (cHUDUnitMarkerGroupItem*)widgetList(self).mRing.mpBegin;
    f32 total = 0.0f;
    while (widget != (cHUDUnitMarkerGroupItem*)widgetList(self).mRing.mpEnd) {
        total += sVec2(self->mpVariables->mCBSpacing).x;
        widget = (cHUDUnitMarkerGroupItem*)(sPoolRing::nodeOf(widget)->mpNext + 1);
    }
    return total - sVec2(self->mpVariables->mCBSpacing).x;
}

// a select on floats that returns double
static inline double maxD(f32 a, f32 b) {
    return (a - b) >= 0.0f ? a : b;
}

// formation marker to entity marker
static inline f32 formationWidth(cHUDUnitSelector* self) {
    sVec2 left = self->mpVariables->mCBFormationScreenPos;
    sVec2 right = self->mpVariables->mCBScreenPos;
    return right.x - left.x;
}

void hudEntityClampX(cHUDUnitSelector* self) {
    f32 high;
    if (gPlayerControllers->mpPlayer[hudPlayer(self)]->mbCanUseCursor) {
        if (!self->mActive) {
            sVec2 home = self->mpVariables->mCBScreenPos;
            self->mScreenPos = home;
        }
        f32 width = formationWidth(self);
        f32 m = maxD(self->mScreenPos.x, 50.0f + width);
        high = 590.0f - self->mTotalWidth;
        f32 highMinusM = high - m;
        self->mScreenPos.x = highMinusM >= 0.0f ? m : high;
    }
}

void hudUnitSelectorStartPulse(cHUDUnitSelector* self) {
    cHUDUnitMarkerGroup* widget = selected(self)->mpWidget;
    if (widget) {
        widget->startPulse();
    }
}

bool hudEntityIsSecondListReady(cHUDUnitSelector* self) {
    for (cHUDUnitMarkerGroupItem* widget = (cHUDUnitMarkerGroupItem*)widgetList(self).mRing.mpBegin;
         widget != (cHUDUnitMarkerGroupItem*)widgetList(self).mRing.mpEnd;
         widget = (cHUDUnitMarkerGroupItem*)(sPoolRing::nodeOf(widget)->mpNext + 1)) {
        if (!markerWidgetHasNoMarkerOfArmy(widget, self->mArmy) && !widget->areUnitsInactive()) {
            return false;
        }
    }
    return true;
}

// the item-list states of cControllerStateSets's controller sets (each set's state 2): slot 0 tests an item
// against the target, slot 1 moves the entity's selection
// the common base: its vtable is stripped by the link (only the derived constructors in cControllerStateSets refer to the
// derived tables)
class cHudItemState {
public:
    virtual bool isItemKeptOnScreen(void*, cHUDWidgetItem** pItem, cHUDUnitMarkerGroup* target) = 0;
    virtual int advanceSelection(cHUDUnitSelector* entity, cHUDWidgetItem** pEnd, s8 a, s8 b);
};

class cControllerSet1HudItemState : public cHudItemState {
public:
    virtual bool isItemKeptOnScreen(void*, cHUDWidgetItem** pItem, cHUDUnitMarkerGroup* target);
    virtual int advanceSelection(cHUDUnitSelector* entity, cHUDWidgetItem**, s8 a, s8 b);
};

class cControllerSet2HudItemState : public cHudItemState {
public:
    virtual bool isItemKeptOnScreen(void*, cHUDWidgetItem** pItem, cHUDUnitMarkerGroup* target);
};

class cPointerHudItemState : public cHudItemState {
public:
    virtual bool isItemKeptOnScreen(void*, cHUDWidgetItem** pItem, cHUDUnitMarkerGroup* target);
};

class cStickHudItemState : public cHudItemState {
public:
    virtual bool isItemKeptOnScreen(void*, cHUDWidgetItem** pItem, cHUDUnitMarkerGroup* target);
    virtual int advanceSelection(cHUDUnitSelector* entity, cHUDWidgetItem**, s8 a, s8 b);
};

bool cControllerSet1HudItemState::isItemKeptOnScreen(void*, cHUDWidgetItem** pItem, cHUDUnitMarkerGroup* target) {
    cHUDUnitMarkerGroup* widget = (*pItem)->mpWidget;
    if (widget->mbKeepOnScreen || (widget == target && widget->mFlag39)) {
        return true;
    }
    return false;
}

bool cControllerSet2HudItemState::isItemKeptOnScreen(void*, cHUDWidgetItem** pItem, cHUDUnitMarkerGroup* target) {
    return (*pItem)->mpWidget == target;
}

bool cPointerHudItemState::isItemKeptOnScreen(void*, cHUDWidgetItem** pItem, cHUDUnitMarkerGroup* target) {
    return (*pItem)->mpWidget == target;
}

bool cStickHudItemState::isItemKeptOnScreen(void*, cHUDWidgetItem** pItem, cHUDUnitMarkerGroup* target) {
    return (*pItem)->mpWidget == target;
}

int cHudItemState::advanceSelection(cHUDUnitSelector* entity, cHUDWidgetItem** pEnd, s8 a, s8 b) {
    if (!selected(entity)->mpWidget->mFlag39) {
        do {
            entity->mpHandle = (sTargetHandle*)nextItem(selected(entity));
            if ((cHUDWidgetItem*)entity->mpHandle == (cHUDWidgetItem*)itemList(entity).mRing.mpEnd) {
                entity->mpHandle = (sTargetHandle*)nextItem(selected(entity));
            }
            if (!selected(entity)->mpWidget) {
                break;
            }
            if (selected(entity)->mpWidget->isSelectable()) {
                break;
            }
        } while (selected(entity) != *pEnd);
        if (entity->mpHandle) {
            hudUnitMarkerGroupStartShake(selected(entity)->mpWidget);
        }
        return 0;
    }
    return selected(entity)->mpWidget->moveSelection(0, a, b);
}

int cControllerSet1HudItemState::advanceSelection(cHUDUnitSelector* entity, cHUDWidgetItem**, s8 a, s8 b) {
    return selected(entity)->mpWidget->moveSelection(0, a, b);
}

int cStickHudItemState::advanceSelection(cHUDUnitSelector* entity, cHUDWidgetItem**, s8 a, s8 b) {
    return selected(entity)->mpWidget->moveSelection(0, a, b);
}

// the code of the four lists
template class cFixedPoolList<cHUDWidgetItem>;
template class cFixedPoolList<cHUDUncarriedMarkerGroup>;
template class cFixedPoolList<cHUDPlayerUnitMarkerGroup>;
template class cFixedPoolList<cHUDUnitMarkerGroupItem>;
