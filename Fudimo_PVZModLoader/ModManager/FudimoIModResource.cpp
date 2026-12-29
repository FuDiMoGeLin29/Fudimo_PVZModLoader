#include "FudimoIModResource.h"
#include "Memory64.h"
#include "AlmanacDemo.h"
#include "ModManager.h"
#include "ModSoundManager.h"
#include "ModEventManager.h"
#include "ModLoaderLogger.h"
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"
#include "../PatchFunction.h"
#include <intrin.h>

namespace
{
	using namespace HookAsm;
	static_assert(NUM_FOLEY == 104);
	static_assert(sizeof(FoleyParams) == 0x34 && sizeof(FoleyTypeData) == 0xA4);
	static_assert(offsetof(LawnApp, mSoundSystem) == 0x784 && offsetof(LawnApp, mMusic) == 0x83C);
	static_assert(offsetof(Music, mCurMusicTune) == 8 && offsetof(Music, mCurMusicFileMain) == 0xC);

	FudimoIModResource* Audio()
	{
		return gModManager->getIModResource();
	}

	void LoadFailed(const ModInformation* theMod, const std::string& thePath)
	{
		ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s 音频加载失败：%s", theMod->mModId.c_str(), thePath.c_str());
	}
}

int FudimoIModResource::GetFoleyCapacity(const TodFoley* theFoley) const
{
	if (!mApp || mApp->mSoundSystem != theFoley || !mOriginalFoley) return MAX_FOLEY_TYPES;
	return (std::max)(MAX_FOLEY_TYPES, (int)mFoleyTable.size());
}

ModAudio::Catalog& FudimoIModResource::GetAudioCatalog()
{
	return Audio()->mCatalog;
}

bool FudimoIModResource::ValidTune(int theTune)
{
	if (theTune < NUM_MUSIC_TUNES)
		return theTune == MUSIC_TUNE_NONE || theTune > 0;
	return Audio()->mCatalog.ValidTune(theTune);
}

int FudimoIModResource::LoadSound(ModAudio::Sample& theSound)
{
	if (theSound.mId >= 0)
		return theSound.mId;

	auto aManager = mApp->mSoundManager;
	if (!aManager || !aManager->Initialized())
		return -1;

	// 按原版资源管理器的两步加载，避免按文件名查找时命中 DSound 留下的失败记录。
	int anId = aManager->GetFreeSoundId();
	if (anId < 0)
		return -1;

	ModResourceFiles::Scope aScope(*theSound.mMod);
	if (!aManager->LoadSound(anId, std_string_PVZ(theSound.mPath.c_str())))
		return -1;

	theSound.mId = theSound.mVariable = anId;
	for (auto anOutput : theSound.mOutputs)
		*anOutput = anId;
	// 首次加载失败后，运行时补载同一文件也要恢复依赖它的 Foley 变体。
	if (mOriginalFoley && !theSound.mOutputs.empty())
		UpdateFoleyDefinitions();
	return anId;
}

__declspec(noinline) IMemory64* FudimoIModResource::QueryMemory64()
{
	auto host = Memory64::gHost.load();
	return host ? host->GetAccess(gModManager->getCurrentMod(_ReturnAddress())) : nullptr;
}

void FudimoIModResource::SoundReleased(Sexy::SoundManager* theManager, int theId)
{
	if (!mApp || theManager != mApp->mSoundManager) return;

	// 直接调用原版 ReleaseSound 或覆盖同一编号时，旧注册及其 Foley 不能指向新音效。
	bool aChanged = false;
	for (auto& aSound : mCatalog.mSounds)
	{
		if (aSound.mId < 0 || (theId >= 0 && aSound.mId != theId)) continue;
		for (auto anOutput : aSound.mOutputs)
			*anOutput = -1;
		aSound.mId = aSound.mVariable = -1;
		aChanged = true;
	}
	if (aChanged && mOriginalFoley)
		UpdateFoleyDefinitions();
}

int FudimoIModResource::LoadNewSound(const char* theFilename)
{
	if (!OnAudioThread()) return -1;
	auto aMod = gModManager->getCurrentMod(_ReturnAddress());
	auto aCount = mCatalog.mSounds.size();
	auto aSound = mCatalog.AddSound(aMod, theFilename, nullptr);
	if (aSound && LoadSound(*aSound) >= 0)
		return aSound->mId;
	if (mCatalog.mSounds.size() > aCount)
		mCatalog.mSounds.pop_back();
	return -1;
}

void FudimoIModResource::PlayNewSound(int theSoundId)
{
	if (OnAudioThread() && ModSoundManager::IsValid(mApp->mSoundManager, theSoundId))
		mApp->PlaySample(theSoundId);
}

bool FudimoIModResource::LoadMusic(ModAudio::Song& theSong)
{
	if (theSong.mLoaded) return true;
	auto aMusic = mApp->mMusic;
	if (!mMusicReady || !aMusic || aMusic->mMusicDisabled || !aMusic->mMusicInterface)
		return false;

	// TodLoadMusic 直接访问 BassMusicInterface 的成员，无声设备使用的空接口不具备这些字段。
	if (!NativeAudio::HasBass(*aMusic))
		return false;

	ModResourceFiles::Scope aScope(*theSong.mMod);
	theSong.mLoaded = aMusic->TodLoadMusic(theSong.mFile, std_string_PVZ(theSong.mPath.c_str()));
	return theSong.mLoaded;
}

int FudimoIModResource::LoadNewMusic(const char* theFilename)
{
	if (!OnAudioThread()) return -1;
	auto aMod = gModManager->getCurrentMod(_ReturnAddress());
	size_t aCount = mCatalog.mSongs.size();
	auto aSong = mCatalog.AddMusic(aMod, theFilename, true, 0, true);
	if (aSong && LoadMusic(*aSong))
		return aSong->mTune;
	if (mCatalog.mSongs.size() > aCount)
		mCatalog.mSongs.pop_back();
	return -1;
}

MusicFile FudimoIModResource::GetMusicFile(int theMusicTune)
{
	if (!OnAudioThread()) return MUSIC_FILE_NONE;
	auto aSong = mCatalog.FindTune(theMusicTune);
	return aSong && aSong->mLoaded ? aSong->mFile : MUSIC_FILE_NONE;
}

void FudimoIModResource::PlayTune(Music* theMusic, int theTune, int theOffset, const bool* theLoop)
{
	auto aSong = mCatalog.FindTune(theTune);
	if (!aSong || !aSong->mLoaded || !theMusic || theMusic->mMusicDisabled || !theMusic->mMusicInterface)
		return;

	// GameMusicPause 恢复时会再次进入 PlayMusic，保留原版取得的位置和本次播放的循环方式。
	bool aResume = theMusic->mPaused && theMusic->mCurMusicTune == theTune && theOffset >= 0 && !theLoop;
	if (!aResume)
	{
		theMusic->StopAllMusic();
		aSong->mPlayingLoop = theLoop ? *theLoop : aSong->mLoop;
	}

	theMusic->mCurMusicTune = aSong->mTune;
	theMusic->mCurMusicFileMain = aSong->mFile;
	theMusic->mCurMusicFileDrums = MUSIC_FILE_NONE;
	theMusic->mCurMusicFileHihats = MUSIC_FILE_NONE;
	theMusic->mPaused = false;
	int anOffset = theOffset < 0 ? aSong->mOffset : theOffset;
	// 1051 的 PlayFromOffset 只给片尾流设置单次播放。流式文件的单次播放仍交给同一个音乐接口。
	// 模块音乐的位置包含段号和行号，必须经过 PlayFromOffset 才能保留高 16 位。
	if (aSong->mStreamData && !aSong->mPlayingLoop)
		theMusic->mMusicInterface->PlayMusic(aSong->mFile, anOffset, true);
	else
		theMusic->PlayFromOffset(aSong->mFile, anOffset, 1.0);
}

void FudimoIModResource::PlayNewMusic(int theMusicId, bool theLoop)
{
	if (OnAudioThread()) PlayTune(mApp->mMusic, theMusicId, -1, &theLoop);
}

void FudimoIModResource::StopNewMusic(int theMusicId)
{
	if (OnAudioThread() && mApp->mMusic && mApp->mMusic->mCurMusicTune == theMusicId && mCatalog.FindTune(theMusicId))
		mApp->mMusic->StopAllMusic();
}

bool FudimoIModResource::StartGameMusic(Music* theMusic, int theTune)
{
	// 资源缺失时让原版 StartGameMusic 按关卡选择默认曲目。
	if (!theMusic || theTune <= 0 || (theTune >= NUM_MUSIC_TUNES && Audio()->GetMusicFile(theTune) == MUSIC_FILE_NONE))
		return false;
	theMusic->MakeSureMusicIsPlaying(static_cast<MusicTune>(theTune));
	return true;
}

void FudimoIModResource::UpdateFoleyDefinitions()
{
	for (const auto& aFoley : mCatalog.mFoley)
		mFoleyTable[aFoley.mFoleyType] = ModAudio::Catalog::ResolveFoley(aFoley,
			[this](int id) { return ModSoundManager::IsValid(mApp->mSoundManager, id); });
}

void FudimoIModResource::LoadingCompleted(LawnApp* theApp)
{
	if (!theApp || mApp) return;
	mApp = theApp;
	for (auto& aSound : mCatalog.mSounds)
		if (LoadSound(aSound) < 0)
			LoadFailed(aSound.mMod, aSound.mPath);

	// 原版加载线程已写入 104 条定义。音效编号回填之后才公布扩展表。
	if (!mFoleyTable.empty() && mApp->mSoundSystem)
	{
		auto& aTable = NativeAudio::FoleyTable();
		auto& aCount = NativeAudio::FoleyCount();
		if (aTable && aCount == NUM_FOLEY)
		{
			std::copy_n(aTable, NUM_FOLEY, mFoleyTable.begin());
			UpdateFoleyDefinitions();
			mOriginalFoley = aTable;
			aTable = mFoleyTable.data();
			aCount = (int)mFoleyTable.size();
		}
		else
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Foley 原版定义表异常，已禁用新增 Foley");
	}

	for (auto& aSong : mCatalog.mSongs)
		if (!LoadMusic(aSong))
			LoadFailed(aSong.mMod, aSong.mPath);

	// 以原版 LoadingCompleted 所在线程为准，加载器的初始化线程可能早已退出。
	mAudioThread.store(GetCurrentThreadId());
	mFonts.Load(theApp);
	ModEventManager::LoadingCompleted(theApp);
}

void FudimoIModResource::Shutdown(LawnApp* theApp)
{
	if (!mApp || mApp != theApp) return;
	AlmanacDemo::Reset();  // Release the preview channels before the sound manager and definitions.
	theApp->KillGameScene(false);
	ModEventManager::Shutdown(theApp);
	Memory64::Stop();
	mAudioThread.store(0);
	mFonts.Release();
	auto aMusic = mApp->mMusic;
	if (aMusic && aMusic->mMusicInterface)
	{
		if (mCatalog.FindTune(aMusic->mCurMusicTune))
			aMusic->StopAllMusic();
		for (auto& aSong : mCatalog.mSongs)
		{
			if (!aSong.mLoaded) continue;
			// BASS 直到 UnloadMusic 仍可能读取流式缓冲区。
			aMusic->mMusicInterface->UnloadMusic(aSong.mFile);
			delete[] aSong.mStreamData;
			aSong.mStreamData = nullptr;
			aSong.mLoaded = false;
		}
	}
	if (mOriginalFoley && NativeAudio::FoleyTable() == mFoleyTable.data())
	{
		NativeAudio::FoleyCount() = NUM_FOLEY;
		NativeAudio::FoleyTable() = mOriginalFoley;
	}
	mOriginalFoley = nullptr;
	// 所有 Sample 和 Foley 实例由原版 SoundManager 统一释放。
	mApp = nullptr;
}

bool FudimoIModResource::InitMusic()
{
	using namespace HookAsm;
	// 0x6A9ED0 只有 NUM_MUSIC_FILES 个指针，紧随其后的是 0x6A9EE4 动画定义数量。
	// 只改写新增文件的缓存去向，原版流、文件读取和音乐播放列表仍走 TodLoadMusic。
	if (HookBegin((LPVOID)0x45A62B, [](Register& r) {
		if ((unsigned)r.ecx < NUM_MUSIC_FILES) return;
		if (auto aSong = Audio()->mCatalog.FindFile(r.ecx))
			aSong->mStreamData = (unsigned char*)r.edi;
		r.eip = 0x45A632;
		}) != ErrorOk) return false;

	// 1051 对原版模块按曲目开关各声部。新增文件保留自身的通道音量。
	if (HookBegin((LPVOID)0x45A6C0, [](Register& r) {
		if (r.ecx >= NUM_MUSIC_FILES && Audio()->mCatalog.FindFile(r.ecx))
			r.eip = Asm_Ret(4);
		}) != ErrorOk) return false;

	// PlayFromOffset 的模块分支固定 push 0x8204。保留其余标志，仅按本次播放方式清除循环位。
	if (HookBegin((LPVOID)0x45AD63, [](Register& r) {
		if (r.ebp < NUM_MUSIC_FILES) return;
		auto aSong = Audio()->mCatalog.FindFile(r.ebp);
		if (aSong && !aSong->mPlayingLoop)
			*reinterpret_cast<unsigned int*>(r.esp) &= ~4u;
		}, OriginalCodeLocation_Front) != ErrorOk) return false;

	// PlayMusic 的 ECX 是曲目，EDX 是偏移，ESI 是 Music。原版跳转表只接受 1～13。
	if (HookBegin((LPVOID)0x45ADB0, [](Register& r) {
		auto aMusic = (Music*)r.esi;
		if (r.ecx <= 0)
		{
			if (r.ecx == MUSIC_TUNE_NONE)
				aMusic->StopAllMusic();
			r.eip = Asm_Ret();
		}
		else if (r.ecx >= NUM_MUSIC_TUNES)
		{
			Audio()->PlayTune(aMusic, r.ecx, r.edx, nullptr);
			r.eip = Asm_Ret();
		}
		else if (aMusic->mCurMusicTune >= NUM_MUSIC_TUNES)
		{
			aMusic->StopAllMusic();
		}
		}) != ErrorOk) return false;

	// MakeSureMusicIsPlaying 会先停止正在播放的曲目，缺失资源须在此之前拦截。
	if (HookBegin((LPVOID)0x45B750, [](Register& r) {
		if (r.edi > 0 && r.edi < NUM_MUSIC_TUNES)
			return;
		auto aMusic = (Music*)r.eax;
		auto aSong = Audio()->mCatalog.FindTune(r.edi);
		if (!aSong || !aSong->mLoaded || aMusic->mMusicDisabled || !aMusic->mMusicInterface)
		{
			if (r.edi == MUSIC_TUNE_NONE)
				aMusic->StopAllMusic();
			r.eip = Asm_Ret();
			return;
		}

		// 原版只比较曲目编号。一次性曲目自然结束时编号还在，允许再次点播。
		if (aMusic->mCurMusicTune == r.edi && !aSong->mPlayingLoop && !aMusic->mPaused &&
			!aMusic->mMusicInterface->IsPlaying(aSong->mFile))
			aMusic->StopAllMusic();
		}) != ErrorOk) return false;

	return true;
}

bool FudimoIModResource::CanPlayFoley(int theType, const TodFoley* theSystem) const
{
	// A Mod may have cached the paused level's system before entering the preview.
	if (AlmanacDemo::Simulating() && (!mApp || !mApp->mSoundManager || !theSystem || theSystem != mApp->mSoundSystem))
		return false;
	if (theType < NUM_FOLEY)
		return theType >= 0;
	return mOriginalFoley && (size_t)theType < mFoleyTable.size() && mFoleyTable[theType].mSfxID[0];
}

bool FudimoIModResource::InitFoley()
{
	using namespace HookAsm;
	// 1051 passes the system on the stack for PlayFoley, in ECX for
	// PlayFoleyPitch and in EDI for StopFoley and IsFoleyPlaying.

	// 原版先随机选择变调，再从候选音效中取一个。若没有加载成功的变体，两处都必须提前返回。
	if (HookBegin((LPVOID)0x515240, [](Register& r) {
		if (!Audio()->CanPlayFoley(r.esi, *reinterpret_cast<TodFoley**>(r.esp + 4))) r.eip = Asm_Ret(4);
		}) != ErrorOk) return false;
	if (HookBegin((LPVOID)0x515020, [](Register& r) {
		if (!Audio()->CanPlayFoley(r.eax, reinterpret_cast<TodFoley*>(r.ecx))) r.eip = Asm_Ret(4);
		}) != ErrorOk) return false;
	if (HookBegin((LPVOID)0x515290, [](Register& r) {
		if (!Audio()->CanPlayFoley(r.eax, reinterpret_cast<TodFoley*>(r.edi))) r.eip = Asm_Ret();
		}) != ErrorOk) return false;
	if (HookBegin((LPVOID)0x515560, [](Register& r) {
		if (!Audio()->CanPlayFoley(r.eax, reinterpret_cast<TodFoley*>(r.edi)))
		{
			r.eax = 0;
			r.eip = Asm_Ret();
		}
		}) != ErrorOk) return false;

	// LawnApp::Init 分配 mSoundSystem 后原地构造各 FoleyTypeData，循环初值是容量减一。
	if (mCatalog.mFoley.empty()) return true;
	if (!NativeAudio::ReserveFoley(mCatalog.FoleyCapacity())) return false;
	mFoleyTable.resize(NUM_FOLEY + mCatalog.mFoley.size());
	return true;
}

bool FudimoIModResource::Init()
{
	using namespace HookAsm;
	if (mCatalog.mClosed) return false;
	mCatalog.mClosed = true;
	mFonts.Close();
	if (HookBegin((LPVOID)0x44F200, [](Register& r) { Audio()->Shutdown((LawnApp*)r.ecx); }) != ErrorOk)
		return false;
	if (HookBegin((LPVOID)0x452CB0, [](Register& r) { Audio()->LoadingCompleted((LawnApp*)r.ecx); }) != ErrorOk)
		return false;

	bool aSoundReady = ModSoundManager::Init([](Sexy::SoundManager* manager, int id) {
		Audio()->SoundReleased(manager, id);
		});
	mMusicReady = InitMusic();
	return InitFoley() && mMusicReady && aSoundReady;
}
