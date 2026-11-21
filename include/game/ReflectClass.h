// The reflection functions every reflected class repeats, written once.
// A unit defines them for its class with REFLECT_CLASS(Class, Base); a class that has derived classes also gets
// REFLECT_SUPER(Class). The class body declares them with REFLECT_DECLARE / REFLECT_DECLARE_SUPER (cReflect.h).
#ifndef GAME_REFLECTCLASS_H
#define GAME_REFLECTCLASS_H

#include "game/cReflect.h"
#include "game/cClassDescriptor.h"
#include "game/cPropertyDef.h"
#include "game/cObjectPropertyDef.h"
#include "game/cResource.h"
#include "game/cWriter.h"
#include "game/cFxStringBuf.h"

// Every function and registrar the reflection macros define is marked force-active, so the linker keeps it
// even when nothing references it.
#define REFLECT_KEEP __declspec(export)

// The class's properties first, then the base's. Base is cReflect (or cResource) for the root classes: cEntity,
// cEditCamera, the resources.
// resolve alone, for a unit whose getClass / getClassName sit between it and getProperty
#define REFLECT_RESOLVE(Class, Base)                                                            \
    REFLECT_KEEP bool Class::resolve() {                                                                  \
        bool own = sClass.resolveReferences(this);                                              \
        bool base = Base::resolveSuper();                                                       \
        if (own || base) {                                                                      \
            return true;                                                                        \
        }                                                                                       \
        return false;                                                                           \
    }

#define REFLECT_PROPERTIES(Class, Base)                                                         \
    REFLECT_KEEP cFxStringBuf Class::getProperty(const cFxString& name, int index) {                    \
        cFxStringBuf value = sClass.getPropertyString(this, name, index);                       \
        if (value != gNoValue) {                                                                \
            return value;                                                                       \
        }                                                                                       \
        return Base::getPropertySuper(name, index);                                             \
    }                                                                                           \
                                                                                                \
    REFLECT_KEEP bool Class::setProperty(const cFxString& name, const cFxString& value, int index) {    \
        cPropertyDef* property = sClass.findProperty(name);                                     \
        if (property) {                                                                         \
            property->setString(this, value, index);                                            \
            onPropertyChanged(name, index);                                                     \
            return true;                                                                        \
        }                                                                                       \
        return Base::setPropertySuper(name, value, index);                                      \
    }                                                                                           \
                                                                                                \
    /* getAddress belongs to the object definition (kind 2), not to the base */                 \
    REFLECT_KEEP bool Class::setPropertyInt(const cFxString& name, u32 value, int index) {    \
        cPropertyDef* property = sClass.findPropertyConst(name);                                \
        if (property) {                                                                         \
            *static_cast<cObjectPropertyDef*>(property)->getAddress(this, index) = value;       \
            return true;                                                                        \
        }                                                                                       \
        return Base::setPropertyIntSuper(name, value, index);                                   \
    }                                                                                           \
                                                                                                \
    /* an unresolved handle (low bit set) is stored as it is, for resolve() to fix up later */  \
    REFLECT_KEEP bool Class::setPropertyHandle(const cFxString& name, u32 handle, int index) {    \
        cResource* property = static_cast<cResource*>(sClass.findProperty(name));               \
        if (property && (handle & 1)) {                                                         \
            ((u32*)((char*)this + property->getOffset()))[index] = handle;                      \
            return false;                                                                       \
        }                                                                                       \
        if (property) {                                                                         \
            property->setHandle(this, reinterpret_cast<cResource*>(handle), index);             \
            return true;                                                                        \
        }                                                                                       \
        return Base::setPropertyHandleSuper(name, handle, index);                               \
    }                                                                                           \
                                                                                                \
    REFLECT_KEEP void Class::writeProperties(Class* object, cWriter* writer) {    \
        object->Base::writePropertiesSuper(writer);                                             \
        sClass.writeProperties(writer, object);                                                 \
    }

#define REFLECT_CLASS(Class, Base)                                                              \
    REFLECT_RESOLVE(Class, Base)                                                               \
    REFLECT_PROPERTIES(Class, Base)

// The base entry points of a class with derived classes. A class whose
// registerProperty sits between resolveSuper and the rest uses the two halves.
#define REFLECT_SUPER_RESOLVE(Class)                                                        \
    REFLECT_KEEP bool Class::resolveSuper() {                                         \
        return Class::resolve();                                                            \
    }

#define REFLECT_SUPER_PROPERTIES(Class)                                                     \
    REFLECT_KEEP cFxStringBuf Class::getPropertySuper(const cFxString& name, int index) { \
        return Class::getProperty(name, index);                                             \
    }                                                                                       \
                                                                                            \
    REFLECT_KEEP bool Class::setPropertySuper(const cFxString& name, const cFxString& value, int index) { \
        return Class::setProperty(name, value, index);                                      \
    }                                                                                       \
                                                                                            \
    REFLECT_KEEP bool Class::setPropertyIntSuper(const cFxString& name, u32 value, int index) { \
        return Class::setPropertyInt(name, value, index);                                   \
    }                                                                                       \
                                                                                            \
    REFLECT_KEEP bool Class::setPropertyHandleSuper(const cFxString& name, u32 handle, int index) { \
        return Class::setPropertyHandle(name, handle, index);                               \
    }                                                                                       \
                                                                                            \
    REFLECT_KEEP void Class::writePropertiesSuper(cWriter* writer) {                  \
        Class::writeProperties(this, writer);                                               \
    }

#define REFLECT_SUPER(Class)                                                                \
    REFLECT_SUPER_RESOLVE(Class)                                                           \
    REFLECT_SUPER_PROPERTIES(Class)

// A registrar: the small static object of a class's property registration, declared before its constructor, which
// the unit defines inline after it. REFLECT_REGISTRAR makes a global object, REFLECT_REGISTRAR_LOCAL a file-static one.
// REFLECT_KEEP keeps an unreferenced registrar, and a unit whose only root is its static initialiser, in the link.
#define REFLECT_REGISTRAR_CLASS(Registrar)                                                      \
    class Registrar {                                                                           \
    public:                                                                                     \
        Registrar();                                                                            \
  u8 pad_00[4];                                                                \
    };

// The object (REFLECT_REGISTRAR, REFLECT_REGISTRAR_LOCAL) is of a class derived from the registrar.
// REFLECT_REGISTRAR_DIRECT: for a constructor that calls a register<X>Properties inline.
#define REFLECT_REGISTRAR(Registrar, object)                                                    \
    REFLECT_REGISTRAR_CLASS(Registrar)                                                          \
    struct Registrar##Object : Registrar {};                                                    \
    REFLECT_KEEP Registrar##Object object;

// REFLECT_REGISTRAR_STRIPPED: a registrar object that is not exported; nothing references it, so the link
// strips it.
#define REFLECT_REGISTRAR_STRIPPED(Registrar, object)                                           \
    REFLECT_REGISTRAR_CLASS(Registrar)                                                          \
    struct Registrar##Object : Registrar {};                                                    \
    Registrar##Object object;

#define REFLECT_REGISTRAR_DIRECT(Registrar, object)                                             \
    REFLECT_REGISTRAR_CLASS(Registrar)                                                          \
    REFLECT_KEEP Registrar object;

#define REFLECT_REGISTRAR_LOCAL(Registrar, object)                                              \
    REFLECT_REGISTRAR_CLASS(Registrar)                                                          \
    struct Registrar##Object : Registrar {};                                                    \
    __declspec(force_export) static Registrar##Object object;

#endif
