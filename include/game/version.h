#ifndef GAME_VERSION_H
#define GAME_VERSION_H

// The disc a build is for (configure.py --version passes BUILD_VERSION), in build order: the later builds keep the
// earlier ones' fixes, so a fix reads `BUILD_VERSION >= BW2_EU` and a regional difference `BUILD_VERSION == BW2_JP`.
#define BW2_US 0   // RBWE01, built Sep  7 2007
#define BW2_EU 1   // RBWP01, Oct 18 2007
#define BW2_JP 2   // RBWJ01 (Totsugeki!! Famicom Wars VS), Dec 17 2007

#ifndef BUILD_VERSION
#define BUILD_VERSION BW2_US
#endif

#endif
