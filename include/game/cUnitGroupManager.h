// The unit group manager: remembers the object it belongs to while it exists; the object is the first argument
// of the group functions.
#ifndef GAME_CUNITGROUPMANAGER_H
#define GAME_CUNITGROUPMANAGER_H

class cUnitGroupManagerBase {
public:
    cUnitGroupManagerBase();
    virtual ~cUnitGroupManagerBase();
};

class cUnitGroupManager : public cUnitGroupManagerBase {
public:
    cUnitGroupManager();
    virtual ~cUnitGroupManager();
};

extern cUnitGroupManager gUnitGroupManager;

#endif
