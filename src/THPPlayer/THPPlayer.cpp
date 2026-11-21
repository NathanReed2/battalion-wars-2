#line 1
#include <THPPlayer/THPPlayer.h>

#include <THPPlayer/THPRead.h>
#include <THPPlayer/THPAudioDecode.h>
#include <THPPlayer/THPVideoDecode.h>

#include <revolution/AI.h>
#include <revolution/OS.h>
#include <revolution/SC.h>
#include <revolution/THP.h>
#include <revolution/VI.h>
#include <string.h>

#include "game/platformInit.h"

THPPlayer ActivePlayer;

static u32 WorkBuffer[16] __attribute__((aligned(32)));
static OSMessageQueue PrepareReadyQueue;
static OSMessageQueue UsedTextureSetQueue;
static OSMessage UsedTextureSetMessage[3];
static s16 SoundBuffer[2][192] __attribute__((aligned(32)));  // one DMA block (0x60 samples) per half

BOOL Initialized;
void* PrepareReadyMessage;
VIRetraceCallback OldVIPostCallback;
static s32 SoundBufferIndex;
static void (*OldAIDCallback)();
static s16* LastAudioBuffer;
static s16* CurAudioBuffer;
static s32 AudioSystem;

// clang-format off
u16 VolumeTable[128] = {
    0, 2, 8, 18, 32, 50, 73, 99, 130,
    164, 203, 245, 292, 343, 398, 457, 520,
    587, 658, 733, 812, 895, 983, 1074, 1170,
    1269, 1373, 1481, 1592, 1708, 1828, 1952, 2080,
    2212, 2348, 2488, 2632, 2781, 2933, 3090, 3250,
    3415, 3583, 3756, 3933, 4114, 4298, 4487, 4680,
    4877, 5079, 5284, 5493, 5706, 5924, 6145, 6371,
    6600, 6834, 7072, 7313, 7559, 7809, 8063, 8321,
    8583, 8849, 9119, 9394, 9672, 9954, 10241, 10531,
    10826, 11125, 11427, 11734, 12045, 12360, 12679, 13002,
    13329, 13660, 13995, 14335, 14678, 15025, 15377, 15732,
    16092, 16456, 16823, 17195, 17571, 17951, 18335, 18723,
    19115, 19511, 19911, 20316, 20724, 21136, 21553, 21974,
    22398, 22827, 23260, 23696, 24137, 24582, 25031, 25484,
    25941, 26402, 26868, 27337, 27810, 28288, 28769, 29255,
    29744, 30238, 30736, 31238, 31744, 32254, 32768
};
// clang-format on

static void MixAudio(s16*, s16*, u32);
static void* PopUsedTextureSet();
static BOOL ProperTimingForStart();
static BOOL ProperTimingForGettingNextFrame();
static void PushUsedTextureSet(OSMessage msg);
static void PlayControl(u32);
static void THPAudioMixCallback();

// The cache is enabled through the game's flag, the player is a THPPlayer
BOOL THPPlayerInit(s32 audioSystem)
{
	memset(&ActivePlayer, 0, sizeof(THPPlayer));
	if (!gLockedCacheEnabled) {
		LCEnable();
		gLockedCacheEnabled = 1;
	}
	OSInitMessageQueue(&UsedTextureSetQueue, UsedTextureSetMessage, 3);

	if (THPInit() == FALSE) {
		return FALSE;
	}

	int old          = OSDisableInterrupts();
	AudioSystem      = audioSystem;
	SoundBufferIndex = 0;
	LastAudioBuffer  = NULL;
	CurAudioBuffer   = NULL;
	OldAIDCallback   = AIRegisterDMACallback(THPAudioMixCallback);

	if (OldAIDCallback == NULL && AudioSystem != 0) {
		AIRegisterDMACallback(NULL);
		OSRestoreInterrupts(old);
		return FALSE;
	}

	OSRestoreInterrupts(old);

	if (AudioSystem == 0) {
		memset(SoundBuffer, 0, sizeof(SoundBuffer));
		DCFlushRange(SoundBuffer, sizeof(SoundBuffer));
		AIInitDMA(SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
		AIStartDMA();
	}

	Initialized = TRUE;
	return TRUE;
}

// Disables the cache only when the flag is set
void THPPlayerQuit()
{
	if (gLockedCacheEnabled) {
		LCDisable();
		gLockedCacheEnabled = 0;
	}
	int old = OSDisableInterrupts();
	if (OldAIDCallback != NULL) {
		AIRegisterDMACallback(OldAIDCallback);
	}
	OSRestoreInterrupts(old);
	Initialized = FALSE;
}

// The file is a cAsyncFile (open: asyncFileOpen, read: asyncFileReadAndWait returns 0 on failure instead of DVDReadPrio's < 0,
// close: asyncFileClose); monoMix is set at the end
BOOL THPPlayerOpen(const char* fileName, BOOL onMemory)
{
	s32 offset;
	s32 i;

	if (Initialized == FALSE) {
		return FALSE;
	}

	if (ActivePlayer.open) {
		return FALSE;
	}

	memset(&ActivePlayer.videoInfo, 0, sizeof(THPVideoInfo));
	memset(&ActivePlayer.audioInfo, 0, sizeof(THPAudioInfo));

	if (asyncFileOpen(&ActivePlayer.fileInfo, fileName) == FALSE) {
		return FALSE;
	}

	if (asyncFileReadAndWait(&ActivePlayer.fileInfo, WorkBuffer, 64, 0) == 0) {
		asyncFileClose(&ActivePlayer.fileInfo);
		return FALSE;
	}

	memcpy(&ActivePlayer.header.magic, WorkBuffer, sizeof(THPHeader));

	if (strcmp(ActivePlayer.header.magic, "THP") != 0) {
		asyncFileClose(&ActivePlayer.fileInfo);
		return FALSE;
	}

	if (ActivePlayer.header.version != 0x11000) {
		asyncFileClose(&ActivePlayer.fileInfo);
		return FALSE;
	}

	offset = ActivePlayer.header.compInfoDataOffsets;

	if (asyncFileReadAndWait(&ActivePlayer.fileInfo, WorkBuffer, 32, offset) == 0) {
		asyncFileClose(&ActivePlayer.fileInfo);
		return FALSE;
	}

	memcpy(&ActivePlayer.compInfo, WorkBuffer, sizeof(THPFrameCompInfo));
	offset += sizeof(THPFrameCompInfo);
	ActivePlayer.audioExist = 0;

	for (i = 0; i < ActivePlayer.compInfo.numComponents; i++) {
		switch (ActivePlayer.compInfo.frameComp[i]) {
		case 0: {
			if (asyncFileReadAndWait(&ActivePlayer.fileInfo, WorkBuffer, 32, offset) == 0) {
				asyncFileClose(&ActivePlayer.fileInfo);
				return FALSE;
			}

			memcpy(&ActivePlayer.videoInfo, WorkBuffer, sizeof(THPVideoInfo));

			offset += sizeof(THPVideoInfo);
			break;
		}
		case 1: {
			if (asyncFileReadAndWait(&ActivePlayer.fileInfo, WorkBuffer, 32, offset) == 0) {
				asyncFileClose(&ActivePlayer.fileInfo);
				return FALSE;
			}
			memcpy(&ActivePlayer.audioInfo, WorkBuffer, sizeof(THPAudioInfo));
			offset += sizeof(THPAudioInfo);
			ActivePlayer.audioExist = 1;
			break;
		}

		default:
			return FALSE;
		}
	}

	ActivePlayer.internalState = 0;
	ActivePlayer.state         = 0;
	ActivePlayer.playFlag      = 0;
	ActivePlayer.onMemory      = onMemory;
	ActivePlayer.open          = TRUE;

	ActivePlayer.curVolume = 127.0f;

	ActivePlayer.targetVolume = ActivePlayer.curVolume;
	ActivePlayer.rampCount    = 0;
	ActivePlayer.monoMix      = SCGetSoundMode() == 0;

	return TRUE;
}

BOOL THPPlayerClose()
{
	if (ActivePlayer.open && ActivePlayer.state == 0) {
		ActivePlayer.open = FALSE;
		asyncFileClose(&ActivePlayer.fileInfo);
		return TRUE;
	}

	return FALSE;
}

u32 THPPlayerCalcNeedMemory()
{
	if (ActivePlayer.open) {
		u32 size = ActivePlayer.onMemory
		               ? ALIGN_NEXT(ActivePlayer.header.movieDataSize, 32)
		               : ALIGN_NEXT(ActivePlayer.header.bufSize, 32) * 10;

		size += ALIGN_NEXT(ActivePlayer.videoInfo.xSize
		                       * ActivePlayer.videoInfo.ySize,
		                   32)
		        * 3;
		size += ALIGN_NEXT(ActivePlayer.videoInfo.xSize
		                       * ActivePlayer.videoInfo.ySize / 4,
		                   32)
		        * 3;
		size += ALIGN_NEXT(ActivePlayer.videoInfo.xSize
		                       * ActivePlayer.videoInfo.ySize / 4,
		                   32)
		        * 3;

		if (ActivePlayer.audioExist) {
			size += ALIGN_NEXT(ActivePlayer.header.audioMaxSamples * 4, 32)
			        * THP_AUDIO_BUFFER_COUNT;
		}
		return size + 0x1000;
	}
	return 0;
}

BOOL THPPlayerSetBuffer(u8* buffer)
{
	u32 i;
	u8* ptr;
	u32 ysize;
	u32 uvsize;

	if (ActivePlayer.open && ActivePlayer.state == 0) {
		ptr = buffer;
		if (ActivePlayer.onMemory) {
			ActivePlayer.movieData = buffer;
			ptr += ActivePlayer.header.movieDataSize;
		} else {
			for (i = 0; i < ARRAY_SIZEU(ActivePlayer.readBuffer); i++) {
				ActivePlayer.readBuffer[i].ptr = ptr;
				ptr += ALIGN_NEXT(ActivePlayer.header.bufSize, 32);
			}
		}

		ysize = ALIGN_NEXT(
		    ActivePlayer.videoInfo.xSize * ActivePlayer.videoInfo.ySize, 32);
		uvsize = ALIGN_NEXT(ActivePlayer.videoInfo.xSize
		                        * ActivePlayer.videoInfo.ySize / 4,
		                    32);

		for (i = 0; i < ARRAY_SIZEU(ActivePlayer.textureSet); i++) {
			ActivePlayer.textureSet[i].ytexture = ptr;

			DCInvalidateRange(ptr, ysize);
			ptr += ysize;

			ActivePlayer.textureSet[i].utexture = ptr;
			DCInvalidateRange(ptr, uvsize);
			ptr += uvsize;

			ActivePlayer.textureSet[i].vtexture = ptr;
			DCInvalidateRange(ptr, uvsize);
			ptr += uvsize;
		}

		if (ActivePlayer.audioExist) {
			for (i = 0; i < ARRAY_SIZEU(ActivePlayer.audioBuffer); i++) {
				ActivePlayer.audioBuffer[i].buffer      = (s16*)ptr;
				ActivePlayer.audioBuffer[i].curPtr      = (s16*)ptr;
				ActivePlayer.audioBuffer[i].validSample = 0;
				ptr += ALIGN_NEXT(ActivePlayer.header.audioMaxSamples * 4, 32);
			}
		}

		ActivePlayer.thpWork = ptr;
		return TRUE;
	}

	return FALSE;
}

static void InitAllMessageQueue()
{
	int i;
	if (ActivePlayer.onMemory == FALSE) {
		for (i = 0; i < THP_READ_BUFFER_COUNT; i++) {
			PushFreeReadBuffer(&ActivePlayer.readBuffer[i]);
		}
	}

	for (i = 0; i < THP_TEXTURE_SET_COUNT; i++) {
		PushFreeTextureSet(&ActivePlayer.textureSet[i]);
	}

	if (ActivePlayer.audioExist) {
		for (i = 0; i < THP_AUDIO_BUFFER_COUNT; i++) {
			PushFreeAudioBuffer(&ActivePlayer.audioBuffer[i]);
		}
	}
	OSInitMessageQueue(&PrepareReadyQueue, &PrepareReadyMessage, 1);
}

static BOOL WaitUntilPrepare()
{
	OSMessage msg;

	OSReceiveMessage(&PrepareReadyQueue, &msg, OS_MSG_BLOCKING);

	if ((BOOL)(intptr_t)msg) {
		return TRUE;
	} else {
		return FALSE;
	}
}

void PrepareReady(BOOL msg)
{
	OSSendMessage(&PrepareReadyQueue, (OSMessage)(intptr_t)msg,
	              OS_MSG_BLOCKING);
}

BOOL THPPlayerPrepare(s32 frame, u8 flag, s32 audioTrack)
{
	u8* threadData;
	if (ActivePlayer.open && ActivePlayer.state == 0) {
		if (frame > 0) {
			if (ActivePlayer.header.offsetDataOffsets == 0)
				return FALSE;

			if (ActivePlayer.header.numFrames > frame) {
				int offset = ActivePlayer.header.offsetDataOffsets + (frame - 1) * 4;
				if (asyncFileReadAndWait(&ActivePlayer.fileInfo, WorkBuffer, 0x20,
				                offset)
				    == 0)
					return FALSE;

				ActivePlayer.initOffset
				    = ActivePlayer.header.movieDataOffsets + WorkBuffer[0];
				ActivePlayer.initReadFrame = frame;
				ActivePlayer.initReadSize  = WorkBuffer[1] - WorkBuffer[0];
			} else {
				return FALSE;
			}
		} else {
			ActivePlayer.initOffset    = ActivePlayer.header.movieDataOffsets;
			ActivePlayer.initReadSize  = ActivePlayer.header.firstFrameSize;
			ActivePlayer.initReadFrame = frame;
		}

		if (ActivePlayer.audioExist) {
			if (audioTrack < 0
			    || audioTrack >= ActivePlayer.audioInfo.sndNumTracks)
				return FALSE;
			ActivePlayer.curAudioTrack = audioTrack;
		}

		flag &= 1;
		ActivePlayer.playFlag         = flag;
		ActivePlayer.videoDecodeCount = 0;

		if (ActivePlayer.onMemory) {
			if (asyncFileReadAndWait(&ActivePlayer.fileInfo, ActivePlayer.movieData,
			                ActivePlayer.header.movieDataSize,
			                ActivePlayer.header.movieDataOffsets)
			    == 0) {
				return FALSE;
			}

			threadData = ActivePlayer.movieData + ActivePlayer.initOffset
			             - ActivePlayer.header.movieDataOffsets;
			CreateVideoDecodeThread(20, threadData);

			if (ActivePlayer.audioExist)
				CreateAudioDecodeThread(12, threadData);
		} else {
			CreateVideoDecodeThread(20, 0);
			if (ActivePlayer.audioExist)
				CreateAudioDecodeThread(12, NULL);
			CreateReadThread(8);
		}

		ActivePlayer.curVideoNumber = -1;  // set before InitAllMessageQueue
		ActivePlayer.curAudioNumber = 0;
		InitAllMessageQueue();
		VideoDecodeThreadStart();

		if (ActivePlayer.audioExist)
			AudioDecodeThreadStart();
		if (ActivePlayer.onMemory == 0)
			ReadThreadStart();

		if (!WaitUntilPrepare())
			return FALSE;

		ActivePlayer.state           = 1;
		ActivePlayer.internalState   = 0;
		ActivePlayer.dispTextureSet  = (THPTextureSet*)NULL;
		ActivePlayer.playAudioBuffer = (THPAudioBuffer*)NULL;

		OldVIPostCallback = VISetPostRetraceCallback(PlayControl);

		return TRUE;
	}

	return FALSE;
}

BOOL THPPlayerPlay()
{
	if (ActivePlayer.open
	    && (ActivePlayer.state == 1 || ActivePlayer.state == 4)) {
		ActivePlayer.state       = 2;
		ActivePlayer.prevCount   = 0;
		ActivePlayer.curCount    = 0;
		ActivePlayer.retaceCount = -1;
		return TRUE;
	}
	return FALSE;
}

void THPPlayerStop()
{
	if (ActivePlayer.open && ActivePlayer.state != 0) {
		ActivePlayer.internalState = 0;
		ActivePlayer.state         = 0;
		VISetPostRetraceCallback(OldVIPostCallback);
		if (ActivePlayer.onMemory == 0) {
			ReadThreadCancel();
		}

		VideoDecodeThreadCancel();
		if (ActivePlayer.audioExist) {
			AudioDecodeThreadCancel();
		}

		while (PopUsedTextureSet() != 0) { }

		ActivePlayer.curVolume  = ActivePlayer.targetVolume;
		ActivePlayer.rampCount  = 0;
		ActivePlayer.dvdError   = 0;
		ActivePlayer.videoError = 0;
	}
}

BOOL THPPlayerPause()
{
	if (ActivePlayer.open && ActivePlayer.state == 2) {
		ActivePlayer.internalState = 4;
		ActivePlayer.state         = 4;
		return TRUE;
	}
	return FALSE;
}

static void PlayControl(u32 retraceCnt)
{
	THPTextureSet* decodedTexture;

	if (OldVIPostCallback != NULL)
		OldVIPostCallback(retraceCnt);

	decodedTexture = (THPTextureSet*)-1;
	if (ActivePlayer.open && ActivePlayer.state == 2) {
		if (ActivePlayer.dvdError || ActivePlayer.videoError) {
			ActivePlayer.internalState = 5;
			ActivePlayer.state         = 5;
			return;
		}

		++ActivePlayer.retaceCount;

		if (ActivePlayer.retaceCount == 0) {
			if (ProperTimingForStart()) {
				if (ActivePlayer.audioExist) {
					if (ActivePlayer.curVideoNumber
					        - ActivePlayer.curAudioNumber
					    <= 1) {
						decodedTexture
						    = (THPTextureSet*)PopDecodedTextureSet(0);
						ActivePlayer.curVideoNumber++;
					} else {
						ActivePlayer.internalState = 2;
					}
				} else {
					decodedTexture = (THPTextureSet*)PopDecodedTextureSet(0);
				}
			} else {
				ActivePlayer.retaceCount = -1;
			}
		} else {
			if (ActivePlayer.retaceCount == 1) {
				ActivePlayer.internalState = 2;
			}

			if (ProperTimingForGettingNextFrame()) {
				if (ActivePlayer.audioExist) {
					if (ActivePlayer.curVideoNumber
					        - ActivePlayer.curAudioNumber
					    <= 1) {
						decodedTexture
						    = (THPTextureSet*)PopDecodedTextureSet(0);
						ActivePlayer.curVideoNumber++;
					}
				} else {
					decodedTexture = (THPTextureSet*)PopDecodedTextureSet(0);
				}
			}
		}

		if (decodedTexture != NULL && decodedTexture != (THPTextureSet*)-1) {
			if (ActivePlayer.dispTextureSet != NULL)
				PushUsedTextureSet(ActivePlayer.dispTextureSet);
			ActivePlayer.dispTextureSet = decodedTexture;
		}

		if ((ActivePlayer.playFlag & 1) == 0) {
			if (ActivePlayer.audioExist) {
				s32 audioFrame
				    = ActivePlayer.curAudioNumber + ActivePlayer.initReadFrame;
				if (audioFrame == ActivePlayer.header.numFrames
				    && ActivePlayer.playAudioBuffer == NULL) {
					ActivePlayer.internalState = 3;
					ActivePlayer.state         = 3;
				}
			} else {
				s32 curFrame;
				if (ActivePlayer.dispTextureSet != NULL)
					curFrame = ActivePlayer.dispTextureSet->frameNumber
					           + ActivePlayer.initReadFrame;
				else
					curFrame = ActivePlayer.initReadFrame - 1;
				if (curFrame == ActivePlayer.header.numFrames - 1
				    && decodedTexture == NULL) {
					ActivePlayer.internalState = 3;
					ActivePlayer.state         = 3;
				}
			}
		}
	}
}

static BOOL ProperTimingForStart()
{
	if (ActivePlayer.videoInfo.videoType & 1) {
		if (VIGetNextField() == 0)
			return TRUE;
	} else if (ActivePlayer.videoInfo.videoType & 2) {
		if (VIGetNextField() == 1)
			return TRUE;
	} else
		return TRUE;

	return FALSE;
}

static BOOL ProperTimingForGettingNextFrame()
{
	if ((ActivePlayer.videoInfo.videoType & 1)) {
		if (VIGetNextField() == 0) {
			return TRUE;
		}
	} else if ((ActivePlayer.videoInfo.videoType & 2)) {
		if (VIGetNextField() == 1) {
			return TRUE;
		}
	} else {
		s32 frameRate = ActivePlayer.header.frameRate * 100.0f;
		// the SDK declares VIGetTvFormat as u32 (unsigned compare)
		if ((u32)VIGetTvFormat() == VI_PAL) {
			ActivePlayer.curCount = ActivePlayer.retaceCount * frameRate / 5000;
		} else {
			ActivePlayer.curCount = ActivePlayer.retaceCount * frameRate / 5994;
		}

		if (ActivePlayer.prevCount != ActivePlayer.curCount) {
			ActivePlayer.prevCount = ActivePlayer.curCount;
			return TRUE;
		}
	}

	return FALSE;
}

s32 THPPlayerDrawCurrentFrame(GXRenderModeObj* rmode, u32 x, u32 y,
                              u32 polygonW, u32 polygonH)
{
	s32 frame;
	if (ActivePlayer.open && ActivePlayer.state != 0
	    && ActivePlayer.dispTextureSet != NULL) {
		THPGXYuv2RgbSetup(rmode);
		THPGXYuv2RgbDraw(ActivePlayer.dispTextureSet->ytexture,
		                 ActivePlayer.dispTextureSet->utexture,
		                 ActivePlayer.dispTextureSet->vtexture, x, y,
		                 ActivePlayer.videoInfo.xSize,
		                 ActivePlayer.videoInfo.ySize, polygonW, polygonH);
		THPGXRestore();
		frame = (ActivePlayer.dispTextureSet->frameNumber
		         + ActivePlayer.initReadFrame)
		        % ActivePlayer.header.numFrames;
	} else {
		frame = -1;
	}
	return frame;
}

BOOL THPPlayerGetVideoInfo(THPVideoInfo* videoInfo)
{
	if (ActivePlayer.open) {
		memcpy(videoInfo, &ActivePlayer.videoInfo, sizeof(THPVideoInfo));
		return TRUE;
	}

	return FALSE;
}

BOOL THPPlayerGetAudioInfo(THPAudioInfo* audioInfo)
{
	if (ActivePlayer.open) {
		memcpy(audioInfo, &ActivePlayer.audioInfo, sizeof(THPAudioInfo));
		return TRUE;
	}

	return FALSE;
}

u32 THPPlayerGetTotalFrame()
{
	if (ActivePlayer.open)
		return ActivePlayer.header.numFrames;

	return 0;
}

u32 THPPlayerGetState() { return ActivePlayer.state; }

static void PushUsedTextureSet(OSMessage msg)
{
	OSSendMessage(&UsedTextureSetQueue, msg, 0);
}

static OSMessage PopUsedTextureSet()
{
	OSMessage msg;
	if (OSReceiveMessage(&UsedTextureSetQueue, &msg, 0) == 1)
		return msg;

	return NULL;
}

void THPPlayerDrawDone()
{
	GXDrawDone();
	if (Initialized) {
		while (TRUE) {
			void* tex = PopUsedTextureSet();
			if (!tex)
				break;
			PushFreeTextureSet(tex);
		}
	}
}

void THPPlayerPostDrawDone()
{
	if (Initialized) {
		OSMessage msg;
		while (TRUE) {
			msg = PopUsedTextureSet();
			if (msg == NULL) {
				break;
			}
			PushFreeTextureSet(msg);
		}
	}
}

static void THPAudioMixCallback()
{
	if (AudioSystem == 0) {
		SoundBufferIndex ^= 1;
		AIInitDMA(SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
		BOOL old = OSEnableInterrupts();
		MixAudio(SoundBuffer[SoundBufferIndex], NULL, 0x60);
		DCFlushRange(SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
		OSRestoreInterrupts(old);
	} else {
		if (AudioSystem == 1) {
			if (LastAudioBuffer != NULL)
				CurAudioBuffer = LastAudioBuffer;
			OldAIDCallback();
			LastAudioBuffer = (s16*)(AIGetDMAStartAddr() + 0x80000000);
		} else {
			OldAIDCallback();
			CurAudioBuffer = (s16*)(AIGetDMAStartAddr() + 0x80000000);
		}

		SoundBufferIndex ^= 1;
		AIInitDMA(SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
		BOOL old = OSEnableInterrupts();
		if (CurAudioBuffer != NULL)
			DCInvalidateRange(CurAudioBuffer, sizeof(SoundBuffer[0]));
		MixAudio(SoundBuffer[SoundBufferIndex], CurAudioBuffer, 0x60);
		DCFlushRange(SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
		OSRestoreInterrupts(old);
	}
}

// Adds the movie's decoded audio to `source`, the audio the game's mixer already produced; with monoMix set,
// both channels become their average.
static void MixAudio(s16* destination, s16* source, u32 sample)
{
	u32 sampleNum;
	u32 requestSample;
	u32 i;
	s16* dst;
	s16* libsrc;
	s16* curPtr;
	s32 mix;
	u16 attenuation;
	s16 left;
	s16 right;
	s32 l_mix, r_mix;

	if (source != NULL) {
		if (ActivePlayer.open && ActivePlayer.internalState == 2
		    && ActivePlayer.audioExist) {
			requestSample = sample;
			dst           = destination;
			libsrc        = source;

			BOOL loop = TRUE;
			do {
				do {
					if (ActivePlayer.playAudioBuffer == (THPAudioBuffer*)NULL) {
						if (!(ActivePlayer.playAudioBuffer
						      = (THPAudioBuffer*)PopDecodedAudioBuffer(0))) {
							memcpy(dst, libsrc, requestSample * 4);
							return;
						}
						ActivePlayer.curAudioNumber++;
					}
				} while ((sampleNum = ActivePlayer.playAudioBuffer->validSample)
				         == 0);

				sampleNum = sampleNum >= requestSample ? requestSample : sampleNum;

				curPtr = ActivePlayer.playAudioBuffer->curPtr;

				for (i = 0; i < sampleNum; i++) {
					if (ActivePlayer.rampCount != 0) {
						ActivePlayer.rampCount--;
						ActivePlayer.curVolume += ActivePlayer.deltaVolume;
					} else {
						ActivePlayer.curVolume = ActivePlayer.targetVolume;
					}

					left  = curPtr[0];
					right = curPtr[1];
					curPtr += 2;
					attenuation = VolumeTable[(s32)ActivePlayer.curVolume];
					if (ActivePlayer.monoMix) {
						left  = (right + left + 1) >> 1;
						right = left;
					}

					mix = libsrc[0] + ((attenuation * left) >> 15);
					if (mix < -32768)
						mix = -32768;
					if (mix > 32767)
						mix = 32767;
					dst[0] = mix;

					mix = libsrc[1] + ((attenuation * right) >> 15);
					if (mix < -32768)
						mix = -32768;
					if (mix > 32767)
						mix = 32767;
					dst[1] = mix;

					dst += 2;
					libsrc += 2;
				}

				requestSample -= sampleNum;
				ActivePlayer.playAudioBuffer->validSample -= sampleNum;
				ActivePlayer.playAudioBuffer->curPtr = curPtr;

				if ((ActivePlayer.playAudioBuffer)->validSample == 0) {
					PushFreeAudioBuffer(ActivePlayer.playAudioBuffer);
					ActivePlayer.playAudioBuffer = (THPAudioBuffer*)NULL;
				}

				if (requestSample == 0) {
					break;
				}

			} while (loop);
		} else {
			memcpy(destination, source, sample * 4);
		}
	} else if (ActivePlayer.open && ActivePlayer.internalState == 2
	           && ActivePlayer.audioExist) {
		requestSample = sample;
		dst           = destination;

		BOOL loop = TRUE;
		do {
			do {
				if (ActivePlayer.playAudioBuffer == (THPAudioBuffer*)NULL) {
					if (!(ActivePlayer.playAudioBuffer
					      = (THPAudioBuffer*)PopDecodedAudioBuffer(0))) {
						memset(dst, 0, requestSample * 4);
						return;
					}
					ActivePlayer.curAudioNumber++;
				}
			} while ((sampleNum = ActivePlayer.playAudioBuffer->validSample)
			         == 0);

			sampleNum = sampleNum >= requestSample ? requestSample : sampleNum;

			curPtr = ActivePlayer.playAudioBuffer->curPtr;

			for (i = 0; i < sampleNum; i++) {
				if (ActivePlayer.rampCount != 0) {
					ActivePlayer.rampCount--;
					ActivePlayer.curVolume += ActivePlayer.deltaVolume;
				} else {
					ActivePlayer.curVolume = ActivePlayer.targetVolume;
				}

				attenuation = VolumeTable[(s32)ActivePlayer.curVolume];

				l_mix = attenuation * curPtr[0] >> 15;
				// clamp volume
				if (l_mix < -32768)
					l_mix = -32768;
				if (l_mix > 32767)
					l_mix = 32767;

				dst[0] = l_mix;

				r_mix = attenuation * curPtr[1] >> 15;
				if (r_mix < -32768)
					r_mix = -32768;
				if (r_mix > 32767)
					r_mix = 32767;

				dst[1] = r_mix;

				dst += 2;
				curPtr += 2;
			}

			requestSample -= sampleNum;
			ActivePlayer.playAudioBuffer->validSample -= sampleNum;
			ActivePlayer.playAudioBuffer->curPtr = curPtr;

			if ((ActivePlayer.playAudioBuffer)->validSample == 0) {
				PushFreeAudioBuffer(ActivePlayer.playAudioBuffer);
				ActivePlayer.playAudioBuffer = (THPAudioBuffer*)NULL;
			}

			if (requestSample == 0) {
				break;
			}

		} while (loop);
	} else {
		memset(destination, 0, sample * 4);
	}
}

// The sample rate comes from AIGetDSPSampleRate.
BOOL THPPlayerSetVolume(s32 vol, s32 duration)
{
	u32 numSamples;
	BOOL interrupt;
	if (ActivePlayer.open && ActivePlayer.audioExist) {
		numSamples = AIGetDSPSampleRate() == 0 ? 32 : 48;

		// clamp volume
		if (vol > 127)
			vol = 127;
		if (vol < 0)
			vol = 0;

		// clamp duration
		if (duration > 60000)
			duration = 60000;
		if (duration < 0)
			duration = 0;

		interrupt = OSDisableInterrupts();

		ActivePlayer.targetVolume = vol;
		if (duration != 0) {
			ActivePlayer.rampCount = numSamples * duration;
			ActivePlayer.deltaVolume
			    = (ActivePlayer.targetVolume - ActivePlayer.curVolume)
			      / ActivePlayer.rampCount;
		} else {
			ActivePlayer.rampCount = 0;
			ActivePlayer.curVolume = ActivePlayer.targetVolume;
		}
		OSRestoreInterrupts(interrupt);

		return TRUE;
	}
	return FALSE;
}
