#pragma once
#include "../PVZForward.h"
#include "SoundInstance.h"

namespace Sexy
{
class DSoundInstance : public Sexy::SoundInstance
{
public:
	Sexy::DSoundManager* mSoundManagerP;	// +0x4
	void* mSourceSoundBuffer;	// +0x8
	void* mSoundBuffer;	// +0xC
	bool mAutoRelease;	// +0x10
	bool mHasPlayed;	// +0x11
	bool mReleased;	// +0x12
	int mBasePan;	// +0x14
	double mBaseVolume;	// +0x18
	int mPan;	// +0x20
	unsigned char mReserved24[0x4];
	double mVolume;	// +0x28
	unsigned long mDefaultFrequency;	// +0x30
	unsigned char mReserved34[0x4];

	DSoundInstance(Sexy::DSoundManager* theSoundManager, IDirectSoundBuffer* theSourceSound);  // 0x5C7B20
	virtual ~DSoundInstance();  // 0x5C7C80
	virtual void Release() override;  // 0x5C7D90
	virtual void SetBaseVolume(double theBaseVolume) override;  // 0x5C7DE0
	virtual void SetBasePan(int theBasePan) override;  // 0x5C7E00
	virtual void AdjustPitch(double theNumSteps) override;  // 0x5C7EB0
	virtual void SetVolume(double theVolume) override;  // 0x5C7DA0
	virtual void SetPan(int thePosition) override;  // 0x5C7DC0
	virtual bool Play(bool looping, bool autoRelease) override;  // 0x5C7E20
	virtual void Stop() override;  // 0x5C7E80
	virtual bool IsPlaying() override;  // 0x5C7F40
	virtual bool IsReleased() override;  // 0x5C7F70
	virtual double GetVolume() override;  // 0x5C7FA0
	void RehupVolume();  // 0x5C7CE0
	void RehupPan();  // 0x5C7D70
};
}
