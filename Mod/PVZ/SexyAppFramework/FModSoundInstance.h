#pragma once
#include "../PVZForward.h"
#include "Common.h"
// LawnProject declaration only. No 1051 function address is known for this module.
#ifndef __FMODSOUNDINSTANCE_H__
#define __FMODSOUNDINSTANCE_H__

#include "SoundInstance.h"
struct FSOUND_STREAM;

namespace Sexy
{

class FModSoundInstance : public SoundInstance
{
public:
	int						mChannelNum;
	FSOUND_STREAM*			mStream;

public:
	FModSoundInstance();
	virtual ~FModSoundInstance();
	virtual void			Release();

	virtual void			SetVolume(double theVolume);
	virtual void			SetPan(int thePosition);

	virtual bool			Play(bool looping, bool autoRelease);
	virtual void			Stop();
	virtual bool			IsPlaying();
	virtual bool			IsReleased();
};

}

#endif
