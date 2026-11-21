// The script bindings' first block of game functions, included by scriptBindings.cpp only. The rest
// follows in scriptBindingsImpl2.h / scriptBindingsImpl3.h.
#ifndef GAME_SCRIPTBINDINGSIMPL_H
#define GAME_SCRIPTBINDINGSIMPL_H

// The event constructors.
inline cUnloadPassengersOrderMessage::cUnloadPassengersOrderMessage(cOrderUnit* target) : mbAll(0), mbForce(0) {
    mpTarget = target;
}

inline cEnterCapturePointOrderMessage::cEnterCapturePointOrderMessage(cOrderUnit* target) : mTime(5.0f) {
    mpTarget = target;
}

inline cStopAndGuardOrderMessage::cStopAndGuardOrderMessage() : mPos(gOrigin), mScale(0.0f) {}

inline cBeachOrderMessage::cBeachOrderMessage() : mPos(gOrigin), mScale(0.0f), mbUnloadPassengers(0) {}

inline cLandOrderMessage::cLandOrderMessage() : mPos(gOrigin), mbUnloadPassengers(0), mRadius(20.0f), mHeading(-1) {}

inline cFollowWaypointOrderMessage::cFollowWaypointOrderMessage() : mpWaypoint(0), mPos(gOrigin), mScale(1.0f), mbLinkable(0) {}

inline cGoToAreaOrderMessage::cGoToAreaOrderMessage() : mPos(gOrigin), mScriptOption(0), mRadius(1.0f), mbLinkable(0), mAreaFlag(0) {}

inline cEnterVehicleOrderMessage::cEnterVehicleOrderMessage(cOrderUnit* target) : mbSummoned(0), mTime(1.0f) {
    mpTarget = target;
}

inline cFollowObjectOrderMessage::cFollowObjectOrderMessage(cOrderUnit* target) : mTime(-1.0f) {
    mpTarget = target;
}

// The message queue of a world object or of a unit group, for
// the templates below.
inline cMsgQueue* messagesOf(cWorldObject* object) {
    return &static_cast<cMsgQueue&>(*object);
}

inline cMsgQueue* messagesOf(sUnitGroupData* group) {
    return &group->mMessages;
}

// The target of an order: the event classes type it as cOrderUnit.
inline cOrderUnit* orderTarget(cReflect* object) {
    return static_cast<cOrderUnit*>(object);
}

// Posts an order to a unit's or a group's message queue under its class's type id (guard and id:
// event_ids.h).
template <class T>
inline void postOrder(T* receiver, cOrderMessage* order, s8& guard, s32& id) {
    msgQueueDispatch(messagesOf(receiver), order, getEventTypeId(guard, id));
}

// Posts a message (a class with NET_MSG_DISPATCH's typeId) to a unit's or a group's message queue.
template <class T, class M>
inline void postMessage(T* receiver, M* message) {
    msgQueueDispatch(messagesOf(receiver), message, M::typeId());
}

// The scripts' 28 bits of the mission status (the top 4 are kept).
inline void setMissionStatus(u32 status) {
    gSaveData.mStatus &= 0xF0000000;
    gSaveData.mStatus |= status & 0x0FFFFFFF;
}

static bool addInArea(sVector4* sphere, void* user);
static bool exitContainer(cUnit* unit);
static bool exitVehicle(cUnit* unit, cUnitCarrier* vehicle);
static void getRealValue(lua_State* L, int tableIdx, int keyIdx);
static bool hasPassengers(cUnit* unit);
static bool isOptionSet(lua_State* L, u32 idx);
static bool isOptionSet2(lua_State* L, u32 idx);
static int lowestBit(u32 flags);
static bool playEffectAt(lua_State* L, cScriptedEffectBase* effect, int flags);
static bool playEffectOnGround(lua_State* L, cScriptedEffectBase* effect, int flags);
static bool playEffectOnObject(lua_State* L, cScriptedEffectBase* effect, int flags);
static void sendNetVariable(lua_State* L, int player, int nameIdx, int valueIdx);
static void setUnitAI0(u32 value, sUnitGroup* group, cUnit* unit);
static void setUnitAI1(u32 value, sUnitGroup* group, cUnit* unit);
static void setUnitAI2(u32 value, sUnitGroup* group, cUnit* unit);
static bool startEffect(cScriptedEffectBase* effect, int flags, const sVector4* position, cWorldObject* object);
static int testGroupTypeFlags(lua_State* L);
static int testTypeFlags(lua_State* L);

// AddToGroup(group, unit) or AddToGroup(group, x, z, radius, shapeFlags, type, minHealth, maxHealth): the
// units of the type and health range in the circle (addInArea)
int AddToGroup(lua_State* L) {
    scriptTrace(L, 2, 8);
    sUnitGroup* group = getGroup(L, 1);
    if (group) {
        if (lua_gettop(L) == 2) {
            cObjectId id = toObjectId(L, 2);
            cReflect* object = findObject(id);
            if (object) {
                if (object->isKindOf(&cUnit::sClass)) {
                    group->addUnit(static_cast<cUnit*>(object));
                } else {
                    scriptError(L, "You cant add something other than a unit to a group");
                }
            } else {
                invalidObjectError(L, id);
            }
        } else if (lua_gettop(L) == 8) {
            sAreaCylinder cylinder;
            cylinder.mCentre.x = toFloat(L, 2);
            cylinder.mCentre.y = 0.0f;
            cylinder.mCentre.z = toFloat(L, 3);
            f32 radius = toFloat(L, 4);
            cylinder.mRadiusSquared = radius * radius;
            cylinder.mRadius = radius;
            cylinder.mBottom = 0.0f;
            cylinder.mHeight = 3.402823466e+38f;
            toUnsigned(L, 6);   // argument 6 is read twice; this value is not used
            sGroupArea area;
            area.mFlags = toUnsigned(L, 5);
            area.mType = toUnsigned(L, 6);
            area.mMinHealth = toFloat(L, 7);
            area.mMaxHealth = toFloat(L, 8);
            area.mpGroup = group;
            worldQueryCylinder(gWorld, &cylinder, area.mFlags, addInArea, &area, 3);
        } else {
            scriptError(L, "Wrong number of arguments passed into AddToGroup");
        }
    } else {
        scriptError(L, "Non-group passed into AddToGroup");
    }
    return 0;
}

// the index of the highest bit set (an error for 0); 0 for -1
static int highestBit(lua_State* L, u32 flags) {
    int count = 0;
    if (flags == 0xFFFFFFFF) {
        return 0;
    }
    while (flags) {
        flags >>= 1;
        count++;
    }
    if (count == 0) {
        scriptError(L, "unknown value trying to be converted to GTYPE");
    }
    return count - 1;
}

// ExtractFromGroup(group, other, unit) moves the unit to the other group (or out of the group);
// ExtractFromGroup(group, other, armies, type, minHealth, maxHealth) filters the group
int ExtractFromGroup(lua_State* L) {
    scriptTrace(L, 3, 6);
    sUnitGroup* group = getGroup(L, 1);
    sUnitGroup* other = getGroup(L, 2);
    u32 armies = toUnsigned(L, 3);
    u32 type = highestBit(L, toUnsigned(L, 4));
    f32 minHealth = toFloat(L, 5);
    f32 maxHealth = toFloat(L, 6);
    if (group) {
        if (lua_gettop(L) == 3) {
            cObjectId id = toObjectId(L, 3);
            cReflect* object = findObject(id);
            if (object) {
                if (object->isKindOf(&cUnit::sClass)) {
                    group->removeUnit(static_cast<cUnit*>(object));
                    if (other) {
                        other->addUnit(static_cast<cUnit*>(object));
                    }
                } else {
                    scriptError(L, "You cant extract something other than a unit from a group");
                }
            } else {
                invalidObjectError(L, id);
            }
        } else if (lua_gettop(L) == 6) {
            cUnitGroupFilter filter(other, armies, type, minHealth, maxHealth);
            group->applyFilter(&filter, 0);
        } else {
            scriptError(L, "Wrong number of arguments for ExtractFromGroup");
        }
    } else {
        scriptError(L, "Non-group passed into ExtractFromGroup");
    }
    return 0;
}

// RemoveFromGroup(group, unit) or RemoveFromGroup(group, armies, type, minHealth, maxHealth)
int RemoveFromGroup(lua_State* L) {
    scriptTrace(L, 5);
    sUnitGroup* group = getGroup(L, 1);
    u32 armies = toUnsigned(L, 3);
    u32 type = highestBit(L, toUnsigned(L, 4));
    f32 minHealth = toFloat(L, 5);
    f32 maxHealth = toFloat(L, 6);
    if (group) {
        if (lua_gettop(L) == 2) {
            cObjectId id = toObjectId(L, 2);
            cReflect* object = findObject(id);
            if (object) {
                if (object->isKindOf(&cUnit::sClass)) {
                    group->removeUnit(static_cast<cUnit*>(object));
                } else {
                    scriptError(L, "You cant remove something other than a unit from a group");
                }
            } else {
                invalidObjectError(L, id);
            }
        } else if (lua_gettop(L) == 5) {
            cUnitGroupFilter filter(0, armies, type, minHealth, maxHealth);
            group->applyFilter(&filter, 0);
        }
    } else {
        scriptError(L, "Non-group passed into ExtractFromGroup");
    }
    return 0;
}

// IsActive(unit): 0 (a number) for a unit another machine has authority over
int IsActive(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object) {
        if (object->isKindOf(&cUnit::sClass)) {
            cUnit* unit = static_cast<cUnit*>(object);
            if (unit->mRemote) {
                lua_pushnumber(L, 0.0);
                return 1;
            }
            lua_pushboolean(L, unitIsActive(unit));
        } else {
            scriptError(L, "IsActive only supports units");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// IsDead(object): an object with health
int IsDead(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cWorldObject* object = static_cast<cWorldObject*>(findObject(id));
    if (object) {
        if (object->getMaterial()) {
            lua_pushboolean(L, object->mFlags & 0x100000);
        } else {
            scriptError(L, "object doesn't have health");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// IsInArea(object, x, z, radius) (a circle on the ground) or IsInArea(object, map zone)
int IsInArea(lua_State* L) {
    scriptTrace(L, 2, 4);
    cObjectId id = toObjectId(L, 1);
    sVector4 centre;
    f32 radius = 0.0f;
    if (lua_gettop(L) == 4) {
        centre.x = toFloat(L, 2);
        centre.z = toFloat(L, 3);
        radius = toFloat(L, 4);
    }
    cReflect* object = findObject(id);
    if (object) {
        if (object->isKindOf(&cWorldObject::sClass)) {
            cWorldObject* worldObject = static_cast<cWorldObject*>(object);
            if (lua_gettop(L) == 4) {
                sVector4 offset = psSub3(worldObject->mPosition, centre);
                lua_pushboolean(L, offset.x * offset.x + offset.z * offset.z < radius * radius);
            } else if (lua_gettop(L) == 2) {
                cObjectId zoneId = toObjectId(L, 2);
                cReflect* zone = findObject(zoneId);
                if (zone) {
                    if (zone->isKindOf(&cMapZone::sClass)) {
                        lua_pushboolean(L, zoneContainsPoint(static_cast<cMapZone*>(zone), &worldObject->mPosition, 0.0f));
                    } else {
                        scriptError(L, "only supports map zones");
                    }
                } else {
                    invalidObjectError(L, id);   // the first argument's id
                }
            } else {
                scriptError(L, "Wrong number of arguments supplied to IsInArea");
            }
        } else {
            scriptError(L, "only supports units");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// GetPlayerUnit([player]): the id of the unit the player commands
int GetPlayerUnit(lua_State* L) {
    s32 unitId = gNoObject[0];   // read before the trace
    scriptTrace(L, 0, 1);
    int player = 0;
    if (lua_gettop(L) >= 1) {
        player = toInt(L, 1);
    }
    if (player < 4) {
        if (gGame.mIsNetworkGame) {
            if (gGame.isLocalPlayerFirst()) {
                cNetGame* net = gGame.mpSession;
                cNetObject* unit = net->mpMessages->getObject(net->mpPlayerUnits->mSlots[player].mObjectId);
                if (unit) {
                    lua_pushnumber(L, unit->mId);
                } else {
                    lua_pushnumber(L, 0.0);
                }
                return 1;
            }
            checkPlayerAuthority(L, player);
            player = 0;
        }
        sScriptPlayerController* view = gPlayerControllers->mpPlayers[gGame.mIsNetworkGame ? 0 : player];
        if (view) {
            if (view->mpUnit) {
                unitId = view->mpUnit->mId;
            }
        } else {
            scriptError(L, "player %d unavailable in this level", player);
        }
    } else {
        scriptError(L, "invalid player number");
    }
    lua_pushnumber(L, unitId);
    return 1;
}

// GetNumMatchingInGroup(group) or GetNumMatchingInGroup(group, armies, type, minHealth, maxHealth)
int GetNumMatchingInGroup(lua_State* L) {
    commandCheck(L);
    scriptTrace(L, 1, 5);
    if (lua_gettop(L) == 1) {
        sUnitGroup* group = getGroup(L, 1);
        if (group) {
            lua_pushnumber(L, group->getCount());
        } else {
            scriptError(L, "Non-group passed into GetNumMatchingInGroup");
        }
    } else if (lua_gettop(L) == 5) {
        sUnitGroup* group = getGroup(L, 1);
        u32 armies = toUnsigned(L, 2);
        u32 type = highestBit(L, toUnsigned(L, 3));
        f32 minHealth = toFloat(L, 4);
        f32 maxHealth = toFloat(L, 5);
        if (group) {
            cUnitGroupFilter filter(0, armies, type, minHealth, maxHealth);
            lua_pushnumber(L, group->applyFilter(&filter, 1));
        } else {
            scriptError(L, "Non-group passed into GetNumMatchingInGroup");
        }
    } else {
        scriptError(L, "Wrong number of arguments supplied to GetNumMatchingInGroup");
    }
    return 1;
}

// GetNumSeatsFree(carrier): 0 for a carrier another machine has authority over
int GetNumSeatsFree(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object) {
        if (object->isKindOf(&cUnitCarrier::sClass)) {
            cUnitCarrier* carrier = static_cast<cUnitCarrier*>(object);
            if (carrier->mRemote) {
                lua_pushnumber(L, 0.0);
                return 1;
            }
            lua_pushnumber(L, carrier->getSeatCount() - carrier->getPassengerCount());
        } else {
            scriptError(L, "GetNumSeatsFree only supports Unit Carriers");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// SpawnUnit(army, type, x, z, heading, radius[, function]): a dead unit of the army and type (the lowest
// flag set) at the place the unit finds; its id, or the no-object id
int SpawnUnit(lua_State* L) {
    scriptTrace(L, 6, 7);
    cUnit* unit = 0;
    bool spawned = false;
    if (gGame.mVictoryArmy == -1) {
        u32 armyIndex = toUnsigned(L, 1);
        u32 flags = toUnsigned(L, 2);
        int army = armyFromMask(armyIndex);
        int type = lowestBit(flags);
        if (unit->mRemote) {   // unit is still 0 here
            lua_pushnumber(L, gNoObject[0]);
            return 1;
        }
        int args = lua_gettop(L);
        if (args == 7) {
            unit = static_cast<cUnit*>(static_cast<cReflect*>(unitFindDeadOfArmy(army, type, 1, 0)));
        } else {
            unit = static_cast<cUnit*>(static_cast<cReflect*>(unitFindDeadOfArmy(army, type, 0, 0)));
        }
        if (unit) {
            sReviveSpot spot;
            spot.mPosition.x = toFloat(L, 3);
            spot.mPosition.y = 0.0f;
            spot.mPosition.z = toFloat(L, 4);
            f32 heading = GAME_DEG_TO_RAD * toFloat(L, 5);
            spot.mHeading = heading;
            checkNumber(L, 6);
            f32 radius = lua_tonumber(L, 6);
            const char* function = 0;
            if (args == 7) {
                function = lua_tostring(L, 7);
                if (!gScriptManager.mManager.hasFunction(function)) {
                    scriptError(L, "SpawnUnit was given an invalid script function name");
                }
            }
            if (unit->findFreePlace(&spot.mPosition, radius, 0, 0)) {
                spot.mHeading = heading;
                unitSpawnAtSpot(unit, &spot, function);
                spawned = true;
            }
        }
    }
    if (unit && spawned) {
        lua_pushnumber(L, unit->mId);
    } else {
        lua_pushnumber(L, gNoObject[0]);
    }
    return 1;
}

// SpawnUnitInCarrier(army, type, carrier[, function]): a dead unit of the army and type (the lowest flag set)
// into the carrier; its id, or the no-object id
int SpawnUnitInCarrier(lua_State* L) {
    scriptTrace(L, 3, 4);
    cUnit* unit = 0;
    int spawned = 0;
    if (gGame.mVictoryArmy == -1) {
        u32 armyIndex = toUnsigned(L, 1);
        u32 flags = toUnsigned(L, 2);
        int army = armyFromMask(armyIndex);
        int type = lowestBit(flags);
        cObjectId id = toObjectId(L, 3);
        cReflect* object = findObject(id);
        if (object) {
            if (object->isKindOf(&cUnitCarrier::sClass)) {
                cUnitCarrier* carrier = static_cast<cUnitCarrier*>(object);
                if (army >= 0 && army < 7 && type >= 0 && type < 28) {
                    if (carrier->mRemote) {
                        lua_pushnumber(L, gNoObject[0]);
                        return 1;
                    }
                    if (objectIsLive(carrier)) {
                        int args = lua_gettop(L);
                        if (args == 4) {
                            unit = static_cast<cUnit*>(static_cast<cReflect*>(unitFindDeadOfArmy(army, type, 1, 0)));
                        } else {
                            unit = static_cast<cUnit*>(static_cast<cReflect*>(unitFindDeadOfArmy(army, type, 0, 1)));
                        }
                        if (unit) {
                            if (unit->mRemote) {
                                lua_pushnumber(L, gNoObject[0]);
                                return 1;
                            }
                            const char* function = 0;
                            if (args == 4) {
                                function = lua_tostring(L, 4);
                                if (!gScriptManager.mManager.hasFunction(function)) {
                                    scriptError(L, "SpawnUnitInCarrier was given an invalid script function name");
                                }
                            }
                            spawned = unitSpawnInCarrier(unit, carrier, function);
                            if (!spawned) {
                                unit->onKilled(0, 0, 0);
                            }
                        }
                    } else {
                        scriptError(L, "SpawnUnitInCarrier Tried to spawn units into dead carrier");
                    }
                }
            } else {
                scriptError(L, "argument 3 of SpawnUnitInCarrier is not a unit carrier");
            }
        } else {
            invalidObjectError(L, id);
            lua_pushnumber(L, 0);
        }
    }
    if (unit && spawned) {
        lua_pushnumber(L, unit->mId);
    } else {
        lua_pushnumber(L, gNoObject[0]);
    }
    return 1;
}

// ReviveFullUnitCarrier(army, type, carrier[, x, z, heading[, radius]]): revives the carrier with a dead unit
// of the army and type (the lowest flag set) for each seat; heading in degrees
int ReviveFullUnitCarrier(lua_State* L) {
    u32 armyIndex;
    int type;
    bool revived;
    u32 flags;
    cUnitCarrier* carrier;
    int army;
    sReviveSpot* where;
    scriptTrace(L, 3, 7);
    revived = false;
    checkNumber(L, 1);
    armyIndex = lua_tonumber(L, 1);
    checkNumber(L, 2);
    flags = lua_tonumber(L, 2);
    army = armyFromMask(armyIndex);
    type = lowestBit(flags);
    cObjectId id = toObjectId(L, 3);
    carrier = static_cast<cUnitCarrier*>(findObject(id));
    if (carrier) {
        if (carrier->isKindOf(&cUnitCarrier::sClass)) {
            if (carrier->mRemote) {
                lua_pushnumber(L, 0);
                return 1;
            }
            if (!carrier) {
                scriptError(L, "revive FullUnitCarrier couldnt find the unit carrier");
            }
            if (!gGame.mIsNetworkGame || !carrier->mRemote) {
                sReviveSpot spot;
                where = 0;
                if (lua_gettop(L) >= 4) {
                    spot.mPosition.x = toFloat(L, 4);
                    spot.mPosition.y = 0.0f;
                    spot.mPosition.z = toFloat(L, 5);
                    spot.mHeading = GAME_DEG_TO_RAD * toFloat(L, 6);
                    if (lua_gettop(L) == 7 && carrier->findFreePlace(&spot.mPosition, toFloat(L, 7), 0, 0)) {
                        spot.mHeading = GAME_DEG_TO_RAD * toFloat(L, 6);
                    }
                    where = &spot;
                }
                u32 seats = carrier->getSeatCount();
                cUnit* units[10] = {0};
                u32 found = unitFindDeadOfArmyMany(army, type, 1, units, seats);
                if (found >= seats) {
                    revived = carrierRevive(carrier, where, found, units);
                }
            }
        } else {
            scriptError(L, "argument 3 of ReviveFullUnitCarrier is not a unit carrier");
        }
    } else {
        invalidObjectError(L, id);
    }
    lua_pushboolean(L, revived);
    return 1;
}

// GetState(object): a capture point's kind bits (0 while inactive), or 1 for a completed objective
int GetState(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = static_cast<cReflect*>(cReflectionManager::get().findObject(id));
    if (object) {
        if (object->isKindOf(&cCapturePoint::sClass)) {
            cCapturePoint* point = static_cast<cCapturePoint*>(object);
            if (point->mActive) {
                lua_pushnumber(L, (s32)(unitGetKindMask(point) & 0x21C23));
            } else {
                lua_pushnumber(L, 0.0);
            }
        } else if (object->isKindOf(&cObjective::sClass)) {
            if (static_cast<cObjective*>(object)->mFlags & 2) {
                lua_pushnumber(L, 1.0);
            } else {
                lua_pushnumber(L, 0.0);
            }
        } else {
            scriptError(L, "GetState only supports CapturePoints and Objectives");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// FollowWaypoint(unit or group, waypoint, x, z[, option, option2])
int FollowWaypoint(lua_State* L) {
    scriptTrace(L, 4, 6);
    cObjectId id = toObjectId(L, 1);
    cObjectId waypointId = toObjectId(L, 2);
    cReflect* waypoint = findObject(waypointId);
    cReflect* object = findObject(id);
    sUnitGroup* group = getGroup(L, 1);
    cFollowWaypointOrderMessage order;
    if (!waypoint->isKindOf(&cWaypoint::sClass)) {
        invalidObjectError(L, waypointId);
    }
    order.mpWaypoint = (cWaypoint*)waypoint;
    order.mPos.x = toFloat(L, 3);
    order.mPos.z = toFloat(L, 4);
    order.mFlag12 = 1;
    order.mFlag11 = isOptionSet(L, 5);
    order.mbLinkable = isOptionSet2(L, 6);
    if (group) {
        postOrder(group->mpGroup, &order, gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId);
        lua_pushboolean(L, true);
        if (group->getFirst()->mRemote) {
            lua_pushboolean(L, false);
            return 1;
        }
    } else if (object) {
        if (object->isKindOf(&cUnit::sClass)) {
            cUnit* unit = static_cast<cUnit*>(object);
            if (unit->mRemote) {
                lua_pushboolean(L, false);
                return 1;
            }
            postOrder(unit, &order, gFollowWaypointOrderMessageTypeIdGuard, gFollowWaypointOrderMessageTypeId);
            lua_pushboolean(L, true);
        } else {
            scriptError(L, "only supports Units and Groups");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// LandAirUnit(air vehicle, x, z[, option[, flag[, value[, heading]]]]): heading in degrees, [0, 359]
int LandAirUnit(lua_State* L) {
    scriptTrace(L, 3, 7);
    int args = lua_gettop(L);
    cObjectId id = toObjectId(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit->mRemote) {
        lua_pushboolean(L, false);
        return 1;
    }
    if (unit) {
        if (unit->isKindOf(&cAirVehicle::sClass)) {
            cLandOrderMessage order;
            order.mPos.x = toFloat(L, 2);
            order.mPos.z = toFloat(L, 3);
            order.mFlag11 = isOptionSet(L, 4);
            order.mFlag12 = 1;
            if (args >= 5) {
                order.mbUnloadPassengers = toBool(L, 5);
            } else {
                order.mbUnloadPassengers = 0;
            }
            if (args >= 6) {
                order.mRadius = toFloat(L, 6);
            } else {
                order.mRadius = 20.0f;
            }
            if (args == 7) {
                order.mHeading = toInt(L, 7);
                order.mHeading = Max(Min((s32)order.mHeading, 359), 0);
            } else {
                order.mHeading = -1;
            }
            postOrder(unit, &order, gLandOrderMessageTypeIdGuard, gLandOrderMessageTypeId);
            lua_pushboolean(L, true);
        } else {
            scriptError(L, "cannot land anything other than airvehicles");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 1;
}

// RollAirUnit(air vehicle)
int RollAirUnit(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    checkUnitAuthority(L, unit);
    if (unit) {
        if (unit->isKindOf(&cAirVehicle::sClass)) {
            airVehicleStartRandomRoll(static_cast<cAirVehicle*>(unit));
        } else {
            scriptError(L, "cannot roll anything other than airvehicles");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// BeachWaterUnit(water vehicle, x, z, heading[, flag]): heading in degrees; false is pushed last in every case
int BeachWaterUnit(lua_State* L) {
    scriptTrace(L, 4, 5);
    int args = lua_gettop(L);
    cObjectId id = toObjectId(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit->mRemote) {
        lua_pushboolean(L, false);
        return 1;
    }
    if (unit && unit->isKindOf(&cWaterVehicle::sClass)) {
        cBeachOrderMessage order;
        order.mPos.x = toFloat(L, 2);
        order.mPos.z = toFloat(L, 3);
        order.mScale = GAME_DEG_TO_RAD * toFloat(L, 4);
        if (args == 5) {
            order.mbUnloadPassengers = toFlag(L, 5);
        } else {
            order.mbUnloadPassengers = 0;
        }
        order.mFlag12 = 1;
        order.mFlag11 = 1;
        postOrder(unit, &order, gBeachOrderMessageTypeIdGuard, gBeachOrderMessageTypeId);
        lua_pushboolean(L, true);
    } else {
        scriptError(L, "cannot beach anything other than water vehicles");
        invalidObjectError(L, id);
    }
    lua_pushboolean(L, false);
    return 1;
}

// MakeLibrary(): a new table, only while the scripts register or load
int MakeLibrary(lua_State* L) {
    scriptTrace(L, 0);
    if (sInitialising != 0 && sInitialising != 1) {
        scriptError(L, "Libraries can only be created when initialising");
    }
    lua_newtable(L);
    return 1;
}

// as cIdleOrder's (flag 16 is 1)
inline cDamagedMessage::cDamagedMessage(cNetObject* source, bool flag14, bool flag15)
    : mAmount(0.0f), mpSource(source), mFlag14(flag14), mFlag15(flag15), mFlag16(1) {}

// Kill(object[, flag]): a unit, a destroyable or a global script
int Kill(lua_State* L) {
    scriptTrace(L, 1, 2);
    int args = lua_gettop(L);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object) {
        if (object->isKindOf(&cUnit::sClass)) {
            cUnit* unit = static_cast<cUnit*>(object);
            bool flag = true;
            if (args == 2) {
                flag = toFlag(L, 2);
            }
            if (unit->mRemote) {
                return 0;
            }
            cDamagedMessage message(0, true, !static_cast<cUnit*>(object)->mRemote);
            message.mFlag16 = flag;
            message.send(&static_cast<cMsgQueue&>(*unit));
        } else if (object->isKindOf(&cDestroyableObject::sClass)) {
            destroyableKill(static_cast<cDestroyableObject*>(object), 1);
        } else if (object->isKindOf(&cGlobalScriptEntity::sClass)) {
            static_cast<cGlobalScriptEntity*>(object)->mbAlive = 0;
        } else {
            scriptError(L, "only supports Units, Global Scripts, and Destroyables");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// Despawn(unit or pickup[, flag])
int Despawn(lua_State* L) {
    scriptTrace(L, 1, 2);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    if (object) {
        if (object->isKindOf(&cUnit::sClass)) {
            cUnit* unit = static_cast<cUnit*>(object);
            if (unit->mRemote) {
                return 0;
            }
            bool flag = false;
            if (lua_gettop(L) == 2) {
                flag = toBool(L, 2);
            }
            cDespawnMessage message;
            message.mbKeepOnMap = flag;
            msgQueueDispatch(&static_cast<cMsgQueue&>(*unit), &message, cDespawnMessage::typeId());
        } else if (object->isKindOf(&cPickupReflected::sClass)) {
            commandCheck(L);
            pickupReflectedDespawn(static_cast<cPickupReflected*>(object));
        } else {
            scriptError(L, "only supports units and pickups");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// The current level is attempted.
inline void markAttempted(cSaveProfile& profile) {
    int level = profile.mMap;
    if (level < 24) {
        profile.mMissionsAttempted |= 1 << level;
    }
}

// StopAndGuard(unit): the unit guards the place where it stands
int StopAndGuard(lua_State* L) {
    scriptTrace(L, 1);
    cObjectId id = toObjectId(L, 1);
    cUnit* unit = static_cast<cUnit*>(findObject(id));
    if (unit) {
        if (unit->isKindOf(&cUnit::sClass)) {
            if (unit->mRemote) {
                return 0;
            }
            cStopAndGuardOrderMessage order;
            order.mFlag12 = 1;
            psCopyVec4(&order.mPos, &unit->mPosition);
            order.mScale = unit->getInfo()->mDefensiveRadius;
            postOrder(unit, &order, gStopAndGuardOrderMessageTypeIdGuard, gStopAndGuardOrderMessageTypeId);
        } else {
            scriptError(L, "StopAndGuard only supports units");
        }
    } else {
        invalidObjectError(L, id);
    }
    return 0;
}

// DebugOut's text (dead, see sUnitTypeNames)
const char* sDebugOutText[] = { "[DebugOut]:", "<not found>" };

static bool playEffectAtObject(lua_State* L, cScriptedEffectBase* effect, int flags);

// PlayEffect(effect, flags, ...): by the number of arguments, at the object (3), on the ground at x, z (4),
// at x, y, z (5), or at an offset from the object (6)
int PlayEffect(lua_State* L) {
    scriptTrace(L, 3, 6);
    int args = lua_gettop(L);
    cObjectId id = toObjectId(L, 1);
    cReflect* object = findObject(id);
    bool started = false;
    if (object) {
        if (object->isKindOf(&cScriptedEffectBase::sClass)) {
            cScriptedEffectBase* effect = static_cast<cScriptedEffectBase*>(object);
            int flags = (int)lua_tonumber(L, 2);
            switch (args) {
            case 3:
                started = playEffectAtObject(L, effect, flags);
                break;
            case 4:
                started = playEffectOnGround(L, effect, flags);
                break;
            case 5:
                started = playEffectAt(L, effect, flags);
                break;
            case 6:
                started = playEffectOnObject(L, effect, flags);
                break;
            }
        } else {
            scriptError(L, "only supports ScriptedEffectBases");
        }
    } else {
        invalidObjectError(L, id);
    }
    lua_pushboolean(L, started);
    return 1;
}

// PlayEffect(effect, flags, object): at the object
static bool playEffectAtObject(lua_State* L, cScriptedEffectBase* effect, int flags) {
    cObjectId id = toObjectId(L, 3);
    cReflect* object = findObject(id);
    bool started = false;
    if (object) {
        if (object->isKindOf(&cWorldObject::sClass)) {
            sVector4 offset = gOrigin;
            started = startEffect(effect, flags, &offset, static_cast<cWorldObject*>(object));
        } else {
            scriptError(L, "can only attach scripted effects to world objects");
        }
    } else {
        invalidObjectError(L, id);
    }
    return started;
}

#endif
