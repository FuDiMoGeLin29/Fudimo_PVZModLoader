#pragma once
#include "../ModInterface/IModResource.h"
#include "ModAudio.h"
#include "ModFont.h"
#include <atomic>

class TodFoley;

class FudimoIModResource : public IModResource
{
private:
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
	bool LoadMusic(ModAudio::SongFile& theFile);
	int LoadSound(ModAudio::Sample& theSound);
	void SoundReleased(Sexy::SoundManager* theManager, int theId);
	bool OnAudioThread() const { return mAudioThread.load() == GetCurrentThreadId(); }
	void UpdateFoleyDefinitions();
	bool CanPlayFoley(int theType, const TodFoley* theSystem) const;
	void PlayTune(Music* theMusic, int theTune, int theOffset);
public:
	bool Init();
	int GetFoleyCapacity(const TodFoley* theFoley) const;
	ModFont::Catalog& GetFonts() { return mFonts; }
	ModAudio::Catalog& GetCatalog() { return mCatalog; }
	static ModAudio::Catalog& GetAudioCatalog();
	static bool ValidTune(int theTune);
	static bool StartGameMusic(Music* theMusic, int theTune);

	int LoadNewSound(const char* theFilename) override;

private:
	// Keep v1-v3 slots 2 through 7 private to the loader. Old Win32 DLLs
	// still expect the callee to pop each method's original arguments.
	virtual void Reserved2(int) {}
	virtual int Reserved3(const char*) { return -1; }
	virtual void Reserved4(int, bool) {}
	virtual void Reserved5(int) {}
	virtual MusicFile Reserved6(int) { return MUSIC_FILE_NONE; }
	virtual void* Reserved7() { return nullptr; }
};
