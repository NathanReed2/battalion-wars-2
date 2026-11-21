#ifndef GAME_CREFLECT_H
#define GAME_CREFLECT_H

#include "game/cObjectHeader.h"
#include "game/cFxString.h"
#include "game/cFxStringBuf.h"

class cWriter;
class cXmlReader;
class cClassDescriptor;
class cPropertyDef;

// Root of the reflected classes: the vptr sits behind the object header.
class cReflect : public cObjectHeader {
public:
    cReflect();
    virtual ~cReflect();
    virtual int isRoot();                                              // 0; the loader makes the object that answers yes the root
    virtual int skipsSave();                                              // 0; the resource classes answer 1 (save() skips them)
    virtual const cClassDescriptor* getClass() const;
    virtual const cFxString* getClassName() const;
    virtual cFxStringBuf getProperty(const cFxString& name, int index);
    virtual bool setProperty(const cFxString& name, const cFxString& value, int index);
    virtual void onPropertyChanged(const cFxString& name, int index); // empty
    virtual void save(cWriter* writer);
    virtual bool setPropertyInt(const cFxString& name, u32 value, int index);
    virtual bool setPropertyHandle(const cFxString& name, u32 handle, int index);
    virtual bool resolve();
    virtual bool isKindOf(const cClassDescriptor* descriptor) const {
        return getStaticClass() == descriptor;
    }
    static const cClassDescriptor* getStaticClass();                  // &sClass, the end of the isKindOf chain

    // Reading the object's members from a level file.
    // The elements of the file: <Attribute> and <Enum> hold <Item> texts, <Pointer> and <Resource> hold <Item> ids
    // (the result: whether every id could be resolved yet), <Group> holds all of these.
    bool loadProperties(cXmlReader*);                                    // also moves the object to the manager's unresolved list
    bool loadGroup(cXmlReader*);
    void loadAttribute(cXmlReader*);
    void loadEnum(cXmlReader*);
    bool loadPointer(cXmlReader*);
    bool loadResource(cXmlReader*);

    static cFxString sClassName;                                      // "cReflect"
    static cClassDescriptor sClass;

    // The end of the base chain for REFLECT_CLASS (ReflectClass.h). cReflect's resolve, setProperty, setPropertyInt
    // and setPropertyHandle return 0; the root classes' copies call none of them, only getPropertySuper.
    bool resolveSuper() { return false; }
    cFxStringBuf getPropertySuper(const cFxString& name, int index);
    bool setPropertySuper(const cFxString& name, const cFxString& value, int index) { return false; }
    bool setPropertyIntSuper(const cFxString& name, u32 value, int index) { return false; }
    bool setPropertyHandleSuper(const cFxString& name, u32 handle, int index) { return false; }
    void writePropertiesSuper(cWriter* writer) {}
};

// What every reflected class declares, at the top of its body: the reflection overrides, then its first new
// virtual, writeProperties (a new virtual per class: its parameter is the class itself).
#define REFLECT_DECLARE(Class)                                                                  \
public:                                                                                         \
    virtual const cClassDescriptor* getClass() const;                                           \
    virtual const cFxString* getClassName() const;                                              \
    virtual cFxStringBuf getProperty(const cFxString& name, int index);                         \
    virtual bool setProperty(const cFxString& name, const cFxString& value, int index);         \
    virtual void save(cWriter* writer);                                                         \
    virtual bool setPropertyInt(const cFxString& name, u32 value, int index);                   \
    virtual bool setPropertyHandle(const cFxString& name, u32 handle, int index);               \
    virtual bool resolve();                                                                     \
    virtual bool isKindOf(const cClassDescriptor* descriptor) const;                            \
    virtual void writeProperties(Class* object, cWriter* writer);                               \
    static void registerProperty(cPropertyDef* property);                                       \
    static cFxString sClassName;                                                                \
    static cClassDescriptor sClass;

// A class other reflected classes derive from also has these: each one is a plain call of the class's own
// version, and a derived class reaches its base's behaviour through them (REFLECT_CLASS in ReflectClass.h).
#define REFLECT_DECLARE_SUPER(Class)                                                            \
public:                                                                                         \
    bool resolveSuper();                                                                        \
    cFxStringBuf getPropertySuper(const cFxString& name, int index);                            \
    bool setPropertySuper(const cFxString& name, const cFxString& value, int index);            \
    bool setPropertyIntSuper(const cFxString& name, u32 value, int index);                      \
    bool setPropertyHandleSuper(const cFxString& name, u32 handle, int index);                  \
    void writePropertiesSuper(cWriter* writer);

#endif
