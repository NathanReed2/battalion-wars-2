#line 1
#ifndef RVL_SDK_PAD_H
#define RVL_SDK_PAD_H
#include <types.h>
#ifdef __cplusplus
extern "C" {
#endif

extern u32 __PADSpec;

typedef enum {
    PAD_BUTTON_LEFT = (1 << 0),
    PAD_BUTTON_RIGHT = (1 << 1),
    PAD_BUTTON_DOWN = (1 << 2),
    PAD_BUTTON_UP = (1 << 3),

    PAD_BUTTON_A = (1 << 8),
    PAD_BUTTON_B = (1 << 9),
    PAD_BUTTON_X = (1 << 10),
    PAD_BUTTON_Y = (1 << 11),

    PAD_BUTTON_L = (1 << 6),
    PAD_BUTTON_R = (1 << 5),
    PAD_BUTTON_Z = (1 << 4),

    PAD_BUTTON_START = (1 << 12),
} PADButton;

/* Alternative button names (the same bits as PAD_BUTTON_Z/R/L/START). */
#define PAD_TRIGGER_Z    (1 << 4)
#define PAD_TRIGGER_R    (1 << 5)
#define PAD_TRIGGER_L    (1 << 6)
#define PAD_BUTTON_MENU  (1 << 12)

/* Error codes, PADStatus, PADClampRegion and the callback type. */
#define PAD_ERR_NONE           0
#define PAD_ERR_NO_CONTROLLER -1
#define PAD_ERR_NOT_READY     -2
#define PAD_ERR_TRANSFER      -3

#define RES_WIRELESS_LITE 0x40000

typedef struct PADStatus {
  u16 button;
  s8 stickX;
  s8 stickY;
  s8 substickX;
  s8 substickY;
  u8 triggerLeft;
  u8 triggerRight;
  u8 analogA;
  u8 analogB;
  s8 err;
} PADStatus;

typedef struct PADClampRegion {
    u8 minTrigger;
    u8 maxTrigger;
    s8 minStick;
    s8 maxStick;
    s8 xyStick;
    s8 minSubstick;
    s8 maxSubstick;
    s8 xySubstick;
    s8 radStick;
    s8 radSubstick;
} PADClampRegion;

typedef void (*PADSamplingCallback)(void);

typedef enum {
    PAD_FLAG_NO_RECALIBRATE = (1 << 6),
} PADFlag;

/* Pad and Padclamp prototypes. */
int PADReset(u32 mask);
BOOL PADRecalibrate(u32 mask);
BOOL PADInit();
u32 PADRead(PADStatus* status);
void PADSetSamplingRate(u32 msec);
void __PADTestSamplingRate(u32 tvmode);
void PADControlAllMotors(const u32* commandArray);
void PADControlMotor(s32 chan, u32 command);
void PADSetSpec(u32 spec);
u32 PADGetSpec();
int PADGetType(s32 chan, u32* type);
BOOL PADSync(void);
void PADSetAnalogMode(u32 mode);
BOOL __PADDisableRecalibration(BOOL disable);
BOOL PADIsBarrel(s32 chan);

PADSamplingCallback PADSetSamplingCallback(PADSamplingCallback callback);

void PADClamp(PADStatus* status);
void PADClampCircle(PADStatus* status);

/* Controller specs, motor commands, channel bits. */
#define PAD_SPEC_0 0
#define PAD_SPEC_1 1
#define PAD_SPEC_2 2
#define PAD_SPEC_3 3
#define PAD_SPEC_4 4
#define PAD_SPEC_5 5

#define PAD_MOTOR_STOP      0
#define PAD_MOTOR_RUMBLE    1
#define PAD_MOTOR_STOP_HARD 2

#define PAD_CHAN0_BIT 0x80000000
#define PAD_CHAN1_BIT 0x40000000
#define PAD_CHAN2_BIT 0x20000000
#define PAD_CHAN3_BIT 0x10000000

#define PAD_MAX_CONTROLLERS     4

#ifdef __cplusplus
}
#endif
#endif
