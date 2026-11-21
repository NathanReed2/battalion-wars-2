// The script bindings' third block of game functions, the page functions, included by scriptBindings.cpp only.
#ifndef GAME_SCRIPTBINDINGSIMPL3_H
#define GAME_SCRIPTBINDINGSIMPL3_H

// GetMPPageFromCode(code): always the play page
int GetMPPageFromCode(lua_State* L) {
    scriptTrace(L, 0);
    lua_pushstring(L, "Play");
    return 1;
}

// OpenPage(table): opens the GUI page the table describes
int OpenPage(lua_State* L) {
    scriptTrace(L, 1);
    bool opened = false;
    if (lua_type(L, 1) == LUA_TTABLE) {
        gFrontendPageStack.open(L);
        opened = true;
    } else {
        scriptError(L, "parameter is not a table");
    }
    lua_pushboolean(L, opened);
    return 1;
}

#if BUILD_VERSION >= BW2_EU
// EU: SetListBoxData(id, row, selected) or SetListBoxData(id, row, value, text); EU widens the text itself, each
// byte unsigned (accented letters), and takes a missing text as a space
int SetListBoxData(lua_State* L) {
    scriptTrace(L, 3, 4);
    cObjectId id = toObjectId(L, 1);
    int row = toInt(L, 2);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cGUIListBoxWidget::sClass)) {
        if (lua_gettop(L) == 3) {
            static_cast<cGUIListBoxWidget*>(object)->setItemPassive(row, lua_toboolean(L, 3) != 0);
        } else {
            int value = toInt(L, 3);
#if BUILD_VERSION >= BW2_JP
            // JP: the text may also be a number, the id of a mission text; anything else is a space
            switch (lua_type(L, 4)) {
            case LUA_TSTRING: {
#endif
            const char* text = lua_tostring(L, 4) ? lua_tostring(L, 4) : " ";
            u16 wide[0x400];
            int length = strlen(text);
            int i;
            for (i = 0; i < length; i++) {
                wide[i] = (u8)text[i];
            }
            wide[length] = 0;
            cFxStringBuf buffer(wide);
            static_cast<cGUIListBoxWidget*>(object)->setItemText(row, value, &buffer);
#if BUILD_VERSION >= BW2_JP
                break;
            }
            case LUA_TNUMBER: {
                cFxStringBuf buffer((const u16*)gMissionData->getTextAux(toUnsigned(L, 4))->mpText);
                static_cast<cGUIListBoxWidget*>(object)->setItemText(row, value, &buffer);
                break;
            }
            default: {
                cFxStringBuf buffer(" ");
                static_cast<cGUIListBoxWidget*>(object)->setItemText(row, value, &buffer);
                break;
            }
            }
#endif
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}
#endif

#endif
