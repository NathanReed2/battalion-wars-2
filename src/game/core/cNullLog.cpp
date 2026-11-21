// Small virtuals, the silent log and the freelist-full callback.
#include "game/cUpdateHandle.h"
#include "game/cNullLog.h"                 // vtables: last defined class first (cHandleOwner's, then this one)
#include "game/cHandleOwner.h"
#include "game/cFreelist.h"
#include "game/cWorld.h"
#include "game/vsprintf.h"
#include "game/sVector3.h"
#include "game/sVectorXZ.h"
#include "game/sWaterHit.h"
#include "game/net/cGame.h"

// virtual slot shared by many classes, so no class to name it after
extern "C" bool onUpdate__12cWorldObjectFv() {
    return true;
}

class cUpdateOwnerView {
public:
    virtual int onUpdate();
};

int cUpdateHandle::onUpdate() {
    return ((cUpdateOwnerView*)mpOwner)->onUpdate();
}

int cUpdateHandle::getUpdateKey() {
    return 0x10000000;
}

void cUpdateHandle::acceptVisitor() {
    onUpdate();
}

int cHandleOwner::getUpdateKey() {
    return 0x10000000;
}

int cNullLog::getLevel() {
    return -1;
}

void cNullLog::printLevel(int level, const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsprintf(buf, fmt, ap);
    va_end(ap);
}

extern cLog* gActiveLog;     // active log

u8 gLog[8] __attribute__((aligned(32)));    // the silent log's storage

static void freelistFullCallback(cFreelist* freelist) {
    cLog* log = gActiveLog;
    if (log) {
        log->printLevel(1, "**ERROR**: Freelist '%s' full!\n", freelist->mpName);
        log->print("Freelist '%s' full!\n", freelist->mpName);
    }
}

extern cFreelist* gPolynodeFreelist;
extern cFreelist* gNodeHierarchyFreelist;
extern cFreelist* gObjectInstancePool;
extern cFreelist* gObjectAnimInstancePool;

void cNullLog::setFreelistFullHandlers(int enable) {
    cFreelistFullCallback callback = enable ? freelistFullCallback : 0;
    if (gPolynodeFreelist) {
        freelistSetFullCallback(gPolynodeFreelist, callback);
    }
    cFreelist* a = freelistGetByIndex(0);
    cFreelist* b = freelistGetByIndex(1);
    cFreelist* c = freelistGetByIndex(2);
    if (a) {
        freelistSetFullCallback(a, callback);
    }
    if (b) {
        freelistSetFullCallback(b, callback);
    }
    if (c) {
        freelistSetFullCallback(c, callback);
    }
    if (gNodeHierarchyFreelist) {
        freelistSetFullCallback(gNodeHierarchyFreelist, callback);
    }
    if (gObjectInstancePool) {
        freelistSetFullCallback(gObjectInstancePool, callback);
    }
    if (gObjectAnimInstancePool) {
        freelistSetFullCallback(gObjectAnimInstancePool, callback);
    }
}

void cNullLog::flush() {
}

cNullLog::~cNullLog() {
}

float getGroundHeight(sWaterHit* hit) {
    sVectorXZ xz;
    xz.x = hit->mPosition.x;
    xz.z = hit->mPosition.z;
    waterFillHitAtPoint(gWorld, &xz, hit);
    return hit->mPosition.y;
}
