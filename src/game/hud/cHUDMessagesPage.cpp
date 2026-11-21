// HUD message list (cHUDMessagesPage) and the mission clock (cHUDTimer, a fading HUD component).
#include "game/kuju_ps.h"
#include "game/cHUDTimer.h"
#include "game/cHUDMessagesPage.h"
#include "game/cHUDClickableTextInl.h"
#include "game/gNoObject.h"
#include "game/cHUDMessageBox.h"
#include "game/cStartupScreen.h"
#include "game/cCheatCodeReader.h"
#include "game/cSprite.h"
#include "game/cFontTable.h"
#include "game/frame_time.h"
#include "game/startup_calls.h"
#include "game/cHUD.h"
#include "game/cHUDVariables.h"
#include "game/net/cOrderUnit.h"
#include "game/net/cHUDUnitSelector.h"
#include "game/net/cPlayerController.h"
#include "game/net/sVec2.h"
#include "game/net/cGame.h"
#include "game/net/settings_calls.h"
#include "game/net/lobby_calls.h"
#include "game/msl_math_calls.h"
#include "game/vec_ops.h"
#include "game/version.h"
#include "game/cPlayerAim.h"
#include "game/cHUDPauseMenu.h"
#include "game/scriptBindings.h"
#include "game/cLog.h"
#include "game/cArmyAllegiance.h"
#if BUILD_VERSION == BW2_EU
#include "game/cViewer.h"
#include "game/sGraphicsState.h"
#include "game/scalar_ops.h"
#include "revolution/GX/GXTransform.h"
#endif

extern "C" {
double __fabs(double x);
}

extern "C" {
#if BUILD_VERSION == BW2_EU
f32 hudMessageListRowHeight(cHUDMessagesPage* list, int row);
f32 videoLayoutXToScreenX(f32 x);
f32 videoLayoutWidthToScreenWidth(f32 width);    // EU (cShoreGrids)
void viewGetClipRectCorners(cViewer*, s16*, s16*);
void viewSetClipRectFromCorners(cViewer* view, const s16* topLeft, const s16* bottomRight);
#endif
}
#if BUILD_VERSION == BW2_EU
extern u8 gWideScreen;
extern cViewer* gCurrentView;
#endif

extern u32 sOutOfBoundsText;                // the string id of the out-of-bounds message
extern u8 gShowTimer;
extern const s32 gPanelItemTextId[1];          // string id of the item above
extern sVec2 gPanelLeftItemOffset;                  // cHUDObjectivesPage
extern const sVec2 gPanelRightItemOffset;

struct sFadeRange {
  f32 mLow;
  f32 mHigh;
  f32 mReverseTime;
    sFadeRange(f32 low, f32 high, f32 other) : mLow(low), mHigh(high), mReverseTime(other) {}
};

// set by the static initialiser
sFadeRange gHUDClockPlaceFadeRange(0.0f, 0.35f, 0.5f);
sFadeRange gHUDClockAlphaFadeRange(0.25f, 0.5f, 0.5f);
sFadeRange gHUDClockFadeTimeRange(0.0f, 0.5f, 0.5f);
sScreenColour kHUDClockPulseColour(250, 50, 10, 255);

// where the clock's digits and colon sit, relative to the component: tens of minutes, minutes, colon, tens of seconds, seconds
const sVec2 sClockDigitOffsets[5] = {{-30.0f, 19.0f}, {-15.0f, 19.0f}, {0.0f, 19.0f}, {15.0f, 19.0f}, {30.0f, 19.0f}};

// HUD layout positions, from the component's position
#if BUILD_VERSION >= BW2_JP
// JP: 5 px further right, the slot above 3 px higher; the list 7 px further right
sVec2 gHudSlotAbovePos = {250.0f, -148.0f};
sVec2 gHudSlotBelowPos = {250.0f, 60.0f};
sVec2 gHudArrowAboveOffset = {250.0f, -90.0f};
sVec2 gHudArrowBelowOffset = {250.0f, 0.0f};
const sVec2 sMessageListOffset = {-46.0f, -44.0f};
#else
sVec2 gHudSlotAbovePos = {245.0f, -145.0f};     // slot above
sVec2 gHudSlotBelowPos = {245.0f, 60.0f};       // slot below
sVec2 gHudArrowAboveOffset = {245.0f, -90.0f};      // arrow above
sVec2 gHudArrowBelowOffset = {245.0f, 0.0f};        // arrow below
const sVec2 sMessageListOffset = {-53.0f, -44.0f};
#endif
#if BUILD_VERSION == BW2_EU
const sVec2 kMessageClipInset = {-3.0f, -3.0f};       // EU: the rows' clip, inside the back (widget 0xA5)
extern const f32 kMessageListHeight;
extern const f32 kMessageClipHalfWidth;
extern const f32 kMessageRowsTop;
#elif BUILD_VERSION < BW2_EU
const sVec2 sMessageListSize = {260.0f, 0.0f};
#endif

static inline sVec2 sub2(const sVec2& a, const sVec2& b) {
    sVec2 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    return r;
}

static inline sVec2 mul2(const sVec2& a, f32 s) {
    sVec2 r;
    r.x = a.x * s;
    r.y = a.y * s;
    return r;
}

static inline sVec2 add2(const sVec2& a, const sVec2& b) {
    sVec2 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}

// a * (1 - t) + b * t
static inline f32 lerp(f32 a, f32 b, f32 t) {
    f32 inverse = 1.0f - t;
    return a * inverse + b * t;
}

static inline sGUIColour colourOf(u32 packed) {
    sGUIColour colour;
    colour.packed = packed;
    return colour;
}

// the player the list's HUD belongs to: the first in a network game
static inline cPlayerControllerView* localPlayer(const cHUDMessagesPage* list) {
    return gPlayerControllers->mpPlayer[gGame.mIsNetworkGame ? 0 : list->mpHUD->mHUDNumber];
}

// a button counts when its lock byte is clear and bit 0 of its byte is set
static inline bool padScrollUpA(cPlayerControllerView* player) {
    if (player->mbMenuUpDisabled) {
        return false;
    }
    return player->mMenuUpState & 1;
}

static inline bool padScrollUpB(cPlayerControllerView* player) {
    if (player->mbMenuUpAltDisabled) {
        return false;
    }
    return player->mMenuUpAltState & 1;
}

static inline bool padScrollDownA(cPlayerControllerView* player) {
    if (player->mbMenuDownDisabled) {
        return false;
    }
    return player->mMenuDownState & 1;
}

static inline bool padScrollDownB(cPlayerControllerView* player) {
    if (player->mbMenuDownAltDisabled) {
        return false;
    }
    return player->mMenuDownAltState & 1;
}

// the click on the arrow under the cursor
static inline bool padClick(cPlayerControllerView* player) {
    if (player->mbMenuSelectDisabled) {
        return false;
    }
    return player->mMenuSelectState & 1;
}

// the draw order of the HUD layer, one hundredth of a layer lower
static inline u16 hudOrderBelow() {
    u16 order = gDrawLayerCount - 5;
    return (u16)((f32)order - 0.026f);
}

cHUDMessagesPage::cHUDMessagesPage(int value, cHUD* hud)
    : cHUDMenuPage(value, hud),
      mRowSpacing(95.0f),
      mHovered(-1),
      mItemA(false, kColourByteBlack),
      mItemB(0x118, 2, 8, true, colourOf(*(u32*)gProbeColour)),
      mSlotA(hud, 0x4B, gHudSlotAbovePos, false, 0.0f),
      mSlotB(hud, 0x4C, gHudSlotBelowPos, false, 0.0f) {
    mpHUD = hud;
    mFirstRow = 0;
    mpFont = gFontTable.mpFonts[3];
    mTimer = 0.0f;
    for (int i = 0; i < 80; i++) {
        mMessages[i].mActive = 0;
        mMessages[i].mArmy = -1;
        mMessages[i].mTextId = 0;
    }
#if BUILD_VERSION < BW2_JP
    for (int i = 0; i < 8; i++) {
        mLines[i].mText[0] = 0;
    }
#endif
    mItemA.mpHud = hud;
    mItemA.mTextId = gPanelItemTextId[0];
    mItemA.mConfirmTextId = kNoConfirmTextId;
    mItemB.mpHud = hud;
    mState = 0;
}

cHUDMessagesPage::~cHUDMessagesPage() {
}

#if BUILD_VERSION == BW2_EU
// a widget's size by value
template <class W> static inline sVec2 sizeOf(const W* widget) { return widget->mSize; }
template <class T> static inline T minOf(T a, T b) { return a < b ? a : b; }
template <class T> static inline T maxOf(T a, T b) { return a > b ? a : b; }
// a 4:3 layout x on a wide screen (squeezed to 0.75 and centred, as cSprite)
static inline f32 squeezeX(f32 x) {
    if (gWideScreen) {
        f32 offset = 80.0f;
        f32 squeeze = 0.75f;
        return offset + squeeze * x;
    }
    return x;
}

// a 4:3 layout width on a wide screen
static inline f32 narrowX(f32 x) {
    if (gWideScreen) {
        f32 squeeze = 0.75f;
        return squeeze * x;
    }
    return x;
}
#endif

// the scrolling of the list: the arrows under the cursor, the buttons, and the five steps of a scroll
void cHUDMessagesPage::updatePage() {
    if (!isShown()) {
        return;
    }
    f32 step = gFrameTime;
    mTimer += step;
    bool rowBelow = false;
#if BUILD_VERSION == BW2_EU
    int below = mFirstRow + 2;   // EU: two rows shown
#else
    int below = mFirstRow + 3;
#endif
    if (below < 80 && mMessages[below].mActive) {
        rowBelow = true;
    }
    bool rowAbove = mFirstRow > 0;
    s8 previous = mHovered;
    if (guiUpdateBoundsHit(&mBoundsAbove) && rowAbove) {
        mHovered = 0;
        mBoundsBelow.mHit = 0;
    } else if (guiUpdateBoundsHit(&mBoundsBelow) && rowBelow) {
        mHovered = 1;
    } else {
        mHovered = -1;
    }
    if (mHovered >= 0 && mHovered != previous) {
        hudPlaySoundAtCamera(mpHUD, 0x13, 0, 0);
        mpHUD->mpMenu->mBlipPending = 1;
    }
    switch (mState) {
    case 1:
        if (mTimer > 0.125f) {
            mTimer -= 0.125f;
            mState = 2;
        }
        break;
    case 4:
        if (mTimer > 0.125f) {
            mTimer -= 0.125f;
            mState = 5;
        }
        break;
    case 2:
#if BUILD_VERSION >= BW2_JP
        if (mFirstRow > 0) {
            if (mTimer > 0.05f) {
                mState = 3;
                mFirstRow--;
                mTimer -= 0.05f;
            }
        } else {                    // JP: no row left above (the list was cleared): the scroll ends
            mState = 0;
            mTimer = 0.0f;
        }
#else
        if (mTimer > 0.05f) {
            mState = 3;
            mFirstRow--;
            mTimer -= 0.05f;
        }
#endif
        break;
    case 5:
        if (mTimer > 0.05f) {
            mState = 6;
            mFirstRow++;
            mTimer -= 0.05f;
        }
        break;
    case 3:
    case 6:
        if (mTimer > 0.125f) {
            mState = 0;
            mTimer = 0.0f;
        }
        break;
    case 0:
        if (padScrollUpA(localPlayer(this)) || padScrollUpB(localPlayer(this))
            || (canUseCursor() && mHovered == 0 && padClick(localPlayer(this)))) {
            if (rowAbove) {
                mState = 1;
                mTimer = 0.0f;
                hudPlaySoundAtCamera(mpHUD, 0x13, 0, 0);
            }
        }
        if (padScrollDownA(localPlayer(this)) || padScrollDownB(localPlayer(this))
            || (canUseCursor() && mHovered == 1 && padClick(localPlayer(this)))) {
            if (rowBelow) {
                mState = 4;
                mTimer = 0.0f;
                hudPlaySoundAtCamera(mpHUD, 0x13, 0, 0);
#if BUILD_VERSION == BW2_EU
                // EU: the rows slide by the height of the one that leaves
                f32 gap = 95.0f - sizeOf(mpHUD->mpPanel->mpWidgets[4]).y;
                mRowSpacing = gap + hudMessageListRowHeight(this, mFirstRow + 1);
#endif
            }
        }
        break;
    }
    mItemA.update();
    mItemB.update();
}

#if BUILD_VERSION == BW2_EU
// EU: the height of row's frame: its text laid out as hudMessageListDrawRows does, three to five lines
extern "C" f32 hudMessageListRowHeight(cHUDMessagesPage* list, int row) {
    sTextEntry text = *gMissionData->getTextAux(list->mMessages[row].mTextId);
    if (text.mpText) {
        wideStrCopy(list->mText, text.mpText);
    }
    int width = 420.0f - 0.5f * sizeOf(list->mpHUD->mpPanel->mpWidgets[0]).x;
    int lines = textLayoutWrapLines(list->mText, (sFont*)list->mpFont, width, list->mLines);
    int n = lines >= 5 ? 5 : lines;
    f32 lineScale = n / 3.0f;
    f32 scale = maxByDifference(lineScale, 1.0f);
    f32 height = sizeOf(list->mpHUD->mpPanel->mpWidgets[4]).y;
    return height * scale;
}
#endif

// an item placed at a position passed by value
template <class T>
static inline void placeAt(T* item, sVec2 pos) {
    item->mPos = pos;
}

// draws the three rows with the arrows and the buttons; in a scroll one row fades and the others slide
// one position reused, passed by value to placeAt
void cHUDMessagesPage::render() {
    f32 slide = 0.0f;
    int row = -1;
    u8 alpha = 255;
    switch (mState) {
    case 1: {
        f32 span = 0.125f;
        row = mFirstRow + 2;
        alpha = (u8)(255.0f * (span - mTimer) / span);
        slide = mTimer / 0.3f;
        break;
    }
    case 2:
        alpha = 0;
        row = mFirstRow + 2;
        slide = (0.125f + mTimer) / 0.3f;
        break;
    case 3:
        row = mFirstRow;
        alpha = (u8)(255.0f * (mTimer / 0.125f));
        slide = (mTimer - 0.125f) / 0.3f;
        break;
    case 4: {
        f32 span = 0.125f;
        row = mFirstRow;
        alpha = (u8)(255.0f * (span - mTimer) / span);
        slide = -(mTimer / 0.3f);
        break;
    }
    case 5:
        alpha = 0;
        row = mFirstRow;
        slide = -((0.125f + mTimer) / 0.3f);
        break;
    case 6:
        row = mFirstRow + 2;
        alpha = (u8)(255.0f * (mTimer / 0.125f));
        slide = -((mTimer - 0.125f) / 0.3f);
        break;
    }
    drawFrame(0, 576.0f, 360.0f, 0);
    sVec2 at = add2(*getShownPosition(), sMessageListOffset);
#if BUILD_VERSION == BW2_EU
    drawFrame(&at, 455.0f, kMessageListHeight, 1);
    // EU: the rows are drawn scissored to the list's back
    sVec2 size = {0.0f, 0.0f};
    if (mpHUD->getWidget(0xA5)) {
        size = sizeOf(mpHUD->getWidget(0xA5));
    }
    size.x += kMessageClipInset.x;
    size.y += kMessageClipInset.y;
    s16 left = at.x - kMessageClipHalfWidth - size.x;
    s16 top = at.y - 130.0f - size.y;
    s16 right = size.x + (kMessageClipHalfWidth + at.x);
    s16 bottom = size.y + (130.0f + at.y);
    s16 oldTopLeft[2];
    s16 oldBottomRight[2];
    viewGetClipRectCorners(gCurrentView, oldTopLeft, oldBottomRight);
    f32 screenLeft = videoLayoutXToScreenX(squeezeX(left));
    s16 clipX = clampInPlace(screenLeft, 0.0f, 640.0f);
    s16 clipY = maxOf<s16>(minOf<s16>((int)top, 480), 0);
    f32 screenWidth = videoLayoutWidthToScreenWidth(narrowX(right - left));
    s16 clipWidth = clampInPlace(screenWidth, 0.0f, (f32)(640 - clipX));
    u16 room = 480 - clipY;
    u16 height = bottom - top;
    s16 clipHeight = maxOf<u16>(minOf(height, room), 0);
    u32 clipMode = gGraphicsState.mClipMode;   // the saved mode is a word (as cNodeHierarchy's clip)
    if (gGraphicsState.mClipMode) {
        gGraphicsState.mClipMode = 0;
        GXSetClipMode((GXClipMode)0);
    }
    GXSetScissor(clipX, clipY, clipWidth, clipHeight);
    sVec2 viewport = *(sVec2*)&gCurrentView->mViewportX;
    sVec2 scissor = *(sVec2*)&gCurrentView->mScissorWidth;
    gCurrentView->mViewportX = clipX;
    gCurrentView->mViewportY = clipY;
    gCurrentView->mScissorWidth = clipWidth;
    gCurrentView->mScissorHeight = clipHeight;
    hudMessageListDrawRows(this, row, alpha, &at, mpHUD->mpPanel, slide);
    *(sVec2*)&gCurrentView->mViewportX = viewport;
    *(sVec2*)&gCurrentView->mScissorWidth = scissor;
    viewSetClipRectFromCorners(gCurrentView, oldTopLeft, oldBottomRight);
    if (gGraphicsState.mClipMode != clipMode) {
        gGraphicsState.mClipMode = clipMode;
        GXSetClipMode((GXClipMode)clipMode);
    }
    GXSetScissor((u32)viewport.x, (u32)viewport.y, (u32)scissor.x, (u32)scissor.y);
#else
#if BUILD_VERSION >= BW2_JP
    drawFrame(&at, 465.0f, 260.0f, 1);   // JP: 10 px wider
#else
    drawFrame(&at, 455.0f, sMessageListSize.x, 1);
#endif
    hudMessageListDrawRows(this, row, alpha, &at, mpHUD->mpPanel, slide);
#endif
    hudMessageListDrawArrows(this);
    sVec2 pos = add2(*getShownPosition(), gPanelLeftItemOffset);
    placeAt(&mItemA, pos);
    mItemA.draw();
    pos = add2(*getShownPosition(), gPanelRightItemOffset);
    placeAt(&mItemB, pos);
    mItemB.draw();
    pos = add2(*getShownPosition(), gHudSlotAbovePos);
    placeAt(&mSlotA, pos);
    slotDrawThreeSpriteBarAndText(&mSlotA);
    pos = add2(*getShownPosition(), gHudSlotBelowPos);
    placeAt(&mSlotB, pos);
    slotDrawThreeSpriteBarAndText(&mSlotB);
}

// draws the three rows from mFirstRow on, one line of text each, at pos and below; the row index has the alpha, the others slide
extern "C" void hudMessageListDrawRows(cHUDMessagesPage* list, int index, u8 alpha, const sVec2* pos, cHUDMessageBox* panel, f32 slide) {
    f32 offset = list->mRowSpacing * slide;
#if BUILD_VERSION == BW2_EU
    f32 y = kMessageRowsTop;
#endif
    for (int i = 0; i < 3; i++) {
        int row = list->mFirstRow + i;
        if (row < 80 && list->mMessages[row].mActive) {
            sHUDMessage* message = &list->mMessages[row];
            u8 rowAlpha = row == index ? alpha : 255;
            f32 fraction = (f32)rowAlpha / 255.0f;
            sHUDSideFrame entry(panel->mpWidgets);
            entry.mpIcon = message->mpIcon;
            entry.mIconScale = 1.0f;
            entry.mIconAngle = 0.0f;
            entry.mIconAlpha = rowAlpha;
            entry.mFrameWidth = 420.0f;
            int side = 0;
            if (list->mpHUD && list->mpHUD->mpOwnUnit) {
                side = armyIsHostile(message->mArmy, list->mpHUD->mpOwnUnit->mArmy);
            }
            sVec2 rowPos = *pos;
#if BUILD_VERSION == BW2_EU
            rowPos.y = rowPos.y + y;
#else
            rowPos.y = rowPos.y + 95.0f * ((f32)i - 1.0f);
#endif
            rowPos.y = rowPos.y + (row != index ? offset : 0.0f);
            sTextEntry text = *gMissionData->getTextAux(message->mTextId);
            if (text.mpText) {
                wideStrCopy(list->mText, text.mpText);
            } else {
                list->mText[0] = 0;
            }
            hudSetUpSideEntry(&panel->mLayoutFlag, &entry, side, message->mArmy, &rowPos, rowAlpha, 1.0f);
#if BUILD_VERSION < BW2_JP
            int line = textLayoutWrapLines(list->mText, (sFont*)list->mpFont, entry.mWidth, list->mLines);
            if (line < 8) {
                list->mLines[line].mText[0] = 0;
            }
#endif
#if BUILD_VERSION == BW2_EU
            // EU: the frame as tall as the text; the next row below it
            f32 height = hudSideEntryDrawFrame(&panel->mLayoutFlag, &entry, 0, line, 1);
            y += height;
            f32 gap = 95.0f - sizeOf(entry.mpWidgets[4]).y;
            y += gap;
            if (i == 0 && (list->mState == 0 || list->mState == 1)) {
                list->mRowSpacing = height + gap;
                offset = list->mRowSpacing * slide;
            }
#else
            hudSideEntryDrawFrame(&panel->mLayoutFlag, &entry, 0, 3, 0);
#endif
#if BUILD_VERSION >= BW2_JP
            // JP: the text drawn as it is, its own line breaks only
            hudDrawTextCentred(&panel->mLayoutFlag, &entry, fraction, (sFont*)gFontTable.mpFonts[3], colourOf(*(u32*)gProbeColour).rgba, list->mText);
#else
            hudDrawTextLinesCentred(&panel->mLayoutFlag, &entry, fraction, (sFont*)gFontTable.mpFonts[3], colourOf(*(u32*)gProbeColour).rgba, list->mLines);
#endif
        }
    }
}

#if BUILD_VERSION == BW2_EU
const f32 kMessageListHeight = 260.0f;
const f32 kMessageClipHalfWidth = 227.5f;      // EU: half the rows' clip width
const f32 kMessageRowsTop = -95.0f;            // EU: the first row's offset; each next one below the last
#endif

extern "C" void hudMessageListDrawArrows(cHUDMessagesPage* list) {
    int above = list->mFirstRow - 1;
    sU8Color bright;
    bright.r = 255;
    bright.g = 255;
    bright.b = 255;
    bright.a = 255;
    sU8Color dim;
    dim.r = 255;
    dim.g = 255;
    dim.b = 255;
    dim.a = 100;
    sVec2 at;
    sVec2 scale = {1.0f, 1.0f};
    const sVec2* origin = list->getShownPosition();
    f32 ay;
    f32 ax = origin->x;
    ay = origin->y;
    at.x = ax + gHudArrowAboveOffset.x;
    at.y = ay + gHudArrowAboveOffset.y;
    cSprite* arrow;
    if (above >= 0 && list->mMessages[above].mActive) {
        if (list->mBoundsAbove.mHit) {
            arrow = list->mpHUD->getWidget(0x109);
        } else {
            arrow = list->mpHUD->getWidget(0xb3);
        }
        arrow->setColour(bright);
    } else {
        arrow = list->mpHUD->getWidget(0xb3);
        arrow->setColour(dim);
        list->mBoundsAbove.mEnabled = 0;
    }
    arrow->setScale(scale);
    arrow->setPos(at);
    arrow->mOrder = gDrawLayerCount - 5;
    arrow->draw(1, 1, (sSpriteBounds*)&list->mBoundsAbove);
    origin = list->getShownPosition();
    at.x = origin->x;
    at.y = origin->y;
    at.x += gHudArrowBelowOffset.x;
    at.y += gHudArrowBelowOffset.y;
    scale.y = -1.0f;
#if BUILD_VERSION == BW2_EU
    int below = list->mFirstRow + 2;
#else
    int below = list->mFirstRow + 3;
#endif

    if (below < 80 && list->mMessages[below].mActive) {
        if (list->mBoundsBelow.mHit) {
            arrow = list->mpHUD->getWidget(0x10a);
        } else {
            arrow = list->mpHUD->getWidget(0xb4);
        }
        arrow->setColour(bright);
    } else {
        arrow = list->mpHUD->getWidget(0xb4);
        arrow->setColour(dim);
        list->mBoundsBelow.mEnabled = 0;
    }
    arrow->setScale(scale);
    arrow->setPos(at);
    arrow->mOrder = gDrawLayerCount - 5;
    arrow->draw(1, 1, (sSpriteBounds*)&list->mBoundsBelow);
}

// the radar offsets of the hidden and shown positions
const sVec2 sTimerHiddenOffset = {0.0f, 10.0f};
const sVec2 sTimerShownOffset = {0.0f, 63.0f};

extern "C" void hudMessageListPush(cHUDMessagesPage* list, u32 textId, int a, void* b, int suppress) {
    if (suppress == 0 && textId != sOutOfBoundsText) {
        if (!hudMessageListHasText(list, textId)) {
            hudMessageListShiftDown(list);
            list->mMessages[0].mTextId = textId;
            list->mMessages[0].mArmy = a;
            list->mMessages[0].mpIcon = b;
            list->mMessages[0].mActive = 1;
            list->mFirstRow = 0;
        }
    }
}

extern "C" void hudMessageListShiftDown(cHUDMessagesPage* list) {
    for (u32 i = 79; i > 0; i--) {
        list->mMessages[i].mTextId = list->mMessages[i - 1].mTextId;
        list->mMessages[i].mArmy = list->mMessages[i - 1].mArmy;
        list->mMessages[i].mpIcon = list->mMessages[i - 1].mpIcon;
        list->mMessages[i].mActive = list->mMessages[i - 1].mActive;
    }
}

extern "C" int hudMessageListHasText(cHUDMessagesPage* list, u32 textId) {
    for (int i = 0; i < 80; i++) {
        if (textId == list->mMessages[i].mTextId) {
            return 1;
        }
    }
    return 0;
}

// by value: mRadarScreenPos is copied into a temporary
static inline sVec2 radarPosOf(const cHUDVariables* view) {
    return view->mRadarScreenPos;
}

cHUDTimer::cHUDTimer(cHUD* hud, cHUDVariables* view) {
    mpHUD = hud;
    mpView = view;
    mColon = 1;
    mAlpha = 255;
    mDone = 0;
    mFadeTime = 0.0f;
    mHiddenPos = add2(radarPosOf(view), sTimerHiddenOffset);
    mPulseTime = 0.0f;
    mShownPos = add2(mHiddenPos, sTimerShownOffset);
    sVec2 here = view->mRadarScreenPos;
    mLeast = 0x7FFFFFFF;
    here.y += 100.0f;
    mPosA = here;
    mPosB = here;
    for (int i = 0; i < 10; i++) {
        mpDigits[i] = mpHUD->getWidget(0xc7 + i);
    }
    hudTimerHide(this);
}

void cHUDTimer::update() {
    hudClockSetShown(this, gShowTimer);
#if BUILD_VERSION >= BW2_JP
    if (gGame.mIsNetworkGame && timerRemaining(0) > 3600.0f) {
        hudTimerHide(this);         // JP: a network game's clock with more than an hour left is not shown
    }
#endif
    if (mShown) {
        hudClockAdvanceFade(this);
        hudClockUpdateDigits(this);
        hudClockPlaceByFade(this);
    }
}

static inline f32 clampHiLo(f32 x, f32 hi, f32 lo) { f32 r; f32 d = hi - x; if (d >= 0.0f) { r = x; } else { r = hi; } d = r - lo; if (d < 0.0f) { r = lo; } return r; }
extern "C" void hudClockAdvanceFade(cHUDTimer* widget) {
    f32 step = gFrameTime;
    widget->mFadeTime += step;
    widget->mFadeTime = clampHiLo(widget->mFadeTime, gHUDClockFadeTimeRange.mHigh, gHUDClockFadeTimeRange.mLow);
    f32 span = gHUDClockFadeTimeRange.mHigh - gHUDClockFadeTimeRange.mLow;
    if (widget->mFadeTime >= span) {
        widget->mDone = 1;
    }
}

extern "C" void hudClockPlaceByFade(cHUDTimer* widget) {
    f32 time = widget->mFadeTime;
    if (widget->mShown == 0) {
        time = gHUDClockPlaceFadeRange.mReverseTime - time;
    }
    f32 zero = 0.0f;
    f32 hi = 1.0f;
    f32 span = gHUDClockPlaceFadeRange.mHigh - gHUDClockPlaceFadeRange.mLow;
    f32 progress = (time - gHUDClockPlaceFadeRange.mLow) / span;
    f32 d = hi - progress;
    if (d >= 0.0f) {
        hi = progress;
    }
    d = hi - zero;
    if (d < 0.0f) {
        hi = zero;
    }
    progress = hi;
    sVec2 shift;
    sVec2 offset = mul2(sub2(widget->mShownPos, widget->mHiddenPos), progress);
    shift = offset;
    widget->mPosB = add2(widget->mHiddenPos, shift);
}

static inline int min9(int x) {
    return x < 9 ? x : 9;
}

static inline int max0(int x) {
    return x > 0 ? x : 0;
}

extern "C" void hudClockUpdateDigits(cHUDTimer* widget) {
    f32 remaining = timerRemaining(0);
    u32 seconds = (s32)remaining;
    if (seconds > widget->mLeast) {
        seconds = widget->mLeast;
    } else if (widget->mLeast != 0x7FFFFFFF || seconds != 0) {
        widget->mLeast = seconds;
    }
    widget->mDigit[0] = seconds % 60 % 10;
    widget->mDigit[1] = seconds % 60 / 10;
    widget->mDigit[2] = seconds / 60 % 10;
    widget->mDigit[3] = seconds / 60 / 10;
    widget->mDigit[1] = max0(min9(widget->mDigit[1]));
    widget->mDigit[3] = max0(min9(widget->mDigit[3]));
    widget->mColon = (remaining - (f32)seconds) < 0.5f;
    f32 time = widget->mFadeTime;
    if (widget->mShown == 0) {
        time = gHUDClockAlphaFadeRange.mReverseTime - time;
    }
    f32 span = gHUDClockAlphaFadeRange.mHigh - gHUDClockAlphaFadeRange.mLow;
    f32 fade = clampByOd((time - gHUDClockAlphaFadeRange.mLow) / span, 0.0f, 1.0f);
    widget->mAlpha = (u8)(255.0f * fade);
}

void cHUDTimer::render() {
    if (!(cCheatCodeReader::sInstance->mField3C & 2) && mShown) {
        f32 pulse = hudClockComputePulse(this);
        hudClockDrawBackdrop(this, pulse);
        hudClockDrawDigits(this, pulse);
    }
}

// the last minute's pulse: from 9 to 15 rad/s, its depth from 0.2 up to 1 (7/6 clamped)
extern "C" f32 hudClockComputePulse(cHUDTimer* widget) {
    f32 remaining = timerRemaining(1);
    f32 span = 60.0f;
    f32 now = gGameTime;
    if (remaining <= span) {
        f32 fraction = (span - remaining) / span;
        f32 t = clampByOd(fraction, 0.0f, 1.0f);
        f32 age = now - widget->mPulseStart;
        f32 speed = lerp(9.0f, 15.0f, t);
        f32 rate = lerp(0.2f, 7.0f / 6.0f, t);
        rate = clampByOd(rate, 0.0f, 1.0f);
        f32 wave = (f32)cos(age * speed);
        return rate * (0.5f - 0.5f * wave);
    }
    widget->mPulseStart = now;
    return 0.0f;
}

extern "C" void hudClockDrawBackdrop(cHUDTimer* widget, f32 pulse) {
    cSprite* sprite = widget->mpHUD->getWidget(0xc0);
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    sprite->setScale(0.125f * pulse + 1.0f);
    sprite->setColour(colour);
    sprite->mOrder = hudOrderBelow();
    sprite->setPos(*widget->getShownPosition());
    sprite->draw(1, 1, 0);
}

extern "C" void hudClockDrawDigits(cHUDTimer* widget, f32 pulse) {
    cSprite* colon = widget->mpHUD->getWidget(0xd1);
    sVec2 origin = *widget->getShownPosition();
    sU8Color colour;
    psLerpColour(&colour.r, &colour.b, gProbeColour, gProbeColour + 2, (const u8*)&kHUDClockPulseColour, (const u8*)&kHUDClockPulseColour + 2, pulse);
    colour.a = widget->mAlpha;
    f32 scale = 0.1f * pulse + 1.0f;
    widget->mpDigits[widget->mDigit[3]]->setScale(scale);
    widget->mpDigits[widget->mDigit[3]]->setColour(colour);
    widget->mpDigits[widget->mDigit[3]]->setPos(add2(mul2(sClockDigitOffsets[0], scale), origin));
    widget->mpDigits[widget->mDigit[3]]->mOrder = hudOrderBelow();
    widget->mpDigits[widget->mDigit[3]]->draw(1, 1, 0);
    widget->mpDigits[widget->mDigit[2]]->setScale(scale);
    widget->mpDigits[widget->mDigit[2]]->setColour(colour);
    widget->mpDigits[widget->mDigit[2]]->setPos(add2(mul2(sClockDigitOffsets[1], scale), origin));
    widget->mpDigits[widget->mDigit[2]]->mOrder = hudOrderBelow();
    widget->mpDigits[widget->mDigit[2]]->draw(1, 1, 0);
    if (widget->mColon) {
        colon->setScale(scale);
        colon->setColour(colour);
        colon->setPos(add2(mul2(sClockDigitOffsets[2], scale), origin));
        colon->mOrder = hudOrderBelow();
        colon->draw(1, 1, 0);
    }
#if BUILD_VERSION >= BW2_JP
    origin.x -= 1.0f;               // JP: the seconds 1 px further left
#endif
    widget->mpDigits[widget->mDigit[1]]->setScale(scale);
    widget->mpDigits[widget->mDigit[1]]->setColour(colour);
    widget->mpDigits[widget->mDigit[1]]->setPos(add2(mul2(sClockDigitOffsets[3], scale), origin));
    widget->mpDigits[widget->mDigit[1]]->mOrder = hudOrderBelow();
    widget->mpDigits[widget->mDigit[1]]->draw(1, 1, 0);
    widget->mpDigits[widget->mDigit[0]]->setScale(scale);
    widget->mpDigits[widget->mDigit[0]]->setColour(colour);
    widget->mpDigits[widget->mDigit[0]]->mOrder = hudOrderBelow();
    widget->mpDigits[widget->mDigit[0]]->setPos(add2(mul2(sClockDigitOffsets[4], scale), origin));
    widget->mpDigits[widget->mDigit[0]]->draw(1, 1, 0);
}

extern "C" void hudTimerHide(cHUDTimer* widget) {
    widget->mShown = 0;
    widget->mFadeTime = 0.0f;
}

extern "C" void hudClockSetShown(cHUDTimer* widget, u8 shown) {
    if (shown != widget->mShown) {
        widget->mShown = shown;
        widget->mFadeTime = 0.0f;
    }
}

cHUDTimer::~cHUDTimer() {
}
