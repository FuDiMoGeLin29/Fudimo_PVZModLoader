#pragma once

// 循环播放与「守住左三列」共用曲目，单次播放使用同一文件的另一种设置。
class MusicTestGame : public INewMiniGame, public IMiniGameSave
{
	MusicTune mLoopTune;
	MusicTune mOnceTune;
	enum Playback : uint8_t { Stopped, Loop, Once, Ended };
	Playback mPlayback = Loop;
	bool mCanResumeMusic;
	bool mRestartOnUpdate = false;
	bool mFinished = false;

	bool IsTestTune(const Music* theMusic) const
	{
		return theMusic && theMusic->mCurMusicTune != MUSIC_TUNE_NONE &&
			(theMusic->mCurMusicTune == mLoopTune || theMusic->mCurMusicTune == mOnceTune);
	}

	void Play(Music* theMusic, Playback theMode)
	{
		mRestartOnUpdate = false;
		if (!theMusic || theMusic->mMusicDisabled || !theMusic->mMusicInterface) return;
		MusicTune aTune = theMode == Once ? mOnceTune : mLoopTune;
		if (aTune == MUSIC_TUNE_NONE) return;
		theMusic->PlayMusic(aTune);
		if (theMusic->mCurMusicTune == aTune) mPlayback = theMode;
	}

	void Stop(Music* theMusic)
	{
		if (IsTestTune(theMusic)) theMusic->StopAllMusic();
	}

public:
	MusicTestGame(MusicTune theLoop, MusicTune theOnce, bool canResumeMusic) :
		mLoopTune(theLoop), mOnceTune(theOnce), mCanResumeMusic(canResumeMusic) {}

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
		theSettings.mMusicTune = mLoopTune;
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
		if (mCanResumeMusic && mRestartOnUpdate && IsTestTune(aMusic) && aMusic->mPaused &&
			aMusic->mCurMusicFileMain != MUSIC_FILE_NONE)
		{
			mRestartOnUpdate = false;
			return;
		}

		// 旧存档没有播放位置，等玩家确认继续后按保存的模式重播。
		Stop(aMusic);
	}

	bool KeyDown(Board* theBoard, int theKey) override
	{
		if (theBoard->mPaused || theBoard->mApp->mGameScene != SCENE_PLAYING || mFinished)
			return false;

		switch (theKey)
		{
		case '1': case Sexy::KEYCODE_NUMPAD1:
		case '2': case Sexy::KEYCODE_NUMPAD2:
			// 音量和暂停位置由原版 Music 管理。
			Play(theBoard->mApp->mMusic, theKey == '1' || theKey == Sexy::KEYCODE_NUMPAD1 ? Loop : Once);
			return true;
		case '3': case Sexy::KEYCODE_NUMPAD3:
			mRestartOnUpdate = false;
			mPlayback = Stopped;
			Stop(theBoard->mApp->mMusic);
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
		if (mRestartOnUpdate) Play(theBoard->mApp->mMusic, mPlayback);

		// 单次流到达结尾后，原版仍记着曲目编号。清除它，避免之后暂停再恢复又开始播放。
		auto aMusic = theBoard->mApp->mMusic;
		if (mPlayback == Once && IsTestTune(aMusic) && aMusic->mCurMusicFileMain != MUSIC_FILE_NONE && !aMusic->mPaused &&
			aMusic->mMusicInterface && !aMusic->mMusicInterface->IsPlaying(aMusic->mCurMusicFileMain))
		{
			mPlayback = Ended;
			Stop(aMusic);
		}
		return MINIGAME_PLAYING;
	}

	void Draw(Board* theBoard, Sexy::Graphics* g) override
	{
		auto aFont = Sexy::FONT_BRIANNETOD12;
		if (!aFont) return;
		auto aMusic = theBoard->mApp->mMusic;
		bool aCurrent = IsTestTune(aMusic);
		MusicTune aTune = aCurrent ? aMusic->mCurMusicTune : (mPlayback == Once || mPlayback == Ended ? mOnceTune : mLoopTune);
		MusicFile aFile = aCurrent ? aMusic->mCurMusicFileMain : MUSIC_FILE_NONE;
		const char* aState;
		if (!aMusic || aMusic->mMusicDisabled || !aMusic->mMusicInterface)
			aState = "音乐不可用";
		else if (mPlayback == Ended)
			aState = "播放结束";
		else if (mPlayback == Stopped)
			aState = "已停止";
		else if (aFile == MUSIC_FILE_NONE)
			aState = "曲目未播放";
		else if (aMusic->mPaused)
			aState = "已暂停";
		else
			aState = mPlayback == Once ? "单次播放" : "循环播放";

		char aTitle[96];
		sprintf_s(aTitle, "音乐测试    %s", aState);
		char aInfo[96];
		sprintf_s(aInfo, "fudimo_marimba.ogg    MusicTune %d    MusicFile %d", (int)aTune, (int)aFile);
		g->SetColor(Sexy::Color(24, 43, 25, 220));
		g->FillRect(154, 236, 492, 116);
		auto aTitleFont = Sexy::FONT_BRIANNETOD16 ? Sexy::FONT_BRIANNETOD16 : aFont;
		TodDrawStringFix(g, std_string_PVZ(aTitle), 400, 266, aTitleFont, Sexy::Color(255, 228, 126), DS_ALIGN_CENTER);
		TodDrawStringFix(g, std_string_PVZ(aInfo), 400, 297, aFont, Sexy::Color(214, 235, 200), DS_ALIGN_CENTER);
		TodDrawStringFix(g, std_string_PVZ("1 循环    2 播放一次    3 停止    回车 完成测试"), 400, 332,
			aFont, Sexy::Color(255, 248, 208), DS_ALIGN_CENTER);
	}

	void EndLevel(Board* theBoard, bool) override
	{
		// 仅停止本曲。若原版已切回菜单音乐，保留当前播放。
		Stop(theBoard->mApp->mMusic);
	}
};
