#pragma once
#include "../PVZForward.h"
#include "Common.h"
// LawnProject declaration only. No 1051 function address is known for this module.
#ifndef __FMODSOUNDMANAGER_H__
#define __FMODSOUNDMANAGER_H__

#include "SoundManager.h"
#include "FModSoundInstance.h"
struct FSOUND_STREAM;

namespace Sexy
{

class FModSoundManager : public SoundManager
{
public:
	double					mMasterVolume;
	FSOUND_STREAM*			mSourceStreams[256];

public:
	FModSoundManager(HWND theWindow);
	virtual ~FModSoundManager();

	virtual bool			Initialized();

	virtual bool			LoadSound(unsigned int theSfxID, const std_string_PVZ& theFilename);
	virtual int			LoadSound(const std_string_PVZ& theFilename);
	virtual void			SetVolume(double theVolume);

	virtual SoundInstance*	GetSoundInstance(unsigned int theSfxID);

	virtual void			ReleaseSounds();
	virtual void			ReleaseChannels();

	virtual double			GetMasterVolume();
	virtual void			SetMasterVolume(double theVolume);

	virtual void			Flush();
	virtual void			SetCooperativeWindow(HWND theHWnd, bool isWindowed);
};

}

#endif
