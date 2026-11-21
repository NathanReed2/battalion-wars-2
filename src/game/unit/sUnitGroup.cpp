// sUnitGroup: the reference-counted handle of a unit group. The group object (sUnitGroupData) and the list behind it
// are in sUnitGroupData.cpp and cFollowLink.cpp; the handle's list functions only forward to them.
#include "game/sUnitGroup.h"
#include "game/sUnitGroupData.h"

sUnitGroup::sUnitGroup(sUnitGroupData* group) {
    mpGroup = group;
    if (group) {
        group->addRef(1);
    }
}

sUnitGroup::sUnitGroup(const sUnitGroup& other) {
    sUnitGroupData* group = other.mpGroup;
    mpGroup = group;
    if (group) {
        group->addRef(1);
    }
}

// the group object goes with its last handle
static inline void release(sUnitGroupData* group) {
    if (group) {
        if (group->addRef(-1) == 0) {
            delete group;
        }
    }
}

sUnitGroup::~sUnitGroup() {
    release(mpGroup);
}

void sUnitGroup::operator=(const sUnitGroup& other) {
    release(mpGroup);
    sUnitGroupData* group = other.mpGroup;
    mpGroup = group;
    if (group) {
        group->addRef(1);
    }
}

// the list functions of the group object
void sUnitGroup::addUnit(cUnit* unit) {
    mpGroup->add(unit);
}

void sUnitGroup::removeUnit(cUnit* unit) {
    mpGroup->remove(unit);
}

u32 sUnitGroup::getCount() {
    return mpGroup->getCount();
}

u32 sUnitGroup::getHealth() {
    return mpGroup->getTotalHealth();
}

u8 sUnitGroup::getHealthPercentage() {
    return mpGroup->getHealthPercentage();
}

cUnit* sUnitGroup::getFirst() {
    return mpGroup->getFirst();
}

cUnit* sUnitGroup::getNext() {
    return mpGroup->getNext();
}

u32 sUnitGroup::applyFilter(cUnitGroupFilter* filter, int count) {
    return mpGroup->applyFilter(filter, count);
}

void sUnitGroup::setScript(int value) {
    mpGroup->setScript(value);
}

// the empty group: the initialiser stores 0 and registers the destructor
sUnitGroup gEmptyUnitGroup;
