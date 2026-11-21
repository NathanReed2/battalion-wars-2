// Calls into the network libraries.
// No structs: pointers are void*.
#ifndef GAME_NET_SDK_CALLS_H
#define GAME_NET_SDK_CALLS_H

#include "game/gtypes.h"
#include "game/net/dwc_types.h"
#include "game/net/os_types.h"
#include "revolution/NET/NETStartup.h"
#include "revolution/OS.h"
// SO.h is not included: it pulls in a large static table.
#define RVL_SDK_VF_PF_CP932_H
#include "revolution/SO.h"

extern "C" {
void __register_global_object(void* object, void* destructor, void* registration);
int OSGetThreadPriority(OSThread* thread);
int DWC_GetLastErrorEx(int* code, int* type); // last DWC error: code, type (non-zero if any)
void DWC_ClearError(); // clears the last error
void DWC_SetReportLevel(int mask);
int DWC_Printf(int level, const char* format, ...);    // debug print
int DWC_SetOwnStatusString(const char* statusText);                // publishes the own status string
int DWC_CanChangeFriendList(void);                       // state query behind IsOkToChangeFriends
void DWC_DeleteBuddyFriendData(void* friendKey);                      // clears a friend key
void DWC_SetBuddyFriendCallback(void* callback, void* param);
int DWC_InitFriendsMatch(u32* match, void* userData, int productId, const char* gameName, const char* secretKey, int sendBufSize, int recvBufSize, void* friendList, int friendListLen);
void DWC_ShutdownFriendsMatch(void);                                 // stops a running connect
void DWC_ProcessFriendsMatch(void);                                 // one step of the DWC matching state machine
int DWC_LoginAsync(void* inGameName, int prefix, void (*callback)(int, int, void*), void* param);
int DWC_UpdateServersAsync(const char* playerName, void (*callback)(int, int, void*), void* param, void* onFriendStatus, void* friendParam, void* onDelete, void* deleteParam);
int DWC_ConnectToAnybodyAsync(u8 numEntry, const char* filter, DWCMatchedCallback matched, void* matchedParam, DWCEvalPlayerCallback eval, void* evalParam);
int DWC_ConnectToFriendsAsync(const u8* friendList, int friendCount, u8 numEntry, int distantFriend, DWCMatchedCallback matched, void* matchedParam, DWCEvalPlayerCallback eval, void* evalParam);
void DWC_SetConnectionClosedCallback(void (*callback)(int, int, int, int, int, void*), void* param); // connection-closed callback
void DWC_CloseConnectionHard(int aid); // closes the connection to one AID
void DWC_CloseConnectionHardBitmap(const u32* aidMask); // act on a mask of AIDs
int DWC_GetNumConnectionHost(void);
u8 DWC_GetMyAID(void);
int DWC_IsValidAID(u8 aid);
void DWC_CancelMatching(void);                                 // clears the match keys
int DWC_AddMatchKeyInt(u8 index, const char* key, const int* valueSrc);
int DWC_AddMatchKeyString(u8 index, const char* key, const char* valueSrc);
int DWC_GetMatchIntValue(int index, const char* key, int defaultValue);
const char* DWC_GetMatchStringValue(int index, const char* key, const char* defaultValue);
int DWC_SendUnreliable(u8 aid, const void* data, u32 size); // send to one AID
void DWC_SetRecvBuffer(u8 aid, void* buffer, int size);
void DWC_SetUserSendCallback(void (*callback)());
void DWC_SetUserRecvCallback(void (*callback)(int, const void*, u32)); // receive callback
void DWC_SetUserRecvTimeoutCallback(void (*callback)(int));
void DWC_SetRecvTimeoutTime(u8 aid, u32 timeout);
int DWC_CheckFriendKey(const void* userData, u64 id);          // is this friend id acceptable
int DWC_IsValidFriendData(const void* friendKey);                 // the slot holds a friend
void DWC_CreateUserData(void* userData);
int DWC_CheckUserData(void* userData);
int DWC_CheckDirtyFlag(const void* userData);                  // user data dirty flag
void DWC_ClearDirtyFlag(void* userData);                       // clears the user data dirty flag
u64 DWC_CreateFriendKey(const void* userData);                  // own friend id
void DWC_CreateFriendKeyToken(void* outFriendKey, u64 id);           // friend key from an id
int DWC_IsEqualFriendData(const void* keyA, const void* keyB);    // friend keys equal
void DWC_ReportUserData(void* userData);
}

#endif
