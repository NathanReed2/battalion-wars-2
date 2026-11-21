// The rest of a reflected class's boilerplate, beside ReflectClass.h's property functions: written once here.
// REFLECT_OBJECT(Class, Base): registerProperty, save, isKindOf, getClass, getClassName.
// REFLECT_FACTORY(Class): the reflection factory
// create and an identical second factory, create2, that nothing calls
// (kept by REFLECT_KEEP, ReflectClass.h).
// REFLECT_STATICS and REFLECT_PROPERTY: the class's static reflection data, built by the unit's static initialiser.
#ifndef GAME_REFLECTOBJECT_H
#define GAME_REFLECTOBJECT_H

#include "game/ReflectClass.h"
#include "game/cMemTag.h"
#include "game/cObjectCreateArgs.h"
#include "game/cReflectionManager.h"
#include "game/cTypeList.h"
#include "game/cTypeLink.h"
#include "game/cPropertyGroup.h"
#include "game/gtypes.h"

#define REFLECT_OBJECT(Class, Base)                                                             \
    REFLECT_KEEP void Class::registerProperty(cPropertyDef* property) {                                    \
        sClass.addProperty(property);                                                           \
    }                                                                                           \
                                                                                                \
    REFLECT_KEEP void Class::save(cWriter* writer) {                                                    \
        if (!skipsSave()) {                                                                         \
            writer->beginElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);                                      \
            writer->writeAttribute(gXmlTagType, cFxStringBuf(*sClass.getName()), cFxStringEmpty<cFxString>::sValue);    \
            writer->writeAttribute(gXmlTagId, formatNumber((s64)mId), cFxStringEmpty<cFxString>::sValue);               \
            writeProperties(this, writer);                                                      \
            writer->endElement(gXmlTagObject, cFxStringEmpty<cFxString>::sValue);                                    \
        }                                                                                       \
    }                                                                                           \
                                                                                                \
    REFLECT_KEEP bool Class::isKindOf(const cClassDescriptor* descriptor) const {                    \
        if (&sClass == descriptor) {                                                            \
            return true;                                                                        \
        }                                                                                       \
        return Base::isKindOf(descriptor);                                                      \
    }                                                                                           \
                                                                                                \
    REFLECT_KEEP const cClassDescriptor* Class::getClass() const {                                    \
        return &sClass;                                                                         \
    }                                                                                           \
                                                                                                \
    REFLECT_KEEP const cFxString* Class::getClassName() const {                                    \
        return &sClassName;                                                                     \
    }

#define REFLECT_FACTORY(Class)                                                                  \
    REFLECT_KEEP cReflect* Class::create(const cObjectCreateArgs* args) {                            \
        Class* object = new (gReflectedTag, getPool()) Class;                                   \
        cObjectId id = args->mId;                                                               \
        cReflectionManager::get().addObject(object, id);                                        \
        endCreate();                                                                            \
        return object;                                                                          \
    }                                                                                           \
                                                                                                \
    REFLECT_KEEP cReflect* Class::create2(const cObjectCreateArgs* args) {                \
        Class* object = new (gReflectedTag, getPool()) Class;                                   \
        cObjectId id = args->mId;                                                               \
        cReflectionManager::get().addObject(object, id);                                        \
        endCreate();                                                                            \
        return object;                                                                          \
    }

// The class's name, its type list, its descriptor (Factory: 0 for an abstract class) and its "Default" group.
#define REFLECT_STATICS(Class, Base, Factory, BaseTypes)                                                \
    cFxString Class::sClassName(#Class);                                                                \
    cTypeList Class::sBaseTypes(BaseTypes);                                                             \
    cClassDescriptor Class::sClass(cFxString(#Class), cFxString(#Base), Factory, &Class::sBaseTypes, 0);\
    static cPropertyGroup s##Class##Group(cFxString("Default"), cFxStringEmpty<cFxStringBuf>::sValue, &Class::sClass);

// One reflected member: a function-local static definition (DefClass by the member's type) filed in Class.
#define REFLECT_PROPERTY(DefClass, Class, TypeName, Member, Count, ElemSize)                                        \
    static DefClass s_##Member(TypeName, #Member, Class::registerProperty, offsetof(Class, Member), Count, ElemSize)

#endif
