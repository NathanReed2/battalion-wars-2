#line 1
#ifndef _REVOLUTION_MIX_H_
#define _REVOLUTION_MIX_H_

#include <revolution/types.h>
#include <revolution/AX.h>

#ifdef __cplusplus
extern "C"
{
#endif

#define MIX_SOUND_MODE_MONO     0
#define MIX_SOUND_MODE_STEREO   1
#define MIX_SOUND_MODE_SURROUND 2
#define MIX_SOUND_MODE_DPL2     3

    typedef struct MIXChannel
    {
  AXVPB* axvpb;
  u32 mode;
  int input;
  int auxA;
  int auxB;
  int auxC;
  int pan;
  int span;
  int fader;
  int l;
  int r;
  int f;
  int b;
  int l1;
  int r1;
  u16 v;
  u16 v1;
  u16 vL;
  u16 vL1;
  u16 vR;
  u16 vR1;
  u16 vS;
  u16 vS1;
  u16 vAL;
  u16 vAL1;
  u16 vAR;
  u16 vAR1;
  u16 vAS;
  u16 vAS1;
  u16 vBL;
  u16 vBL1;
  u16 vBR;
  u16 vBR1;
  u16 vBS;
  u16 vBS1;
  u16 vCL;
  u16 vCL1;
  u16 vCR;
  u16 vCR1;
  u16 vCS;
  u16 vCS1;
    } MIXChannel;

    void MIXInit(void);
    void MIXSetSoundMode(u32 mode);
    void MIXInitChannel(AXVPB* axvpb, u32 mode, int input, int auxA, int auxB, int auxC,
        int pan, int span, int fader);
    void MIXReleaseChannel(AXVPB* axvpb);
    void MIXSetInput(AXVPB* p, int dB);
    void MIXSetAuxA(AXVPB* p, int dB);
    void MIXSetAuxB(AXVPB* p, int dB);
    void MIXSetFader(AXVPB* p, int dB);
    void MIXSetPan(AXVPB* p, int pan);
    void MIXSetSPan(AXVPB* p, int span);
    void MIXUpdateSettings(void);

    void MIXRmtSetVolumes(AXVPB* p, u32 mode, int main0, int main1, int main2, int main3,
        int aux0, int aux1, int aux2, int aux3);
    void MIXRmtSetFader(AXVPB* p, int channelIndex, int fader);

#ifdef __cplusplus
}
#endif

#endif
