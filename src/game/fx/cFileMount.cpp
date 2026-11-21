// The volume table: cFileMount, adding, removing and finding a mount by name, and the "os" mount
// the static initialiser constructs.
#include "game/cFxString8Buf.h"
#include "game/cFxStringBuf.h"
#include "game/fxstring_calls.h"
#include "game/net/cNetPool.h"
#include "game/net/placement_new.h"
#include "game/cFilePath.h"
#include "game/cXmlReader.h"
#include "game/cStringTemp.h"
#include "game/cFxStringPool.h"
#include "game/pathTileGrid.h"
#include "game/net/cGame.h"
#include "game/net/cGameLoop.h"
#include "game/msgQueue.h"
#include "game/script_calls.h"
#include "MSL/errno.h"
#include "game/cFileMount.h"

cFileMount gOsFileMount;                // the "os" volume
cFileMount* gFileMounts;               // the mounted volumes, newest first

cFileMount::cFileMount() {}

extern "C" {
void fxStringSetChars(void*, const char*);
}

#pragma dont_inline on
cFileMount::~cFileMount() {}
#pragma dont_inline reset

extern "C" int fileMountAdd(cFileMount* mount, const cStringTemp& name, cFileDevice* device, const cFilePath& root, int flag) {
    if (reinterpret_cast<const cFxString8&>(name).length() == 0 || fxString8FindChar(reinterpret_cast<const cFxString8&>(name), ':', 0) >= 0 || fxString8FindChar(reinterpret_cast<const cFxString8&>(name), '/', 0) >= 0 || fileMountFind(name) != 0) {
        fxSetLastError(0xE0030006);
        return 0;
    }
    fileMountRemove(mount);
    fxStringAssign(reinterpret_cast<cFxString*>(&mount->mName), reinterpret_cast<const cFxString*>(&name));
    mount->mpDevice = device;
    mount->mRoot = root;
    mount->mFlag = flag;
    mount->mpNext = gFileMounts;
    gFileMounts = mount;
    return 1;
}

extern "C" void fileMountRemove(cFileMount* mount) {
    if (mount->mpDevice != 0) {
        cFileMount** link = &gFileMounts;
        cFileMount* current = gFileMounts;
        while (current != 0) {
            if (current == mount) {
                *link = mount->mpNext;
                break;
            }
        }
        fxStringSetChars(mount, "");
        mount->mpDevice = 0;
        mount->mRoot = "";
        mount->mFlag = 0;
    }
}

extern "C" cFileMount* fileMountFind(const cStringTemp& name) {
    for (cFileMount* mount = gFileMounts; mount != 0; mount = mount->mpNext) {
        bool same;
        {
            cStringTemp found = fileMountGetName(mount);
            same = found == name;
        }
        if (same) {
            return mount;
        }
    }
    return 0;
}

extern "C" cStringTemp fileMountGetName(const cFileMount* mount) {
    return mount->mName;
}
