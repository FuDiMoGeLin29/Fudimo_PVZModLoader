#pragma once
#include "../../ModInterface/Internal/PVZArray.h"
#include "../SexyAppFramework/DSoundInstance.h"
#include "../PVZForward.h"

#define MAX_FOLEY_TYPES 110
#define MAX_FOLEY_INSTANCES 8

enum FoleyType : int;

// 这些枚举值是 mFoleyFlags 中的位序号。
enum FoleyFlags
{
	FOLEYFLAGS_LOOP,
	FOLEYFLAGS_ONE_AT_A_TIME,
	FOLEYFLAGS_MUTE_ON_PAUSE,
	FOLEYFLAGS_USES_MUSIC_VOLUME,
	FOLEYFLAGS_DONT_REPEAT
};

class FoleyParams
{
public:
	FoleyType			mFoleyType = (FoleyType)-1;			//+0x00
	float				mPitchRange = 0.0f;		//+0x04
	int*				mSfxID[10] = {};			//+0x08
	unsigned int		mFoleyFlags = 0;		//+0x30
};

namespace Sexy
{
	class SoundInstance;
}

class FoleyInstance
{
public:
	Sexy::SoundInstance* mInstance = nullptr;
	int							mRefCount = 0;
	bool						mPaused = false;
	int							mStartTime = 0;
	int							mPauseOffset = 0;
};

class FoleyTypeData
{
public:
	FoleyInstance				mFoleyInstances[MAX_FOLEY_INSTANCES];
	int							mLastVariationPlayed;

public:
	//FoleyTypeData();

public:
	FoleyTypeData();  // 0x514ED0
};

class TodFoley
{
public:
	PVZArray::List<PVZArray::Member::FoleyTypeData, FoleyTypeData, MAX_FOLEY_TYPES> mFoleyTypeData;

public:
	//void						PlayFoley(FoleyType theFoleyType);
	//void						StopFoley(FoleyType theFoleyType);
	//bool						IsFoleyPlaying(FoleyType theFoleyType);
	//void						GamePause(bool theEnteringPause);
	//void						PlayFoleyPitch(FoleyType theFoleyType, float thePitch);
	//void						CancelPausedFoley();
	//void						ApplyMusicVolume(FoleyInstance* theFoleyInstance);
	//void						RehookupSoundWithMusicVolume();

public:
	void PlayFoleyPitch(FoleyType theFoleyType, float thePitch);  // 0x515020
	void PlayFoley(FoleyType theFoleyType);  // 0x515240
	void StopFoley(FoleyType theFoleyType);  // 0x515290
	void GamePause(bool theEnteringPause);  // 0x5152D0
	void CancelPausedFoley();  // 0x5153F0
	static void ApplyMusicVolume(FoleyInstance* theFoleyInstance);  // 0x515460
	void RehookupSoundWithMusicVolume();  // 0x5154A0
	bool IsFoleyPlaying(FoleyType theFoleyType);  // 0x515560
};

class TodDSoundInstance : public Sexy::DSoundInstance
{
public:

};

void SoundSystemReleaseFinishedInstances(TodFoley* theSoundSystem);  // 0x514F70

bool SoundSystemHasFoleyPlayedTooRecently(TodFoley* theSoundSystem, FoleyType theFoleyType);  // 0x514FE0
