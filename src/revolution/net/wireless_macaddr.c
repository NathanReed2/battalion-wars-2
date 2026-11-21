#line 1
#define PACKED
#include <revolution/NCD.h>
#include <revolution/NET_fwd.h>

int NETGetWirelessMacAddress(void* data)
{
    return NCDiGetWirelessMacAddress(data);
}
