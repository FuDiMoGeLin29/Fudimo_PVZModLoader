#pragma once
#include "MusicInterface.h"
#include "../PVZForward.h"

namespace Sexy
{
class FModMusicInfo
{
public:
	void* mHSample;	// +0x0
	void* mHMusic;	// +0x4
	double mVolume;	// +0x8
	double mVolumeAdd;	// +0x10
	double mVolumeCap;	// +0x18
	bool mStopOnFade;	// +0x20
	bool mRepeats;	// +0x21
	unsigned char mReserved22[0x6];

	FModMusicInfo();  // 0x5C9E40
};
}

namespace Sexy
{
class FModMusicInterface : public Sexy::MusicInterface
{
public:
	UnknownClass<0xC> mMusicMap;	// +0x4
	double mMasterVolume;	// +0x10
	int mMaxMusicVolume;	// +0x18
	int mMaxSampleVolume;	// +0x1C

	FModMusicInterface();  // 0x5C9E60
	virtual bool LoadSample(int theSongId, const std_string_PVZ& theFileName, bool repeat);  // 0x5CA4B0
	virtual bool LoadSample(int theSongId, const std_string_PVZ& theIntroFileName, const std_string_PVZ& theRepeatFileName, bool repeat);  // 0x5CA5D0
	virtual ~FModMusicInterface();  // 0x5C9F30
	virtual bool LoadMusic(int theSongId, const std_string_PVZ& theFileName) override;  // 0x5CA9D0
	virtual void PlayMusic(int theSongID, int theOffset, bool noLoop) override;  // 0x5CAA50
	virtual void StopMusic(int theSongID) override;  // 0x5CAC90
	virtual void PauseMusic(int theSongId) override;  // 0x5CAB90
	virtual void ResumeMusic(int theSongId) override;  // 0x5CAC10
	virtual void StopAllMusic() override;  // 0x5CAD10
	virtual void FadeIn(int theSongId, int theOffset, double theSpeed, bool noLoop) override;  // 0x5CADB0
	virtual void FadeOut(int theSongId, bool stopSong, double theSpeed) override;  // 0x5CAF10
	virtual void SetSongVolume(int theSongID, double theVolume) override;  // 0x5CB050
	virtual bool IsPlaying(int theSongID) override;  // 0x5CB110
	virtual void SetVolume(double theVolume) override;  // 0x5CAF80
	virtual void Update() override;  // 0x5CB190
	static int LoadFMODSample(const std_string_PVZ& theFileName);  // 0x5C9F90
};
}
