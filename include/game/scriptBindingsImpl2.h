// The script bindings' second block of game functions, included by scriptBindings.cpp only.
#ifndef GAME_SCRIPTBINDINGSIMPL2_H
#define GAME_SCRIPTBINDINGSIMPL2_H

// PlayerAngleToTarget(object): degrees between the facing of the object and the direction
// to the object; 999 without it
int PlayerAngleToTarget(lua_State* L) {
    commandCheck(L);
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    f32 angle = 999.0f;
    if (object) {
        if (object->isKindOf(&cWorldObject::sClass)) {
            cObjectId playerId = gCurrentCameraIds[0];
            cWorldObject* player = static_cast<cWorldObject*>(findObject(playerId));
            if (player) {
                sVector4 forward = player->mForward;
                sVector4 direction;
                static_cast<cWorldObject*>(object)->getAimPoint(&direction, 0, 0);
                psSubVec3FromKeep(&direction, &player->mPosition);
                normalizeRowKeepNewton(&direction.x);
                f32 cosine = psDot3(&forward, &direction);
                cosine = clampByOd(cosine, -1.0f, 1.0f);
                angle = GAME_RAD_TO_DEG * (f32)fabs(acosf(cosine));
            }
        } else {
            scriptError(L, "only supports world objects");
        }
    } else {
        invalidObjectError(L, id);
    }
    lua_pushnumber(L, angle);
    return 1;
}

// SetMissionComplete(result[, reason]) or (result, data1, data2, data3, data4[, movie]): result 0 lost,
// 1 won, 2 won by player 2 only, 3 won by both; the data are kept when the mission is won
int SetMissionComplete(lua_State* L) {
    scriptTrace(L, 1, 6);
    if (lua_gettop(L) != 1 && lua_gettop(L) != 2 && lua_gettop(L) != 5 && lua_gettop(L) != 6) {
        scriptError(L, "Wrong number of arguments supplied to SetMissionComplete");
    }
    if (gMissionComplete) {
        scriptError(L, "SetMissionComplete called more than once. This is bad.");
    } else {
        gMissionComplete = true;
        u32 kept = gSaveData.mStatus & 0x60;
        switch (toInt(L, 1)) {
        case 0:
        default:
            setMissionStatus(kept | 0x400);
            gMissionWon[1] = false;
            gMissionWon[0] = false;
            if (lua_gettop(L) == 2) {
                gSaveData.mReasonForDefeat = toInt(L, 2);
            }
            break;
        case 1:
            setMissionStatus(kept | 0x800);
            gMissionWon[0] = true;
            gMissionWon[1] = false;
            break;
        case 2:
            setMissionStatus(0x400);
            gMissionWon[0] = false;
            gMissionWon[1] = true;
            break;
        case 3:
            setMissionStatus(0x800);
            gMissionWon[1] = true;
            gMissionWon[0] = true;
            break;
        }
        if ((kept | 0x800) & gSaveData.mStatus) {
            u8 data0 = toInt(L, 2);
            u8 data1 = toInt(L, 3);
            u8 data2 = toInt(L, 4);
            u8 data3 = toInt(L, 5);
            gSaveData.mCursor.mByte0 = data0;
            gSaveData.mCursor.mByte1 = data1;
            gSaveData.mCursor.mByte2 = data2;
            gSaveData.mCursor.mByte3 = data3;
        }
        if (lua_isstring(L, 6)) {
            const char* movie = lua_tostring(L, 6);
            if (movie && *movie) {
                gVideoPlayer.load(movie);
                gVideoPlayer.setMode(1);
            }
        }
        cHUD* hud = gPlayerControllers->mpPlayers[0]->mpHUD;
        if (hud && hud->mpMenu->mOpen) {
            hudMenuClose(hud->mpMenu, 0, 1);
        }
        gGame.beginLoad(0);
    }
    markAttempted(currentProfile());
    gMissionData->summarize();
    return 0;
}

// StartMusic(piece[, volume[, a]]) or StartMusic(FILENAME, file1, file2[, volume[, a]])
int StartMusic(lua_State* L) {
    scriptTrace(L, 1, 5);
    u32 piece = toUnsigned(L, 1);
    u32 last = 2;
    if (piece == 3) {
        scriptTrace(L, 3, 5);
        last = 5;
    } else {
        scriptTrace(L, 1, 2);
    }
    u32 args = lua_gettop(L);
    f32 volume = 0.0f;
    if (args >= last - 1) {
        volume = toFloat(L, last - 1);
    }
    int a = 0;
    if (args >= last) {
        a = (int)lua_tonumber(L, last);
    }
    switch (piece) {
    case 0: {
        cFxString8 file1 = gLevelSettings->getIntroMusic1();
        cFxString8 file2 = gLevelSettings->getIntroMusic2();
        streamPlayerRestartStereoB(gStreamPlayer, str8Chars(file1), str8Chars(file2), volume, a);
        break;
    }
    case 1: {
        cFxString8 file1 = gLevelSettings->getMusic1();
        cFxString8 file2 = gLevelSettings->getMusic2();
        streamPlayerRestartStereoB(gStreamPlayer, str8Chars(file1), str8Chars(file2), volume, a);
        break;
    }
    case 2: {
        cFxString8 file1 = gLevelSettings->getOutroMusic1();
        cFxString8 file2 = gLevelSettings->getOutroMusic2();
        streamPlayerRestartStereoB(gStreamPlayer, str8Chars(file1), str8Chars(file2), volume, a);
        break;
    }
    case 3:
        lua_pushboolean(L, streamPlayerRestartStereoB(gStreamPlayer, lua_tostring(L, 2), lua_tostring(L, 3), volume, a));
        return 1;
    default:
        scriptError(L, "You need to supply one of the music constants (INTRO, MUSIC, OUTRO, FILENAME) as an argument for StartMusic");
        break;
    }
    return 0;
}

// StartVO(FILENAME, file1, file2[, volume[, a]]): the volume is read but not used
int StartVO(lua_State* L) {
    scriptTrace(L, 1, 5);
    u32 kind = toUnsigned(L, 1);
    u32 last = 2;
    if (kind == 3) {
        scriptTrace(L, 3, 5);
        last = 5;
    } else {
        scriptTrace(L, 1, 2);
    }
    u32 args = lua_gettop(L);
    f32 volume = 0.0f;
    if (args >= last - 1) {
        volume = toFloat(L, last - 1);
    }
    int a = 0;
    if (args >= last) {
        a = (int)lua_tonumber(L, last);
    }
    switch (kind) {
    case 3:
        lua_pushboolean(L, streamPlayerStartMono(gStreamPlayer, lua_tostring(L, 2), lua_tostring(L, 3), a));
        return 1;
    default:
        scriptError(L, "You need to supply the filename as an argument for StartVO");
        break;
    }
    return 0;
}

// SetMusicVolume(volume[, seconds]): volume 0 to 1, scaled by the local player's and the mission's; the
// fade takes at least a frame (5 seconds by default)
int SetMusicVolume(lua_State* L) {
    scriptTrace(L, 1, 2);
    f32 volume = toFloat(L, 1);
    f32 seconds = 5.0f;
    if (lua_gettop(L) == 2) {
        seconds = toFloat(L, 2);
    }
    int localPlayer = -1;
    for (int player = 0; player < 4; player++) {
        if (hudIsMessageBoxActive(player)) {
            localPlayer = player;
        }
    }
    if (localPlayer >= 0) {
        if (lua_gettop(L) == 1) {
            return 0;
        }
        volume *= hudGetByPlayerIndex(localPlayer)->mVOMusicDuckerControl;
    }
    if (volume < 0.0f || volume > 1.0f) {
        scriptError(L, "SetMusicVolume only takes volumes between 0 and 1");
    } else {
        f32 d;
        f32 music = gLevelSettings->mMusicVolume;
        volume *= music;
        d = gFrameTime - seconds;
        streamPlayerStartVolumeFade(volume, d >= 0.0f ? gFrameTime : seconds);
        if (lua_gettop(L) == 1 && !gStreamPlayer->mStereoB->mState && !gMusicPlaylist->mField11) {
            cFxString8 file1 = gLevelSettings->getMusic1();
            cFxString8 file2 = gLevelSettings->getMusic2();
            streamPlayerRestartStereoB(gStreamPlayer, str8Chars(file1), str8Chars(file2), 0.0f, 0);
        }
    }
    return 0;
}

// Colour(r, g, b[, a]): the four bytes as one number; each 0 to 255 (a is 255 without it)
int Colour(lua_State* L) {
    scriptTrace(L, 3, 4);
    bool valid = false;
    sU8Color colour;
    colour.r = kColourByteGrey[0];
    colour.g = kColourByteGrey[1];
    colour.b = kColourByteGrey[2];
    colour.a = kColourByteGrey[3];
    f32 g;
    f32 b;
    f32 a;
    if (lua_gettop(L) == 4) {
        checkNumber(L, 4);
        a = lua_tonumber(L, 4);
    } else {
        a = 255.0f;
    }
    checkNumber(L, 3);
    b = lua_tonumber(L, 3);
    checkNumber(L, 2);
    g = lua_tonumber(L, 2);
    sVector4 rgba(toFloat(L, 1), g, b, a);
    if (rgba.x >= 0.0f && rgba.x <= 255.0f && rgba.y >= 0.0f && rgba.y <= 255.0f && rgba.z >= 0.0f &&
        rgba.z <= 255.0f && rgba.w >= 0.0f && rgba.w <= 255.0f) {
        colour.r = rgba.x;
        colour.g = rgba.y;
        colour.b = rgba.z;
        colour.a = rgba.w;
        valid = true;
    }
    if (!valid) {
        scriptError(L, "illegal colour parameters");
    }
    lua_pushnumber(L, *(u32*)&colour);
    return 1;
}

// AttackTarget(unit or group, target[, option]): the target is a unit
int AttackTarget(lua_State* L) {
    scriptTrace(L, 2, 3);
    cObjectId id = toObjectId(L, 1);
    cObjectId targetId = toObjectId(L, 2);
    cReflect* object = findObject(id);
    cReflect* target = findObject(targetId);
    sUnitGroup* group = getGroup(L, 1);
    sUnitGroup* targetGroup = getGroup(L, 2);
    cAttackTargetOrderMessage order;
    order.mFlag11 = isOptionSet(L, 3);
    order.mFlag12 = 1;
    if (group) {
        if (targetGroup) {
            scriptError(L, "do not support attacking groups");
        } else if (!target) {
            invalidObjectError(L, targetId);
        } else if (target->isKindOf(&cUnit::sClass)) {
            if (group->getFirst()->mRemote) {
                lua_pushboolean(L, false);
                return 1;
            }
            order.mpTarget = orderTarget(target);
            postOrder(group->mpGroup, &order, gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId);
            lua_pushboolean(L, true);
        } else {
            invalidObjectError(L, targetId);
        }
    } else if (!object) {
        invalidObjectError(L, id);
    } else if (object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (targetGroup) {
            scriptError(L, "do not support attacking groups");
        } else if (!target) {
            invalidObjectError(L, targetId);
        } else if (target->isKindOf(&cUnit::sClass)) {
            if (unit->mRemote) {
                lua_pushboolean(L, false);
                return 1;
            }
            order.mpTarget = orderTarget(target);
            postOrder(unit, &order, gAttackTargetOrderMessageTypeIdGuard, gAttackTargetOrderMessageTypeId);
            lua_pushboolean(L, true);
        } else {
            invalidObjectError(L, targetId);
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// GetGroupHealth(group)
int GetGroupHealth(lua_State* L) {
    scriptTrace(L, 1);
    sUnitGroup* group = getGroup(L, 1);
    if (group) {
        lua_pushnumber(L, group->getHealth());
    } else {
        scriptError(L, "Non group passed to GetGroupHealth");
    }
    return 1;
}

// GetGroupHealthPercent(group)
int GetGroupHealthPercent(lua_State* L) {
    scriptTrace(L, 1);
    sUnitGroup* group = getGroup(L, 1);
    if (group) {
        lua_pushnumber(L, group->getHealthPercentage());
    } else {
        scriptError(L, "Non group passed to GetGroupHealthPercent");
    }
    return 1;
}

// GetGroupMember(group, n): the n-th unit, from 1 (a non-group gets GetGroupHealthPercent's message)
int GetGroupMember(lua_State* L) {
    scriptTrace(L, 2);
    sUnitGroup* group = getGroup(L, 1);
    if (group) {
        int index = toInt(L, 2);
        if (index > 0 && (u32)index <= group->getCount()) {
            cUnit* unit = group->getFirst();
            while (index-- > 1) {
                unit = group->getNext();
            }
            if (unit) {
                lua_pushnumber(L, unit->mId);
            } else {
                scriptError(L, "The group is smaller than index supplied into GetGroupMember");
            }
        } else {
            scriptError(L, "Member index supplied to GetGroupMember is either too low or too high");
        }
    } else {
        scriptError(L, "Non group passed to GetGroupHealthPercent");
    }
    return 1;
}

// CheckCapturePoint(point, army, height[, tolerance[, value]]): whether the army owns the point and its
// flag is at height (a percentage) give or take the tolerance
int CheckCapturePoint(lua_State* L) {
    scriptTrace(L, 3, 5);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object && object->isKindOf(&cCapturePoint::sClass)) {
        cCapturePoint* point = static_cast<cCapturePoint*>(object);
        int args = lua_gettop(L);
        if (args == 5) {
            int value = lua_tonumber(L, 5);
            if (value != point->mFlagState) {
                lua_pushboolean(L, false);
                return 1;
            }
        }
        if (toUnsigned(L, 2) == capturePointGetOccupantArmy(point)) {
            int height = toInt(L, 3);
            u8 tolerance;
            if (args > 3) {
                tolerance = toInt(L, 4);
            } else {
                tolerance = 0;
            }
            if ((u8)height <= 100) {
                f32 flagHeightMax = point->mFlagHeightMax;
                f32 flagHeight = point->mFlagHeight;
                u8 current = 100.0f * (flagHeight / flagHeightMax);
                if (current >= (u8)height - tolerance && current <= (u8)height + tolerance) {
                    lua_pushboolean(L, true);
                    return 1;
                }
            } else {
                scriptError(L, "CheckCapturePoint: Test Height must be between 0 and 100");
            }
        }
    } else {
        scriptError(L, "CheckCapturePoint: Supplied ID is not a valid capturepoint");
    }
    lua_pushboolean(L, false);
    return 1;
}

// GetHealthTotals(player, which)
int GetHealthTotals(lua_State* L) {
    scriptTrace(L, 2);
    u32 total;
    u32 player = toUnsigned(L, 1);
    u32 which = toUnsigned(L, 2);
    int army = armyFromMask(player);
    switch (which) {
    case 0:
        total = gMissionData->mScores[army].mCur[1];
        lua_pushnumber(L, total);
        break;
    case 1:
        total = gMissionData->mScores[army].mCur[0];
        lua_pushnumber(L, total);
        break;
    default:
        scriptError(L, "wrong value supplied to argument 2 of GetHealthTotals");
        break;
    }
    return 1;
}

// GetFriendlyHealthTotals(which)
int GetFriendlyHealthTotals(lua_State* L) {
    scriptTrace(L, 1);
    u32 total;
    switch (toUnsigned(L, 1)) {
    case 0:
        total = gMissionData->sumA1();
        lua_pushnumber(L, total);
        break;
    case 1:
        total = gMissionData->sumA0();
        lua_pushnumber(L, total);
        break;
    default:
        scriptError(L, "wrong value supplied to argument 1 of GetFriendlyHealthTotals");
        break;
    }
    return 1;
}

// GetEnemyHealthTotals(which)
int GetEnemyHealthTotals(lua_State* L) {
    scriptTrace(L, 1);
    u32 total;
    switch (toUnsigned(L, 1)) {
    case 0:
        total = gMissionData->sumB1();
        lua_pushnumber(L, total);
        break;
    case 1:
        total = gMissionData->sumB0();
        lua_pushnumber(L, total);
        break;
    default:
        scriptError(L, "wrong value supplied to argument 1 of GetEnemyHealthTotals");
        break;
    }
    return 1;
}

// GetScoreTotals(player, which)
int GetScoreTotals(lua_State* L) {
    scriptTrace(L, 2);
    u32 total;
    u32 player = toUnsigned(L, 1);
    u32 which = toUnsigned(L, 2);
    int army = armyFromMask(player);
    switch (which) {
    case 0:
        total = gMissionData->mScores[army].mCur[3];
        lua_pushnumber(L, total);
        break;
    case 1:
        total = gMissionData->mScores[army].mCur[2];
        lua_pushnumber(L, total);
        break;
    default:
        scriptError(L, "wrong value supplied to argument 2 of GetScoreTotals");
        break;
    }
    return 1;
}

// GetFriendlyScoreTotals([which]): the saved score without an argument
int GetFriendlyScoreTotals(lua_State* L) {
    scriptTrace(L, 0, 1);
    u32 total;
    if (lua_gettop(L) == 0) {
        lua_pushnumber(L, gSaveData.mMissionResults.mOpponentScore);
    } else {
        switch (toUnsigned(L, 1)) {
        case 0:
            total = gMissionData->sumA3();
            lua_pushnumber(L, total);
            break;
        case 1:
            total = gMissionData->sumA2();
            lua_pushnumber(L, total);
            break;
        default:
            scriptError(L, "wrong value supplied to argument 1 of GetFriendlyScoreTotals");
            break;
        }
    }
    return 1;
}

// GetEnemyScoreTotals([which]): the saved score without an argument
int GetEnemyScoreTotals(lua_State* L) {
    scriptTrace(L, 0, 1);
    u32 total;
    if (lua_gettop(L) == 0) {
        lua_pushnumber(L, gSaveData.mMissionResults.mOwnScore);
    } else {
        switch (toUnsigned(L, 1)) {
        case 0:
            total = gMissionData->sumB3();
            lua_pushnumber(L, total);
            break;
        case 1:
            total = gMissionData->sumB2();
            lua_pushnumber(L, total);
            break;
        default:
            scriptError(L, "wrong value supplied to argument 1 of GetEnemyScoreTotals");
            break;
        }
    }
    return 1;
}

// SetInvulnerable(player, on)
int SetInvulnerable(lua_State* L) {
    scriptTrace(L, 2);
    u32 player = toUnsigned(L, 1);
    bool on = toFlag(L, 2);
    int army = armyFromMask(player);
    checkArmyAuthority(L, army);
    if (army != -1) {
        gArmyInvulnerable[army] = on;
    } else {
        scriptError(L, "Bad army flag passed to SetInvulnerable");
    }
    return 0;
}

// ExitVehicle(unit[, vehicle]) or ExitVehicle(nil, vehicle): a unit leaves (the vehicle), or a vehicle is
// emptied
int ExitVehicle(lua_State* L) {
    cObjectId unitId = toObjectId(L, 1);
    cObjectId vehicleId = toObjectId(L, 2);
    cReflect* object = findObject(unitId);
    cReflect* vehicleObject = findObject(vehicleId);
    cUnit* unit = 0;
    cUnitCarrier* vehicle = 0;
    bool exited = false;
    if (object && object->isKindOf(&cUnit::sClass)) {
        unit = static_cast<cUnit*>(object);
        if (unit->mRemote) {
            lua_pushboolean(L, false);
            return 1;
        }
    }
    if (vehicleObject && vehicleObject->isKindOf(&cUnitCarrier::sClass)) {
        vehicle = static_cast<cUnitCarrier*>(vehicleObject);
    }
    if (unit || vehicle) {
        if (unit && vehicle) {
            exited = exitVehicle(unit, vehicle);
        } else if (unit) {
            exited = exitContainer(unit);
        } else {
            exited = hasPassengers(vehicle);
        }
    } else {
        scriptError(L, "You have to supply at least one unit id into ExitVehicle!");
    }
    lua_pushboolean(L, exited);
    return 1;
}

// EnableWeapon(unit, enable): 1 enables
int EnableWeapon(lua_State* L) {
    scriptTrace(L, 2);
    cObjectId id = toObjectId(L, 1);
    u32 enable = toUnsigned(L, 2);
    cReflect* object = findObject(id);
    if (object) {
        if (object->isKindOf(&cUnit::sClass)) {
            cUnit* unit = static_cast<cUnit*>(object);
            if (unit && unitGetWeapons(unit)) {
                if (enable == 1) {
                    weaponTableAllowAllFiring(unitGetWeapons(unit));
                } else {
                    weaponTableBlockAllFiring(unitGetWeapons(unit));
                }
            }
        } else {
            scriptError(L, "needs to be a type of unit");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// The controller item states ReadControllerState reads: a disabled item reads false in states 1 to 3.
inline bool itemState0(const sPlayerView* view, u8 item) {
    return view->mItemState0[item];
}

inline bool itemState1(const sPlayerView* view, int item) {
    return view->mItemDisabled[item] ? false : view->mItemStates[item].mState1;
}

inline bool itemState2(const sPlayerView* view, int item) {
    return view->mItemDisabled[item] ? false : view->mItemStates[item].mState2;
}

inline bool itemState3(const sPlayerView* view, int item) {
    return view->mItemDisabled[item] ? false : view->mItemStates[item].mState3;
}

// ReadControllerState(item, state[, player])
int ReadControllerState(lua_State* L) {
    scriptTrace(L, 2, 3);
    u32 item = toUnsigned(L, 1);
    u32 state = toUnsigned(L, 2);
    int player = 0;
    if (lua_gettop(L) > 2) {
        player = toInt(L, 3);
    }
    sPlayerView* view = static_cast<sPlayerView*>(gGame.getPlayerView(player));
    if (view) {
        switch (state) {
        case 0:
            lua_pushboolean(L, itemState0(view, item));
            break;
        case 1:
            lua_pushboolean(L, itemState1(view, item));
            break;
        case 2:
            lua_pushboolean(L, itemState2(view, item));
            break;
        case 3:
            lua_pushboolean(L, itemState3(view, item));
            break;
        default:
            scriptError(L, "wrong controller state in ReadControllerState");
            break;
        }
    } else {
        lua_pushboolean(L, false);
    }
    return 1;
}

// TurnUnitLightsOn(vehicle, on)
int TurnUnitLightsOn(lua_State* L) {
    scriptTrace(L, 2);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object) {
        u32 on = toUnsigned(L, 2);
        if (object->isKindOf(&cSurfaceVehicle::sClass)) {
            cSurfaceVehicle* vehicle = static_cast<cSurfaceVehicle*>(object);
            if (on) {
                vehicle->setLightFlags(7);
            } else {
                vehicle->clearLightFlags(7);
            }
            return 0;
        }
        scriptError(L, "invalid object type. Can only TurnUnitLightsOn for PLVH or AIVH objects.");
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// SetUnitAI(unit or group, style, value): style 0 to 2
int SetUnitAI(lua_State* L) {
    scriptTrace(L, 3);
    u32 style = toUnsigned(L, 2);
    u32 value = toUnsigned(L, 3);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObjectIf(id);
    sUnitGroup* group = getGroup(L, 1);
    cUnit* unit = 0;
    if (object && object->isKindOf(&cUnit::sClass)) {
        unit = static_cast<cUnit*>(object);
        if (unit->mRemote) {
            return 0;
        }
    }
    switch (style) {
    case 0:
        setUnitAI0(value, group, unit);
        break;
    case 1:
        setUnitAI1(value, group, unit);
        break;
    case 2:
        setUnitAI2(value, group, unit);
        break;
    default:
        scriptError(L, "invalid ai style to alter");
        break;
    }
    return 0;
}

// NumItemsInArea(x, z, radius, shapeFlags[, filter]): the units in the sphere on the ground (countInArea);
// NumItemsInArea(map zone, kinds[, flag]): the zone's count
int NumItemsInArea(lua_State* L) {
    scriptTrace(L, 2, 5);
    if (lua_gettop(L) == 4 || lua_gettop(L) == 5) {
        sVector4 sphere;
        sphere.x = toFloat(L, 1);
        sphere.z = toFloat(L, 2);
        sphere.y = getTerrainHeight(0, sphere.x, sphere.z);
        sphere.w = toFloat(L, 3);
        u32 flags = toUnsigned(L, 4);
        sAreaCount count;
        count.mFlags = flags;
        count.mCount = 0;
        count.mFiltered = (lua_gettop(L) == 5 ? toUnsigned(L, 5) : 0) != 0;
        worldQuerySphere(gWorld, &sphere, flags, countInArea, &count, 3);
        lua_pushnumber(L, count.mCount);
    } else if (lua_gettop(L) == 2 || lua_gettop(L) == 3) {
        cObjectId id = toObjectId(L, 1);
        cReflect* object = findObject(id);
        if (object) {
            if (object->isKindOf(&cMapZone::sClass)) {
                u32 kinds = toUnsigned(L, 2);
                u32 flag = lua_gettop(L) == 3 ? toUnsigned(L, 3) : 0;
                lua_pushnumber(L, zoneCountObjects(static_cast<cMapZone*>(object), kinds, flag != 0));
            } else {
                scriptError(L, "Expected map zone id as argument 2");
            }
        } else {
            invalidObjectError(L, id);
        }
    } else {
        scriptError(L, "Wrong number of args supplied to NumItemsInArea");
    }
    return 1;
}

// IsSubmarineSubmerged(submarine)
int IsSubmarineSubmerged(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    bool submerged = false;
    if (object && object->isKindOf(&cWaterVehicle::sClass)) {
        submerged = static_cast<cWaterVehicle*>(object)->mSubmerged > 0.9f;
    } else {
        scriptError(L, "Bad ID for Submarine in IsSumbarineSubmerged");
    }
    lua_pushboolean(L, submerged);
    return 1;
}

// GetSubmarineAirpercentage(submarine)
int GetSubmarineAirpercentage(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    u32 percent = 100;
    if (object && object->isKindOf(&cWaterVehicle::sClass)) {
        percent = 100.0f * static_cast<cWaterVehicle*>(object)->getAir();
    } else {
        scriptError(L, "Bad ID for Submarine in GetSubmarineAirpercentage");
    }
    lua_pushnumber(L, percent);
    return 1;
}

// SubmarineDive(submarine): false when already submerged
int SubmarineDive(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    bool dived = false;
    if (object && object->isKindOf(&cWaterVehicle::sClass)) {
        cWaterVehicle* submarine = static_cast<cWaterVehicle*>(object);
        if (!(submarine->mSubmerged > 0.9f)) {
            cSubmarineDiveMessage message(1);
            postMessage(submarine, &message);
            dived = true;
        }
    } else {
        scriptError(L, "Bad ID for Submarine in SubmarineDive");
    }
    lua_pushboolean(L, dived);
    return 1;
}

// SubmarineSurface(submarine): false when not submerged
int SubmarineSurface(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    bool surfaced = false;
    if (object && object->isKindOf(&cWaterVehicle::sClass)) {
        cWaterVehicle* submarine = static_cast<cWaterVehicle*>(object);
        if (submarine->mSubmerged > 0.9f) {
            cSubmarineDiveMessage message(0);
            postMessage(submarine, &message);
            surfaced = true;
        }
    } else {
        scriptError(L, "Bad ID for Submarine in SubmarineSurface");
    }
    lua_pushboolean(L, surfaced);
    return 1;
}

// the two ids equal, compared signed
static inline bool sameObject(const cObjectId& id, const cObjectIdRef& other) {
    return (s32)id.mValue == (s32)other.mValue;
}

// IsUnderPlayerCommand(unit[, player]): player 0 to 3
int IsUnderPlayerCommand(lua_State* L) {
    bool commanded;
    int player;
    scriptTrace(L, 1, 2);
    commanded = false;
    player = 0;
    if (lua_gettop(L) == 1) {
        commandCheck(L);
    } else {
        player = toInt(L, 2);
        checkPlayerAuthority(L, player);
        if (player >= 4) {
            scriptError(L, "invalid player number passed to IsUnderPlayerCommand");
        }
    }
    cObjectId id = toObjectId(L, 1);
    cReflect* object;
    cObjectHeader* header = cReflectionManager::get().findObject(id);
    if (header) {
        object = static_cast<cReflect*>(header);
    } else {
        object = 0;
    }
    if (object && object->isKindOf(&cUnit::sClass)) {
        cUnit* unit = static_cast<cUnit*>(object);
        if (unitQueryBottomAction(unit) ||
            sameObject(id, playerGetCommandedUnitId(gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : player]))) {
            commanded = true;
        } else {
            commanded = false;
        }
    } else {
        invalidObjectError(L, id);
    }
    lua_pushboolean(L, commanded);
    return 1;
}

// TestFlags(unit, flags, kind): kind constant.TYPE (0) or constant.GTYPE (1)
int TestFlags(lua_State* L) {
    scriptTrace(L, 3);
    u32 kind = toUnsigned(L, 3);
    if (kind == 0) {
        return testTypeFlags(L);
    }
    if (kind == 1) {
        return testGroupTypeFlags(L);
    }
    scriptError(L, "You HAVE to supply either constant.TYPE or constant.GTYPE as the third argument to TestFlags");
    return 1;
}

// NumUnitsInCommandBar(type[, player]): types 0x5E to 0x71; the 0 pushed last is what the script gets
int NumUnitsInCommandBar(lua_State* L) {
    scriptTrace(L, 1, 2);
    commandCheck(L);
    int count = 0;
    int type = toInt(L, 1);
    int player = 1;
    if (lua_gettop(L) >= 2) {
        player = toInt(L, 2);
    }
    if (player < 4) {
        if (type <= 0x71 || type >= 0x5E) {     // always true: the range test is inverted
            scriptError(L, "Unknown Command Bar Type %d", type);
        }
        sScriptPlayerController* view = gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : player];
        lua_pushnumber(L, commandBarCountUnits(view->mCommandBar, type));
    }
    lua_pushnumber(L, count);
    return 1;
}

// SetObjectiveData(object, field, value...): an objective's text (0), flags (1, 2) and colour (3); a marker's
// flag (0), target (1) and position (2, x and z)
int SetObjectiveData(lua_State* L) {
    scriptTrace(L, 3, 4);
    cObjectId id = toObjectId(L, 1);
    int field = toUnsigned(L, 2);
    cReflect* object = static_cast<cReflect*>(cReflectionManager::get().findObject(id));
    bool done = false;
    if (object) {
        if (object->isKindOf(&cObjective::sClass)) {
            cObjective* objective = static_cast<cObjective*>(object);
            done = true;
            switch (field) {
            case 0: {
                scriptTrace(L, 3);
                u32 text = toUnsigned(L, 3);
                u32 textCount = gMissionData->getTextCount();
                objective->mText = textCount + text;
                break;
            }
            case 1:
                scriptTrace(L, 3);
                objectiveSetVisible(objective, toNonzero(L, 3));
                break;
            case 2:
                scriptTrace(L, 3);
                objectiveSetComplete(objective, toNonzero(L, 3));
                break;
            case 3: {
                scriptTrace(L, 3);
                u32 rgba = toUnsigned(L, 3);
                objective->mColour = *(sU8Color*)&rgba;
                break;
            }
            default:
                done = false;
                break;
            }
        } else if (object->isKindOf(&cObjectiveMarker::sClass)) {
            cObjectiveMarker* marker = static_cast<cObjectiveMarker*>(object);
            done = true;
            switch (field) {
            case 1: {
                scriptTrace(L, 3);
                cObjectId targetId = toObjectId(L, 3);
                cReflect* target = findObject(targetId);
                if (target) {
                    if (target->isKindOf(&cWorldObject::sClass)) {
                        marker->mAttachedTo = static_cast<cNetObject*>(target);   // NET's view of a world object
                    } else {
                        done = false;
                    }
                } else {
                    invalidObjectError(L, targetId);
                }
                break;
            }
            case 0:
                scriptTrace(L, 3);
                objectiveMarkerSetVisible(marker, toNonzero(L, 3), 0, 1);
                break;
            case 2: {
                scriptTrace(L, 4);
                sVector4 position = gOrigin;
                position.x = toFloat(L, 3);
                position.z = toFloat(L, 4);
                objectiveMarkerSetPosition(marker, &position);
                break;
            }
            default:
                done = false;
                break;
            }
        } else {
            scriptError(L, "SetObjectiveData only works on Objectives and ObjectiveMarkers");
        }
    } else {
        invalidObjectError(L, id);
    }
    lua_pushboolean(L, done);
    return 1;
}

// SetObjectivePlayers(objective, player...): toggles each player (at most two)
int SetObjectivePlayers(lua_State* L) {
    commandCheck(L);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = static_cast<cReflect*>(cReflectionManager::get().findObject(id));
    int args = lua_gettop(L);
    if (args >= 4) {
        scriptError(L, "SetObjectivePlayers is being called with too many players being specified");
    }
    if (object && object->isKindOf(&cObjective::sClass)) {
        cObjective* objective = static_cast<cObjective*>(object);
        u32 player;
        int i;
        for (i = 2; i <= args; i++) {
            player = toInt(L, i);
            if (objectiveHasPlayer(objective, player)) {
                objectiveRemovePlayer(objective, player);
            } else {
                objectiveAddPlayer(objective, player);
            }
        }
    }
    return 1;
}

// The metamethods of the globals and of the constant, read-only and net variable tables: the values live in the
// table's "realtable"; sInitialising is 0 while the scripts register, 1 while they load and 2 once they run.

// GlobalIndexHandler(table, key)
int GlobalIndexHandler(lua_State* L) {
    getRealValue(L, LUA_GLOBALSINDEX, 2);
    lua_remove(L, -2);
    if (lua_type(L, -1) == LUA_TNIL && sInitialising == 2) {
        scriptError(L, "attempt to access undefined global '%s'", lua_tostring(L, 2));
    }
    return 1;
}

// GlobalNewIndexHandler(table, key, value): functions, internal data and tables cannot be overwritten;
// once the scripts run, new globals cannot be created either
int GlobalNewIndexHandler(lua_State* L) {
    getRealValue(L, LUA_GLOBALSINDEX, 2);
    const char* name = lua_tostring(L, 2);
    switch (sInitialising) {
    case 0:
        break;
    case 1:
        if (lua_type(L, 5) == LUA_TFUNCTION) {
            scriptError(L, "function '%s' cannot be overwritten", name);
        } else if (lua_type(L, 5) == LUA_TLIGHTUSERDATA) {
            scriptError(L, "'%s' is internal data that cannot be overwritten", name);
        } else if (lua_type(L, 5) == LUA_TTABLE) {
            scriptError(L, "table '%s' cannot be overwritten", name);
        }
        break;
    case 2:                         // the scripts run
    default:
        if (lua_type(L, 5) == LUA_TFUNCTION) {
            scriptError(L, "function '%s' cannot be overwritten", name);
        } else if (lua_type(L, 5) == LUA_TLIGHTUSERDATA) {
            scriptError(L, "'%s' is internal data that cannot be overwritten", name);
        } else if (lua_type(L, 5) == LUA_TTABLE) {
            scriptError(L, "table '%s' cannot be overwritten", name);
        } else if (lua_type(L, 5) == LUA_TNIL && lua_type(L, 3) != LUA_TLIGHTUSERDATA) {
            if (lua_type(L, 3) == LUA_TFUNCTION) {
                scriptError(L, "cannot create new global function '%s'", name);
            } else {
                scriptError(L, "cannot create new global variable '%s'", name);
            }
            return 0;
        }
        break;
    }
    lua_pop(L, 1);
    if (lua_type(L, 3) == LUA_TTABLE) {
        // a table assigned to a global becomes a constant table holding it
        lua_newtable(L);
        lua_pushlightuserdata(L, (void*)sRealTable);
        lua_pushvalue(L, 3);
        lua_settable(L, 5);
        lua_pushlightuserdata(L, (void*)sConstMt);
        lua_rawget(L, LUA_GLOBALSINDEX);
        lua_setmetatable(L, 5);
        lua_pushvalue(L, 2);
        lua_pushvalue(L, 5);
        lua_settable(L, 4);
        lua_pop(L, 2);
    } else {
        lua_pushvalue(L, 2);
        lua_pushvalue(L, 3);
        lua_settable(L, 4);
        lua_pop(L, 1);
    }
    return 0;
}

// ConstantTableIndexHandler(table, key)
int ConstantTableIndexHandler(lua_State* L) {
    getRealValue(L, 1, 2);
    lua_remove(L, 3);
    if (sInitialising && lua_type(L, 3) == LUA_TNIL) {
        scriptError(L, "constant variable '%s' is undefined", lua_tostring(L, 2));
    }
    return 1;
}

// ConstantTableNewIndexHandler(table, key, value)
int ConstantTableNewIndexHandler(lua_State* L) {
    getRealValue(L, 1, 2);
    if (sInitialising && lua_type(L, 5) != LUA_TNIL) {
        scriptError(L, "attempting to overwrite constant '%s' - could be caused by two entites having this name",
                    lua_tostring(L, 2));
    }
    lua_pop(L, 1);
    if (sInitialising && lua_type(L, 3) == LUA_TTABLE) {
        scriptError(L, "cannot create sub-tables in constant tables");
    } else {
        lua_pushvalue(L, 2);
        lua_pushvalue(L, 3);
        lua_settable(L, 4);
        lua_pop(L, 1);
    }
    return 0;
}

// ReadOnlyTableIndexHandler(table, key)
int ReadOnlyTableIndexHandler(lua_State* L) {
    getRealValue(L, 1, 2);
    lua_remove(L, 3);
    if (sInitialising && lua_type(L, -1) == LUA_TNIL) {
        scriptError(L, "read-only variable '%s' is undefined", lua_tostring(L, 2));
    }
    return 1;
}

// ReadOnlyTableNewIndexHandler(table, key, value): always an error
int ReadOnlyTableNewIndexHandler(lua_State* L) {
    getRealValue(L, 1, 2);
    if (lua_type(L, -1) == LUA_TNIL) {
        scriptError(L, "attempting to create '%s' in a read-only table", lua_tostring(L, 2));
    } else {
        scriptError(L, "attempting to write to read-only value '%s'", lua_tostring(L, 2));
    }
    lua_pop(L, 2);
    return 0;
}

// NetVariableTableIndexHandler(table, key)
int NetVariableTableIndexHandler(lua_State* L) {
    getRealValue(L, 1, 2);
    lua_remove(L, 3);
    if (sInitialising == 2 && lua_type(L, -1) == LUA_TNIL) {
        scriptError(L, "network variable '%s' undefined", lua_tostring(L, 2));
    }
    return 1;
}

// NetVariableTableNewIndexHandler(table, key, value): a number or a boolean; in a network game only the
// machine of the table's player (netvars_player, -1 for the host) may set it, and a change is sent
// The player is compared with the local one unsigned
int NetVariableTableNewIndexHandler(lua_State* L) {
    if (!lua_isnumber(L, 3) && lua_type(L, 3) != LUA_TBOOLEAN) {
        scriptError(L, "trying to set a network variable '%s' to a value of type '%s'", lua_tostring(L, 2),
                    lua_typename(L, 3));
    }
    getRealValue(L, 1, 2);
    if (lua_type(L, -1) == LUA_TNIL && sInitialising == 2) {
        scriptError(L, "cannot create a network variable '%s'", lua_tostring(L, 2));
    }
    bool changed = !lua_equal(L, 3, -1);
    lua_pop(L, 1);
    lua_pushlightuserdata(L, (void*)sNetVarsPlayer);
    lua_rawget(L, 1);
    int player = lua_tonumber(L, -1);
    lua_pop(L, 1);
    lua_replace(L, 1);
    if (gGame.mIsNetworkGame && sInitialising == 2) {
        if ((player == -1 && !gGame.isLocalPlayerFirst()) ||
            (u32)player != (u32)(gGame.mpSession->getLocalPlayer() + 1)) {
            scriptError(L, "not allowed to set network variable '%s' belonging to another machine", lua_tostring(L, 2));
        }
        if (changed) {
            sendNetVariable(L, player, 2, 3);
        }
    }
    lua_settable(L, -3);
    return 0;
}

#endif
