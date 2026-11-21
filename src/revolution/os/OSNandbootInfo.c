#line 1
#include <revolution/OS/OSNandbootinfo.h>
#include <revolution/NAND.h>
#include <string.h>

static u32 CheckSum(OSNandbootInfo* info) {
    u32 *ptr, i, sum;

    ptr = (u32*)&(info->ArgOffset);
    sum = 0;
    for (i = 0; i < (sizeof(OSNandbootInfo) - 4) / 4; i++)
    {
        sum = sum + *ptr;
        ptr++;
    }

    return sum;
}

BOOL __OSCreateNandbootInfo(void) {
    NANDStatus status;
    s32 result;

    result = NANDPrivateGetStatus("/shared2/sys/NANDBOOTINFO", &status);
    if (result == 0 && status.permission == 0x3F) {
        return TRUE;
    }
    else if (result == 0 && status.permission != 0x3F) {
        result = NANDPrivateDelete("/shared2/sys/NANDBOOTINFO");

        if (result != 0) {
            return FALSE;
        }
    }
    else if (result == -12) {

    }
    else {
        return FALSE;
    }

    result = NANDPrivateCreate("/shared2/sys/NANDBOOTINFO", 63, 0);

    if (result != 0) {
        return FALSE;
    }

    return TRUE;
}

BOOL __OSWriteNandbootInfo(OSNandbootInfo *info) {
    NANDFileInfo fileInfo;
    s32 result;
    info->CheckSum = CheckSum(info);
    result = NANDPrivateOpen("/shared2/sys/NANDBOOTINFO", &fileInfo, 2);

    if (result == 0) {
        result = NANDWrite(&fileInfo, info, sizeof(OSNandbootInfo));

        if (result != sizeof(OSNandbootInfo)) {
            NANDClose(&fileInfo);
            return FALSE;
        }

        result = NANDClose(&fileInfo);
        if (result != 0) {
            return FALSE;
        }
    }
    else {
        return FALSE;
    }

    return TRUE;
}

BOOL __OSReadNandbootInfo(OSNandbootInfo *info) {
    NANDFileInfo fileInfo;
    s32 result;

    result = NANDPrivateOpen("/shared2/sys/NANDBOOTINFO", &fileInfo, 1);
    if (result == 0) {
        result = NANDRead(&fileInfo, info, sizeof(OSNandbootInfo));
        NANDClose(&fileInfo);
        if (result != sizeof(OSNandbootInfo)) {
            memset(info, 0, sizeof(OSNandbootInfo));
            return FALSE;
        }
    }
    else {
        memset(info, 0, sizeof(OSNandbootInfo));
        return FALSE;
    }

    if (info->CheckSum != CheckSum(info)) {
        memset(info, 0, sizeof(OSNandbootInfo));
        return FALSE;
    }

    return TRUE;
}
