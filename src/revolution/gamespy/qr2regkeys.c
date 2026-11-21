#line 1

#include "qr2regkeys.h"

#include "../common/gsDebug.h"

#ifdef __CWCC__ // CodeWarrior requires prototypes
void qr2_register_keyW(int keyid, const unsigned short* key);
void qr2_register_keyA(int keyid, const char* key);
#endif

const char* qr2_registered_key_list[MAX_REGISTERED_KEYS] = {
    "",              // 0 is reserved
    "hostname",
    "gamename",
    "gamever",
    "hostport",
    "mapname",
    "gametype",
    "gamevariant",
    "numplayers",
    "numteams",
    "maxplayers",
    "gamemode",
    "teamplay",
    "fraglimit",
    "teamfraglimit",
    "timeelapsed",
    "timelimit",
    "roundtime",
    "roundelapsed",
    "password",
    "groupid",
    "player_",
    "score_",
    "skill_",
    "ping_",
    "team_",
    "deaths_",
    "pid_",
    "team_t",
    "score_t",
    "nn_groupid",
};

void qr2_register_keyA(int keyid, const char* key) {
  gsDebugFormat(GSIDebugCat_QR2, GSIDebugType_Misc, GSIDebugLevel_StackTrace,
                "qr2_register_keyA()\r\n");

  // Verify the key range
  if (keyid < NUM_RESERVED_KEYS || keyid > MAX_REGISTERED_KEYS) {
    gsDebugFormat(GSIDebugCat_QR2, GSIDebugType_Misc, GSIDebugLevel_WarmError,
                  "Attempted to register invalid key %d - %s\r\n", keyid, key);
    return;
  }

  gsDebugFormat(GSIDebugCat_QR2, GSIDebugType_Misc, GSIDebugLevel_Comment,
                "Registered key %d - %s\r\n", keyid, key);

  qr2_registered_key_list[keyid] = key;
}
