// NxQuickSort: the foundation's in-place quicksort of [start, end] (both inclusive), pivot at a quarter of the range;
// recurses on the left part and loops on the right one.
#ifndef PHYSX_NXQUICKSORT_H
#define PHYSX_NXQUICKSORT_H

template <class Sortable, class Predicate>
inline void NxQuickSort(Sortable* start, Sortable* end)
{
    Predicate p;
    Sortable* i;
    Sortable* j;
    Sortable m;

    do {
        i = start;
        j = end;
        m = *(i + ((j - i) >> 2));
        while (i <= j) {
            while (p(*i, m)) {
                i++;
            }
            while (p(m, *j)) {
                j--;
            }
            if (i <= j) {
                if (i != j) {
                    Sortable k = *i;
                    *i = *j;
                    *j = k;
                }
                i++;
                j--;
            }
        }
        if (start < j) {
            NxQuickSort<Sortable, Predicate>(start, j);
        }
        start = i;
    } while (i < end);
}

#endif
