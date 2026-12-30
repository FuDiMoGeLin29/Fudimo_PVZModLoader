// Exercise the 1051 SyncBoard hooks. A late failure must not change a song or its loop mode.
static void TestMusicSave()
{
	using namespace ModTypeManager;
	const auto types = gTypes, first = gFirst;
	auto names = gNames;
	auto hooks = registered;
	registered.clear();
	HasWarning::InitHook();
	auto app = (LawnApp*)calloc(1, sizeof(LawnApp));
	app->mBoard = (Board*)1;
	auto music = app->mMusic = (Music*)calloc(1, sizeof(Music));
	music->mApp = app;
	music->mMusicInterface = (Sexy::MusicInterface*)0x1000;
	ModInformation mod, other;
	mod.mModId = "SongTest";
	other.mModId = "AnotherMod";
	other.mDllDirectory = "mods\\Other";
	Register r = {};
	r.ebp = (int)app;
	auto fire = [&](int site) { r.eip = 0; registered.at(site)(r); };
	auto sync = [&](SaveGameContext& save)
	{
		r.ebx = (int)&save;
		r.eax = (int)music;
		fire(0x4819D0);
		fire(0x481C50);
		save.SyncBytes((void*)r.eax, sizeof(Music));
	};
	auto write = [&]() {
		bytes.clear();
		SaveGameContext save = {};
		sync(save);
		CHECK(!save.mFailed);
	};
	auto load = [&]() {
		auto save = Reader();
		sync(save);
		CHECK(save.mFailed || save.mBuffer.mReadBitPos == (int)bytes.size() * 8);
		return !save.mFailed;
	};
	for (bool named : { false, true })
	{
		gTypes = types;
		gFirst = first;
		gNames = names;
		testAudio = {};
		mod.mDllDirectory = "mods\\Original";
		auto song = testAudio.AddMusic(&mod, "folder/theme.ogg", false, 22);
		CHECK(song);
		if (named) Add(ModType::Music, "SongTest:Main", song->mTune);
		testAudio.FindFile(song->mFile)->mLoaded = true;
		song->mPlayingLoop = true;
		music->mCurMusicTune = song->mTune;
		music->mCurMusicFileMain = song->mFile;
		music->mPauseOffset = 456;
		music->mPaused = true;
		write();
		auto saved = bytes;
		CHECK(saved.size() > sizeof(Music) + 4);
		for (size_t n = 0; n < saved.size(); ++n)
		{
			bytes.assign(saved.begin(), saved.begin() + n);
			CHECK(!load());
			CHECK(music->mApp == app && music->mMusicInterface == (Sexy::MusicInterface*)0x1000);
		}
		bytes = saved;
		testAudio = {};
		gTypes = types;
		gNames = names;
		mod.mDllDirectory = "mods\\Renamed";
		auto wrong = testAudio.AddMusic(&other, "folder/theme.ogg", false, 22);
		CHECK(wrong);
		testAudio.FindFile(wrong->mFile)->mLoaded = true;
		music->mCurMusicTune = MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME;
		for (bool yes : { false, true })
		{
			cleanupPrompts = 0;
			acceptCleanup = yes;
			CHECK(load() == yes);
			CHECK(cleanupPrompts == 1 && music->mCurMusicTune == MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME);
			if (!yes) continue;
			fire(0x482073);
			CHECK(music->mCurMusicTune == MUSIC_TUNE_NONE && music->mCurMusicFileMain == MUSIC_FILE_NONE);
			int pause[2] = {};
			r.edi = (int)music;
			r.esp = (int)pause;
			resumeDefault = 0;
			fire(0x45B930);
			CHECK(resumeDefault == 1 && r.eip == 101 && !music->mPaused);
			fire(0x45B930);
			CHECK(resumeDefault == 1 && r.eip == 0);
		}
		acceptCleanup = false;
		// The first tune of this file has a different loop setting and the same offset.
		auto path = named ? "new/theme.ogg" : "folder/theme.ogg";
		auto otherMode = testAudio.AddMusic(&mod, path, true, 22)->mTune;
		auto right = testAudio.AddMusic(&mod, path, false, 22);
		CHECK(right && right->mTune != music->mCurMusicTune && right->mTune != otherMode);
		CHECK(testAudio.FindTune(otherMode)->mFile == right->mFile && testAudio.mFiles.size() == 2);
		testAudio.FindFile(right->mFile)->mLoaded = true;
		if (named) Add(ModType::Music, "SongTest:Main", right->mTune);
		CHECK(load());
		fire(0x44F851);
		CHECK(!right->mPlayingLoop && music->mCurMusicTune == MUSIC_TUNE_NONE);
		CHECK(load());
		fire(0x482073);
		CHECK(music->mCurMusicTune == right->mTune && music->mCurMusicFileMain == right->mFile);
		CHECK(music->mPauseOffset == 456 && music->mPaused && right->mPlayingLoop);
		CHECK(!testAudio.mSongs.front().mPlayingLoop && !testAudio.FindTune(otherMode)->mPlayingLoop);
		// Legacy saves cannot prove ownership of their numeric Mod tune.
		bytes.assign(saved.end() - sizeof(Music) - 4, saved.end());
		CHECK(load());
		fire(0x482073);
		CHECK(music->mCurMusicTune == MUSIC_TUNE_NONE && music->mPauseOffset == 0);
	}
	testAudio = {};
	music->mCurMusicTune = MUSIC_TUNE_DAY_GRASSWALK;
	music->mCurMusicFileMain = MUSIC_FILE_MAIN_MUSIC;
	write();
	CHECK(bytes.size() == sizeof(Music) + 4);
	const auto day = bytes;
	// A valid tune with a wrong file ID would make GameMusicPause look up a missing BASS handle.
	for (int i = MUSIC_TUNE_DAY_GRASSWALK; i < NUM_MUSIC_TUNES; ++i)
	{
		bytes = day;
		int files[] = { i, 0, 9999, -2 };
		memcpy(bytes.data() + 4 + offsetof(Music, mCurMusicTune), files, sizeof(files));
		CHECK(load());
		fire(0x482073);
		CHECK(music->mCurMusicTune == i);
		CHECK(music->mCurMusicFileMain == (i == MUSIC_TUNE_CREDITS_ZOMBIES_ON_YOUR_LAWN ?
			MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN : MUSIC_FILE_MAIN_MUSIC));
		CHECK(music->mCurMusicFileDrums == (i <= MUSIC_TUNE_ROOF_GRAZETHEROOF ? MUSIC_FILE_DRUMS : MUSIC_FILE_NONE));
		CHECK(music->mCurMusicFileHihats == (i <= MUSIC_TUNE_ROOF_GRAZETHEROOF && i != MUSIC_TUNE_NIGHT_MOONGRAINS ?
			MUSIC_FILE_HIHATS : MUSIC_FILE_NONE));
	}
	bytes = day;
	music->mMusicDisabled = true;
	CHECK(load());
	fire(0x482073);
	CHECK(music->mMusicDisabled && music->mCurMusicTune == MUSIC_TUNE_NONE && !music->mPaused);
	music->mMusicDisabled = false;
	music->mMusicInterface = nullptr;
	CHECK(load());
	fire(0x482073);
	CHECK(!music->mMusicInterface && music->mCurMusicTune == MUSIC_TUNE_NONE && !music->mFadeOutCounter);
	puts("PASS: repaired native track mappings, disabled audio and unavailable playback interfaces");
	fire(0x4819D0);
	bytes.clear();
	gTypes = types;
	gFirst = first;
	gNames = names;
	registered = hooks;
	cleanupPrompts = 0;
	free(music);
	free(app);
	puts("PASS: music ID relocation, renamed folder, loop and pause, removal, legacy, truncations and failed trailer");
}
