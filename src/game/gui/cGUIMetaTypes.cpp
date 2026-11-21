// The GUI meta types: the values a GUI page reads (numbers, bools, vectors, scales, colours, strings, matrices),
// constant or looked up in Lua by label, and their reflection.
#include "game/cGUIMetaDataType.h"
#include "game/cGUIMetaNumber.h"
#include "game/cGUINumberNumber.h"
#include "game/cGUINumberFromLabel.h"
#include "game/cGUINumberFromFunction.h"
#include "game/cGUIMetaBool.h"
#include "game/cGUIBoolBool.h"
#include "game/cGUIBoolFromLabel.h"
#include "game/cGUIBoolFromFunction.h"
#include "game/cGUIMetaVector.h"
#include "game/cGUIVectorVector.h"
#include "game/cGUIVectorFromLabel.h"
#include "game/cGUIVectorFromFunction.h"
#include "game/cGUIMetaScale.h"
#include "game/cGUIScaleNumber.h"
#include "game/cGUIScaleVector.h"
#include "game/cGUIScaleFromLabel.h"
#include "game/cGUIScaleFromFunction.h"
#include "game/cGUIMetaColour.h"
#include "game/cGUIColourNumber.h"
#include "game/cGUIColourColour.h"
#include "game/cGUIColourFromLabel.h"
#include "game/cGUIColourFromFunction.h"
#include "game/cGUIMetaString.h"
#include "game/cGUIStringNumber.h"
#include "game/cGUIStringString.h"
#include "game/cGUIStringFromLabel.h"
#include "game/cGUIStringFromFunction.h"
#include "game/cGUIScriptFunction.h"
#include "game/cGUIMetaMatrix.h"
#include "game/cGUIMatrixMatrix.h"
#include "game/cGUIMatrixFromLabel.h"
#include "game/cGUIMatrixFromFunction.h"
#include "game/ReflectClass.h"
#include "game/ReflectBoilerplate.h"
#include "game/ReflectObject.h"
#include "game/gui_lua_calls.h"
#include <stdio.h>
#include <string.h>
#include "game/cSFloatPropertyDef.h"
#include "game/cEnumPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cFxString8PropertyDef.h"
#include "game/cSVectorXZPropertyDef.h"
#include "game/cSUInt8PropertyDef.h"
#include "game/cSU8ColorPropertyDef.h"
#include "game/cSUInt32PropertyDef.h"
#pragma sym on
#include "game/cFxString16PropertyDef.h"
#pragma sym off
#include "game/cMatrix4x4PropertyDef.h"
#include "game/guiScriptValues.h"

// Where a label is looked up: the table under the key on the stack, then the globals.
int sLabelTables[2] = { -2, LUA_GLOBALSINDEX };            // also cGUIEventHandler's (one global)

// cGUIMetaDataType: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIMetaDataType)
REFLECT_REGISTER_PROPERTY(cGUIMetaDataType)
REFLECT_SUPER_PROPERTIES(cGUIMetaDataType)
REFLECT_SAVE(cGUIMetaDataType)

// cGUIMetaDataType: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIMetaDataType, cEntity)
REFLECT_RESOLVE(cGUIMetaDataType, cEntity)
REFLECT_GET_CLASS(cGUIMetaDataType)
REFLECT_PROPERTIES(cGUIMetaDataType, cEntity)

int cGUIMetaDataType::getPool() {
    return 0;
}

void cGUIMetaDataType::endCreate() {
}

// cGUIMetaNumber: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIMetaNumber)
REFLECT_REGISTER_PROPERTY(cGUIMetaNumber)
REFLECT_SUPER_PROPERTIES(cGUIMetaNumber)
REFLECT_SAVE(cGUIMetaNumber)

// cGUIMetaNumber: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIMetaNumber, cGUIMetaDataType)
REFLECT_RESOLVE(cGUIMetaNumber, cGUIMetaDataType)
REFLECT_GET_CLASS(cGUIMetaNumber)
REFLECT_PROPERTIES(cGUIMetaNumber, cGUIMetaDataType)

// cGUINumberNumber: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUINumberNumber)
REFLECT_REGISTER_PROPERTY(cGUINumberNumber)
REFLECT_SUPER_PROPERTIES(cGUINumberNumber)
REFLECT_SAVE(cGUINumberNumber)

REFLECT_FACTORY(cGUINumberNumber)

// cGUINumberNumber: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUINumberNumber, cGUIMetaNumber)
REFLECT_RESOLVE(cGUINumberNumber, cGUIMetaNumber)
REFLECT_GET_CLASS(cGUINumberNumber)
REFLECT_PROPERTIES(cGUINumberNumber, cGUIMetaNumber)

// cGUINumberFromLabel: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUINumberFromLabel)
REFLECT_REGISTER_PROPERTY(cGUINumberFromLabel)
REFLECT_SUPER_PROPERTIES(cGUINumberFromLabel)
REFLECT_SAVE(cGUINumberFromLabel)

REFLECT_FACTORY(cGUINumberFromLabel)

// cGUINumberFromLabel: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUINumberFromLabel, cGUIMetaNumber)
REFLECT_RESOLVE(cGUINumberFromLabel, cGUIMetaNumber)
REFLECT_GET_CLASS(cGUINumberFromLabel)
REFLECT_PROPERTIES(cGUINumberFromLabel, cGUIMetaNumber)

// cGUINumberFromFunction: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUINumberFromFunction)
REFLECT_REGISTER_PROPERTY(cGUINumberFromFunction)
REFLECT_SUPER_PROPERTIES(cGUINumberFromFunction)
REFLECT_SAVE(cGUINumberFromFunction)

REFLECT_FACTORY(cGUINumberFromFunction)

// cGUINumberFromFunction: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUINumberFromFunction, cGUINumberFromLabel)
REFLECT_RESOLVE(cGUINumberFromFunction, cGUINumberFromLabel)
REFLECT_GET_CLASS(cGUINumberFromFunction)
REFLECT_PROPERTIES(cGUINumberFromFunction, cGUINumberFromLabel)

f32 cGUINumberNumber::getValue(lua_State* L) {
    return msNumber;
}

f32 cGUINumberFromLabel::getValue(lua_State* L) {
    f32 value = 0.0f;
    bool found = false;
    const char* label = mcString.chars();
    if (label && *label) {
        for (int i = 0; i < 2 && !found; i++) {
            lua_pushstring(L, label);
            lua_gettable(L, sLabelTables[i]);
            found = convert(L, &value);
            lua_pop(L, 1);
        }
    }
    return value;
}

bool cGUINumberFromLabel::convert(lua_State* L, f32* value) {
    switch (lua_type(L, -1)) {
    case LUA_TNUMBER:
        *value = lua_tonumber(L, -1);
        break;
    case LUA_TFUNCTION: {
        int count = pushArgs(L);
        lua_pushnumber(L, count);
        *value = guiCallNumber(L);
        break;
    }
    default:
        return false;
    }
    return true;
}

int cGUINumberFromFunction::pushArgs(lua_State* L) {
    int count = 0;
    for (int i = 0; i < 2; i++) {
        if (mpParameter[i]) {
            lua_pushnumber(L, mpParameter[i]->getValue(L));
            count++;
        }
    }
    return count;
}

// cGUIMetaBool: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIMetaBool)
REFLECT_REGISTER_PROPERTY(cGUIMetaBool)
REFLECT_SUPER_PROPERTIES(cGUIMetaBool)
REFLECT_SAVE(cGUIMetaBool)

// cGUIMetaBool: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIMetaBool, cGUIMetaDataType)
REFLECT_RESOLVE(cGUIMetaBool, cGUIMetaDataType)
REFLECT_GET_CLASS(cGUIMetaBool)
REFLECT_PROPERTIES(cGUIMetaBool, cGUIMetaDataType)

// cGUIBoolBool: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIBoolBool)
REFLECT_REGISTER_PROPERTY(cGUIBoolBool)
REFLECT_SUPER_PROPERTIES(cGUIBoolBool)
REFLECT_SAVE(cGUIBoolBool)

REFLECT_FACTORY(cGUIBoolBool)

// cGUIBoolBool: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIBoolBool, cGUIMetaBool)
REFLECT_RESOLVE(cGUIBoolBool, cGUIMetaBool)
REFLECT_GET_CLASS(cGUIBoolBool)
REFLECT_PROPERTIES(cGUIBoolBool, cGUIMetaBool)

// cGUIBoolFromLabel: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIBoolFromLabel)
REFLECT_REGISTER_PROPERTY(cGUIBoolFromLabel)
REFLECT_SUPER_PROPERTIES(cGUIBoolFromLabel)
REFLECT_SAVE(cGUIBoolFromLabel)

REFLECT_FACTORY(cGUIBoolFromLabel)

// cGUIBoolFromLabel: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIBoolFromLabel, cGUIMetaBool)
REFLECT_RESOLVE(cGUIBoolFromLabel, cGUIMetaBool)
REFLECT_GET_CLASS(cGUIBoolFromLabel)
REFLECT_PROPERTIES(cGUIBoolFromLabel, cGUIMetaBool)

// cGUIBoolFromFunction: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIBoolFromFunction)
REFLECT_REGISTER_PROPERTY(cGUIBoolFromFunction)
REFLECT_SUPER_PROPERTIES(cGUIBoolFromFunction)
REFLECT_SAVE(cGUIBoolFromFunction)

REFLECT_FACTORY(cGUIBoolFromFunction)

// cGUIBoolFromFunction: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIBoolFromFunction, cGUIBoolFromLabel)
REFLECT_RESOLVE(cGUIBoolFromFunction, cGUIBoolFromLabel)
REFLECT_GET_CLASS(cGUIBoolFromFunction)
REFLECT_PROPERTIES(cGUIBoolFromFunction, cGUIBoolFromLabel)

bool cGUIBoolBool::getValue(lua_State* L) {
    return meBool != 0;
}

void cGUIBoolBool::setValue(lua_State* L, int value) {
    meBool = value != 0;
}

// true when the label is not found
bool cGUIBoolFromLabel::getValue(lua_State* L) {
    bool value = true;
    bool found = false;
    const char* label = mcString.chars();
    if (label && *label) {
        for (int i = 0; i < 2 && !found; i++) {
            lua_pushstring(L, label);
            lua_gettable(L, sLabelTables[i]);
            found = convert(L, &value);
            lua_pop(L, 1);
        }
    }
    return value;
}

void cGUIBoolFromLabel::setValue(lua_State* L, int value) {
}

bool cGUIBoolFromLabel::convert(lua_State* L, bool* value) {
    switch (lua_type(L, -1)) {
    case LUA_TBOOLEAN:
        *value = lua_toboolean(L, -1) != 0;
        break;
    case LUA_TFUNCTION: {
        int count = pushArgs(L);
        lua_pushnumber(L, count);
        *value = guiCallBool(L);
        break;
    }
    default:
        return false;
    }
    return true;
}

int cGUIBoolFromFunction::pushArgs(lua_State* L) {
    int count = 0;
    for (int i = 0; i < 2; i++) {
        if (mpParameter[i]) {
            lua_pushnumber(L, mpParameter[i]->getValue(L));
            count++;
        }
    }
    return count;
}

// cGUIMetaVector: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIMetaVector)
REFLECT_REGISTER_PROPERTY(cGUIMetaVector)
REFLECT_SUPER_PROPERTIES(cGUIMetaVector)
REFLECT_SAVE(cGUIMetaVector)

// cGUIMetaVector: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIMetaVector, cGUIMetaDataType)
REFLECT_RESOLVE(cGUIMetaVector, cGUIMetaDataType)
REFLECT_GET_CLASS(cGUIMetaVector)
REFLECT_PROPERTIES(cGUIMetaVector, cGUIMetaDataType)

// cGUIVectorVector: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIVectorVector)
REFLECT_REGISTER_PROPERTY(cGUIVectorVector)
REFLECT_SUPER_PROPERTIES(cGUIVectorVector)
REFLECT_SAVE(cGUIVectorVector)

REFLECT_FACTORY(cGUIVectorVector)

// cGUIVectorVector: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIVectorVector, cGUIMetaVector)
REFLECT_RESOLVE(cGUIVectorVector, cGUIMetaVector)
REFLECT_GET_CLASS(cGUIVectorVector)
REFLECT_PROPERTIES(cGUIVectorVector, cGUIMetaVector)

// cGUIVectorFromLabel: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIVectorFromLabel)
REFLECT_REGISTER_PROPERTY(cGUIVectorFromLabel)
REFLECT_SUPER_PROPERTIES(cGUIVectorFromLabel)
REFLECT_SAVE(cGUIVectorFromLabel)

REFLECT_FACTORY(cGUIVectorFromLabel)

// cGUIVectorFromLabel: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIVectorFromLabel, cGUIMetaVector)
REFLECT_RESOLVE(cGUIVectorFromLabel, cGUIMetaVector)
REFLECT_GET_CLASS(cGUIVectorFromLabel)
REFLECT_PROPERTIES(cGUIVectorFromLabel, cGUIMetaVector)

// cGUIVectorFromFunction: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIVectorFromFunction)
REFLECT_REGISTER_PROPERTY(cGUIVectorFromFunction)
REFLECT_SUPER_PROPERTIES(cGUIVectorFromFunction)
REFLECT_SAVE(cGUIVectorFromFunction)

REFLECT_FACTORY(cGUIVectorFromFunction)

// cGUIVectorFromFunction: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIVectorFromFunction, cGUIVectorFromLabel)
REFLECT_RESOLVE(cGUIVectorFromFunction, cGUIVectorFromLabel)
REFLECT_GET_CLASS(cGUIVectorFromFunction)
REFLECT_PROPERTIES(cGUIVectorFromFunction, cGUIVectorFromLabel)

sVectorXZ cGUIVectorVector::getValue(lua_State* L) {
    return msVector;
}

sVectorXZ cGUIVectorFromLabel::getValue(lua_State* L) {
    bool found = false;
    sVectorXZ value = { 0.0f, 0.0f };
    const char* label = mcString.chars();
    if (label && *label) {
        for (int i = 0; i < 2 && !found; i++) {
            lua_pushstring(L, label);
            lua_gettable(L, sLabelTables[i]);
            found = convert(L, &value);
            lua_pop(L, 1);
        }
    }
    return value;
}

bool cGUIVectorFromLabel::convert(lua_State* L, sVectorXZ* value) {
    switch (lua_type(L, -1)) {
    case LUA_TFUNCTION: {
        int count = pushArgs(L);
        lua_pushnumber(L, count);
        guiCallVector2Strict(L, &value->x);
        break;
    }
    case LUA_TTABLE:
        guiReadVector2Table(L, &value->x, -1);
        break;
    default:
        return false;
    }
    return true;
}

int cGUIVectorFromFunction::pushArgs(lua_State* L) {
    int count = 0;
    for (int i = 0; i < 2; i++) {
        if (mpParameter[i]) {
            lua_pushnumber(L, mpParameter[i]->getValue(L));
            count++;
        }
    }
    return count;
}

// cGUIMetaScale: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIMetaScale)
REFLECT_REGISTER_PROPERTY(cGUIMetaScale)
REFLECT_SUPER_PROPERTIES(cGUIMetaScale)
REFLECT_SAVE(cGUIMetaScale)

// cGUIMetaScale: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIMetaScale, cGUIMetaDataType)
REFLECT_RESOLVE(cGUIMetaScale, cGUIMetaDataType)
REFLECT_GET_CLASS(cGUIMetaScale)
REFLECT_PROPERTIES(cGUIMetaScale, cGUIMetaDataType)

// cGUIScaleNumber: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIScaleNumber)
REFLECT_REGISTER_PROPERTY(cGUIScaleNumber)
REFLECT_SUPER_PROPERTIES(cGUIScaleNumber)
REFLECT_SAVE(cGUIScaleNumber)

REFLECT_FACTORY(cGUIScaleNumber)

// cGUIScaleNumber: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIScaleNumber, cGUIMetaScale)
REFLECT_RESOLVE(cGUIScaleNumber, cGUIMetaScale)
REFLECT_GET_CLASS(cGUIScaleNumber)
REFLECT_PROPERTIES(cGUIScaleNumber, cGUIMetaScale)

// cGUIScaleVector: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIScaleVector)
REFLECT_REGISTER_PROPERTY(cGUIScaleVector)
REFLECT_SUPER_PROPERTIES(cGUIScaleVector)
REFLECT_SAVE(cGUIScaleVector)

REFLECT_FACTORY(cGUIScaleVector)

// cGUIScaleVector: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIScaleVector, cGUIMetaScale)
REFLECT_RESOLVE(cGUIScaleVector, cGUIMetaScale)
REFLECT_GET_CLASS(cGUIScaleVector)
REFLECT_PROPERTIES(cGUIScaleVector, cGUIMetaScale)

// cGUIScaleFromLabel: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIScaleFromLabel)
REFLECT_REGISTER_PROPERTY(cGUIScaleFromLabel)
REFLECT_SUPER_PROPERTIES(cGUIScaleFromLabel)
REFLECT_SAVE(cGUIScaleFromLabel)

REFLECT_FACTORY(cGUIScaleFromLabel)

// cGUIScaleFromLabel: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIScaleFromLabel, cGUIMetaScale)
REFLECT_RESOLVE(cGUIScaleFromLabel, cGUIMetaScale)
REFLECT_GET_CLASS(cGUIScaleFromLabel)
REFLECT_PROPERTIES(cGUIScaleFromLabel, cGUIMetaScale)

// cGUIScaleFromFunction: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIScaleFromFunction)
REFLECT_REGISTER_PROPERTY(cGUIScaleFromFunction)
REFLECT_SUPER_PROPERTIES(cGUIScaleFromFunction)
REFLECT_SAVE(cGUIScaleFromFunction)

REFLECT_FACTORY(cGUIScaleFromFunction)

// cGUIScaleFromFunction: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIScaleFromFunction, cGUIScaleFromLabel)
REFLECT_RESOLVE(cGUIScaleFromFunction, cGUIScaleFromLabel)
REFLECT_GET_CLASS(cGUIScaleFromFunction)
REFLECT_PROPERTIES(cGUIScaleFromFunction, cGUIScaleFromLabel)

sVectorXZ cGUIScaleNumber::getValue(lua_State* L) {
    sVectorXZ value;
    value.x = msNumber;
    value.z = msNumber;
    return value;
}

sVectorXZ cGUIScaleVector::getValue(lua_State* L) {
    return msVector;
}

sVectorXZ cGUIScaleFromLabel::getValue(lua_State* L) {
    bool found = false;
    sVectorXZ value = { 1.0f, 1.0f };
    const char* label = mcString.chars();
    if (label && *label) {
        for (int i = 0; i < 2 && !found; i++) {
            lua_pushstring(L, label);
            lua_gettable(L, sLabelTables[i]);
            found = convert(L, &value);
            lua_pop(L, 1);
        }
    }
    return value;
}

// a number scales both axes
bool cGUIScaleFromLabel::convert(lua_State* L, sVectorXZ* value) {
    switch (lua_type(L, -1)) {
    case LUA_TNUMBER:
        value->x = value->z = lua_tonumber(L, -1);
        break;
    case LUA_TFUNCTION: {
        int count = pushArgs(L);
        lua_pushnumber(L, count);
        guiCallVector2(L, &value->x);
        break;
    }
    case LUA_TTABLE:
        guiReadVector2Table(L, &value->x, -1);
        break;
    default:
        return false;
    }
    return true;
}

int cGUIScaleFromFunction::pushArgs(lua_State* L) {
    int count = 0;
    for (int i = 0; i < 2; i++) {
        if (mpParameter[i]) {
            lua_pushnumber(L, mpParameter[i]->getValue(L));
            count++;
        }
    }
    return count;
}

// cGUIMetaColour: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIMetaColour)
REFLECT_REGISTER_PROPERTY(cGUIMetaColour)
REFLECT_SUPER_PROPERTIES(cGUIMetaColour)
REFLECT_SAVE(cGUIMetaColour)

// cGUIMetaColour: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIMetaColour, cGUIMetaDataType)
REFLECT_RESOLVE(cGUIMetaColour, cGUIMetaDataType)
REFLECT_GET_CLASS(cGUIMetaColour)
REFLECT_PROPERTIES(cGUIMetaColour, cGUIMetaDataType)

// cGUIColourNumber: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIColourNumber)
REFLECT_REGISTER_PROPERTY(cGUIColourNumber)
REFLECT_SUPER_PROPERTIES(cGUIColourNumber)
REFLECT_SAVE(cGUIColourNumber)

REFLECT_FACTORY(cGUIColourNumber)

// cGUIColourNumber: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIColourNumber, cGUIMetaColour)
REFLECT_RESOLVE(cGUIColourNumber, cGUIMetaColour)
REFLECT_GET_CLASS(cGUIColourNumber)
REFLECT_PROPERTIES(cGUIColourNumber, cGUIMetaColour)

// cGUIColourColour: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIColourColour)
REFLECT_REGISTER_PROPERTY(cGUIColourColour)
REFLECT_SUPER_PROPERTIES(cGUIColourColour)
REFLECT_SAVE(cGUIColourColour)

REFLECT_FACTORY(cGUIColourColour)

// cGUIColourColour: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIColourColour, cGUIMetaColour)
REFLECT_RESOLVE(cGUIColourColour, cGUIMetaColour)
REFLECT_GET_CLASS(cGUIColourColour)
REFLECT_PROPERTIES(cGUIColourColour, cGUIMetaColour)

// cGUIColourFromLabel: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIColourFromLabel)
REFLECT_REGISTER_PROPERTY(cGUIColourFromLabel)
REFLECT_SUPER_PROPERTIES(cGUIColourFromLabel)
REFLECT_SAVE(cGUIColourFromLabel)

REFLECT_FACTORY(cGUIColourFromLabel)

// cGUIColourFromLabel: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIColourFromLabel, cGUIMetaColour)
REFLECT_RESOLVE(cGUIColourFromLabel, cGUIMetaColour)
REFLECT_GET_CLASS(cGUIColourFromLabel)
REFLECT_PROPERTIES(cGUIColourFromLabel, cGUIMetaColour)

// cGUIColourFromFunction: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIColourFromFunction)
REFLECT_REGISTER_PROPERTY(cGUIColourFromFunction)
REFLECT_SUPER_PROPERTIES(cGUIColourFromFunction)
REFLECT_SAVE(cGUIColourFromFunction)

REFLECT_FACTORY(cGUIColourFromFunction)

// cGUIColourFromFunction: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIColourFromFunction, cGUIColourFromLabel)
REFLECT_RESOLVE(cGUIColourFromFunction, cGUIColourFromLabel)
REFLECT_GET_CLASS(cGUIColourFromFunction)
REFLECT_PROPERTIES(cGUIColourFromFunction, cGUIColourFromLabel)

sGUIColour cGUIColourNumber::getValue(lua_State* L) {
    sGUIColour colour;
    colour.rgba.r = gProbeColour[0];
    colour.rgba.g = gProbeColour[1];
    colour.rgba.b = gProbeColour[2];
    colour.rgba.a = msNumber;
    return colour;
}

sGUIColour cGUIColourColour::getValue(lua_State* L) {
    return msColour;
}

sGUIColour cGUIColourFromLabel::getValue(lua_State* L) {
    bool found = false;
    sGUIColour value;
    value.rgba.r = gProbeColour[0];
    value.rgba.g = gProbeColour[1];
    value.rgba.b = gProbeColour[2];
    value.rgba.a = gProbeColour[3];
    const char* label = mcString.chars();
    if (label && *label) {
        for (int i = 0; i < 2 && !found; i++) {
            lua_pushstring(L, label);
            lua_gettable(L, sLabelTables[i]);
            found = convert(L, &value.rgba);
            lua_pop(L, 1);
        }
    }
    return value;
}

// a number sets the alpha
bool cGUIColourFromLabel::convert(lua_State* L, sU8Color* value) {
    switch (lua_type(L, -1)) {
    case LUA_TNUMBER:
        value->a = lua_tonumber(L, -1);
        break;
    case LUA_TFUNCTION: {
        int count = pushArgs(L);
        lua_pushnumber(L, count);
        guiCallColour(L, &value->r);
        break;
    }
    case LUA_TTABLE:
        guiReadColourTable(L, &value->r, -1);
        break;
    default:
        return false;
    }
    return true;
}

int cGUIColourFromFunction::pushArgs(lua_State* L) {
    int count = 0;
    for (int i = 0; i < 2; i++) {
        if (mpParameter[i]) {
            lua_pushnumber(L, mpParameter[i]->getValue(L));
            count++;
        }
    }
    return count;
}

// cGUIMetaString: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIMetaString)
REFLECT_REGISTER_PROPERTY(cGUIMetaString)
REFLECT_SUPER_PROPERTIES(cGUIMetaString)
REFLECT_SAVE(cGUIMetaString)

// cGUIMetaString: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIMetaString, cGUIMetaDataType)
REFLECT_RESOLVE(cGUIMetaString, cGUIMetaDataType)
REFLECT_GET_CLASS(cGUIMetaString)
REFLECT_PROPERTIES(cGUIMetaString, cGUIMetaDataType)

// cGUIStringNumber: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIStringNumber)
REFLECT_REGISTER_PROPERTY(cGUIStringNumber)
REFLECT_SUPER_PROPERTIES(cGUIStringNumber)
REFLECT_SAVE(cGUIStringNumber)

REFLECT_FACTORY(cGUIStringNumber)

// cGUIStringNumber: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIStringNumber, cGUIMetaString)
REFLECT_RESOLVE(cGUIStringNumber, cGUIMetaString)
REFLECT_GET_CLASS(cGUIStringNumber)
REFLECT_PROPERTIES(cGUIStringNumber, cGUIMetaString)

// cGUIStringString: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIStringString)
REFLECT_REGISTER_PROPERTY(cGUIStringString)
REFLECT_SUPER_PROPERTIES(cGUIStringString)
REFLECT_SAVE(cGUIStringString)

REFLECT_FACTORY(cGUIStringString)

// cGUIStringString: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIStringString, cGUIMetaString)
REFLECT_RESOLVE(cGUIStringString, cGUIMetaString)
REFLECT_GET_CLASS(cGUIStringString)
REFLECT_PROPERTIES(cGUIStringString, cGUIMetaString)

// cGUIStringFromLabel: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIStringFromLabel)
REFLECT_REGISTER_PROPERTY(cGUIStringFromLabel)
REFLECT_SUPER_PROPERTIES(cGUIStringFromLabel)
REFLECT_SAVE(cGUIStringFromLabel)

REFLECT_FACTORY(cGUIStringFromLabel)

// cGUIStringFromLabel: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIStringFromLabel, cGUIMetaString)
REFLECT_RESOLVE(cGUIStringFromLabel, cGUIMetaString)
REFLECT_GET_CLASS(cGUIStringFromLabel)
REFLECT_PROPERTIES(cGUIStringFromLabel, cGUIMetaString)

// cGUIStringFromFunction: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIStringFromFunction)
REFLECT_REGISTER_PROPERTY(cGUIStringFromFunction)
REFLECT_SUPER_PROPERTIES(cGUIStringFromFunction)
REFLECT_SAVE(cGUIStringFromFunction)

REFLECT_FACTORY(cGUIStringFromFunction)

// cGUIStringFromFunction: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIStringFromFunction, cGUIStringFromLabel)
REFLECT_RESOLVE(cGUIStringFromFunction, cGUIStringFromLabel)
REFLECT_GET_CLASS(cGUIStringFromFunction)
REFLECT_PROPERTIES(cGUIStringFromFunction, cGUIStringFromLabel)

cFxStringBuf cGUIStringNumber::getValue(lua_State* L) {
    return cFxStringBuf(guiGetText(msNumber));
}

cFxStringBuf cGUIStringString::getValue(lua_State* L) {
    return mcString;
}

// the label in the table on top of the stack, else "table.field" or the label in the globals
cFxStringBuf cGUIStringFromLabel::getValue(lua_State* L) {
    cFxStringBuf value("");
    const char* label = mcString.chars();
    if (label && *label) {
        lua_pushstring(L, label);
        lua_gettable(L, -2);
        bool found = convert(L, &value);
        lua_pop(L, 1);
        if (!found) {
            if (strchr(label, '.')) {
                // a stack copy of the label (alloca), split at the '.'
                char* table = (char*)__alloca(strlen(label) + 1);
                strcpy(table, label);
                char* field = strchr(table, '.');
                *field++ = '\0';
                lua_pushstring(L, table);
                lua_gettable(L, LUA_GLOBALSINDEX);
                if (lua_type(L, -1) == LUA_TTABLE) {
                    lua_pushstring(L, field);
                    lua_gettable(L, -2);
                    convert(L, &value);
                    lua_pop(L, 1);
                }
                lua_pop(L, 1);
            } else {
                lua_pushstring(L, label);
                lua_gettable(L, LUA_GLOBALSINDEX);
                convert(L, &value);
                lua_pop(L, 1);
            }
        }
    }
    return value;
}

// a number is a text id; a string is not accepted
bool cGUIStringFromLabel::convert(lua_State* L, cFxStringBuf* value) {
    switch (lua_type(L, -1)) {
    case LUA_TNUMBER:
        *value = guiGetText((u32)lua_tonumber(L, -1));
        break;
    case LUA_TFUNCTION: {
        int count = pushArgs(L);
        lua_pushnumber(L, count);
        guiCallText(L, value);
        break;
    }
    case LUA_TTABLE:
        guiReadTextList(L, value, -1);
        break;
    default:
        return false;
    }
    return true;
}

int cGUIStringFromFunction::pushArgs(lua_State* L) {
    int count = 0;
    for (int i = 0; i < 2; i++) {
        if (mpParameter[i]) {
            lua_pushnumber(L, mpParameter[i]->getValue(L));
            count++;
        }
    }
    return count;
}

// cGUIScriptFunction: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIScriptFunction)
REFLECT_REGISTER_PROPERTY(cGUIScriptFunction)
REFLECT_SUPER_PROPERTIES(cGUIScriptFunction)
REFLECT_SAVE(cGUIScriptFunction)

REFLECT_FACTORY(cGUIScriptFunction)

// cGUIScriptFunction: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIScriptFunction, cGUIMetaDataType)
REFLECT_RESOLVE(cGUIScriptFunction, cGUIMetaDataType)
REFLECT_GET_CLASS(cGUIScriptFunction)
REFLECT_PROPERTIES(cGUIScriptFunction, cGUIMetaDataType)

cGUIScriptFunction::cGUIScriptFunction() : mcString("") {
    mpParameter[0] = 0;
    mpParameter[1] = 0;
}

void cGUIScriptFunction::run(lua_State* L) {
    if (findFunction(L)) {
        callFunction(L);
        lua_pop(L, 1);
    }
}

// leaves the function on the stack when it finds one
bool cGUIScriptFunction::findFunction(lua_State* L) const {
    const char* label = mcString.chars();
    if (label && *label) {
        for (int i = 0; i < 2; i++) {
            lua_pushstring(L, label);
            lua_gettable(L, sLabelTables[i]);
            if (lua_type(L, -1) == LUA_TFUNCTION) {
                return true;
            }
            lua_pop(L, 1);
        }
    }
    return false;
}

void cGUIScriptFunction::callFunction(lua_State* L) {
    lua_pushvalue(L, -1);
    int count = 0;
    for (int i = 0; i < 2; i++) {
        if (mpParameter[i]) {
            lua_pushnumber(L, mpParameter[i]->getValue(L));
            count++;
        }
    }
    lua_call(L, count, 0);
}

// cGUIMetaMatrix: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIMetaMatrix)
REFLECT_REGISTER_PROPERTY(cGUIMetaMatrix)
REFLECT_SUPER_PROPERTIES(cGUIMetaMatrix)
REFLECT_SAVE(cGUIMetaMatrix)

// cGUIMetaMatrix: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIMetaMatrix, cGUIMetaDataType)
REFLECT_RESOLVE(cGUIMetaMatrix, cGUIMetaDataType)
REFLECT_GET_CLASS(cGUIMetaMatrix)
REFLECT_PROPERTIES(cGUIMetaMatrix, cGUIMetaDataType)

// cGUIMatrixMatrix: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIMatrixMatrix)
REFLECT_REGISTER_PROPERTY(cGUIMatrixMatrix)
REFLECT_SUPER_PROPERTIES(cGUIMatrixMatrix)
REFLECT_SAVE(cGUIMatrixMatrix)

REFLECT_FACTORY(cGUIMatrixMatrix)

// cGUIMatrixMatrix: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIMatrixMatrix, cGUIMetaMatrix)
REFLECT_RESOLVE(cGUIMatrixMatrix, cGUIMetaMatrix)
REFLECT_GET_CLASS(cGUIMatrixMatrix)
REFLECT_PROPERTIES(cGUIMatrixMatrix, cGUIMetaMatrix)

// cGUIMatrixFromLabel: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIMatrixFromLabel)
REFLECT_REGISTER_PROPERTY(cGUIMatrixFromLabel)
REFLECT_SUPER_PROPERTIES(cGUIMatrixFromLabel)
REFLECT_SAVE(cGUIMatrixFromLabel)

REFLECT_FACTORY(cGUIMatrixFromLabel)

// cGUIMatrixFromLabel: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIMatrixFromLabel, cGUIMetaMatrix)
REFLECT_RESOLVE(cGUIMatrixFromLabel, cGUIMetaMatrix)
REFLECT_GET_CLASS(cGUIMatrixFromLabel)
REFLECT_PROPERTIES(cGUIMatrixFromLabel, cGUIMetaMatrix)

// cGUIMatrixFromFunction: resolveSuper, registerProperty, the Super entry points, save
REFLECT_SUPER_RESOLVE(cGUIMatrixFromFunction)
REFLECT_REGISTER_PROPERTY(cGUIMatrixFromFunction)
REFLECT_SUPER_PROPERTIES(cGUIMatrixFromFunction)
REFLECT_SAVE(cGUIMatrixFromFunction)

REFLECT_FACTORY(cGUIMatrixFromFunction)

// cGUIMatrixFromFunction: isKindOf, resolve, getClass / getClassName, the property functions
REFLECT_ISKINDOF(cGUIMatrixFromFunction, cGUIMatrixFromLabel)
REFLECT_RESOLVE(cGUIMatrixFromFunction, cGUIMatrixFromLabel)
REFLECT_GET_CLASS(cGUIMatrixFromFunction)
REFLECT_PROPERTIES(cGUIMatrixFromFunction, cGUIMatrixFromLabel)

// cMatrix4x4's copy constructor, inlined
cMatrix4x4 cGUIMatrixMatrix::getValue(lua_State* L) {
    return cMatrix4x4(mMatrix);
}

cMatrix4x4 cGUIMatrixFromLabel::getValue(lua_State* L) {
    cMatrix4x4 value = gIdentityMatrix;
    bool found = false;
    const char* label = mcString.chars();
    if (label && *label) {
        for (int i = 0; i < 2 && !found; i++) {
            lua_pushstring(L, label);
            lua_gettable(L, sLabelTables[i]);
            found = convert(L, &value);
            lua_pop(L, 1);
        }
    }
    return value;
}

bool cGUIMatrixFromLabel::convert(lua_State* L, cMatrix4x4* value) {
    switch (lua_type(L, -1)) {
    case LUA_TFUNCTION: {
        int count = pushArgs(L);
        lua_pushnumber(L, count);
        guiCallMatrix(L, &value->m[0][0]);
        break;
    }
    case LUA_TTABLE:
        guiReadMatrixTable(L, &value->m[0][0], -1);
        break;
    default:
        return false;
    }
    return true;
}

int cGUIMatrixFromFunction::pushArgs(lua_State* L) {
    int count = 0;
    for (int i = 0; i < 2; i++) {
        if (mpParameter[i]) {
            lua_pushnumber(L, mpParameter[i]->getValue(L));
            count++;
        }
    }
    return count;
}

#pragma sym on
#include "game/cGUIMetaTypesImpl.h"

// the static initialiser: each class's name, type list, descriptor and "Default" group, then its property definitions.

REFLECT_STATICS(cGUIMetaDataType, cEntity, 0, cTypeLink(0))

REFLECT_STATICS(cGUIMetaNumber, cGUIMetaDataType, 0, cTypeLink(0))

REFLECT_STATICS(cGUINumberNumber, cGUIMetaNumber, cGUINumberNumber::create,
                cTypeLink("sFloat") | cTypeLink("cGUIMetaNumber"))

REFLECT_REGISTRAR(cGUINumberNumberRegistrar, sGUINumberNumberRegistrar)

inline cGUINumberNumberRegistrar::cGUINumberNumberRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, cGUINumberNumber, "sFloat", msNumber, 1, sizeof(f32));
}

REFLECT_STATICS(cGUINumberFromLabel, cGUIMetaNumber, cGUINumberFromLabel::create,
                cTypeLink("cFxString8") | cTypeLink("cGUIMetaNumber"))

REFLECT_REGISTRAR(cGUINumberFromLabelRegistrar, sGUINumberFromLabelRegistrar)

inline cGUINumberFromLabelRegistrar::cGUINumberFromLabelRegistrar() {
    REFLECT_PROPERTY(cFxString8PropertyDef, cGUINumberFromLabel, "cFxString8", mcString, 1, sizeof(cFxString8));
}

REFLECT_STATICS(cGUINumberFromFunction, cGUINumberFromLabel, cGUINumberFromFunction::create,
                cTypeLink("cFxString8") | cTypeLink("cGUIMetaNumber"))

REFLECT_REGISTRAR(cGUINumberFromFunctionRegistrar, sGUINumberFromFunctionRegistrar)

inline cGUINumberFromFunctionRegistrar::cGUINumberFromFunctionRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cGUINumberFromFunction, "cGUIMetaNumber", mpParameter,
                     2, sizeof(cGUIMetaNumber*));
}

REFLECT_STATICS(cGUIMetaBool, cGUIMetaDataType, 0, cTypeLink(0))

REFLECT_STATICS(cGUIBoolBool, cGUIMetaBool, cGUIBoolBool::create,
                cTypeLink("eBoolean") | cTypeLink("cGUIMetaBool"))

REFLECT_REGISTRAR(cGUIBoolBoolRegistrar, sGUIBoolBoolRegistrar)

inline cGUIBoolBoolRegistrar::cGUIBoolBoolRegistrar() {
    REFLECT_PROPERTY(cEnumPropertyDef, cGUIBoolBool, "eBoolean", meBool, 1, sizeof(u32));
}

REFLECT_STATICS(cGUIBoolFromLabel, cGUIMetaBool, cGUIBoolFromLabel::create,
                cTypeLink("cFxString8") | cTypeLink("cGUIMetaBool"))

REFLECT_REGISTRAR(cGUIBoolFromLabelRegistrar, sGUIBoolFromLabelRegistrar)

inline cGUIBoolFromLabelRegistrar::cGUIBoolFromLabelRegistrar() {
    REFLECT_PROPERTY(cFxString8PropertyDef, cGUIBoolFromLabel, "cFxString8", mcString, 1, sizeof(cFxString8));
}

REFLECT_STATICS(cGUIBoolFromFunction, cGUIBoolFromLabel, cGUIBoolFromFunction::create, cTypeLink("cGUIMetaNumber"))

REFLECT_REGISTRAR(cGUIBoolFromFunctionRegistrar, sGUIBoolFromFunctionRegistrar)

inline cGUIBoolFromFunctionRegistrar::cGUIBoolFromFunctionRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIBoolFromFunction, "cGUIMetaNumber", mpParameter,
                     2, sizeof(cGUIMetaNumber*));
}

REFLECT_STATICS(cGUIMetaVector, cGUIMetaDataType, 0, cTypeLink(0))

REFLECT_STATICS(cGUIVectorVector, cGUIMetaVector, cGUIVectorVector::create,
                cTypeLink("sVectorXZ") | cTypeLink("cGUIMetaVector"))

REFLECT_REGISTRAR(cGUIVectorVectorRegistrar, sGUIVectorVectorRegistrar)

inline cGUIVectorVectorRegistrar::cGUIVectorVectorRegistrar() {
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cGUIVectorVector, "sVectorXZ", msVector, 1, sizeof(sVectorXZ));
}

REFLECT_STATICS(cGUIVectorFromLabel, cGUIMetaVector, cGUIVectorFromLabel::create,
                cTypeLink("cFxString8") | cTypeLink("cGUIMetaVector"))

REFLECT_REGISTRAR(cGUIVectorFromLabelRegistrar, sGUIVectorFromLabelRegistrar)

inline cGUIVectorFromLabelRegistrar::cGUIVectorFromLabelRegistrar() {
    REFLECT_PROPERTY(cFxString8PropertyDef, cGUIVectorFromLabel, "cFxString8", mcString, 1, sizeof(cFxString8));
}

REFLECT_STATICS(cGUIVectorFromFunction, cGUIVectorFromLabel, cGUIVectorFromFunction::create, cTypeLink("cGUIMetaNumber"))

REFLECT_REGISTRAR(cGUIVectorFromFunctionRegistrar, sGUIVectorFromFunctionRegistrar)

inline cGUIVectorFromFunctionRegistrar::cGUIVectorFromFunctionRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIVectorFromFunction, "cGUIMetaNumber", mpParameter,
                     2, sizeof(cGUIMetaNumber*));
}

REFLECT_STATICS(cGUIMetaScale, cGUIMetaDataType, 0, cTypeLink(0))

REFLECT_STATICS(cGUIScaleNumber, cGUIMetaScale, cGUIScaleNumber::create, cTypeLink("cGUIMetaScale"))

REFLECT_REGISTRAR(cGUIScaleNumberRegistrar, sGUIScaleNumberRegistrar)

inline cGUIScaleNumberRegistrar::cGUIScaleNumberRegistrar() {
    REFLECT_PROPERTY(cSFloatPropertyDef, cGUIScaleNumber, "sFloat32", msNumber, 1, sizeof(f32));
}

REFLECT_STATICS(cGUIScaleVector, cGUIMetaScale, cGUIScaleVector::create,
                cTypeLink("sVectorXZ") | cTypeLink("cGUIMetaScale"))

REFLECT_REGISTRAR(cGUIScaleVectorRegistrar, sGUIScaleVectorRegistrar)

inline cGUIScaleVectorRegistrar::cGUIScaleVectorRegistrar() {
    REFLECT_PROPERTY(cSVectorXZPropertyDef, cGUIScaleVector, "sVectorXZ", msVector, 1, sizeof(sVectorXZ));
}

REFLECT_STATICS(cGUIScaleFromLabel, cGUIMetaScale, cGUIScaleFromLabel::create,
                cTypeLink("cFxString8") | cTypeLink("cGUIMetaScale"))

REFLECT_REGISTRAR(cGUIScaleFromLabelRegistrar, sGUIScaleFromLabelRegistrar)

inline cGUIScaleFromLabelRegistrar::cGUIScaleFromLabelRegistrar() {
    REFLECT_PROPERTY(cFxString8PropertyDef, cGUIScaleFromLabel, "cFxString8", mcString, 1, sizeof(cFxString8));
}

REFLECT_STATICS(cGUIScaleFromFunction, cGUIScaleFromLabel, cGUIScaleFromFunction::create, cTypeLink("cGUIMetaNumber"))

REFLECT_REGISTRAR(cGUIScaleFromFunctionRegistrar, sGUIScaleFromFunctionRegistrar)

inline cGUIScaleFromFunctionRegistrar::cGUIScaleFromFunctionRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIScaleFromFunction, "cGUIMetaNumber", mpParameter,
                     2, sizeof(cGUIMetaNumber*));
}

REFLECT_STATICS(cGUIMetaColour, cGUIMetaDataType, 0, cTypeLink(0))

REFLECT_STATICS(cGUIColourNumber, cGUIMetaColour, cGUIColourNumber::create,
                cTypeLink("sFloat") | cTypeLink("cGUIMetaColour"))

REFLECT_REGISTRAR(cGUIColourNumberRegistrar, sGUIColourNumberRegistrar)

inline cGUIColourNumberRegistrar::cGUIColourNumberRegistrar() {
    REFLECT_PROPERTY(cSUInt8PropertyDef, cGUIColourNumber, "sUInt8", msNumber, 1, sizeof(u8));
}

REFLECT_STATICS(cGUIColourColour, cGUIMetaColour, cGUIColourColour::create,
                cTypeLink("sU8Color") | cTypeLink("cGUIMetaColour"))

REFLECT_REGISTRAR(cGUIColourColourRegistrar, sGUIColourColourRegistrar)

inline cGUIColourColourRegistrar::cGUIColourColourRegistrar() {
    REFLECT_PROPERTY(cSU8ColorPropertyDef, cGUIColourColour, "cU8Color", msColour, 1, sizeof(sU8Color));
}

REFLECT_STATICS(cGUIColourFromLabel, cGUIMetaColour, cGUIColourFromLabel::create,
                cTypeLink("cFxString8") | cTypeLink("cGUIMetaColour"))

REFLECT_REGISTRAR(cGUIColourFromLabelRegistrar, sGUIColourFromLabelRegistrar)

inline cGUIColourFromLabelRegistrar::cGUIColourFromLabelRegistrar() {
    REFLECT_PROPERTY(cFxString8PropertyDef, cGUIColourFromLabel, "cFxString8", mcString, 1, sizeof(cFxString8));
}

REFLECT_STATICS(cGUIColourFromFunction, cGUIColourFromLabel, cGUIColourFromFunction::create,
                cTypeLink("cGUIMetaColour") | cTypeLink("cGUIColourFromLabel"))

REFLECT_REGISTRAR(cGUIColourFromFunctionRegistrar, sGUIColourFromFunctionRegistrar)

inline cGUIColourFromFunctionRegistrar::cGUIColourFromFunctionRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIColourFromFunction, "cGUIMetaNumber", mpParameter,
                     2, sizeof(cGUIMetaNumber*));
}

REFLECT_STATICS(cGUIMetaString, cGUIMetaDataType, 0, cTypeLink(0))

REFLECT_STATICS(cGUIStringNumber, cGUIMetaString, cGUIStringNumber::create,
                cTypeLink("sFloat") | cTypeLink("cGUIMetaString"))

REFLECT_REGISTRAR(cGUIStringNumberRegistrar, sGUIStringNumberRegistrar)

inline cGUIStringNumberRegistrar::cGUIStringNumberRegistrar() {
    REFLECT_PROPERTY(cSUInt32PropertyDef, cGUIStringNumber, "sUInt32", msNumber, 1, sizeof(u32));
}

REFLECT_STATICS(cGUIStringString, cGUIMetaString, cGUIStringString::create,
                cTypeLink("cFxString8") | cTypeLink("cGUIMetaString"))

REFLECT_REGISTRAR(cGUIStringStringRegistrar, sGUIStringStringRegistrar)

inline cGUIStringStringRegistrar::cGUIStringStringRegistrar() {
    REFLECT_PROPERTY(cFxString16PropertyDef, cGUIStringString, "cFxString16", mcString, 1, sizeof(cFxStringBuf));
}

REFLECT_STATICS(cGUIStringFromLabel, cGUIMetaString, cGUIStringFromLabel::create,
                cTypeLink("cFxString8") | cTypeLink("cGUIMetaString"))

REFLECT_REGISTRAR(cGUIStringFromLabelRegistrar, sGUIStringFromLabelRegistrar)

inline cGUIStringFromLabelRegistrar::cGUIStringFromLabelRegistrar() {
    REFLECT_PROPERTY(cFxString8PropertyDef, cGUIStringFromLabel, "cFxString8", mcString, 1, sizeof(cFxString8));
}

REFLECT_STATICS(cGUIStringFromFunction, cGUIStringFromLabel, cGUIStringFromFunction::create,
                cTypeLink("cGUIMetaNumber") | cTypeLink("cGUIStringFromLabel"))

REFLECT_REGISTRAR(cGUIStringFromFunctionRegistrar, sGUIStringFromFunctionRegistrar)

inline cGUIStringFromFunctionRegistrar::cGUIStringFromFunctionRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIStringFromFunction, "cGUIMetaNumber", mpParameter,
                     2, sizeof(cGUIMetaNumber*));
}

REFLECT_STATICS(cGUIScriptFunction, cGUIMetaDataType, cGUIScriptFunction::create, cTypeLink("cFxString8"))

REFLECT_REGISTRAR(cGUIScriptFunctionRegistrar, sGUIScriptFunctionRegistrar)

inline cGUIScriptFunctionRegistrar::cGUIScriptFunctionRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIScriptFunction, "cGUIMetaNumber", mpParameter,
                     2, sizeof(cGUIMetaNumber*));
    REFLECT_PROPERTY(cFxString8PropertyDef, cGUIScriptFunction, "cFxString8", mcString, 1, sizeof(cFxString8));
}

REFLECT_STATICS(cGUIMetaMatrix, cGUIMetaDataType, 0, cTypeLink(0))

REFLECT_STATICS(cGUIMatrixMatrix, cGUIMetaMatrix, cGUIMatrixMatrix::create,
                cTypeLink("cMatrix4x4") | cTypeLink("cGUIMetaMatrix"))

REFLECT_REGISTRAR(cGUIMatrixMatrixRegistrar, sGUIMatrixMatrixRegistrar)

inline cGUIMatrixMatrixRegistrar::cGUIMatrixMatrixRegistrar() {
    REFLECT_PROPERTY(cMatrix4x4PropertyDef, cGUIMatrixMatrix, "cMatrix4x4", mMatrix, 1, sizeof(cMatrix4x4));
}

REFLECT_STATICS(cGUIMatrixFromLabel, cGUIMetaMatrix, cGUIMatrixFromLabel::create,
                cTypeLink("cFxString8") | cTypeLink("cGUIMetaMatrix"))

REFLECT_REGISTRAR(cGUIMatrixFromLabelRegistrar, sGUIMatrixFromLabelRegistrar)

inline cGUIMatrixFromLabelRegistrar::cGUIMatrixFromLabelRegistrar() {
    REFLECT_PROPERTY(cFxString8PropertyDef, cGUIMatrixFromLabel, "cFxString8", mcString, 1, sizeof(cFxString8));
}

REFLECT_STATICS(cGUIMatrixFromFunction, cGUIMatrixFromLabel, cGUIMatrixFromFunction::create, cTypeLink("cGUIMetaNumber"))

REFLECT_REGISTRAR(cGUIMatrixFromFunctionRegistrar, sGUIMatrixFromFunctionRegistrar)

inline cGUIMatrixFromFunctionRegistrar::cGUIMatrixFromFunctionRegistrar() {
    REFLECT_PROPERTY(cObjectPropertyDef, cGUIMatrixFromFunction, "cGUIMetaNumber", mpParameter,
                     2, sizeof(cGUIMetaNumber*));
}
