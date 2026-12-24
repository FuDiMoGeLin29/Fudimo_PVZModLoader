#pragma once
#include "../PVZForward.h"

namespace Sexy
{
class SoundInstance
{
public:

	virtual ~SoundInstance();  // 0x5C5340
	virtual void Release() = 0;
	virtual void SetBaseVolume(double theArg1) = 0;
	virtual void SetBasePan(int theArg1) = 0;
	virtual void AdjustPitch(double theArg1) = 0;
	virtual void SetVolume(double theArg1) = 0;
	virtual void SetPan(int theArg1) = 0;
	virtual bool Play(bool theArg1, bool theArg2) = 0;
	virtual void Stop() = 0;
	virtual bool IsPlaying() = 0;
	virtual bool IsReleased() = 0;
	virtual double GetVolume() = 0;
};
}
