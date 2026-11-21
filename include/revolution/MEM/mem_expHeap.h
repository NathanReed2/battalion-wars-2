#line 1
#ifndef RVL_SDK_MEM_EXP_HEAP_H
#define RVL_SDK_MEM_EXP_HEAP_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

#define MEM_EXP_HEAP_MIN_SIZE                                                  \
    (sizeof(MEMiHeapHead) + sizeof(MEMiExpHeapHead) +                          \
     sizeof(MEMiExpHeapMBlock) + 4)

// Forward declarations
typedef struct MEMiHeapHead MEMiHeapHead;

typedef enum {
    MEM_EXP_HEAP_ALLOC_FAST, //!< When allocating memory blocks, take the first
                             //!< usable found block rather than trying to
                             //!< find a more optimal block
} MEMiExpHeapAllocMode;

// The expanded heap's structures. The short type names are typedefs of the same structs (MEM_EXP_HEAP_MIN_SIZE above uses them).
typedef struct MEMiExpHeapMBlockHead MEMiExpHeapMBlockHead;

struct MEMiExpHeapMBlockHead {
    u16 signature; // at 0x0
    union {
        u16 val;
        struct {
            u16 allocDir : 1;
            u16 alignment : 7;
            u16 groupID : 8;
        } fields;
    } attribute;                 // at 0x2
    u32 blockSize;               // at 0x4
    MEMiExpHeapMBlockHead* prev; // at 0x8
    MEMiExpHeapMBlockHead* next; // at 0xC
};
typedef MEMiExpHeapMBlockHead MEMiExpHeapMBlock;

typedef struct MEMiExpMBlockList {
    MEMiExpHeapMBlockHead* head; // at 0x0
    MEMiExpHeapMBlockHead* tail; // at 0x4
} MEMiExpMBlockList;
typedef MEMiExpMBlockList MEMiExpHeapMBlockList;

// Placed in heap after base heap head
typedef struct MEMiExpHeapHead {
    MEMiExpMBlockList mbFreeList; // at 0x0
    MEMiExpMBlockList mbUsedList; // at 0x8
    u16 groupID;                  // at 0x10
    union {
        u16 val;
        struct {
            u16 _reserved : 14;
            u16 useMarginOfAlign : 1;
            u16 allocMode : 1;
        } fields;
    } feature; // at 0x12
} MEMiExpHeapHead;

MEMiHeapHead* MEMCreateExpHeapEx(void* start, u32 size, u16 opt);
void* MEMDestroyExpHeap(MEMiHeapHead* heap);
void* MEMAllocFromExpHeapEx(MEMiHeapHead* heap, u32 size, int align);
u32 MEMResizeForMBlockExpHeap(MEMiHeapHead* heap, void* memBlock, u32 size);
void MEMFreeToExpHeap(MEMiHeapHead* heap, void* memBlock);
u32 MEMGetAllocatableSizeForExpHeapEx(MEMiHeapHead* heap, int align);
u32 MEMAdjustExpHeap(MEMiHeapHead* heap);

static MEMiHeapHead* MEMCreateExpHeap(void* start, u32 size) {
    return MEMCreateExpHeapEx(start, size, 0);
}

static void* MEMAllocFromExpHeap(MEMiHeapHead* heap, u32 size) {
    return MEMAllocFromExpHeapEx(heap, size, 4);
}

static u32 MEMGetAllocatableSizeForExpHeap(MEMiHeapHead* heap) {
    return MEMGetAllocatableSizeForExpHeapEx(heap, 4);
}

#ifdef __cplusplus
}
#endif
#endif
