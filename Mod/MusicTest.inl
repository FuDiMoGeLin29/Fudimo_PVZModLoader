#pragma once

// 独立的试听关卡。RegisterNewMusic 只在 UIAudio::Register 中调用一次，两关共用同一个 MusicTune。
class MusicTestGame : public INewMiniGame, public IMiniGameSave
{
	IModResource* mResource;
	MusicTune mTune;
	enum Playback : uint8_t { Stopped, Loop, Once, Ended };
	Playback mPlayback = Loop;
	bool mCanResumeMusic;
	bool mRestartOnUpdate = false;
	bool mFinished = false;

	void Play(Playback theMode)
	{
		mRestartOnUpdate = false;
		if (mResource->GetMusicFile(mTune) == MUSIC_FILE_NONE) return;
		mPlayback = theMode;
		mResource->PlayNewMusic(mTune, theMode == Loop);
	}

public:
	MusicTestGame(IModResource* theResource, MusicTune theTune, bool canResumeMusic) :
		mResource(theResource), mTune(theTune), mCanResumeMusic(canResumeMusic) {}

	const char* GetLevelId() override { return "MusicTest"; }

	MiniGameDefinition GetMiniGameDefinition() override
	{
		MiniGameDefinition aDef = {};
		aDef.mName = "音乐测试";
		aDef.mIconIndex = 15;
		aDef.mBackground = BACKGROUND_1_DAY;
		aDef.mConveyorBelt = 0;
		aDef.mStartingSun = 0;
		aDef.mFlags = MINIGAME_MANUAL_SPAWN | MINIGAME_NO_SUN | MINIGAME_NO_MOWERS;
		return aDef;
	}

	void GetLevelSettings(MiniGameSettings& theSettings) override
	{
		theSettings.mChooseSeeds = 0;
		theSettings.mSeedSlots = 0;
		theSettings.mShowShovel = 0;
		// 由 1051 的 StartGameMusic 选曲。无需在 Update 里反复播放，否则单次播放结束后会再次响起。
		theSettings.mMusicTune = mTune;
	}

	void Initialize(Board* theBoard) override
	{
		mPlayback = Loop;
		mRestartOnUpdate = false;
		mFinished = false;
		// 零卡槽时原版仍绘制阳光槽和空底板。仅隐藏本关的 SeedBank。
		if (theBoard->mSeedBank) theBoard->mSeedBank->mVisible = false;
	}

	// 只保存试听模式。MusicTune 和 MusicFile 都可能随 Mod 加载顺序改变。
	IMiniGameSave* GetMiniGameSave() override { return this; }
	void SavingData(uint8_t*& theData, int& theSize, Board*, IExtraClass*) override
	{
		theSize = 1;
		theData = new uint8_t[1]{ mPlayback };
	}
	void SavingDataFree(uint8_t* theData) override { delete[] theData; }
	void ReadingData(uint8_t* theData, int theSize, Board*, IExtraClass*) override
	{
		mPlayback = theData && theSize == 1 && *theData <= Ended ? (Playback)*theData : Stopped;
	}

	void OnLoaded(Board* theBoard) override
	{
		mFinished = false;
		if (theBoard->mSeedBank) theBoard->mSeedBank->mVisible = false;
		// ModAPI 6 已按当前注册表还原曲目、播放模式和暂停位置。让原版继续，重复 Play 会从头开始。
		auto aMusic = theBoard->mApp->mMusic;
		mRestartOnUpdate = mPlayback == Loop || mPlayback == Once;
		if (mCanResumeMusic && mRestartOnUpdate && aMusic && aMusic->mPaused && aMusic->mCurMusicTune == mTune &&
			aMusic->mCurMusicFileMain != MUSIC_FILE_NONE && aMusic->mCurMusicFileMain == mResource->GetMusicFile(mTune))
		{
			mRestartOnUpdate = false;
			return;
		}

		// 旧版或无法还原位置的存档，等玩家确认继续后按保存的播放模式重播。
		if (aMusic && aMusic->mCurMusicTune >= NUM_MUSIC_TUNES)
			aMusic->StopAllMusic();
	}

	bool KeyDown(Board* theBoard, int theKey) override
	{
		if (theBoard->mPaused || theBoard->mApp->mGameScene != SCENE_PLAYING || mFinished)
			return false;

		switch (theKey)
		{
		case '1': case Sexy::KEYCODE_NUMPAD1:
		case '2': case Sexy::KEYCODE_NUMPAD2:
			// 仍由原版 Music 管理音量和暂停位置。这里只改变本次播放方式，保留曲目注册时的默认值。
			Play(theKey == '1' || theKey == Sexy::KEYCODE_NUMPAD1 ? Loop : Once);
			return true;
		case '3': case Sexy::KEYCODE_NUMPAD3:
			mRestartOnUpdate = false;
			mPlayback = Stopped;
			mResource->StopNewMusic(mTune);
			return true;
		case Sexy::KEYCODE_RETURN:
			mFinished = true;
			return true;
		default:
			return false;
		}
	}

	MiniGameResult Update(Board* theBoard) override
	{
		if (mFinished) return MINIGAME_WIN;
		if (mRestartOnUpdate) Play(mPlayback);

		// 单次流到达结尾后，原版仍记着曲目编号。清除它，避免之后暂停再恢复又开始播放。
		auto aMusic = theBoard->mApp->mMusic;
		if (mPlayback == Once && aMusic && aMusic->mCurMusicTune == mTune && !aMusic->mPaused &&
			aMusic->mMusicInterface && !aMusic->mMusicInterface->IsPlaying(aMusic->mCurMusicFileMain))
		{
			mPlayback = Ended;
			mResource->StopNewMusic(mTune);
		}
		return MINIGAME_PLAYING;
	}

	void Draw(Board* theBoard, Sexy::Graphics* g) override
	{
		auto aFont = Sexy::FONT_BRIANNETOD12;
		if (!aFont) return;
		auto aMusic = theBoard->mApp->mMusic;
		MusicFile aFile = mResource->GetMusicFile(mTune);
		const char* aState;
		if (!aMusic || aMusic->mMusicDisabled || !aMusic->mMusicInterface)
			aState = "音乐不可用";
		else if (aFile == MUSIC_FILE_NONE)
			aState = "曲目加载失败";
		else if (mPlayback == Ended)
			aState = "播放结束";
		else if (aMusic->mCurMusicTune != mTune)
			aState = "已停止";
		else if (aMusic->mPaused)
			aState = "已暂停";
		else
			aState = mPlayback == Once ? "单次播放" : "循环播放";

		char aTitle[96];
		sprintf_s(aTitle, "音乐测试    %s", aState);
		char aInfo[96];
		sprintf_s(aInfo, "fudimo_marimba.ogg    MusicTune %d    MusicFile %d", (int)mTune, (int)aFile);
		g->SetColor(Sexy::Color(24, 43, 25, 220));
		g->FillRect(154, 236, 492, 116);
		auto aTitleFont = Sexy::FONT_BRIANNETOD16 ? Sexy::FONT_BRIANNETOD16 : aFont;
		TodDrawStringFix(g, std_string_PVZ(aTitle), 400, 266, aTitleFont, Sexy::Color(255, 228, 126), DS_ALIGN_CENTER);
		TodDrawStringFix(g, std_string_PVZ(aInfo), 400, 297, aFont, Sexy::Color(214, 235, 200), DS_ALIGN_CENTER);
		TodDrawStringFix(g, std_string_PVZ("1 循环    2 播放一次    3 停止    回车 完成测试"), 400, 332,
			aFont, Sexy::Color(255, 248, 208), DS_ALIGN_CENTER);
	}

	void EndLevel(Board*, bool) override
	{
		// 仅停止本曲。若原版已切回菜单音乐，保留当前播放。
		mResource->StopNewMusic(mTune);
	}
};
