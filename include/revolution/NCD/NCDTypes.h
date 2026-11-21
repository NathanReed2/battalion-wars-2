#line 1
#ifndef REVOLUTION_NCD_TYPES_H
#define REVOLUTION_NCD_TYPES_H

#include <revolution/types.h>

typedef s32 NCDErr;

enum {
    NCD_MODE_NONE = 0,
    NCD_MODE_WEP40,
    NCD_MODE_WEP104,
    NCD_MODE_INVALID3,
    NCD_MODE_WPA_PSK_TKIP,
    NCD_MODE_WPA2_PSK_TKIP,
    NCD_MODE_WPA_PSK_AES,
};
enum {
    NCD_LINKSTATUS_WIRED = 3,
};

enum {
    NCD_RESULT_SUCCESS = 0,
    NCD_RESULT_4 = -4,
    NCD_RESULT_INPROGRESS = -8,
};

enum {
    NCD_NWC24_PERMISSION_NONE = 0,
    NCD_NWC24_PERMISSION_SEND_MAIL = 1,
    NCD_NWC24_PERMISSION_RECEIVE_MAIL = 2,
    NCD_NWC24_PERMISSION_MESSAGE = (NCD_NWC24_PERMISSION_RECEIVE_MAIL | NCD_NWC24_PERMISSION_SEND_MAIL),
    NCD_NWC24_PERMISSION_DOWNLOAD = 4,
    NCD_NWC24_PERMISSION_ALL = 7
};

#define NCD_MAC_ADDRESS_LENGTH 6

#define NCD_CONNECT_TEST_FLAG 5
#define NCD_DHCP_FLAG 1
#define NCD_DNS_FLAG 2

typedef struct NCDProxyServerProfile {
    u8 mode;
    u8 authType;
    u8 reserved[2];

    char server[256];
    u16 port;

    char username[33];
    char password[33];
} PACKED NCDProxyServerProfile;

typedef struct NCDProxyProfile {
    NCDProxyServerProfile http;
    NCDProxyServerProfile ssl;

    struct {
        u32 isEnabled;
        char servers[1024];
    } noProxy;

    struct {
        u32 isEnabled;
        u32 isAutomaticEnabled;
        char automatic[256];
    } browser;
} PACKED NCDProxyProfile;

typedef struct NCDIpAdjustProfile {
    s32 maxTransferUnit;
    s32 tcpRetransTimeout;
    s32 dhcpRetransCount;
} NCDIpAdjustProfile;

typedef struct NCDIpProfile {
    u8 addr[4];
    u8 netmask[4];
    u8 gateway[4];
    u8 dns1[4];
    u8 dns2[4];
} NCDIpProfile;

typedef struct NCDIpConfig {
    BOOL useDhcp;
    BOOL useProxy;

    NCDIpProfile ip;

    NCDIpAdjustProfile adjust;
    NCDProxyProfile proxy;
} NCDIpConfig;

typedef struct NCDWiredProfile {
    u8 reserved[4];
} NCDWiredProfile;

typedef struct NCDPrivacy {
    u16 mode;
    u8 reserved[2];
    union {
        struct {
            u16 keyId;
            union {
                u16 option;
                u8 reserved[2];
            };
            u8 key[4][5];
        } wep40;
        struct {
            u16 keyId;
            union {
                u16 option;
                u8 reserved[2];
            };
            u8 key[4][13];
        } wep104;
        struct {
            u16 keyLen;
            u8 reserved[2];
            u8 key[64];
        } tkip;
        struct {
            u16 keyLen;
            u8 reserved[2];
            u8 key[64];
        } aes;
    };
} PACKED NCDPrivacy;

typedef struct NCDApConfig {
    u8 ssid[32];
    u16 ssidLength;

    u8 reserved[2];

    NCDPrivacy privacy;
} PACKED NCDApConfig;

typedef struct NCDRakuApConfig {
    NCDApConfig cfg;
    u32 reserved;
} NCDRakuApConfig;

typedef struct NCDUsbapConfig {
    u16 nickname[11];
    u8 reserved[2];
} PACKED NCDUsbapConfig;

typedef struct NCDAossConfig {
    struct {
        u8 ssid[32];
        u16 ssidLength;
        u16 keyId;
        u8 key[4][5];
    } wep40;
    struct {
        u8 ssid[32];
        u16 ssidLength;
        u16 keyId;
        u8 key[4][13];
    } wep104;
    struct {
        u8 ssid[32];
        u16 ssidLength;
        u16 keyLen;
        u8 key[64];
    } tkip;
    struct {
        u8 ssid[32];
        u16 ssidLength;
        u16 keyLen;
        u8 key[64];
    } aes;
} PACKED NCDAossConfig;

typedef struct NCDWirelessProfile {
    u16 rateset;
    u8 configMethod;
    u8 retryLimit;
    union {
        NCDApConfig manual;
        NCDUsbapConfig usbap;
        NCDAossConfig aoss;
        NCDApConfig rakuraku;
    } config;
} PACKED NCDWirelessProfile;

typedef struct NCDIfConfig {
    u8 selectedMedia;
    u8 linkTimeout;
    union {
        NCDWiredProfile wired;
        NCDWirelessProfile wireless;
    } netif;
} NCDIfConfig;

typedef struct NCDProfile {
    u8 flags;
    u8 reserved[3];
    NCDIpProfile ip;
    NCDIpAdjustProfile adjust;
    NCDProxyProfile proxy;
    union {
        NCDWiredProfile wired;
        NCDWirelessProfile wireless;
    } netif;
} NCDProfile;

typedef struct NCDConfig {
    u32 version;
    u8 selectedMedia;
    u8 nwc24Permission;
    u8 linkTimeout;
    u8 reserved[1];
    NCDProfile profiles[3];
} PACKED NCDConfig;

#endif  // REVOLUTION_NCD_TYPES_H
