// The pooled game objects' accept(visitor), the frame statistics row and the collision and damage type descriptors.
#include "game/cWorldObject.h"
#include "game/cPoolEntry.h"
#include "game/cDestroyableObject.h"
#include "game/sStatRow.h"
#include "game/cPickup.h"
#include "game/cExplosion.h"
#include "game/cProjectile.h"
#include "game/cFlameProjectile.h"
#include "game/cScriptedEffect.h"
#include "game/cFlagsDescriptor.h"
#include "game/cEnumDescriptor.h"

// cWorldObject slot 69 (shared by ~17 classes): a constant type code
int cWorldObject::getUpdateKey() {
    return 0x10000000;
}

template <class T> void cPoolPartEntry<T>::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(mpObject);
}
template void cPoolPartEntry<cDestroyableObject>::acceptVisitor(cPoolVisitor* visitor);

sStatRow::sStatRow() {
    u32* word = mSamples;
    for (int i = 0; i < 19; i++) {
        word[i] = 0;
    }
}

// the world object at +8 and the effect handle are destroyed, the pool takes the element back
cScriptedEffect::~cScriptedEffect() {}

// accept(visitor) hands the visitor the world object at +8 (CB8: the element itself)
void cScriptedEffect::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(&static_cast<cWorldObject&>(*this));
}

void cPickup::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(this);
}

void cExplosion::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(&static_cast<cWorldObject&>(*this));
}

void cFlameProjectile::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(&static_cast<cWorldObject&>(*this));
}

void cProjectile::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(&static_cast<cWorldObject&>(*this));
}

void cIncidental::acceptVisitor(cPoolVisitor* visitor) {
    visitor->visit(&static_cast<cWorldObject&>(*this));
}

// ---- collision and damage types ----

#define FLAG(name, value) cFlagValue(name, value)
#define ENUM_VALUE(name, value) cEnumValue(name, value)

// The flags types and the enum type the game's scripts and data refer to by name.
static cFlagsDescriptor sCollideTypeWithNoArmies("e32CollideTypeWithNoArmies",
    FLAG("COL_PLATFORM", 0x8) | FLAG("COL_DUMMYTARGET", 0x10) | FLAG("COL_BACKGROUND", 0x200000)
    | FLAG("COL_BLOCKSPATHFINDING", 0x400000) | FLAG("COL_TANKCRUSHABLE", 0x1000000) | FLAG("COL_SOLID", 0x80000000));

static cFlagsDescriptor sCollideType("e32CollideType",
    FLAG("COL_PLATFORM", 0x8) | FLAG("COL_DUMMYTARGET", 0x10) | FLAG("COL_VEHICLE", 0x40) | FLAG("COL_AIRCRAFT", 0x80)
    | FLAG("COL_INFANTRY", 0x100) | FLAG("COL_ACTIVEBUILDING", 0x200) | FLAG("COL_BACKGROUND", 0x200000)
    | FLAG("COL_BLOCKSPATHFINDING", 0x400000) | FLAG("COL_TREAT_AS_TERRAIN", 0x800000)
    | FLAG("COL_TANKCRUSHABLE", 0x1000000) | FLAG("COL_SOLID", 0x80000000));

static cEnumDescriptor sDamageType("eDamageType",
    ENUM_VALUE("DAMAGE_NO_DAMAGE", 0) | ENUM_VALUE("DAMAGE_SMALLBULLET", 1) | ENUM_VALUE("DAMAGE_LARGEBULLET", 2)
    | ENUM_VALUE("DAMAGE_ARMOURPIERCING", 3) | ENUM_VALUE("DAMAGE_IMPACT", 4) | ENUM_VALUE("DAMAGE_EXPLOSIVE", 5)
    | ENUM_VALUE("DAMAGE_FIRE", 6) | ENUM_VALUE("DAMAGE_CRUSHING", 7) | ENUM_VALUE("DAMAGE_HEALING", 8)
    | ENUM_VALUE("DAMAGE_REPAIR", 9) | ENUM_VALUE("DAMAGE_PRECALCULATED", 99) | ENUM_VALUE("DAMAGE_BIGBOMB", 13)
    | ENUM_VALUE("DAMAGE_CUSTOM_1", 14) | ENUM_VALUE("DAMAGE_CUSTOM_2", 15) | ENUM_VALUE("DAMAGE_ANTIAIR", 10)
    | ENUM_VALUE("DAMAGE_SHIP_0", 16) | ENUM_VALUE("DAMAGE_SHIP_1", 17) | ENUM_VALUE("DAMAGE_SHIP_2", 18)
    | ENUM_VALUE("DAMAGE_SHIP_3", 19) | ENUM_VALUE("DAMAGE_GENERIC_0", 20) | ENUM_VALUE("DAMAGE_GENERIC_1", 21)
    | ENUM_VALUE("DAMAGE_GENERIC_2", 22) | ENUM_VALUE("DAMAGE_GENERIC_3", 23) | ENUM_VALUE("DAMAGE_GENERIC_4", 24)
    | ENUM_VALUE("DAMAGE_GENERIC_5", 25) | ENUM_VALUE("DAMAGE_GENERIC_6", 26) | ENUM_VALUE("DAMAGE_GENERIC_7", 27)
    | ENUM_VALUE("DAMAGE_GENERIC_8", 28) | ENUM_VALUE("DAMAGE_GENERIC_9", 29));
