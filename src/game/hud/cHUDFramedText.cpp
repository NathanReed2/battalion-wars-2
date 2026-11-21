// HUD items: a line of text (cHUDTextLine) in a three-part frame (cHUDFramedText), with a sprite beside it (cHUDSpriteText,
// cHUDTitleSpriteText), and the clickable variants' updates.
#include "game/cHUDTitleSpriteText.h"
#include "game/cHUDClickableText.h"
#include "game/cHUDPageTitle.h"
#include "game/cHUD.h"
#include "game/cSprite.h"
#include "game/cFontTable.h"
#include "game/sSpriteBounds.h"
#include "game/net/cMissionData.h"
#include "game/net/cPlayerControllers.h"
#include "game/startup_calls.h"
#include "game/engine_unit_calls.h"
#include "game/cHUDPauseMenu.h"
#include "game/scalar_ops.h"
#include "game/cLog.h"
#include "game/cPlayerAim.h"
#include "game/cFont.h"

extern s32 gDrawLayerCount;                        // draw order of the HUD layer
#if BUILD_VERSION >= BW2_JP
extern s32 kTextMultiByteGlyphSpacing;             // cFont: the gap after a wide glyph
extern s32 gBitmapFontLineGapExtra;                // cFont: added to a bitmap font's line height
#endif

#if BUILD_VERSION >= BW2_JP
static f32 sTextOffset = 70.0f;                 // JP: 12 px lower
#else
static f32 sTextOffset = 58.0f;                 // the text sits this far below the sprite in modes 0 and 1
#endif
static f32 sBesideScale = 1.0f;                 // the scales of the three sprite draws
static f32 sAtTextScale = 1.0f;
static f32 sPairedScale = 1.0f;

// the ids of the frame sprites: left, middle, right
static const int sIdleIds[3] = {0xBD, 0xBF, 0xBE};
static const int sHoverIds[3] = {0x10B, 0x10D, 0x10C};
static const int sUnusedIds[3] = {0x12C, 0x12D, 0x12E};
static const int sStackedIds[3] = {0x125, 0x126, 0x127};            // the sprite above the text (modes 0, 1)
static const int sStackedHoverIds[3] = {0x128, 0x129, 0x12A};

// the divisor is a variable: 1 / 2 is computed at every use
static inline sVec2 halved(const sVec2& v) {
    f32 two = 2.0f;
    f32 inverse = 1.0f / two;
    sVec2 half;
    half.x = v.x * inverse;
    half.y = v.y * inverse;
    return half;
}

static inline sVec2 operator+(const sVec2& a, sVec2 b) {
    sVec2 sum;
    sum.x = a.x + b.x;
    sum.y = a.y + b.y;
    return sum;
}

static inline sVec2 operator-(const sVec2& a, sVec2 b) {
    sVec2 difference;
    difference.x = a.x - b.x;
    difference.y = a.y - b.y;
    return difference;
}

// cHUDTextLine's two default slots are inline (its vtable is written here; the kept copies are
// cHUDPauseMenu.cpp's, earlier in the link)
inline const cHUDFramedText* cHUDTextLine::getFramedText() const {
    return 0;
}

inline cHUDFramedText* cHUDTextLine::getFramedText() {
    return 0;
}

cHUDTextLine::cHUDTextLine(cHUD* hud, int textId, bool shadow, sGUIColour colour) {
    mTextId = textId;
    mpHud = hud;
    mAlpha = 1.0f;
    mDimmed = false;
    mHoverable = true;
    mShadow = shadow;
    mColour = colour.rgba;
#if BUILD_VERSION >= BW2_JP
    // JP: every HUD text line is pale green
    mColour.r = 0xB7;
    mColour.g = 0xFF;
    mColour.b = 0xA4;
    mColour.a = 0xFF;
#endif
}

cHUDFramedText::cHUDFramedText(bool shadow, sGUIColour colour) : cHUDTextLine(0, -1, shadow, colour) {
    mWidth = 200.0f;
    mHover = false;
    mConfirmTextId = 11;
}

void cHUDFramedText::update() {}

void cHUDFramedText::draw() {
    drawFrame(sIdleIds, sHoverIds);
    drawText(mPos);
}

void cHUDSpriteText::draw() {
    f32 side = 1.0f;
    switch (mMode) {
    case 0:
    case 1: {
        drawFrame(sStackedIds, sStackedHoverIds);
        sVec2 base = mPos;
        base.y = base.y + sTextOffset;
        drawText(base);
        drawSprite();
        break;
    }
    case 2:
        side = -1.0f;
    case 3:
        drawFrame(sIdleIds, sHoverIds);
        drawSpriteBeside(side);
        break;
    }
}

void cHUDSpriteText::drawSpriteBeside(f32 side) {
    cSprite* sprite = mpHud->getWidget(mWidgetId);
    if (!sprite) {
        drawText(mPos);
        return;
    }
    sVec2 pos = mPos;
    sVec2 spritePos = mPos;
#if BUILD_VERSION >= BW2_JP
    pos.x = pos.x - 2.0f;           // JP: text and sprite nudged left
    spritePos.x = spritePos.x - 5.0f;
#endif
    sVec2 half = halved(sprite->getSize());
    sVec2 halfText;
    f32 shift = side * half.x;
    pos.x = pos.x - shift;
#if BUILD_VERSION >= BW2_JP
    sVec2 textSize = drawText(pos, 0, 1);
#else
    sVec2 textSize = drawText(pos);
#endif
    sU8Color colour;
    halfText = halved(textSize);
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    f32 beside = side * halfText.x;
    spritePos.x = spritePos.x + beside;
    colour.a = (u8)((f32)colour.a * mAlpha);
    sprite->setColour(colour);
    sprite->setPos(spritePos);
    sprite->mOrder = gDrawLayerCount - 5;
    sprite->setScale(sBesideScale);
    sprite->draw(1, 1, 0);
}

cHUDSpriteText::cHUDSpriteText(int widgetId, int mode, bool shadow, sGUIColour colour) : cHUDFramedText(shadow, colour) {
    mWidgetId = widgetId;
    mMode = mode;
}

void cHUDSpriteText::drawSprite() {
    cSprite* sprite = mpHud->getWidget(mWidgetId);
    if (sprite) {
        sU8Color colour;
        colour.r = gProbeColour[0];
        colour.g = gProbeColour[1];
        colour.b = gProbeColour[2];
        colour.a = gProbeColour[3];
        colour.a = (u8)((f32)colour.a * mAlpha);
        sprite->setColour(colour);
        sVec2 pos = mPos;
        u32 height = fontGetScaledHeight(gFontTable.mpFonts[3]) >> 1;
        pos.y = pos.y - (f32)height;
        sprite->setPos(pos);
        sprite->mOrder = gDrawLayerCount - 5;
        sprite->setScale(sAtTextScale);
        sprite->draw(1, 1, 0);
    }
}

// three sprites
// the dimmed alpha is halved as `/ 2.0f`
// side by side centred on pos: left and right at the ends of width, the middle stretched between
static void drawThreePart(const int* ids, f32 width, const sVec2* pos, cHUD* hud, f32 alpha, bool dimmed, sGUIBounds* bounds) {
    cSprite* left;
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    f32 half = 0.5f;
    f32 halfWidth = width * half;
    sVec2 scale;
    sVec2 drawPos = *pos;
#if BUILD_VERSION >= BW2_JP
    scale.y = 1.2f;                     // JP: taller frame
#else
    scale.y = 1.0f;
#endif
    scale.x = 1.0f;

    cSprite* right = hud->getWidget(ids[2]);
    right->mOrder = gDrawLayerCount - 5;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    colour.a = (u8)((f32)colour.a * alpha);
    if (dimmed) {
        colour.a = (u8)((f32)colour.a / 2.0f);
    }
    right->setScale(scale);
    right->setColour(colour);
    drawPos.x = pos->x + halfWidth;
    if ((int)right->getSize().x % 2) {
        drawPos.x = drawPos.x - 0.25f;
    }
    right->setPos(drawPos);
    right->drawFrame();
    right->draw(1, 1, 0);
    width = width - 0.5f * right->getSize().x;

    left = hud->getWidget(ids[0]);
    left->mOrder = gDrawLayerCount - 5;
    left->setScale(scale);
    drawPos.x = pos->x - halfWidth;
    left->setColour(colour);
    left->setPos(drawPos);
    left->drawFrame();
    left->draw(1, 1, 0);
    width = width - 0.5f * left->getSize().x;

    cSprite* middle = hud->getWidget(ids[1]);
    middle->mOrder = gDrawLayerCount - 5;
    scale.x = width / middle->getSize().x;
    middle->setScale(scale);
    middle->setColour(colour);
    middle->setPos(*pos);
    middle->drawFrame();
    middle->draw(1, 1, (sSpriteBounds*)bounds);        // sGUIBounds starts with the same fields
}

// the ternary in the call; drawThreePart's parameters in the order the arguments are set up
void cHUDFramedText::drawFrame(const int* idleIds, const int* hoverIds) {
    sGUIBounds* bounds = &mBounds;
    drawThreePart(mHover ? hoverIds : idleIds, mWidth, &mPos, mpHud, mAlpha, mDimmed, bounds);
}

// the half sizes as `/ 2.0f`
#if BUILD_VERSION >= BW2_JP
// JP: glyph spacing and line gap for the call (-100: the defaults, 0 and 1)
sVec2 cHUDTextLine::drawText(sVec2 pos, int glyphSpacing, int lineGap) {
#else
sVec2 cHUDTextLine::drawText(sVec2 pos) {
#endif
    sTextEntry entry;
    sU8Color colour = mColour;
    sU8Color shadow;
    shadow.r = kColourByteBlack.rgba.r;
    shadow.g = kColourByteBlack.rgba.g;
    shadow.b = kColourByteBlack.rgba.b;
    shadow.a = kColourByteBlack.rgba.a;
    colour.a = (u8)(255.0f * mAlpha);
    shadow.a = (u8)(255.0f * mAlpha);
    entry = *gMissionData->getTextAux(mTextId);
    wchar_t text[64];
    wideStrCopy(text, entry.mpText);
    sVec2 size;
    size.x = (f32)textMeasureWidth(gFontTable.mpFonts[0], text);
    size.y = (f32)fontGetScaledHeight(gFontTable.mpFonts[0]);
    pos.x = pos.x - size.x / 2.0f;
#if BUILD_VERSION >= BW2_JP
    pos.x = pos.x - 3.5f;
    pos.y = pos.y - (size.y / 2.0f + 2.0f);
    s32 spacing = 0;
    s32 gap = 1;
    if (glyphSpacing != -100) {
        spacing = glyphSpacing;
    }
    if (lineGap != -100) {
        gap = lineGap;
    }
    s32 oldSpacing = kTextMultiByteGlyphSpacing;
    s32 oldGap = gBitmapFontLineGapExtra;
    kTextMultiByteGlyphSpacing = spacing;
    gBitmapFontLineGapExtra = gap;
#else
    pos.y = pos.y - (size.y / 2.0f + 1.0f);
#endif
    if (mShadow) {
        textDrawAligned(gFontTable.mpFonts[0], text, &pos, &colour, &shadow, 0, gDrawLayerCount);
    } else {
        textDrawWide(gFontTable.mpFonts[0], text, &pos, &colour, 0, gDrawLayerCount, 0);
    }
#if BUILD_VERSION >= BW2_JP
    kTextMultiByteGlyphSpacing = oldSpacing;
    gBitmapFontLineGapExtra = oldGap;
#endif
    return size;
}

struct sHUDSpriteTextHolder {
    sHUDSpriteTextHolder();

    cHUDSpriteText mText;
};

sHUDSpriteTextHolder::sHUDSpriteTextHolder() : mText(0, 0, false) {}

cHUDTitleSpriteText::cHUDTitleSpriteText(int widgetId, int mode, int textId, bool shadow, sGUIColour colour) : cHUDSpriteText(widgetId, mode, shadow, colour) {
    mTextId = textId;
}

bool cHUDFramedText::updateHover() {
    bool hover = false;
    if (!mDimmed) {
        if (guiUpdateBoundsHit(&mBounds)) {
            if (mHoverable) {
                hover = true;
            }
        }
    }
    mHover = hover;
    return hover;
}

static inline sVec2 plusRef(const sVec2& a, const sVec2& b) {
    sVec2 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    return r;
}

static inline sVec2 minusRef(const sVec2& a, const sVec2& b) {
    sVec2 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    return r;
}

// the smaller and the larger of two floats: the difference a named local, the select an if / return (fsel)
static inline f32 minf(f32 a, f32 b) {
    f32 d = b - a;
    if (d >= 0.0f) {
        return a;
    }
    return b;
}

static inline f32 maxf(f32 a, f32 b) {
    f32 d = a - b;
    if (d >= 0.0f) {
        return a;
    }
    return b;
}

// a sprite's area as draw() keeps it on the stack (enabled byte, min, max)
struct sDrawBounds {
    sDrawBounds(const sVec2& lo, const sVec2& hi) : mEnabled(1), min(lo), max(hi) {}
    u8 mEnabled;
    sVec2 min;
    sVec2 max;
};

// grows the bounds to hold a second area
static inline void growBounds(sGUIBounds& bounds, const sDrawBounds& area) {
    f32 minX = area.min.x;
    f32 minY = area.min.y;
    f32 maxX = area.max.x;
    f32 maxY = area.max.y;
    bounds.min.x = minf(bounds.min.x, minX);
    bounds.min.y = minf(bounds.min.y, minY);
    bounds.max.x = maxf(bounds.max.x, maxX);
    bounds.max.y = maxf(bounds.max.y, maxY);
}

// the text line, then the sprite beside it (modes 2 / 3) or above / below it (0 / 1); the hover area is
// the text's area grown by the sprite's
void cHUDTitleSpriteText::draw() {
    cSprite* sprite = mpHud->getWidget(mWidgetId);
    if (!sprite) {
        sVec2 textSize = drawText(mPos);
        setBounds(mBounds, mPos - halved(textSize), mPos + halved(textSize));
        return;
    }
    f32 side = 1.0f;
    sVec2 textPos = mPos;
    sVec2 spritePos = mPos;
    sVec2 half = halved(sprite->getSize());
    sVec2 halfText;
    switch (mMode) {
    case 2:
        side = -1.0f;
    case 3: {
        f32 shift = side * half.x;
        textPos.x = textPos.x - shift;
        sVec2 textSize = drawText(textPos);
        halfText = halved(textSize);
#if BUILD_VERSION >= BW2_JP
        halfText.x += 5.0f;     // JP: a gap between the text and the sprite
#endif
        f32 beside = side * halfText.x;
        spritePos.x = spritePos.x + beside;
        break;
    }
    case 0:
        side = -1.0f;
    case 1: {
        f32 shift = side * half.y;
        textPos.y = textPos.y - shift;
        sVec2 textSize = drawText(textPos);
        halfText = halved(textSize);
        f32 beside = side * halfText.y;
        spritePos.y = spritePos.y + beside;
        break;
    }
    }
    setBounds(mBounds, minusRef(textPos, halfText), plusRef(textPos, halfText));
    sDrawBounds spriteArea(minusRef(spritePos, half), plusRef(spritePos, half));
    growBounds(mBounds, spriteArea);
    sU8Color colour;
    colour.r = gProbeColour[0];
    colour.g = gProbeColour[1];
    colour.b = gProbeColour[2];
    colour.a = gProbeColour[3];
    colour.a = (u8)((f32)colour.a * mAlpha);
    sprite->setColour(colour);
    sprite->setPos(spritePos);
    sprite->mOrder = gDrawLayerCount - 5;
    sprite->setScale(sPairedScale);
    sprite->draw(1, 1, 0);
}

// bit 1 of the local player's byte 0xFA7, unless 0x1760 is set (the controller is locked out)
static inline bool buttonFA7Pressed(cPlayerControllerView* player) {
    if (player->mbMenuSelectDisabled) {
        return false;
    }
    return (player->mMenuSelectState >> 1) & 1;
}

// bit 1 of byte 0xFA8, unless 0x1761 is set
static inline bool buttonFA8Pressed(cPlayerControllerView* player) {
    if (player->mbMenuBackDisabled) {
        return false;
    }
    return (player->mMenuBackState >> 1) & 1;
}

// the 0xFA7 button counts on the item only, the 0xFA8 button anywhere
void cHUDClickableText::update() {
    cHUDFramedText::update();
    bool hit = false;
    if (canUseCursor()) {
        if (guiUpdateBoundsHit(&mBounds)) {
            hit = true;
        }
    }
    bool clicked = false;
    if (hit) {
        if (!mHover) {
            if (mHoverable) {
                mHover = true;
            }
            hudPlaySoundAtCamera(mpHud, 0x13, 0, 0);
            mpHud->mpMenu->mBlipPending = 1;
        }
        if (buttonFA7Pressed(gPlayerControllers->mpPlayer[0])) {
            clicked = true;
        }
    } else {
        mHover = false;
    }
    if (buttonFA8Pressed(gPlayerControllers->mpPlayer[0])) {
        clicked = true;
    }
    if (clicked) {
        hudMenuSwitchToPage((cHUDPauseMenu*)mpHud->mpMenu, 2);
        hudPlaySoundAtCamera(mpHud, 0x11, 0, 0);
    }
}

void cHUDPageTitle::update() {
    cHUDFramedText::update();
    mHover = false;
}

// returns this; the base returns 0
cHUDFramedText* cHUDFramedText::getFramedText() {
    return this;
}

// returns this, as the other overload
const cHUDFramedText* cHUDFramedText::getFramedText() const {
    return this;
}

// An item that overrides update only. No item of this kind is made.
class cHUDFramedTextItem : public cHUDFramedText {
public:
    virtual void update();
};

void cHUDFramedTextItem::update() {}

// the confirm text id cHUDPageTitle's constructor stores (the HUD pages inline it)
extern const int kNoConfirmTextId = -1;
