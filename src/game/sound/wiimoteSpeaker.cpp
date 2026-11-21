// The Wii remote speaker.
#include "game/cStreamPlayer.h"
#include "game/cStereoAdpcmStream.h"
#include "game/cMonoAdpcmStream.h"
#include "game/cSampleLoader.h"
#include "game/cVariationFileProvider.h"
#include "game/cMusicPlaylist.h"
#include "game/cStreamLists.h"
#include "game/cPoolSort.h"
#include "game/sAdpcmVoice.h"
#include "game/sAllocHeader.h"
#include "game/gamefile_calls.h"
#include "game/cStreamingBufferAllocation.h"
#include "game/cStreamedAudioPlayerBase.h"
#include "game/net/game_calls.h"
#include "game/net/os_types.h"
#include "game/net/libc.h"
#include "game/engine_core_calls.h"
#include "game/frame_time.h"
#include "revolution/AX.h"
#include "revolution/MIX.h"
#include "revolution/OS.h"
#include "revolution/WENC.h"
#include "revolution/WPAD.h"
#include "game/gameLoop_calls.h"
#include "game/sHeapArena.h"
#include "game/wiimoteSpeaker.h"
#include "game/soundEngine.h"

int operator==(const cFxStringBuf& a, const cFxStringBuf& b);

// OSNanosecondsToTicks of the SDK (revolution/OS/OSTime.h)
#define NANOSECONDS_TO_TICKS(nsec) (((nsec) * (OS_TIMER_CLOCK / 125000)) / 8000)

// The AX voice function the SDK headers do not declare.
extern "C" {
void AXSetVoiceRmtOn(AXVPB* vpb, u16 on);
struct WENCInfo;
}

// This unit's functions, for the ones that come before their definition.
extern "C" {
static inline void wiimote_speaker_stop();
}

int gWiimoteSpeakerHomeMode[2] = {3, 0};
int gWiimoteSpeakerMuteState;
u32 gWiimoteSpeakerRetryDelayTicks = (OS_TIMER_CLOCK / 1000) * 50;
// The speaker's data, one object each.
u8 gSpeakerStreamAlarm[0x30];              // the stream alarm (an OSAlarm)
u8 gSpeakerWencInfos[4][0x20];           // the WENCInfo (SDK wenc.h) of each speaker
volatile int gSpeakerStates[4];       // the state of each speaker; the alarm and WPAD callbacks change it
u8 gSpeakerRetryAlarm[0x30];              // the retry alarm (an OSAlarm)
s16 gSpeakerSampleBlocks[4][0x28];          // the samples of the block being collected for each speaker
int gSpeakerSampleCounts[4];                // how many of them are there

extern "C" void wiimoteSpeakerRouteVoice(AXVPB* voice, int channel, f32 volume) {
    if (wiimoteSpeakerIsPlaying(channel) && (u32)channel < 4) {
        int level = soundVolumeToTenthsDB(volume);
        MIXRmtSetVolumes(voice, 0, level, level, level, level, -960, -960, -960, -960);
        AXSetVoiceRmtOn(voice, 1);
    }
}

extern "C" void mixSetVoiceFaderMin(AXVPB* voice) {
    MIXSetFader(voice, -960);
}

extern "C" int wiimoteSpeakerGetHomeMode() {
    return gWiimoteSpeakerHomeMode[0];
}

extern "C" void wiimote_pad_connect_callback(int channel) {
    static char name[] = "wiimote_pad_connect_callback";
    debugPrintfStub("#######DAve####### %s\n", name);
    wiimote_speaker_connect(channel);
}

extern "C" int debugPrintfStub(const char* format, ...) {
    return 0;
}

extern "C" void wiimote_speaker_initialize() {
    static char name[] = "wiimote_speaker_initialize";
    debugPrintfStub("#######DAve####### %s\n", name);
    for (int i = 0; i < 4; i++) {
        gSpeakerStates[i] = 0;
    }
}

extern "C" void wiimote_speaker_play_callback(s32 channel, s32 result) {
    static char name[] = "wiimote_speaker_play_callback";
    debugPrintfStub("#######DAve####### %s\n", name);
    if (result == 0) {
        if (gSpeakerStates[channel] == 2) {
            gSpeakerStates[channel] = 3;
            if (gWiimoteSpeakerMuteState == 1) {
                wiimote_speaker_mute(channel);
            }
        } else {
            debugPrintfStub("#######DAve####### %s Error - Not In expected state\n", name);
        }
    } else if (result != -1) {
        OSCancelAlarm((OSAlarm*)gSpeakerRetryAlarm);
        OSSetAlarm((OSAlarm*)gSpeakerRetryAlarm, gWiimoteSpeakerRetryDelayTicks, wiimote_speaker_retry_play_alarm);
        debugPrintfStub("#######DAve####### %s Error - Retry?\n", name);
    }
}

extern "C" void wiimote_speaker_retry_play_alarm(OSAlarm* alarm, OSContext* context) {
    WPADControlSpeaker(0, 4, wiimote_speaker_play_callback);
}

extern "C" void wiimote_speaker_on_callback(s32 channel, s32 result) {
    static char name[] = "wiimote_speaker_on_callback";
    debugPrintfStub("#######DAve####### %s\n", name);
    if (result == 0) {
        if (gSpeakerStates[channel] == 1) {
            gSpeakerStates[channel] = 2;
            WPADControlSpeaker(channel, 4, wiimote_speaker_play_callback);
        } else {
            debugPrintfStub("#######DAve####### %s Error - Not In expected state\n", name);
        }
    } else if (result == -1) {
        gSpeakerStates[channel] = 0;
    } else {
        OSCancelAlarm((OSAlarm*)gSpeakerRetryAlarm);
        OSSetAlarm((OSAlarm*)gSpeakerRetryAlarm, gWiimoteSpeakerRetryDelayTicks, wiimote_speaker_retry_on_alarm);
        debugPrintfStub("#######DAve####### %s Error - Retry?\n", name);
    }
}

extern "C" void wiimote_speaker_retry_on_alarm(OSAlarm* alarm, OSContext* context) {
    WPADControlSpeaker(0, 1, wiimote_speaker_on_callback);
}

extern "C" void wiimote_speaker_turn_on(int channel) {
    static char name[] = "wiimote_speaker_turn_on";
    debugPrintfStub("#######DAve####### %s\n", name);
    if (gSpeakerStates[channel] == 0) {
        gSpeakerStates[channel] = 1;
        WPADControlSpeaker(channel, 1, wiimote_speaker_on_callback);
    }
}

extern "C" void wiimote_speaker_connect(int channel) {
    static char name[] = "wiimote_speaker_connect";
    debugPrintfStub("#######DAve####### %s\n", name);
    gSpeakerStates[channel] = 0;
    wiimote_speaker_turn_on(channel);
    gWiimoteSpeakerMuteState = 0;
}

extern "C" void wiimote_speaker_home_button_start() {
    static char name[] = "wiimote_speaker_home_button_start";
    debugPrintfStub("#######DAve####### %s\n", name);
    for (int i = 0; i < 4; i++) {
        if (WPADProbe(i, 0) == 0) {
            if (gSpeakerStates[i] > 0) {
                gSpeakerStates[i] = 6;
            } else {
                debugPrintfStub("#######DAve####### %s Error - Not In expected state\n", name);
            }
        } else {
            debugPrintfStub("#######DAve####### %s Error - Retry?\n", name);
        }
    }
    wiimote_speaker_stop();
}

extern "C" void wiimote_speaker_home_button_finish() {
    static char name[] = "wiimote_speaker_home_button_finish";
    debugPrintfStub("#######DAve####### %s\n", name);
    for (int i = 0; i < 4; i++) {
        if (WPADProbe(i, 0) == 0) {
            if (gSpeakerStates[i] == 6 || gSpeakerStates[i] == 3) {
                gSpeakerStates[i] = 0;
                wiimote_speaker_turn_on(i);
            } else {
                debugPrintfStub("#######DAve####### %s Error - Not In expected state\n", name);
            }
        } else {
            debugPrintfStub("#######DAve####### %s Error - Retry?\n", name);
        }
    }
    wiimote_speaker_start();
}

extern "C" void wiimote_speaker_retry_reinit_alarm(OSAlarm* alarm, OSContext* context) {
    WPADControlSpeaker(0, 0, wiimote_speaker_reinit_callback);
}

extern "C" void wiimote_speaker_reinit_callback(s32 channel, s32 result) {
    static char name[] = "wiimote_speaker_reinit_callback";
    debugPrintfStub("#######DAve####### %s\n", name);
    if (result == 0) {
        gSpeakerStates[channel] = 0;
        wiimote_speaker_turn_on(channel);
    } else if (result != -1) {
        OSCancelAlarm((OSAlarm*)gSpeakerRetryAlarm);
        OSSetAlarm((OSAlarm*)gSpeakerRetryAlarm, gWiimoteSpeakerRetryDelayTicks, wiimote_speaker_retry_reinit_alarm);
        debugPrintfStub("#######DAve####### %s Error - Retry?\n", name);
    }
}

extern "C" void wiimote_speaker_reinitialize() {
    wiimote_speaker_stop();
    for (int i = 0; i < 4; i++) {
        if (WPADProbe(i, 0) == 0) {
            WPADControlSpeaker(i, 0, wiimote_speaker_reinit_callback);
        }
    }
    wiimote_speaker_start();
}

// once all 0x28 samples of a block are there, encodes it and sends it
extern "C" void wiimote_speaker_stream(OSAlarm* alarm, OSContext* context) {
    static char name[] = "wiimote_speaker_stream";
    int i;   // one index for both loops
    int interrupts = OSDisableInterrupts();
    u32 advance[4] = {0, 0, 0, 0};
    for (i = 0; i < 4; i++) {
        if (gSpeakerStates[i] == 3) {
            debugPrintfStub("XXXXXXXDAveXXXXXXX %s chan %d Entered with WIIMOTE_SPEAKER_STATE_PLAY_FIRST\n", name, i);
        }
        advance[i] = AXRmtGetSamples(i, gSpeakerSampleBlocks[i] + gSpeakerSampleCounts[i], 0x28 - gSpeakerSampleCounts[i]);
        gSpeakerSampleCounts[i] += advance[i];
    }
    s32 advanced = AXRmtAdvancePtr(advance[0]);
    if (advanced != advance[0]) {
        debugPrintfStub("XXXXXXXDAveXXXXXXX %s advance != WIIMOTE_SPEAKER_SAMPLES\n", name);
    }
    if (gSpeakerSampleCounts[0] == 0x28) {
        for (i = 0; i < 4; i++) {
            gSpeakerSampleCounts[i] = 0;
            if (WPADCanSendStreamData(i)) {
                u32 flag = 1;
                switch (gSpeakerStates[i]) {
                case 3:
                    debugPrintfStub("#######DAve>>>>>>> %s WIIMOTE_SPEAKER_STATE_PLAY_FIRST\n", name);
                    gSpeakerStates[i] = 4;
                    flag = 0;
                case 4: {
                    u8 packet[0x14];
                    WENCGetEncodeData((WENCInfo*)gSpeakerWencInfos[i], flag, gSpeakerSampleBlocks[i], 0x28, packet);
                    if (gWiimoteSpeakerMuteState == 2) {
                        WPADSendStreamData(i, packet, 0x14);
                    }
                }
                }
            }
        }
    }
    OSRestoreInterrupts(interrupts);
}

extern "C" void wiimote_speaker_start() {
    static char name[] = "wiimote_speaker_start";
    debugPrintfStub("#######DAve####### %s\n", name);
    OSCreateAlarm((OSAlarm*)gSpeakerStreamAlarm);
    OSSetPeriodicAlarm((OSAlarm*)gSpeakerStreamAlarm, OSGetTime(), (OSTime)(NANOSECONDS_TO_TICKS(6666667) >> 1),
                       wiimote_speaker_stream);
}

// expanded into wiimote_speaker_home_button_start and wiimote_speaker_reinitialize
static inline void wiimote_speaker_stop() {
    static const char name[] = "wiimote_speaker_stop";
    debugPrintfStub("#######DAve####### %s\n", name);
    OSCancelAlarm((OSAlarm*)gSpeakerStreamAlarm);
}

extern "C" void wiimote_speaker_mute(int channel) {
    if (gWiimoteSpeakerMuteState != 1) {
        gWiimoteSpeakerMuteState = 1;
        WPADControlSpeaker(channel, 2, 0);
    }
}

extern "C" void wiimote_speaker_unmute(int channel) {
    if (gWiimoteSpeakerMuteState != 2) {
        gWiimoteSpeakerMuteState = 2;
        if (gSpeakerStates[channel] == 0 || gSpeakerStates[channel] == 5) {
            wiimote_speaker_turn_on(channel);
        }
        WPADControlSpeaker(channel, 3, 0);
    }
}

extern "C" void wiimote_pad_open_connection() {
    static char name[] = "wiimote_pad_open_connection";
    if (WPADGetAcceptConnection()) {
        debugPrintfStub("#######DAve####### %s WPADGetAcceptConnection state = TRUE\n", name);
    } else {
        debugPrintfStub("#######DAve####### %s WPADGetAcceptConnection state = FALSE\n", name);
    }
    WPADSetAcceptConnection(1);
    debugPrintfStub("#######DAve####### %s\n", name);
    if (WPADGetAcceptConnection()) {
        debugPrintfStub("#######DAve####### %s WPADGetAcceptConnection state = TRUE\n", name);
    } else {
        debugPrintfStub("#######DAve####### %s WPADGetAcceptConnection state = FALSE\n", name);
    }
}

extern "C" void wiimote_pad_close_connection() {
    static char name[] = "wiimote_pad_close_connection";
    if (WPADGetAcceptConnection()) {
        debugPrintfStub("#######DAve####### %s WPADGetAcceptConnection state = TRUE\n", name);
    } else {
        debugPrintfStub("#######DAve####### %s WPADGetAcceptConnection state = FALSE\n", name);
    }
    WPADSetAcceptConnection(0);
    debugPrintfStub("#######DAve####### %s\n", name);
    if (WPADGetAcceptConnection()) {
        debugPrintfStub("#######DAve####### %s WPADGetAcceptConnection state = TRUE\n", name);
    } else {
        debugPrintfStub("#######DAve####### %s WPADGetAcceptConnection state = FALSE\n", name);
    }
}

extern "C" int wiimoteSpeakerIsPlaying(int channel) {
    return gSpeakerStates[channel] == 4;
}

// debug strings nothing refers to
extern const char sSpeakerStateDebugStrings[] = "#######DAve####### %s state = TRUE\n\0#######DAve####### %s state = FALSE\n";
