#pragma once
#include "../ModInterface/IModResource.h"
#include "ModAudio.h"
#include "ModFont.h"
#include <atomic>

class TodFoley;

class FudimoIModResource : public IModResource
{
private:
	IMemory64* QueryMemory64() override;
	ModAudio::Catalog mCatalog;
	ModFont::Catalog mFonts;
	LawnApp* mApp = nullptr;
	std::atomic<DWORD> mAudioThread = 0;
	std::vector<FoleyParams> mFoleyTable;
	bool mMusicReady = false;
	FoleyParams* mOriginalFoley = nullptr;

	bool InitFoley();
	bool InitMusic();
	void LoadingCompleted(LawnApp* theApp);
	void Shutdown(LawnApp* theApp);
	bool LoadMusic(ModAudio::Song& theSong);
	int LoadSound(ModAudio::Sample& theSound);
	void SoundReleased(Sexy::SoundManager* theManager, int theId);
	bool OnAudioThread() const { return mAudioThread.load() == GetCurrentThreadId(); }
	void UpdateFoleyDefinitions();
	bool CanPlayFoley(int theType, const TodFoley* theSystem) const;
	void PlayTune(Music* theMusic, int theTune, int theOffset, const bool* theLoop);
public:
	bool Init();
	int GetFoleyCapacity(const TodFoley* theFoley) const;
	ModFont::Catalog& GetFonts() { return mFonts; }
	ModAudio::Catalog& GetCatalog() { return mCatalog; }
	static ModAudio::Catalog& GetAudioCatalog();
	static bool ValidTune(int theTune);
	static bool StartGameMusic(Music* theMusic, int theTune);

	int LoadNewSound(const char* theFilename) override;
	void PlayNewSound(int theSoundId) override;
	int LoadNewMusic(const char* theFilename) override;
	void PlayNewMusic(int theMusicId, bool theLoop) override;
	void StopNewMusic(int theMusicId) override;
	MusicFile GetMusicFile(int theMusicTune) override;
};
