// The register of the cursor's pages: the entries of every unit
// that can be listed, a spare set of entries, and the pages built from page sources. A page keeps the units its source takes.
#ifndef GAME_CPAGEMANAGER_H
#define GAME_CPAGEMANAGER_H

#include "game/net/cPageEntryFixedPoolList.h"
#include "game/net/cPageFixedPoolList.h"

class cPageItem;
class cPageSource;
class cPage;
class cPageRef;
class cPageEntryRing;

class cPageManager {
public:
    cPageManager();
    void collect();                                             // gives back the pages no one holds
    void destroyPage(cPage*);
    void addItem(cPageItem*);                                   // lists a unit
    void removeItem(cPageItem*);
    void shutdown();
    cPageRef createPage(cPageSource*, cPageRef*);   // the units the source takes, from the parent page or all
    void sortPage(cPageEntryRing*, cPageSource*);

  cPageEntryFixedPoolList mItems;                 // 300 entries, one per listed unit
  cPageEntryFixedPoolList mSpare;                 // 400 entries for the pages
  cPageFixedPoolList mPages;                 // 32 pages

private:
    void releaseUnused();
};

#endif
