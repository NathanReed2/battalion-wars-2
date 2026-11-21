// A call into the settings code that the vehicle physics needs without the rest of settings_calls.h (which declares
// unitIsCommandedByLocalPlayer with other parameter types than physics_calls.h); settings_calls.h includes this header.
#ifndef GAME_NET_RELATION_CALLS_H
#define GAME_NET_RELATION_CALLS_H

class cNetObject;

extern "C" {
int padIsDevType3(void* handle);
}

#endif
