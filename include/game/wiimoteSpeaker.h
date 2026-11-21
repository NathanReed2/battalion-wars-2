// The functions of wiimoteSpeaker.cpp that other files call.
#ifndef GAME_WIIMOTESPEAKER_H
#define GAME_WIIMOTESPEAKER_H

#include "game/gtypes.h"
#include "game/sAdpcmVoice.h"
#include "revolution/DVD/dvd.h"
#include "revolution/AI/ai.h"

extern "C" {
void wiimote_pad_close_connection();
void wiimote_pad_connect_callback(int channel);
void wiimote_speaker_mute(int channel);
void wiimote_speaker_unmute(int channel);
int debugPrintfStub(const char* format, ...);
int wiimoteSpeakerGetHomeMode();
int wiimoteSpeakerIsPlaying(int channel);
void mixSetVoiceFaderMin(AXVPB* voice);
void wiimoteSpeakerRouteVoice(AXVPB* voice, int channel, f32 volume);
void wiimote_speaker_connect(int channel);
void wiimote_speaker_home_button_finish();
void wiimote_speaker_home_button_start();
void wiimote_speaker_initialize();
void wiimote_speaker_on_callback(s32 channel, s32 result);
void wiimote_speaker_play_callback(s32 channel, s32 result);
void wiimote_speaker_reinit_callback(s32 channel, s32 result);
void wiimote_speaker_retry_on_alarm(OSAlarm* alarm, OSContext* context);
void wiimote_speaker_retry_play_alarm(OSAlarm* alarm, OSContext* context);
void wiimote_speaker_retry_reinit_alarm(OSAlarm* alarm, OSContext* context);
void wiimote_speaker_start();
void wiimote_speaker_stream(OSAlarm* alarm, OSContext* context);
void wiimote_speaker_turn_on(int channel);
void wiimote_speaker_reinitialize();
void wiimote_pad_open_connection();
}

#endif
