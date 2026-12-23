#pragma once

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
	FoleyType			mFoleyType;			//+0x00
	float				mPitchRange;		//+0x04
	int*				mSfxID[10];			//+0x08
	unsigned int		mFoleyFlags;		//+0x30
};

namespace Sexy
{
	class SoundInstance;
}

class FoleyInstance
{
public:
	Sexy::SoundInstance* mInstance;
	int							mRefCount;
	bool						mPaused;
	int							mStartTime;
	int							mPauseOffset;

public:
	//FoleyInstance();
};

class FoleyTypeData
{
public:
	FoleyInstance				mFoleyInstances[MAX_FOLEY_INSTANCES];
	int							mLastVariationPlayed;

public:
	//FoleyTypeData();
};

class TodFoley
{
public:
	FoleyTypeData				mFoleyTypeData[MAX_FOLEY_TYPES];

public:
	//void						PlayFoley(FoleyType theFoleyType);
	//void						StopFoley(FoleyType theFoleyType);
	//bool						IsFoleyPlaying(FoleyType theFoleyType);
	//void						GamePause(bool theEnteringPause);
	//void						PlayFoleyPitch(FoleyType theFoleyType, float thePitch);
	//void						CancelPausedFoley();
	//void						ApplyMusicVolume(FoleyInstance* theFoleyInstance);
	//void						RehookupSoundWithMusicVolume();
};