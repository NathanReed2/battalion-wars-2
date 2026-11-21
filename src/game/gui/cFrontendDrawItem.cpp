// The script draw items' base class, cFrontendDrawItem.
#include "game/cGUIRectWidget.h"
#include "game/cGUIVertexColouredRectWidget.h"
#include "game/cFrontendRect.h"
#include "game/cGUIMetaVector.h"
#include "game/cGUIMetaColour.h"
#include "game/sGUIVertexColourState.h"
#include "game/sTexture.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/GUIScript.h"
#include "game/GUIStateOps.h"
#include "game/cTypeLink.h"
#include "game/cTypeList.h"
#include "game/cPropertyGroup.h"
#include "game/cPropertyGroupEnd.h"
#include "game/sprite_calls.h"
#include "game/sprite_unit_calls.h"
#include "game/texture_layer_calls.h"
#include "game/drawState.h"
#include "game/cShoreGrids.h"

static inline sU8Color modulatedBLow(const sU8Color& a, const sU8Color& b) {
    sU8Color product;
    product = a;
    psModulateColourBLow(&product, b);
    return product;
}

static inline void layObjectStateBLow(const cFrontendDrawItem& object, sGUIState& state) {
    state.position = state.position + object.mPos;
    state.colour.rgba = modulatedBLow(state.colour.rgba, object.mColour);
}

// the x of a 4:3 layout on a wide screen (squeezed to 0.75 and centred)
static inline f32 squeezeX(f32 x) {
    if (gWideScreen) {
        f32 offset = 80.0f;
        f32 scale = 0.75f;
        x = offset + scale * x;
    }
    return x;
}

// the sort key of a drawing: the widget's depth times the layer step (the same factor in every GUI draw)
static inline u16 drawOrder(int zDepth) {
    return (u16)(zDepth * ((gDrawLayerCount >> 5) & 0x7FF));
}

cFrontendDrawItem::cFrontendDrawItem() {
    mPos.y = 0.0f;
    mPos.x = 0.0f;
    mColour.r = gProbeColour[0];
    mColour.g = gProbeColour[1];
    mColour.b = gProbeColour[2];
    mColour.a = gProbeColour[3];
    mFlags = 0;
}

cFrontendDrawItem::~cFrontendDrawItem() {
}
