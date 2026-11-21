// A handler node that calls a member function of T with the message (cMsgHandler's inline form, written by the classes that
// register handlers in their static initialisers), and the shared type-id counter of the message classes.
#ifndef GAME_NET_CMSGNODE_H
#define GAME_NET_CMSGNODE_H

#include "game/gtypes.h"
#include "game/net/cMsgHandler.h"
#include "game/net/cNetObjectMessage.h"           // gNetTypeCounter

template <class T, class M>
class cMsgNode : public cMsgHandler {
public:
    typedef bool (T::*tHandler)(M* msg);
    cMsgNode(cMsgClassId& list, s32 typeId, tHandler handler) : cMsgHandler(typeId), mHandler(handler) {
        msgClassPushHandler(&list, this);
    }
    inline cMsgNode(cMsgClassId&, tHandler);                // takes the type id from M itself
    virtual bool invoke(cMsgTarget* target, void* msg) {
        return (((T*)target)->*mHandler)((M*)msg);      // the handler's result is passed through
    }

  tHandler mHandler;
};

// MSG_HANDLER(T, M, fn): T's handler of message M, declared in T's class with a link to its node (a static
// cMsgNode<T, M>).
#define MSG_HANDLER(T, M, fn) \
    bool fn(M* msg);          \
    static cMsgHandler* fn##Node(cMsgNode<T, M>& node) { return &node; }

// The type id of a message class: assigned on first use from a shared counter (the statics live with the message).
inline s32 getMsgTypeId(s8& initialised, s32& id) {
    if (!initialised) {
        initialised = 1;
        id = ++gNetTypeCounter;
    }
    return id;
}

#endif
