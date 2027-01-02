#pragma once
#include "ExtraClassSyncFuncs.h"
#include "HasWarning.h"
#include "ModAudio.h"
#include "ModTypeManager.h"
#include <type_traits>

namespace MusicSave
{
	// 1051 原样写入 Music，曲目编号和文件编号都随加载顺序变化。
	// 只有 Mod 曲目才在原版 Music 数据前写 MUS1。未命名的曲目按所属 Mod 和相对资源路径匹配。
	constexpr int HEADER = 0x3153554D;
	static_assert(sizeof(Music) == 0x4C && offsetof(Music, mCurMusicTune) == 8);
	static_assert(std::is_trivially_copyable_v<Music>);
	static_assert(offsetof(Music, mPaused) == 0x40 && offsetof(Music, mFadeOutCounter) == 0x44 &&
		offsetof(Music, mFadeOutDuration) == 0x48);

	struct Pending
	{
		Music* target = nullptr;
		unsigned char bytes[sizeof(Music)] = {};
		MusicTune tune = MUSIC_TUNE_NONE;
		bool loop = false;
		bool hasName = false;
	};

	inline std::string LocalPath(const ModAudio::SongFile& file)
	{
		return file.mPath.substr(ModResourceFiles::FolderPrefixLength(*file.mMod, file.mPath, 0));
	}

	inline bool SyncText(SaveGameContext* save, std::string& text, int limit)
	{
		int length = (int)text.size();
		save->SyncInt(length);
		if (save->mFailed || length <= 0 || length > limit) return false;
		if (save->mReading) text.resize(length);
		save->SyncBytes(text.data(), length);
		return !save->mFailed && text.find('\0') == std::string::npos;
	}

	inline bool Sync(SaveGameContext* save, Music* music, ModAudio::Catalog& catalog, Pending& pending)
	{
		if (save->mFailed) return false;
		if (!SyncOptionalHeader(save, HEADER, !save->mReading && music->mCurMusicTune >= NUM_MUSIC_TUNES))
			return !save->mFailed;

		enum { PlayingLoop = 1, Named = 2, DefaultLoop = 4 };
		int flags = 0, offset = 0;
		std::string owner, key;
		if (!save->mReading)
		{
			auto song = catalog.FindTune(music->mCurMusicTune);
			auto file = catalog.FindFile(music->mCurMusicFileMain);
			if (!song || !file || !file->mMod || song->mFile != file->mFile) return false;
			owner = file->mMod->mModId;
			flags = song->mPlayingLoop ? PlayingLoop : 0;
			auto name = ModTypeManager::GetName(ModType::Music, song->mTune);
			if (name && !strstr(name, ":@") && ModTypeManager::Find(ModType::Music, name) == song->mTune)
			{
				flags |= Named;
				key = name;
			}
			else
			{
				if (song->mLoop) flags |= DefaultLoop;
				key = LocalPath(*file);
				offset = song->mOffset;
			}
		}

		save->SyncInt(flags);
		save->SyncInt(offset);
		if (save->mFailed || (flags & ~7) || offset < 0 ||
			!SyncText(save, owner, MAX_SYNCED_MOD_ID_SIZE) || !ModTypeManager::LocalName(owner.c_str()) ||
			!SyncText(save, key, (flags & Named) ? MAX_SYNCED_MOD_ID_SIZE * 2 + 1 : 32767)) return false;
		if (!save->mReading) return true;

		ModAudio::Song* song = nullptr;
		if (flags & Named)
		{
			if (!key.starts_with(owner + ":") || !ModTypeManager::ValidName(key.c_str())) return false;
			song = catalog.FindTune(ModTypeManager::FindSaved(ModType::Music, key.c_str()));
		}
		else
		{
			for (auto& item : catalog.mSongs)
			{
				if (item.mOffset != offset || item.mLoop != !!(flags & DefaultLoop)) continue;
				auto file = catalog.FindFile(item.mFile);
				if (file && file->mMod && file->mMod->mModId == owner && !_stricmp(LocalPath(*file).c_str(), key.c_str()))
				{
					song = &item;
					break;
				}
			}
		}
		pending.hasName = true;
		pending.loop = !!(flags & PlayingLoop);
		auto file = song ? catalog.FindFile(song->mFile) : nullptr;
		if (!file || !file->mMod || file->mMod->mModId != owner) return HasWarning::ConfirmCleanup();
		pending.tune = song->mTune;
		return true;
	}

	// 1051 PlayMusic (0x45ADB0) 由曲目确定主音轨和伴奏。文件编号 0 未分配，
	// GameMusicPause 直接按主音轨取播放位置，不能把损坏的编号交给它。
	inline void RestoreOriginalFiles(Music& state)
	{
		auto tune = state.mCurMusicTune;
		state.mCurMusicFileMain = tune == MUSIC_TUNE_CREDITS_ZOMBIES_ON_YOUR_LAWN ?
			MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN : MUSIC_FILE_MAIN_MUSIC;
		bool drums = tune >= MUSIC_TUNE_DAY_GRASSWALK && tune <= MUSIC_TUNE_ROOF_GRAZETHEROOF;
		state.mCurMusicFileDrums = drums ? MUSIC_FILE_DRUMS : MUSIC_FILE_NONE;
		state.mCurMusicFileHihats = drums && tune != MUSIC_TUNE_NIGHT_MOONGRAINS ? MUSIC_FILE_HIHATS : MUSIC_FILE_NONE;
	}

	// 直到原版校验文件尾成功才修改公共播放器。返回 true 时由原版在继续游戏时重新选曲。
	inline bool Commit(Music* music, const Pending& pending, ModAudio::Catalog& catalog)
	{
		if (!music || music != pending.target) return false;
		// 只复制播放字段。保存时的进程指针、禁用状态和填充字节都不属于当前进程。
		auto state = *music;
		constexpr size_t begin = offsetof(Music, mCurMusicTune);
		memcpy((char*)&state + begin, pending.bytes + begin, offsetof(Music, mPaused) - begin);
		state.mPaused = pending.bytes[offsetof(Music, mPaused)] != 0;
		memcpy(&state.mFadeOutCounter, pending.bytes + offsetof(Music, mFadeOutCounter), sizeof(int) * 2);
		if (state.mFadeOutCounter < 0 || state.mFadeOutCounter > state.mFadeOutDuration)
			state.mFadeOutCounter = state.mFadeOutDuration = 0;
		bool unavailable = state.mMusicDisabled || !state.mMusicInterface;
		bool restart = false;
		if (unavailable) state.mCurMusicTune = MUSIC_TUNE_NONE;
		else if (pending.hasName || state.mCurMusicTune >= NUM_MUSIC_TUNES)
		{
			auto song = catalog.FindLoadedTune(pending.tune);
			if (song)
			{
				state.mCurMusicTune = song->mTune;
				state.mCurMusicFileMain = song->mFile;
				state.mCurMusicFileDrums = state.mCurMusicFileHihats = MUSIC_FILE_NONE;
				song->mPlayingLoop = pending.loop;
			}
			else restart = true; // 旧档无稳定标识，不能把数字当成本次的曲目。
		}
		else if (state.mCurMusicTune >= MUSIC_TUNE_DAY_GRASSWALK) RestoreOriginalFiles(state);
		else if (state.mCurMusicTune != MUSIC_TUNE_NONE) restart = true;

		if (restart || state.mCurMusicTune == MUSIC_TUNE_NONE)
		{
			state.mCurMusicTune = MUSIC_TUNE_NONE;
			state.mCurMusicFileMain = state.mCurMusicFileDrums = state.mCurMusicFileHihats = MUSIC_FILE_NONE;
			state.mMusicBurstState = MUSIC_BURST_OFF;
			state.mMusicDrumsState = MUSIC_DRUMS_OFF;
			state.mPauseOffset = state.mPauseOffsetDrums = state.mFadeOutCounter = 0;
			state.mPaused = restart;
		}
		*music = state;
		return restart;
	}
}
