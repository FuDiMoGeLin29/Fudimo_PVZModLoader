#pragma once
#include "../PVZForward.h"

namespace Sexy
{
class SoundManager
{
public:

	virtual ~SoundManager();
	virtual bool Initialized() = 0;
	virtual bool LoadSound(unsigned int theArg1, const std_string_PVZ& theArg2) = 0;
	virtual int LoadSound(const std_string_PVZ& theArg1) = 0;
	virtual void ReleaseSound(unsigned int theArg1) = 0;
	virtual void SetVolume(double theArg1) = 0;
	virtual bool SetBaseVolume(unsigned int theArg1, double theArg2) = 0;
	virtual bool SetBasePan(unsigned int theArg1, int theArg2) = 0;
	virtual Sexy::SoundInstance* GetSoundInstance(unsigned int theArg1) = 0;
	virtual void ReleaseSounds() = 0;
	virtual void ReleaseChannels() = 0;
	virtual double GetMasterVolume() = 0;
	virtual void SetMasterVolume(double theArg1) = 0;
	virtual void Flush() = 0;
	virtual void SetCooperativeWindow(HWND theArg1, bool theArg2) = 0;
	virtual void StopAllSounds() = 0;
	virtual int GetFreeSoundId() = 0;
	virtual int GetNumSounds() = 0;
};
}
