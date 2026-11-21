// cHUDVoiceMessageBox: the HUD message box (a queue of scrolling text messages next to an icon sprite).
#include "game/cHUDVoiceMessageBox.h"
#include "game/cStartupScreen.h"
#include "game/cFontTable.h"
#include "game/net/cMissionData.h"
#include "game/net/sFont.h"
#include "game/cViewer.h"
#include "game/cSample.h"
#include "game/frame_time.h"
#include "game/cShoreGrids.h"
#include "game/cFont.h"
#include "game/soundEngine.h"
#include "game/drawState.h"

extern f32 gScreenHeightScale;                // scale of the screen's height
extern u32 gGameFrame;                // frame counter
extern f32 gFrameTime;                // time of one frame
extern s32 gDrawLayerCount;                // number of draw layers
extern cViewer* gCurrentView;      // the current view
extern cFreelist* gVoiceFreelist;         // pool of the sound voices
extern u8 kVoicePoolNoReserve;
extern u8 kColourByteBlack[4];              // the text's outline colour

// when set, the view's old clip rectangle is put back after the text (the text is clipped to the box either way)
static u8 sRestoreClip = 1;

// the background of the box, set by the static initialiser
static sScreenColour sBackColour(255, 255, 255, 128);

cHUDVoiceMessageBox::cHUDVoiceMessageBox(cHUD* hud) {
    mBackColour = sBackColour;
    mMaxMessages = 20;
    mCount = 0;
    mFlags = 1;
    mIconLeft = 100;
    mIconTop = (s16)(300.0f * gScreenHeightScale);
    mIconRight = mIconLeft + 48;
    mIconBottom = mIconTop + 48;
    mBoxLeft = 150;
    mBoxTop = (s16)(300.0f * gScreenHeightScale);
    mBoxRight = 430;
    f32 scale = gScreenHeightScale;
    mBoxBottom = (s16)(400.0f * scale);
    mPadX = 10;
    mPadY = 10;
    mpHUD = hud;
}

cHUDVoiceMessageBox::~cHUDVoiceMessageBox() {}

// the first message's text in a layout, pen below the box by the scroll, in the message's colour
sTextRect cHUDVoiceMessageBox::layoutText(sTextLayout* layout) {
    sFont* font = (sFont*)gFontTable.mpFonts[3];
    layout->mpFont = font;
    layout->mpFontData = font->mpData;
    sTextRect box;
    box.mMin.x = (f32)(s16)(mBoxLeft + mPadX);
    box.mMin.y = (f32)(s16)(mBoxTop + mPadY);
    box.mMax.x = (f32)(s16)(mBoxRight - mPadX);
    box.mMax.y = (f32)(s16)(mBoxBottom - mPadY);
    textLayoutSetBox(layout, &box);
    sVec2 pen = {0.0f, 0.0f};
    pen.y = (f32)mMessages[0].mScroll + (box.mMax.y - box.mMin.y);
    textLayoutSetPen(layout, &pen);
    sTextEntry entry = *gMissionData->getTextAux(mMessages[0].mTextId);
    sU8Color colour;
    colour.r = entry.mColour;
    colour.g = entry.mColour >> 8;
    colour.b = entry.mColour >> 16;
    colour.a = 255;
    textLayoutSetColour(layout, &colour);
    textLayoutLayOutWide(layout, entry.mpText);
    return box;
}

// render's point helpers: the box and the padding are halfword pairs (copied as words), turned into float pairs
// A screen point in halfwords, copied as one word
struct sScreenPoint {
    s16 x;
    s16 y;
} __attribute__((aligned(4)));

// A screen point's halfwords as floats (returned by value)
static inline sVec2 toFloats(const sScreenPoint& p) {
    s16 x = p.x;
    s16 y = p.y;
    sVec2 v;
    v.x = x;
    v.y = y;
    return v;
}

// A float pair copied member by member
static inline void setFloats(sVec2& to, const sVec2& from) {
    to.x = from.x;
    to.y = from.y;
}

static inline sScreenPoint operator+(const sScreenPoint& a, const sScreenPoint& b) {
    sScreenPoint sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

static inline sScreenPoint operator-(const sScreenPoint& a, const sScreenPoint& b) {
    sScreenPoint diff;
    diff.x = a.x - b.x;
    diff.y = a.y - b.y;
    return diff;
}

void cHUDVoiceMessageBox::render() {
    if (mCount == 0) {
        return;
    }
    sTextEntry entry = *gMissionData->getTextAux(mMessages[0].mTextId);
    const sScreenPoint& boxTopLeft = *(const sScreenPoint*)&mBoxLeft;
    const sScreenPoint& boxBottomRight = *(const sScreenPoint*)&mBoxRight;
    const sScreenPoint& pad = *(const sScreenPoint*)&mPadX;
    sVec2 topLeft;
    setFloats(topLeft, toFloats(boxTopLeft));
    sVec2 bottomRight;
    setFloats(bottomRight, toFloats(boxBottomRight));
    sU8Color back = mBackColour;
    draw2dFillRectFloats(&topLeft, &bottomRight, (u16)(gDrawLayerCount - 5), (const u8*)&back);
    sScreenPoint clipTopLeft = boxTopLeft;
    sScreenPoint clipBottomRight = boxBottomRight;
    sScreenPoint oldTopLeft;
    sScreenPoint oldBottomRight;
    viewGetClipRectCorners(gCurrentView, &oldTopLeft.x, &oldBottomRight.x);
    viewSetClipRectFromCorners(gCurrentView, &clipTopLeft.x, &clipBottomRight.x);
    sU8Color colour;
    colour.r = entry.mColour;
    colour.g = entry.mColour >> 8;
    colour.b = entry.mColour >> 16;
    colour.a = 255;
    sU8Color outline;
    outline.r = kColourByteBlack[0];
    outline.g = kColourByteBlack[1];
    outline.b = kColourByteBlack[2];
    outline.a = 255;
    sVec2 textTopLeft = toFloats(boxTopLeft + pad);
    sVec2 textBottomRight = toFloats(boxBottomRight - pad);
    sVec2 pen = {0.0f, 0.0f};
    pen.y = (f32)mMessages[0].mScroll + (textBottomRight.y - textTopLeft.y);
    textDrawInBoxOutlined((sFont*)gFontTable.mpFonts[4], entry.mpText, &textTopLeft, &textBottomRight, &pen, (const u8*)&colour,
                (const u8*)&outline, gDrawLayerCount, 0);
    if (sRestoreClip) {
        viewSetClipRectFromCorners(gCurrentView, &oldTopLeft.x, &oldBottomRight.x);
    }
}

void cHUDVoiceMessageBox::update() {
    u32 i = 0;
    while (i != mCount) {
        if (i == 0) {
            sTextLayout layout;
            textLayoutInit(&layout);
            textLayoutResetPenState(&layout);
            sTextRect box = layoutText(&layout);
            sTextRect bounds = box;
            textLayoutGrowBoundsToGlyphs(&layout, &bounds);
            textLayoutResetQueues(&layout);
            if (bounds.mMax.y > box.mMax.y || mMessages[i].mScroll > (mBoxTop - mBoxBottom) + mPadY * 2) {
                if (gGameFrame & 1) {
                    mMessages[i].mScroll--;
                }
            } else {
                mMessages[i].mTimeLeft = mMessages[i].mTimeLeft - frameTime();
            }
            textLayoutDestruct(&layout, -1);
        } else {
            mMessages[i].mTimeLeft = mMessages[i].mTimeLeft - frameTime();
        }
        if (mMessages[i].mTimeLeft <= 0.0f) {
            if (i == 0) {
                hideIcon();
            }
            for (u32 j = i; j < mCount; j++) {
                mMessages[j].mTextId = mMessages[j + 1].mTextId;
                mMessages[j].mScroll = mMessages[j + 1].mScroll;
                mMessages[j].mTimeLeft = mMessages[j + 1].mTimeLeft;
                mMessages[j].mVoiceHandle = mMessages[j + 1].mVoiceHandle;
            }
            mCount--;
            if (i == 0 && mCount != 0) {
                startMessage();
            }
        } else {
            i++;
        }
    }
    if (mFlags & 2) {
        sVec2 spriteSize = mIcon.mSize;
        sVec2 size;
        size.x = (f32)(mIconRight - mIconLeft);
        size.y = (f32)(mIconBottom - mIconTop);
        sVec2 scale;
        scale.x = size.x / spriteSize.x;
        scale.y = size.y / spriteSize.y;
        mIcon.setScale(scale);
        sVec2 pos;
        pos.x = 0.5f * size.x + (f32)mIconLeft;
        pos.y = 0.5f * size.y + (f32)mIconTop;
        mIcon.setPos(pos);
    }
}

void cHUDVoiceMessageBox::startMessage() {
    sTextEntry entry = *gMissionData->getTextAux(mMessages[0].mTextId);
    mMessages[0].mTimeLeft = 0.01f * entry.mDurationEnglish;
    const char* sampleName = (const char*)entry.mpSampleName;
    if (sampleName && *sampleName && *sampleName != '"') {
        cSample* sample = soundFindSample(sampleName);
        if (sample) {
            void* voice = freelistTake(gVoiceFreelist, kVoicePoolNoReserve ? 0 : 2);
            if (voice) {
                soundStartVoice((sVoice*)voice, 0x484D5347, 0, sample, 0, 0, 0, 0, 0, 0, 1.0f, 0.0f, 1.0f, 0.5f);     // 'HMSG'
            }
        }
    }
    if (entry.mIconIndex != -1) {
        mIcon.setBase((u8)entry.mIconIndex);
        mIcon.mFrame = 0;
        mIcon.mTimer = 0.0f;
        if (mIcon.mFlags & SPRPROP_TILEDFORANIM) {
            mIcon.mFlags |= SPRPROP_ANIMATE;
        }
        mFlags |= 2;
    } else {
        mFlags &= ~2;
    }
}

void cHUDVoiceMessageBox::hideIcon() {
    // the entry is copied and none of it is read
    sTextEntry entry = *gMissionData->getTextAux(mMessages[0].mTextId);
    mFlags &= ~2;
}
