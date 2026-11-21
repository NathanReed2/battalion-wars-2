// DWC callback types (the arguments the library passes)
#ifndef GAME_NET_DWC_TYPES_H
#define GAME_NET_DWC_TYPES_H

// Matched callback: error, cancel, self, isServer, index, param
typedef void (*DWCMatchedCallback)(int error, int cancel, int self, int isServer, int index, void* param);
// Candidate evaluation callback: the score of the candidate at index
typedef int (*DWCEvalPlayerCallback)(int index, void* param);

#endif
