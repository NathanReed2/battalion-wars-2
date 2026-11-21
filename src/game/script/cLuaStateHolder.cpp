// The Lua state holder cLuaStateHolder (script loading).
#include "game/cLuaStateHolder.h"
#include "game/lua_api.h"

cLuaStateHolder::cLuaStateHolder(lua_State* L) {
    mL = L;
}

lua_State* cLuaStateHolder::takeState() {
    lua_State* L = mL;
    if (L) {
        mL = 0;
    }
    return L;
}

// the buffer lua_load reads from, in chunks of up to 0x1400 bytes
struct sLuaBuffer {
  const char* mName;
  const char* mData;
  u32 mSize;
};

extern "C" int luaLoadBuffer(cLuaStateHolder& holder, const void* data, u32 size, const char* name, int* result) {
    if (!holder.mL) {
        return 1;
    }
    sLuaBuffer buffer;
    buffer.mName = name;
    buffer.mData = (const char*)data;
    buffer.mSize = size;
    int status = lua_load(holder.mL, luaReadBufferChunk, &buffer, name);
    if (result) {
        *result = status;
    }
    if (status == 0) {
        return 0;
    }
    return 2;
}

extern "C" const char* luaReadBufferChunk(lua_State* L, void* userData, unsigned long* size) {
    sLuaBuffer* buffer = (sLuaBuffer*)userData;
    if (buffer->mSize == 0) {
        return 0;
    }
    const char* chunk = buffer->mData;
    if (buffer->mSize < 0x1400) {
        *size = buffer->mSize;
    } else {
        *size = 0x1400;
    }
    buffer->mData = chunk + *size;
    buffer->mSize -= *size;
    return chunk;
}

void cLuaStateHolder::reportError(const char* name, bool pop) {
    lua_tostring(mL, -1);
    if (pop) {
        lua_settop(mL, -2);
    }
}
