#pragma once
#include "../PVZForward.h"

namespace Sexy
{
class BASS_INSTANCE
{
public:
	HINSTANCE__* mModule;	// +0x4
	bool mVersion2;	// +0x8
	void* BASS_GetVersion;	// +0xC
	void* BASS_Init;	// +0x10
	void* BASS_Init2;	// +0x14
	void* BASS_Free;	// +0x18
	void* BASS_Stop;	// +0x1C
	void* BASS_Start;	// +0x20
	void* BASS_SetGlobalVolumes;	// +0x24
	void* BASS_SetVolume;	// +0x28
	void* BASS_GetVolume;	// +0x2C
	void* BASS_GetInfo;	// +0x30
	void* BASS_SetConfig;	// +0x34
	void* BASS_GetConfig;	// +0x38
	void* BASS_ChannelStop;	// +0x3C
	void* BASS_ChannelPlay;	// +0x40
	void* BASS_ChannelPause;	// +0x44
	void* BASS_ChannelSetAttributes;	// +0x48
	void* BASS_ChannelGetAttributes;	// +0x4C
	void* BASS_ChannelSetPosition;	// +0x50
	void* BASS_ChannelGetPosition;	// +0x54
	void* BASS_ChannelSetFlags;	// +0x58
	void* BASS_ChannelIsActive;	// +0x5C
	void* BASS_ChannelSlideAttributes;	// +0x60
	void* BASS_ChannelIsSliding;	// +0x64
	void* BASS_ChannelGetLevel;	// +0x68
	void* BASS_ChannelSetFX;	// +0x6C
	void* BASS_ChannelRemoveFX;	// +0x70
	void* BASS_ChannelGetLength;	// +0x74
	void* BASS_ChannelGetData;	// +0x78
	void* BASS_ChannelPreBuf;	// +0x7C
	void* BASS_ChannelSetSync;	// +0x80
	void* BASS_ChannelRemoveSync;	// +0x84
	void* BASS_MusicLoad;	// +0x88
	void* BASS_MusicLoad2;	// +0x8C
	void* BASS_MusicFree;	// +0x90
	void* BASS_StreamCreateFile;	// +0x94
	void* BASS_StreamFree;	// +0x98
	void* BASS_FXSetParameters;	// +0x9C
	void* BASS_FXGetParameters;	// +0xA0
	void* BASS_MusicGetAttribute;	// +0xA4
	void* BASS_MusicSetAttribute;	// +0xA8
	void* BASS_MusicGetOrders;	// +0xAC
	void* BASS_MusicGetOrderPosition;	// +0xB0
	void* BASS_PluginLoad;	// +0xB4
	void* BASS_SampleLoad;	// +0xB8
	void* BASS_SampleFree;	// +0xBC
	void* BASS_SampleSetInfo;	// +0xC0
	void* BASS_SampleGetInfo;	// +0xC4
	void* BASS_SampleGetChannel;	// +0xC8
	void* BASS_SampleStop;	// +0xCC
	void* BASS_ErrorGetCode;	// +0xD0

	BASS_INSTANCE();  // 0x5C8020
	virtual ~BASS_INSTANCE();  // 0x5C85E0

	int BASS_MusicSetAmplify(unsigned long handle, unsigned long amp);
	int BASS_MusicPlay(unsigned long handle);
	int BASS_MusicPlayEx(unsigned long handle, unsigned long pos, int flags);
	int BASS_ChannelResume(unsigned long handle);
	int BASS_StreamPlay(unsigned long handle, int flush, unsigned long flags);
};
}

void CheckBassFunction(unsigned int theFunc, const char* theName);  // 0x5C7FB0

namespace Sexy { void LoadBassDLL(); }  // 0x5C86A0

namespace Sexy { void FreeBassDLL(); }  // 0x5C8700
