// The from-label classes' pushArgs (no arguments). Included once by cGUIMetaTypes.cpp, before its statics.
#ifndef GAME_CGUIMETATYPESIMPL_H
#define GAME_CGUIMETATYPESIMPL_H

inline int cGUINumberFromLabel::pushArgs(lua_State*) {
    return 0;
}

inline int cGUIBoolFromLabel::pushArgs(lua_State*) {
    return 0;
}

inline int cGUIVectorFromLabel::pushArgs(lua_State*) {
    return 0;
}

inline int cGUIScaleFromLabel::pushArgs(lua_State*) {
    return 0;
}

inline int cGUIColourFromLabel::pushArgs(lua_State*) {
    return 0;
}

inline int cGUIStringFromLabel::pushArgs(lua_State*) {
    return 0;
}

inline int cGUIMatrixFromLabel::pushArgs(lua_State*) {
    return 0;
}

#endif
