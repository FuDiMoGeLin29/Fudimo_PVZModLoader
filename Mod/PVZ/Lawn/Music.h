#pragma once
#include "../PVZForward.h"

enum MusicBurstState
{
	MUSIC_BURST_OFF,
	MUSIC_BURST_STARTING,
	MUSIC_BURST_ON,
	MUSIC_BURST_FINISHING,
};

enum MusicDrumsState
{
	MUSIC_DRUMS_OFF,
	MUSIC_DRUMS_ON_QUEUED,
	MUSIC_DRUMS_ON,
	MUSIC_DRUMS_OFF_QUEUED,
	MUSIC_DRUMS_FADING,
};

enum MusicFile : int
{
	MUSIC_FILE_NONE = -1,
	MUSIC_FILE_MAIN_MUSIC = 1,
	MUSIC_FILE_DRUMS,
	MUSIC_FILE_HIHATS,
	MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN,
	NUM_MUSIC_FILES,
};

enum MusicTune : int
{
	MUSIC_TUNE_NONE = -1,
	MUSIC_TUNE_DAY_GRASSWALK = 1,
	MUSIC_TUNE_NIGHT_MOONGRAINS,
	MUSIC_TUNE_POOL_WATERYGRAVES,
	MUSIC_TUNE_FOG_RIGORMORMIST,
	MUSIC_TUNE_ROOF_GRAZETHEROOF,
	MUSIC_TUNE_CHOOSE_YOUR_SEEDS,
	MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME,
	MUSIC_TUNE_ZEN_GARDEN,
	MUSIC_TUNE_PUZZLE_CEREBRAWL,
	MUSIC_TUNE_MINIGAME_LOONBOON,
	MUSIC_TUNE_CONVEYER,
	MUSIC_TUNE_FINAL_BOSS_BRAINIAC_MANIAC,
	MUSIC_TUNE_CREDITS_ZOMBIES_ON_YOUR_LAWN,
	NUM_MUSIC_TUNES,
};

class Music
{
public:
	LawnApp* mApp;	// +0x0
	Sexy::MusicInterface* mMusicInterface;	// +0x4
	MusicTune mCurMusicTune;	// +0x8
	MusicFile mCurMusicFileMain;	// +0xC
	MusicFile mCurMusicFileDrums;	// +0x10
	MusicFile mCurMusicFileHihats;	// +0x14
	int mBurstOverride;	// +0x18
	int mBaseBPM;	// +0x1C
	int mBaseModSpeed;	// +0x20
	MusicBurstState mMusicBurstState;	// +0x24
	int mBurstStateCounter;	// +0x28
	MusicDrumsState mMusicDrumsState;	// +0x2C
	int mQueuedDrumTrackPackedOrder;	// +0x30
	int mDrumsStateCounter;	// +0x34
	int mPauseOffset;	// +0x38
	int mPauseOffsetDrums;	// +0x3C
	bool mPaused;	// +0x40
	bool mMusicDisabled;	// +0x41
	int mFadeOutCounter;	// +0x44
	int mFadeOutDuration;	// +0x48

	Music();  // 0x45A260
	bool TodLoadMusic(MusicFile theMusicFile, const std_string_PVZ& theFileName);  // 0x45A2C0
	void SetupMusicFileForTune(MusicFile theMusicFile, MusicTune theMusicTune);  // 0x45A6C0
	void MusicTitleScreenInit();  // 0x45A8A0
	void MusicInit();  // 0x45A980
	void MusicCreditScreenInit();  // 0x45AAC0
	void StopAllMusic();  // 0x45ABB0
	int GetBassMusicHandle(MusicFile theMusicFile);  // 0x45AC20
	void PlayFromOffset(MusicFile theMusicFile, int theOffset, double theVolume);  // 0x45AC70
	void PlayMusic(MusicTune theMusicTune, int theOffset = -1, int theDrumsOffset = -1);  // 0x45ADB0
	void MusicResyncChannel(MusicFile theMusicFileToMatch, MusicFile theMusicFileToSync);  // 0x45B1B0
	void StartBurst();  // 0x45B240
	void UpdateMusicBurst();  // 0x45B260
	void MusicUpdate();  // 0x45B670
	void MakeSureMusicIsPlaying(MusicTune theMusicTune);  // 0x45B750
	void StartGameMusic();  // 0x45B770
	void GameMusicPause(bool thePause);  // 0x45B930
};

class MusicFileData
{
public:
	unsigned char* mFileData;	// +0x0

};

PakInterfaceBase* GetPakPtr_Music();  // 0x45A0C0

PFILE* p_fopen_Music(const char* theFileName);  // 0x45A130

int p_fclose_Music(PFILE* theFile);  // 0x45A190

int p_fseek_Music(PFILE* theFile, int theOrigin);  // 0x45A1D0

int p_ftell_Music(PFILE* theFile);  // 0x45A200

int p_fread_Music(void* thePtr, int theCount, PFILE* theFile);  // 0x45A230
