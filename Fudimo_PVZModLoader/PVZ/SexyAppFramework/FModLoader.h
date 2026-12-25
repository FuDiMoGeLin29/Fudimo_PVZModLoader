#pragma once
#include "../PVZForward.h"

namespace Sexy
{
class FMOD_INSTANCE
{
public:
	HINSTANCE__* mModule;	// +0x4
	void* FSOUND_SetBufferSize;	// +0x8
	void* FSOUND_SetHWND;	// +0xC
	void* FSOUND_Init;	// +0x10
	void* FSOUND_Close;	// +0x14
	void* FSOUND_Sample_Load;	// +0x18
	void* FSOUND_Sample_Alloc;	// +0x1C
	void* FSOUND_Sample_Free;	// +0x20
	void* FSOUND_Sample_Lock;	// +0x24
	void* FSOUND_Sample_Unlock;	// +0x28
	void* FSOUND_Sample_SetLoopPoints;	// +0x2C
	void* FSOUND_Sample_GetLength;	// +0x30
	void* FSOUND_Sample_GetDefaults;	// +0x34
	void* FSOUND_Sample_GetMode;	// +0x38
	void* FSOUND_PlaySound;	// +0x3C
	void* FSOUND_StopSound;	// +0x40
	void* FSOUND_SetVolume;	// +0x44
	void* FSOUND_SetPaused;	// +0x48
	void* FSOUND_SetLoopMode;	// +0x4C
	void* FSOUND_IsPlaying;	// +0x50
	void* FSOUND_Stream_OpenFile;	// +0x54
	void* FSOUND_Stream_Close;	// +0x58
	void* FSOUND_Stream_Play;	// +0x5C
	void* FMUSIC_LoadSong;	// +0x60
	void* FMUSIC_PlaySong;	// +0x64
	void* FMUSIC_StopSong;	// +0x68
	void* FMUSIC_SetLooping;	// +0x6C
	void* FMUSIC_SetOrder;	// +0x70
	void* FMUSIC_SetPaused;	// +0x74
	void* FMUSIC_SetMasterVolume;	// +0x78
	void* FMUSIC_IsPlaying;	// +0x7C

	FMOD_INSTANCE();
	virtual ~FMOD_INSTANCE();
};
}

void CheckFModFunction(unsigned int theFunc, const char* theName);  // 0x5C9980

namespace Sexy { void LoadFModDLL(); }  // 0x5C9DA0

namespace Sexy { void FreeFModDLL(); }  // 0x5C9E00
