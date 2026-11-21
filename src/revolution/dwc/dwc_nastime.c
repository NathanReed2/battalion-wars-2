#line 1
#include <dwc/dwc_auth_interface.h>
#include <dwc/dwc_nastime.h>
#include <dwc/dwc_nonport.h>
#include <dwc/dwc_memfunc.h>

#include <time.h>

DWCIngamesnCheckResult DWC_GetIngamesnCheckResult(void)
{
    return (DWCIngamesnCheckResult)DWCi_Auth_GetIngamesnCheckResult();
}

// DWCi_CfReset: frees the list (next pointer at +0x18) with DWC_ALLOCTYPE_OPTION_CF (11) and returns 0.
typedef struct DWCiCfNode {
    u8 pad_00[0x18];
    struct DWCiCfNode* next; // at 0x18
} DWCiCfNode;

static DWCiCfNode* sCfList;

int DWCi_CfReset(void)
{
    DWCiCfNode* node = sCfList;
    DWCiCfNode* next;

    while (node != NULL)
    {
        next = node->next;
        DWC_Free(DWC_ALLOCTYPE_OPTION_CF, node, 0);
        sCfList = next;
        node = next;
    }

    return 0;
}

BOOL DWC_GetDateTime(DWCDate* date, DWCTime* time)
{
    s64 diff;
    s64 localsec = DWCi_Np_GetTimeInSeconds();
    BOOL result = DWCi_Auth_GetServerTimeOffsetInSeconds(&diff);
    struct tm* tm;

    if (result)
    {
        localsec += diff;
    }

    tm = DWCi_Np_SecondsToCalendarTime(&localsec);
    date->year = tm->tm_year + 1900;
    date->month = tm->tm_mon;
    date->mday = tm->tm_mday;
    date->yday = tm->tm_yday;
    date->wday = tm->tm_wday;
    time->hour = tm->tm_hour;
    time->min = tm->tm_min;
    time->sec = tm->tm_sec;
    time->msec = 0;
    time->usec = 0;
    return result;
}
