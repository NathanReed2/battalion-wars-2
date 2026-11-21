// The engine's malloc: boundary-tagged chunks in size bins, memory behind a bump pointer.
#include <stdio.h>
#include <string.h>
#include "MSL/errno.h"
#include "game/dlmalloc.h"

extern "C" void* memcpy(void* dst, const void* src, u32 count);

// malloc

// A chunk as malloc keeps it: the size word with two flag bits, the memory behind it (the links only while it is free)
struct sMallocChunk {
    u32 prevSize;
    u32 size;       // bit 0: the chunk before is in use, bit 1: from mmap
    sMallocChunk* fd;
    sMallocChunk* bk;
};

// The state of one malloc heap (Doug Lea's malloc 2.7: fast bins, 126 small and large bins; the last two words:
// memory behind the heap the next morecore takes)
struct sMallocState {
  u32 mMaxFast;           // bit 0: no fast chunks, bit 1: memory not contiguous
  sMallocChunk* mFastBins[11];
  sMallocChunk* mpTop;
  sMallocChunk* mpLastRemainder;
  sMallocChunk* mBins[256];
  u32 mBinMap[4];
  u32 mTrimThreshold;
  u32 mTopPad;
  u32 mMmapThreshold;
  int mMmaps;
  int mMmapsMax;
  int mMaxMmaps;
  u32 mPageSize;
  u32 mMmappedMem;
  u32 mSbrkedMem;
  u32 mMaxSbrkedMem;
  u32 mMaxMmappedMem;
  u32 mMaxTotalMem;
  char* mpBreak;
  int mRemaining;
};

sMallocState* gMallocState;             // the heap malloc works on

extern "C" sMallocState* dlMallocSwapState(sMallocState* state) {
    sMallocState* old = gMallocState;
    gMallocState = state;
    return old;
}

extern "C" void dlMallocInitHeap(sMallocState* state, int size) {
    memset(state, 0, 0x480);
    state->mpBreak = (char*)state + 0x480;
    state->mRemaining = size - 0x480;
    gMallocState = state;
}

extern "C" char* dlMallocMorecore(int bytes) {
    sMallocState* state = gMallocState;
    int remaining = state->mRemaining;
    char* old = state->mpBreak;
    if (remaining < bytes) {
        return (char*)-1;
    }
    state->mpBreak = old + bytes;
    state->mRemaining = state->mRemaining - bytes;
    return old;
}

extern "C" int dlMallocSystrim(u32 pad, sMallocState* av) {
    u32 topSize = av->mpTop->size & ~3;
    u32 pageSize = av->mPageSize;
    int extra = (((topSize - pad - 16 + (pageSize - 1)) / pageSize) - 1) * pageSize;
    if (extra > 0) {
        char* currentBrk = dlMallocMorecore(0);
        if (currentBrk == (char*)av->mpTop + topSize) {
            dlMallocMorecore(-extra);
            char* newBrk = dlMallocMorecore(0);
            if (newBrk != (char*)-1) {
                int released = currentBrk - newBrk;
                if (released != 0) {
                    av->mSbrkedMem -= released;
                    av->mpTop->size = (topSize - released) | 1;
                    return 1;
                }
            }
        }
    }
    return 0;
}

// Doug Lea's macros, as malloc.c has them (chunks are 16-byte aligned here)
#define PREV_INUSE 1u
#define SIZE_BITS 3u
#define MINSIZE 16u
#define MALLOC_ALIGN_MASK 15u
#define MORECORE_FAILURE ((char*)-1)
#define FASTCHUNKS_BIT 1u
#define NONCONTIGUOUS_BIT 2u
#define DEFAULT_MXFAST 80u
#define FASTBIN_CONSOLIDATION_THRESHOLD 0x10000u
#define ENOMEM_CODE 12

#define chunksize(p) ((p)->size & ~SIZE_BITS)
#define chunk2mem(p) ((void*)((char*)(p) + 8))
#define mem2chunk(m) ((sMallocChunk*)((char*)(m) - 8))
#define chunk_at_offset(p, s) ((sMallocChunk*)((char*)(p) + (s)))
#define prev_inuse(p) ((p)->size & PREV_INUSE)
#define chunk_is_mmapped(p) ((p)->size & 2u)
#define inuse(p) (chunk_at_offset(p, (p)->size & ~PREV_INUSE)->size & PREV_INUSE)
#define inuse_bit_at_offset(p, s) (chunk_at_offset(p, s)->size & PREV_INUSE)
#define set_inuse_bit_at_offset(p, s) (chunk_at_offset(p, s)->size |= PREV_INUSE)
#define set_head(p, s) ((p)->size = (s))
#define set_head_size(p, s) ((p)->size = ((p)->size & PREV_INUSE) | (s))
#define set_foot(p, s) (chunk_at_offset(p, s)->prevSize = (s))
#define unlink(P, BK, FD) \
    {                     \
        FD = (P)->fd;     \
        BK = (P)->bk;     \
        FD->bk = BK;      \
        BK->fd = FD;      \
    }

#define request2size(req) \
    (((req) + 4 + MALLOC_ALIGN_MASK < MINSIZE) ? MINSIZE : ((req) + 4 + MALLOC_ALIGN_MASK) & ~MALLOC_ALIGN_MASK)
#define bin_at(m, i) ((sMallocChunk*)((char*)&(m)->mBins[(i) << 1] - 8))
#define next_bin(b) ((sMallocChunk*)((char*)(b) + 8))
#define first(b) ((b)->fd)
#define last(b) ((b)->bk)
#define unsorted_chunks(m) (bin_at(m, 1))
#define in_smallbin_range(sz) ((sz) < 512u)
#define smallbin_index(sz) ((sz) >> 3)
#define largebin_index(sz)                                                                          \
    (((sz) >> 6) <= 32 ? 56 + ((sz) >> 6)                                                           \
     : ((sz) >> 9) <= 20 ? 91 + ((sz) >> 9)                                                         \
     : ((sz) >> 12) <= 10 ? 110 + ((sz) >> 12)                                                      \
     : ((sz) >> 15) <= 4 ? 119 + ((sz) >> 15)                                                       \
     : ((sz) >> 18) <= 2 ? 124 + ((sz) >> 18)                                                       \
                         : 126)
#define fastbin_index(sz) (((sz) >> 3) - 2)
#define idx2block(i) ((i) >> 5)
#define idx2bit(i) (1u << ((i) & 31))
#define mark_bin(m, i) ((m)->mBinMap[idx2block(i)] |= idx2bit(i))
#define have_fastchunks(m) (((m)->mMaxFast & FASTCHUNKS_BIT) == 0)
#define set_fastchunks(m) ((m)->mMaxFast &= ~FASTCHUNKS_BIT)
#define clear_fastchunks(m) ((m)->mMaxFast |= FASTCHUNKS_BIT)
#define contiguous(m) (((m)->mMaxFast & NONCONTIGUOUS_BIT) == 0)

extern "C" {
void dlMallocConsolidate(sMallocState* av);
}

// dlmalloc's sYSMALLOc, inlined into dlMalloc: the top is too small, take memory from morecore.
static inline void* sysMalloc(u32 nb, sMallocState* av) {
    sMallocChunk* oldTop;
    u32 oldSize;
    char* oldEnd;
    int size;
    char* brk;
    int correction;
    char* sndBrk;
    u32 frontMisalign;
    u32 endMisalign;
    char* alignedBrk;
    sMallocChunk* p;
    sMallocChunk* remainder;
    u32 remainderSize;
    u32 pageMask = av->mPageSize - 1;

    oldTop = av->mpTop;
    oldSize = chunksize(oldTop);
    oldEnd = (char*)oldTop + oldSize;
    brk = sndBrk = MORECORE_FAILURE;
    size = nb + av->mTopPad + MINSIZE;
    if (contiguous(av)) {
        size -= oldSize;
    }
    size = (size + pageMask) & ~pageMask;
    if (size > 0) {
        brk = dlMallocMorecore(size);
    }
    if (brk != MORECORE_FAILURE) {
        av->mSbrkedMem += size;
        if (brk == oldEnd) {
            set_head(oldTop, (size + oldSize) | PREV_INUSE);
        } else {
            correction = 0;
            alignedBrk = brk;
            if (contiguous(av)) {
                frontMisalign = (u32)chunk2mem(brk) & MALLOC_ALIGN_MASK;
                if (frontMisalign > 0) {
                    correction = 16 - frontMisalign;
                    alignedBrk += correction;
                }
                correction += oldSize;
                endMisalign = (u32)(brk + size + correction);
                correction += ((endMisalign + pageMask) & ~pageMask) - endMisalign;
                sndBrk = dlMallocMorecore(correction);
                if (sndBrk == MORECORE_FAILURE) {
                    correction = 0;
                    sndBrk = dlMallocMorecore(0);
                }
            } else {
                sndBrk = dlMallocMorecore(0);
            }
            if (sndBrk != MORECORE_FAILURE) {
                av->mpTop = (sMallocChunk*)alignedBrk;
                set_head(av->mpTop, (sndBrk - alignedBrk + correction) | PREV_INUSE);
                av->mSbrkedMem += correction;
                if (oldSize != 0) {
                    // a double fencepost behind the old top, then free what is left of it
                    oldSize = (oldSize - 12) & ~MALLOC_ALIGN_MASK;
                    set_head(oldTop, oldSize | PREV_INUSE);
                    chunk_at_offset(oldTop, oldSize)->size = 5;
                    chunk_at_offset(oldTop, oldSize + 4)->size = 5;
                    if (oldSize >= MINSIZE) {
                        dlFree(chunk2mem(oldTop));
                    }
                }
            }
        }
        u32 mem = av->mSbrkedMem;
        if (mem > av->mMaxSbrkedMem) {
            av->mMaxSbrkedMem = mem;
        }
        mem += av->mMmappedMem;
        if (mem > av->mMaxTotalMem) {
            av->mMaxTotalMem = mem;
        }
        p = av->mpTop;
        size = chunksize(p);
        if ((u32)size >= nb + MINSIZE) {
            remainderSize = size - nb;
            remainder = chunk_at_offset(p, nb);
            av->mpTop = remainder;
            set_head(p, nb | PREV_INUSE);
            set_head(remainder, remainderSize | PREV_INUSE);
            return chunk2mem(p);
        }
    }
    errno = ENOMEM_CODE;
    return 0;
}

extern "C" void* dlMalloc(u32 bytes) {
    u32 nb;
    u32 idx;
    sMallocChunk* bin;
    sMallocChunk** fb;
    sMallocChunk* victim;
    u32 size;
    int victimIndex;
    sMallocChunk* remainder;
    u32 remainderSize;
    u32 block;
    u32 bit;
    u32 map;
    sMallocChunk* fwd;
    sMallocChunk* bck;
    sMallocState* av = gMallocState;

    if (bytes >= (u32)-2 * MINSIZE) {
        errno = ENOMEM_CODE;
        return 0;
    }
    nb = request2size(bytes);

    if (nb <= av->mMaxFast) {
        fb = &av->mFastBins[fastbin_index(nb)];
        if ((victim = *fb) != 0) {
            *fb = victim->fd;
            return chunk2mem(victim);
        }
    }

    if (in_smallbin_range(nb)) {
        idx = smallbin_index(nb);
        bin = bin_at(av, idx);
        if ((victim = last(bin)) != bin) {
            if (victim == 0) {
                dlMallocConsolidate(av);
            } else {
                bck = victim->bk;
                set_inuse_bit_at_offset(victim, nb);
                bin->bk = bck;
                bck->fd = bin;
                return chunk2mem(victim);
            }
        }
    } else {
        idx = largebin_index(nb);
        if (have_fastchunks(av)) {
            dlMallocConsolidate(av);
        }
    }

    for (;;) {
        while ((victim = unsorted_chunks(av)->bk) != unsorted_chunks(av)) {
            bck = victim->bk;
            size = chunksize(victim);

            if (in_smallbin_range(nb) && bck == unsorted_chunks(av) && victim == av->mpLastRemainder &&
                size > nb + MINSIZE) {
                // split the last remainder
                remainderSize = size - nb;
                remainder = chunk_at_offset(victim, nb);
                unsorted_chunks(av)->bk = unsorted_chunks(av)->fd = remainder;
                av->mpLastRemainder = remainder;
                remainder->bk = remainder->fd = unsorted_chunks(av);
                set_head(victim, nb | PREV_INUSE);
                set_head(remainder, remainderSize | PREV_INUSE);
                set_foot(remainder, remainderSize);
                return chunk2mem(victim);
            }

            unsorted_chunks(av)->bk = bck;
            bck->fd = unsorted_chunks(av);

            if (size == nb) {
                set_inuse_bit_at_offset(victim, size);
                return chunk2mem(victim);
            }

            // put the chunk into its bin
            if (in_smallbin_range(size)) {
                victimIndex = smallbin_index(size);
                bck = bin_at(av, victimIndex);
                fwd = bck->fd;
            } else {
                victimIndex = largebin_index(size);
                bck = bin_at(av, victimIndex);
                fwd = bck->fd;
                if (fwd != bck) {
                    size |= PREV_INUSE;
                    if (size <= bck->bk->size) {
                        fwd = bck;
                        bck = bck->bk;
                    } else {
                        while (size < fwd->size) {
                            fwd = fwd->fd;
                        }
                        bck = fwd->bk;
                    }
                }
            }
            mark_bin(av, victimIndex);
            victim->bk = bck;
            victim->fd = fwd;
            fwd->bk = victim;
            bck->fd = victim;
        }

        // a large request: the best fit of its own bin
        if (!in_smallbin_range(nb)) {
            bin = bin_at(av, idx);
            if ((victim = last(bin)) != bin && first(bin)->size >= nb) {
                while ((size = chunksize(victim)) < nb) {
                    victim = victim->bk;
                }
                remainderSize = size - nb;
                unlink(victim, bck, fwd);
                if (remainderSize < MINSIZE) {
                    set_inuse_bit_at_offset(victim, size);
                    return chunk2mem(victim);
                } else {
                    remainder = chunk_at_offset(victim, nb);
                    unsorted_chunks(av)->bk = unsorted_chunks(av)->fd = remainder;
                    remainder->bk = remainder->fd = unsorted_chunks(av);
                    set_head(victim, nb | PREV_INUSE);
                    set_head(remainder, remainderSize | PREV_INUSE);
                    set_foot(remainder, remainderSize);
                    return chunk2mem(victim);
                }
            }
        }

        // the next larger bin that has a chunk
        ++idx;
        bin = bin_at(av, idx);
        block = idx2block(idx);
        map = av->mBinMap[block];
        bit = idx2bit(idx);

        for (;;) {
            if (bit > map || bit == 0) {
                do {
                    if (++block >= 4) {
                        goto use_top;
                    }
                } while ((map = av->mBinMap[block]) == 0);
                bin = bin_at(av, (block << 5));
                bit = 1;
            }
            while ((bit & map) == 0) {
                bin = next_bin(bin);
                bit <<= 1;
            }
            victim = last(bin);
            if (victim == bin) {
                av->mBinMap[block] = map &= ~bit;
                bin = next_bin(bin);
                bit <<= 1;
            } else {
                size = chunksize(victim);
                remainderSize = size - nb;
                bck = victim->bk;
                bin->bk = bck;
                bck->fd = bin;
                if (remainderSize < MINSIZE) {
                    set_inuse_bit_at_offset(victim, size);
                    return chunk2mem(victim);
                } else {
                    remainder = chunk_at_offset(victim, nb);
                    unsorted_chunks(av)->bk = unsorted_chunks(av)->fd = remainder;
                    remainder->bk = remainder->fd = unsorted_chunks(av);
                    if (in_smallbin_range(nb)) {
                        av->mpLastRemainder = remainder;
                    }
                    set_head(victim, nb | PREV_INUSE);
                    set_head(remainder, remainderSize | PREV_INUSE);
                    set_foot(remainder, remainderSize);
                    return chunk2mem(victim);
                }
            }
        }

    use_top:
        victim = av->mpTop;
        size = chunksize(victim);
        if (size >= nb + MINSIZE) {
            remainderSize = size - nb;
            remainder = chunk_at_offset(victim, nb);
            av->mpTop = remainder;
            set_head(victim, nb | PREV_INUSE);
            set_head(remainder, remainderSize | PREV_INUSE);
            return chunk2mem(victim);
        } else if (have_fastchunks(av)) {
            dlMallocConsolidate(av);
            idx = smallbin_index(nb);
        } else {
            return sysMalloc(nb, av);
        }
    }
}

extern "C" void dlFree(void* memory) {
    sMallocState* av = gMallocState;
    sMallocChunk* p;
    u32 size;
    sMallocChunk** fb;
    sMallocChunk* nextChunk;
    u32 nextSize;
    u32 prevSize;
    int nextInUse;
    sMallocChunk* bck;
    sMallocChunk* fwd;

    if (memory != 0) {
        p = mem2chunk(memory);
        size = chunksize(p);
        if (size <= av->mMaxFast) {
            set_fastchunks(av);
            fb = &av->mFastBins[fastbin_index(size)];
            p->fd = *fb;
            *fb = p;
        } else if (!chunk_is_mmapped(p)) {
            nextChunk = chunk_at_offset(p, size);
            nextSize = chunksize(nextChunk);
            if (!prev_inuse(p)) {
                prevSize = p->prevSize;
                size += prevSize;
                p = (sMallocChunk*)((char*)p - prevSize);
                unlink(p, bck, fwd);
            }
            if (nextChunk != av->mpTop) {
                nextInUse = inuse_bit_at_offset(nextChunk, nextSize);
                set_head(nextChunk, nextSize);
                if (!nextInUse) {
                    unlink(nextChunk, bck, fwd);
                    size += nextSize;
                }
                bck = unsorted_chunks(av);
                fwd = bck->fd;
                p->bk = bck;
                p->fd = fwd;
                bck->fd = p;
                fwd->bk = p;
                set_head(p, size | PREV_INUSE);
                set_foot(p, size);
            } else {
                size += nextSize;
                set_head(p, size | PREV_INUSE);
                av->mpTop = p;
            }
            if (size >= FASTBIN_CONSOLIDATION_THRESHOLD) {
                if (have_fastchunks(av)) {
                    dlMallocConsolidate(av);
                }
                if (chunksize(av->mpTop) >= av->mTrimThreshold) {
                    dlMallocSystrim(av->mTopPad, av);
                }
            }
        }
    }
}

extern "C" void dlMallocConsolidate(sMallocState* av) {
    sMallocChunk** fb;
    sMallocChunk** maxfb;
    sMallocChunk* p;
    sMallocChunk* nextp;
    sMallocChunk* unsortedBin;
    sMallocChunk* firstUnsorted;
    u32 size;
    sMallocChunk* nextChunk;
    u32 nextSize;
    u32 prevSize;
    int nextInUse;
    sMallocChunk* bck;
    sMallocChunk* fwd;

    if (av->mMaxFast != 0) {
        clear_fastchunks(av);
        unsortedBin = unsorted_chunks(av);
        maxfb = &av->mFastBins[fastbin_index(av->mMaxFast)];
        fb = &av->mFastBins[0];
        do {
            if ((p = *fb) != 0) {
                *fb = 0;
                do {
                    nextp = p->fd;
                    size = p->size & ~PREV_INUSE;
                    nextChunk = chunk_at_offset(p, size);
                    nextSize = chunksize(nextChunk);
                    if (!prev_inuse(p)) {
                        prevSize = p->prevSize;
                        size += prevSize;
                        p = (sMallocChunk*)((char*)p - prevSize);
                        unlink(p, bck, fwd);
                    }
                    if (nextChunk != av->mpTop) {
                        nextInUse = inuse_bit_at_offset(nextChunk, nextSize);
                        set_head(nextChunk, nextSize);
                        if (!nextInUse) {
                            size += nextSize;
                            unlink(nextChunk, bck, fwd);
                        }
                        firstUnsorted = unsortedBin->fd;
                        unsortedBin->fd = p;
                        firstUnsorted->bk = p;
                        set_head(p, size | PREV_INUSE);
                        p->bk = unsortedBin;
                        p->fd = firstUnsorted;
                        set_foot(p, size);
                    } else {
                        size += nextSize;
                        set_head(p, size | PREV_INUSE);
                        av->mpTop = p;
                    }
                } while ((p = nextp) != 0);
            }
        } while (fb++ != maxfb);
    } else {
        // malloc_init_state
        for (int i = 1; i < 128; ++i) {
            bck = bin_at(av, i);
            bck->fd = bck->bk = bck;
        }
        av->mTopPad = 0;
        av->mMmapsMax = 0;
        av->mMmapThreshold = 0x20000;
        av->mTrimThreshold = 0x20000;
        av->mMaxFast = (av->mMaxFast & NONCONTIGUOUS_BIT) | DEFAULT_MXFAST | FASTCHUNKS_BIT;
        av->mpTop = unsorted_chunks(av);
        av->mPageSize = 16;
    }
}

extern "C" void* dlRealloc(void* oldMemory, u32 bytes) {
    sMallocState* av = gMallocState;
    u32 nb;
    sMallocChunk* oldp;
    u32 oldsize;
    sMallocChunk* newp;
    u32 newsize;
    void* newmem;
    sMallocChunk* next;
    sMallocChunk* remainder;
    u32 remainderSize;
    sMallocChunk* bck;
    sMallocChunk* fwd;

    if (bytes == 0) {
        dlFree(oldMemory);
        return 0;
    }
    if (oldMemory == 0) {
        return dlMalloc(bytes);
    }
    if (bytes >= (u32)-2 * MINSIZE) {
        errno = ENOMEM_CODE;
        return 0;
    }
    nb = request2size(bytes);

    oldp = mem2chunk(oldMemory);
    oldsize = chunksize(oldp);
    if (!chunk_is_mmapped(oldp)) {
        if (oldsize >= nb) {
            newp = oldp;
            newsize = oldsize;
        } else {
            next = chunk_at_offset(oldp, oldsize);
            if (next == av->mpTop && (newsize = oldsize + chunksize(next)) >= nb + MINSIZE) {
                // grow into the top
                set_head_size(oldp, nb);
                av->mpTop = chunk_at_offset(oldp, nb);
                set_head(av->mpTop, (newsize - nb) | PREV_INUSE);
                return chunk2mem(oldp);
            } else if (next != av->mpTop && !inuse(next) &&
                       (newsize = oldsize + chunksize(next)) >= nb) {
                // grow into the free chunk behind
                newp = oldp;
                unlink(next, bck, fwd);
            } else {
                newmem = dlMalloc(nb - MALLOC_ALIGN_MASK);
                if (newmem == 0) {
                    return 0;
                }
                newp = mem2chunk(newmem);
                newsize = chunksize(newp);
                if (newp == next) {
                    newsize += oldsize;
                    newp = oldp;
                } else {
                    // MALLOC_COPY of the old contents
                    u32 copyBytes = oldsize - 4;
                    u32 copyWords = copyBytes >> 2;
                    if (copyWords > 9) {
                        memcpy(newmem, oldMemory, copyBytes);
                    } else {
                        u32* src = (u32*)oldMemory;
                        u32* dst = (u32*)newmem;
                        dst[0] = src[0];
                        dst[1] = src[1];
                        dst[2] = src[2];
                        if (copyWords > 4) {
                            dst[3] = src[3];
                            dst[4] = src[4];
                            if (copyWords > 6) {
                                dst[5] = src[5];
                                dst[6] = src[6];
                                if (copyWords > 8) {
                                    dst[7] = src[7];
                                    dst[8] = src[8];
                                }
                            }
                        }
                    }
                    dlFree(oldMemory);
                    return chunk2mem(newp);
                }
            }
        }

        // give back what is more than the request
        remainderSize = newsize - nb;
        if (remainderSize < MINSIZE) {
            set_head_size(newp, newsize);
            set_inuse_bit_at_offset(newp, newsize);
        } else {
            remainder = chunk_at_offset(newp, nb);
            set_head_size(newp, nb);
            set_head(remainder, remainderSize | PREV_INUSE);
            set_inuse_bit_at_offset(remainder, remainderSize);
            dlFree(chunk2mem(remainder));
        }
        return chunk2mem(newp);
    }
    errno = ENOMEM_CODE;
    return 0;
}

extern "C" void* dlMemalign(u32 alignment, u32 bytes) {
    u32 nb;
    char* m;
    sMallocChunk* p;
    char* brk;
    sMallocChunk* newp;
    u32 newsize;
    u32 leadsize;
    u32 size;
    sMallocChunk* remainder;
    u32 remainderSize;

    if (alignment <= 16) {
        return dlMalloc(bytes);
    }
    if (alignment < MINSIZE) {
        alignment = MINSIZE;
    }
    if ((alignment & (alignment - 1)) != 0) {
        u32 a = 32;
        while (a < alignment) {
            a <<= 1;
        }
        alignment = a;
    }
    if (bytes >= (u32)-2 * MINSIZE) {
        errno = ENOMEM_CODE;
        return 0;
    }
    nb = request2size(bytes);

    m = (char*)dlMalloc(nb + alignment + MINSIZE);
    if (m == 0) {
        return 0;
    }
    p = mem2chunk(m);
    if (((u32)m % alignment) != 0) {
        // give the lead back, use the aligned rest
        brk = (char*)mem2chunk(((u32)(m + alignment - 1)) & -(int)alignment);
        if ((u32)(brk - (char*)p) < MINSIZE) {
            brk += alignment;
        }
        newp = (sMallocChunk*)brk;
        leadsize = brk - (char*)p;
        newsize = chunksize(p) - leadsize;
        if (chunk_is_mmapped(p)) {
            newp->prevSize = p->prevSize + leadsize;
            set_head(newp, newsize | 2u);
            return chunk2mem(newp);
        }
        set_head(newp, newsize | PREV_INUSE);
        set_inuse_bit_at_offset(newp, newsize);
        set_head_size(p, leadsize);
        dlFree(chunk2mem(p));
        p = newp;
    }
    if (!chunk_is_mmapped(p)) {
        size = chunksize(p);
        if (size > nb + MINSIZE) {
            remainderSize = size - nb;
            remainder = chunk_at_offset(p, nb);
            set_head(remainder, remainderSize | PREV_INUSE);
            set_head_size(p, nb);
            dlFree(chunk2mem(remainder));
        }
    }
    return chunk2mem(p);
}

extern "C" u32 dlMallocUsableSize(void* memory) {
    if (memory != 0) {
        sMallocChunk* chunk = (sMallocChunk*)((char*)memory - 8);
        if (chunk->size & 2) {
            return (chunk->size & ~3) - 8;
        }
        sMallocChunk* next = (sMallocChunk*)((char*)chunk + (chunk->size & ~1));
        if (next->size & 1) {
            return (chunk->size & ~3) - 4;
        }
    }
    return 0;
}
