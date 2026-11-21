// ReadWriteMutex.cpp: the read-write lock.

#include "physx/ReadWriteMutex.h"

ReadWriteMutex::ReadWriteMutex()
    : mApiLock(0)
{
    mWriteLock = 0;
}

ReadWriteMutex::~ReadWriteMutex()
{
}

