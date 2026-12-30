#pragma once
#include "ModResourceFiles.h"
#include "../PatchFunction.h"
#include "../PVZ/Lawn/LawnApp.h"
#include "../PVZ/Lawn/Music.h"
#include <algorithm>
#include <cmath>
#include <climits>
#include <string>
#include <vector>
#include <deque>
#include <memory>

// 1051 的 MusicTune 表示曲目，MusicFile 是音乐接口中真正加载的文件。
// 同一 Mod、同一路径的不同播放方式共用一个文件。两组编号只在本次启动中有效。
namespace ModAudio
{
	// 文件由音频系统加载一次。曲目只存播放设置和对应的文件编号。
	struct SongFile
	{
		ModInformation* mMod;
		std::string mPath;
		MusicFile mFile;
		bool mLoaded = false;
		std::unique_ptr<unsigned char[]> mStreamData;
	};

	struct Song
	{
		MusicTune mTune;
		MusicFile mFile;
		bool mLoop;
		int mOffset;
		bool mPlayingLoop = false;
	};

	struct Sample
	{
		ModInformation* mMod;
		std::string mPath;
		int mId = -1;
		std::vector<int*> mOutputs;
		int mVariable = -1;

		int& Variable() { return mOutputs.empty() ? mVariable : *mOutputs.front(); }
	};

	using ModResourceFiles::ResourcePath;

	class Catalog
	{
	public:
		std::vector<SongFile> mFiles;
		std::vector<Song> mSongs;
		// LoadNewSound 可以在游戏中继续添加。GetSoundRefById 返回的引用必须保持有效。
		std::deque<Sample> mSounds;
		std::vector<FoleyParams> mFoley;
		bool mClosed = false;

		Song* FindTune(int theTune)
		{
			if (theTune < NUM_MUSIC_TUNES) return nullptr;
			size_t anIndex = theTune - NUM_MUSIC_TUNES;
			return anIndex < mSongs.size() ? &mSongs[anIndex] : nullptr;
		}

		SongFile* FindFile(int theFile)
		{
			if (theFile < NUM_MUSIC_FILES) return nullptr;
			size_t anIndex = theFile - NUM_MUSIC_FILES;
			return anIndex < mFiles.size() ? &mFiles[anIndex] : nullptr;
		}

		Song* FindLoadedTune(int theTune)
		{
			auto aSong = FindTune(theTune);
			auto aFile = aSong ? FindFile(aSong->mFile) : nullptr;
			return aFile && aFile->mLoaded ? aSong : nullptr;
		}

		bool ValidTune(int theTune) const
		{
			return theTune == MUSIC_TUNE_NONE || (theTune > 0 && (size_t)theTune < NUM_MUSIC_TUNES + mSongs.size());
		}

		Song* AddMusic(ModInformation* theMod, const char* theName, bool theLoop, int theOffset)
		{
			if (!theMod || theOffset < 0 || mClosed) return nullptr;
			auto aPath = ResourcePath(*theMod, theName, false);
			if (aPath.empty()) return nullptr;
			MusicFile aFile = MUSIC_FILE_NONE;
			for (const auto& aSource : mFiles)
			{
				if (aSource.mMod != theMod || _stricmp(aSource.mPath.c_str(), aPath.c_str())) continue;
				aFile = aSource.mFile;
				for (auto& aSong : mSongs)
					if (aSong.mFile == aFile && aSong.mLoop == theLoop && aSong.mOffset == theOffset)
						return &aSong;
				break;
			}

			if (mSongs.size() >= INT_MAX - NUM_MUSIC_TUNES) return nullptr;
			if (aFile == MUSIC_FILE_NONE)
			{
				aFile = static_cast<MusicFile>(NUM_MUSIC_FILES + mFiles.size());
				mFiles.push_back({ theMod, std::move(aPath), aFile });
			}
			auto aTune = static_cast<MusicTune>(NUM_MUSIC_TUNES + mSongs.size());
			mSongs.push_back({ aTune, aFile, theLoop, theOffset });
			return &mSongs.back();
		}

		Sample* AddSound(ModInformation* theMod, const char* theName, int* theOutput)
		{
			if (!theMod || mClosed != (theOutput == nullptr)) return nullptr;
			auto aPath = ResourcePath(*theMod, theName, true);
			if (aPath.empty()) return nullptr;
			Sample* aSound = nullptr;
			for (auto& anEntry : mSounds)
			{
				if (anEntry.mMod == theMod && !_stricmp(anEntry.mPath.c_str(), aPath.c_str()))
					aSound = &anEntry;
				if (theOutput && std::find(anEntry.mOutputs.begin(), anEntry.mOutputs.end(), theOutput) != anEntry.mOutputs.end())
					return aSound == &anEntry ? aSound : nullptr;
			}

			if (!aSound)
			{
				mSounds.push_back({ theMod, aPath });
				aSound = &mSounds.back();
			}
			if (theOutput)
			{
				*theOutput = -1;
				aSound->mOutputs.push_back(theOutput);
			}
			return aSound;
		}

		FoleyType AddFoley(const FoleyParams& theParams)
		{
			if (mClosed || !std::isfinite(theParams.mPitchRange) || theParams.mPitchRange < 0 ||
				(theParams.mFoleyFlags & ~0x1Fu) || !theParams.mSfxID[0] ||
				mFoley.size() >= INT_MAX / sizeof(FoleyTypeData) - NUM_FOLEY)
				return FOLEY_NONE;

			auto aType = static_cast<FoleyType>(NUM_FOLEY + mFoley.size());
			mFoley.push_back(theParams);
			mFoley.back().mFoleyType = aType;
			return aType;
		}

		// 延迟加载失败的编号不可送入原版随机选择。只剩一个变体时必须允许连续播放。
		template<class IsValid>
		static FoleyParams ResolveFoley(const FoleyParams& theParams, IsValid theIsValid)
		{
			FoleyParams aResult = {};
			aResult.mFoleyType = theParams.mFoleyType;
			aResult.mPitchRange = theParams.mPitchRange;
			aResult.mFoleyFlags = theParams.mFoleyFlags;
			int aCount = 0;
			for (auto aSound : theParams.mSfxID)
			{
				if (!aSound) break;
				if (theIsValid(*aSound))
					aResult.mSfxID[aCount++] = aSound;
			}
			if (aCount < 2)
				aResult.mFoleyFlags &= ~(1u << FOLEYFLAGS_DONT_REPEAT);
			return aResult;
		}

		int FoleyCapacity() const
		{
			return (std::max)(MAX_FOLEY_TYPES, NUM_FOLEY + (int)mFoley.size());
		}
	};
}

// 只在音频系统初始化和退出时访问 1051 的全局数据。没有音频设备时游戏可能使用空接口。
namespace NativeAudio
{
	inline bool HasBass(const Music& theMusic)
	{
		return theMusic.mMusicInterface && theMusic.mApp &&
			theMusic.mApp->mMusicInterface == theMusic.mMusicInterface &&
			*reinterpret_cast<uintptr_t*>(theMusic.mMusicInterface) == 0x67608C && *(void**)0x6A9FF0;
	}

	inline FoleyParams*& FoleyTable()
	{
		return *reinterpret_cast<FoleyParams**>(0x6A9F00);
	}

	inline int& FoleyCount()
	{
		return *reinterpret_cast<int*>(0x6A9F04);
	}

	inline bool ReserveFoley(int theCapacity)
	{
		if (theCapacity <= MAX_FOLEY_TYPES) return true;
		// 先确认两条指令都是 1051 的原值，避免只改动分配大小或只改动构造循环。
		if (ReadMemoryType<unsigned char>(0x451CF0) != 0x68 ||
			ReadMemoryType<int>(0x451CF1) != MAX_FOLEY_TYPES * sizeof(FoleyTypeData) ||
			ReadMemoryType<unsigned char>(0x451D0D) != 0xBE ||
			ReadMemoryType<int>(0x451D0E) != MAX_FOLEY_TYPES - 1)
			return false;
		WriteMemoryType(0x451CF1, theCapacity * sizeof(FoleyTypeData));
		WriteMemoryType(0x451D0E, theCapacity - 1);
		return true;
	}
}
