// The module loader (RSO / DLL modules)
#include "game/physics/cPhysHandle.h"
#include "game/collision_box_calls.h"
#include "game/vec_ops.h"
#include "game/cGameFile.h"
#include "game/fxString.h"

extern "C" {
int RSOIsImportSymbolResolved(void*, int);
int RSOGetNumImportSymbols(void*);
const char* RSOGetImportSymbolName(void*, int);
void OSReport(const char*, ...);
}

u32 sDllModuleFreelist[2];

// constructor of the module loader (cRsoLoader.h)
cRsoLoader::cRsoLoader() {
    mpList = 0;
    mpJumpCode = 0;
    mModules.mpHead = 0;
}

// destructor
cRsoLoader::~cRsoLoader() {
}

// loads the module list of the path and makes its jump code
extern "C" int rsoLoadListAndMakeJumpCode(cRsoLoader* loader, const char* path, int heapId) {
    loader->mpList = gameFileLoadAligned(path, 0, 2);
    if (!loader->mpList) {
        return 0;
    }
    RSOListInit(loader->mpList);
    dllModuleCreateFreelist(heapId);
    void* list = loader->mpList;
    loader->mpJumpCode = (u32)heapAlloc(RSOGetJumpCodeSize((RSOObjectHeader*)list), 0, 4);
    RSOMakeJumpCode((RSOObjectHeader*)list, (void*)loader->mpJumpCode);
    return 1;
}

// loads a module of the loader, links it and keeps it in the loader's list
extern "C" void* rsoLoadModule(cRsoLoader* loader, const char* path, int heap, int fileKind, int imageKind) {
    void* module;
    sRsoFile* file = (sRsoFile*)gameFileLoadAligned(path, heap, fileKind);
    u32 size = file->mBssSize;
    void* image = 0;
    if (size) {
        heapAlignTop(0x40, heap, imageKind);
        image = heapAlloc((size + 0x1F) & ~0x1F, heap, imageKind);
    }
    module = dllModuleAlloc(0x110);
    if (module) {
        module = dllModuleInit(module, file, image, (void*)loader->mpJumpCode, loader->mpList, path);
    }
    dllModuleCheckImports(module, 1);
    dllModuleRunStart(module);
    singlyLinkedListAppend(&loader->mModules, module, 0);
    return module;
}

extern "C" void* gameFileLoadAligned(const char* path, int heap, int kind) {
    char directory[0x100];
    char name[0x100];
    u32 rounded;
    int file;
    u32 size;
    void* block;
    splitGamePath(directory, name, path);
    file = openGameFile(directory, name, 1);
    if (file >= 0) {
        size = getGameFileSize(file);
        rounded = size + 0x1F;
        rounded &= ~0x1F;
        heapAlignTop(0x40, heap, kind);
        block = heapAlloc(rounded, heap, kind);
        memset(block, 0, rounded);
        readGameFile(file, block, size);
        closeGameFile(file);
        return block;
    }
    return 0;
}

extern "C" void* dllModuleInit(void* module, void* list, void* image, void* jump, void* table, const char* name) {
    u32* words = (u32*)module;
    words[1] = (u32)list;
    words[2] = (u32)image;
    words[0] = 0;
    words[3] = (u32)jump;
    memset(words + 4, 0, 0x100);
    strncpy((char*)(words + 4), name, 0xFF);
    RSOLinkList((void*)words[1], (void*)words[2]);
    RSOLinkJump((RSOObjectHeader*)words[1], (RSOObjectHeader*)table, (void*)words[3]);
    return module;
}

extern "C" int dllModuleCheckImports(const void* module, int flag) {
    const u32* words = (const u32*)module;
    u32 header = words[1];
    if (!RSOIsImportSymbolResolvedAll((RSOObjectHeader*)header)) {
        OSReport("***ERROR: Failed importing all symbols for DLL '%s'\n", (char*)(words + 4));
        if (flag) {
            int count = RSOGetNumImportSymbols((void*)(header + 0x4C));
            for (int i = 0; i < count; i++) {
                if (!RSOIsImportSymbolResolved((void*)header, i)) {
                    OSReport("Unresolved symbol: %s\n", RSOGetImportSymbolName((void*)(header + 0x4C), i));
                }
            }
        }
        gActiveLog->print("Failed loading DLL symbols\n");
        return 0;
    }
    return 1;
}

extern "C" void* dllModuleFindExport(void* module, const char* name, int flag) {
    u32* words = (u32*)module;
    void* address = RSOFindExportSymbolAddr((RSOObjectHeader*)words[1], name);
    if (flag && !address) {
        OSReport("**ERROR**: Failed finding DLL symbol '%s' in module '%s'\n", name, (char*)(words + 4));
    }
    return address;
}

extern "C" void rsoBindSymbolTable(void* module, const void* symbols, int count, int flag) {
    const sSymbolEntry* entry = (const sSymbolEntry*)symbols;
    for (u32 i = 0; i < (u32)count; i++) {
        *entry->mpDest = dllModuleFindExport(module, entry->mpName, flag);
        entry++;
    }
}

extern "C" void dllModuleRunStart(void* module) {
    typedef void (*Start)();
    Start start = *(Start*)((u8*)((u32*)module)[1] + 0x24);
    if (start) {
        start();
    }
}

extern "C" void* dllModuleAlloc(u32) {
    return freelistTake((void*)sDllModuleFreelist[0], 0);
}

extern "C" void dllModuleCreateFreelist(u32 count) {
    sFreelistSlot* found = findFreeSlot();
    void* list = found;
    if (found) {
        list = freelistCreate(found, 0x110, count, gCurrentMemoryFrame, "DLL modules", 4);
    }
    sDllModuleFreelist[0] = (u32)list;
}

