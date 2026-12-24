#pragma once
#include "MusicInterface.h"
#include "../PVZForward.h"

namespace Sexy
{
class BassMusicInfo
{
public:
	unsigned long mHMusic;	// +0x0
	unsigned long mHStream;	// +0x4
	double mVolume;	// +0x8
	double mVolumeAdd;	// +0x10
	double mVolumeCap;	// +0x18
	bool mStopOnFade;	// +0x20
	unsigned char mReserved21[0x7];

	BassMusicInfo();  // 0x5C8740
};
}

namespace Sexy
{
class BassMusicInterface : public Sexy::MusicInterface
{
public:
	UnknownClass<0xC> mMusicMap;	// +0x4
	int mMaxMusicVolume;	// +0x10
	int mMusicLoadFlags;	// +0x14

	BassMusicInterface(HWND theHWnd);  // 0x5C8760
	virtual ~BassMusicInterface();  // 0x5C8990
	virtual bool LoadMusic(int theSongId, const std_string_PVZ& theFileName) override;  // 0x5C8A10
	virtual void PlayMusic(int theSongID, int theOffset, bool noLoop) override;  // 0x5C8D20
	virtual void StopMusic(int theSongID) override;  // 0x5C8E50
	virtual void PauseMusic(int theSongId) override;  // 0x5C90E0
	virtual void ResumeMusic(int theSongId) override;  // 0x5C9280
	virtual void StopAllMusic() override;  // 0x5C8EC0
	virtual void UnloadMusic(int theSongID) override;  // 0x5C8F40
	virtual void UnloadAllMusic() override;  // 0x5C8FF0
	virtual void PauseAllMusic() override;  // 0x5C9150
	virtual void ResumeAllMusic() override;  // 0x5C91F0
	virtual void FadeIn(int theSongId, int theOffset, double theSpeed, bool noLoop) override;  // 0x5C92F0
	virtual void FadeOut(int theSongId, bool stopSong, double theSpeed) override;  // 0x5C9430
	virtual void FadeOutAll(bool stopSong, double theSpeed) override;  // 0x5C94A0
	virtual void SetSongVolume(int theSongID, double theVolume) override;  // 0x5C95A0
	virtual void SetSongMaxVolume(int theSongID, double theMaxVolume) override;  // 0x5C9630
	virtual bool IsPlaying(int theSongID) override;  // 0x5C96D0
	virtual void SetVolume(double theVolume) override;  // 0x5C9520
	virtual void SetMusicAmplify(int theSongId, double theAmp) override;  // 0x5C9750
	virtual void Update() override;  // 0x5C97E0
	unsigned int GetMusicOrder(int theSongID);  // 0x5C9900
};
}
