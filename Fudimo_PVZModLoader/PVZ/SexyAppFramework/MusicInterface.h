#pragma once
#include "../PVZForward.h"

namespace Sexy
{
class MusicInterface
{
public:

	MusicInterface();  // 0x5CB300
	virtual ~MusicInterface();  // 0x5CB330
	virtual bool LoadMusic(int theSongId, const std_string_PVZ& theFileName);  // vftable + 0x4
	virtual void PlayMusic(int theSongID, int theOffset, bool noLoop);  // 0x5CB350
	virtual void StopMusic(int theSongId);  // vftable + 0xC
	virtual void PauseMusic(int theSongId);  // vftable + 0x10
	virtual void ResumeMusic(int theSongId);  // vftable + 0x14
	virtual void StopAllMusic();  // vftable + 0x18
	virtual void UnloadMusic(int theSongId);  // vftable + 0x1C
	virtual void UnloadAllMusic();  // vftable + 0x20
	virtual void PauseAllMusic();  // vftable + 0x24
	virtual void ResumeAllMusic();  // vftable + 0x28
	virtual void FadeIn(int theSongId, int theOffset, double theSpeed, bool noLoop);  // 0x5CB340
	virtual void FadeOut(int theSongId, bool stopSong, double theSpeed);  // vftable + 0x30
	virtual void FadeOutAll(bool stopSong, double theSpeed);  // vftable + 0x34
	virtual void SetSongVolume(int theSongId, double theVolume);  // vftable + 0x38
	virtual void SetSongMaxVolume(int theSongId, double theMaxVolume);  // vftable + 0x3C
	virtual bool IsPlaying(int theSongId);  // vftable + 0x40
	virtual void SetVolume(double theVolume);  // vftable + 0x44
	virtual void SetMusicAmplify(int theSongId, double theAmp);  // vftable + 0x48
	virtual void Update();  // vftable + 0x4C
};
}
