// Exercise the actual ModTemplete level against the loader's player and the 1051 test vtable.
#include "ModInterface/INewMiniGame.h"
#include "../../Mod/MusicTest.inl"

static Sexy::Font* musicFont;
static Sexy::Font* musicTitle;
Sexy::Font*& Sexy::FONT_BRIANNETOD12 = musicFont;
Sexy::Font*& Sexy::FONT_BRIANNETOD16 = musicTitle;
static std::vector<std::string> musicLabels;
Sexy::Color::Color(int r, int g, int b) : Color(r, g, b, 255) {}
Sexy::Color::Color(int r, int g, int b, int a) : mRed(r), mGreen(g), mBlue(b), mAlpha(a) {}
void Sexy::Graphics::SetColor(const Color& color) { mColor = color; }
void Sexy::Graphics::FillRect(int x, int y, int w, int h)
{
	CHECK(x >= 0 && y >= 0 && x + w <= 800 && y + h <= 600);
}
void TodDrawStringFix(Sexy::Graphics*, const std_string_PVZ& text, int x, int y, Sexy::Font* font,
	const Sexy::Color&, DrawStringJustification align)
{
	CHECK(align == DS_ALIGN_CENTER && x == 400 && y > 0 && y < 600 && font == musicFont);
	musicLabels.emplace_back(text.c_str());
}

static void TestMusicLevel(MusicTune tune, MusicTune missing, MusicTune other)
{
	Fixture<Board> boardData;
	Fixture<SeedBank> bankData;
	Fixture<Sexy::Graphics> canvas;
	Fixture<Sexy::Font> font;
	auto board = boardData.get();
	board->mApp = app;
	board->mSeedBank = bankData.get();
	board->mSeedBank->mVisible = true;
	app->mGameScene = SCENE_PLAYING;
	auto music = app->mMusic;
	auto file = resources.GetMusicFile(tune);
	CHECK(tune > NUM_MUSIC_TUNES && file > NUM_MUSIC_FILES && (int)file != (int)tune);
	CHECK(resources.GetVTableVersion() >= 3 && !resources.GetMemory64());
	MusicTestGame level(&resources, tune, true);
	MiniGameSettings settings{};
	level.GetLevelSettings(settings);
	CHECK(settings.mMusicTune == tune && !strcmp(level.GetLevelId(), "MusicTest"));
	level.Initialize(board);
	CHECK(!board->mSeedBank->mVisible);
	level.StartLevel(board);
	CHECK(resources.StartGameMusic(music, settings.mMusicTune) && nextSong == tune);
	Register r{};
	r.esi = (int)music;
	r.ecx = nextSong;
	r.edx = -1;
	callbacks.at(0x45ADB0)(r);
	CHECK(filePlayed == file && playing && !once && offsetPlayed == 0);
	level.Draw(board, canvas.get());
	CHECK(musicLabels.empty());
	musicFont = font.get();
	auto status = [&](MusicTestGame& game) {
		musicLabels.clear();
		game.Draw(board, canvas.get());
		CHECK(musicLabels.size() == 3 && musicLabels[1].find("fudimo_marimba.ogg") != std::string::npos);
		return musicLabels[0];
	};
	auto loopLabel = status(level);
	CHECK(musicLabels[1].find("MusicTune " + std::to_string(tune)) != std::string::npos);
	CHECK(musicLabels[1].find("MusicFile " + std::to_string(file)) != std::string::npos);
	CHECK(!level.KeyDown(board, Sexy::KEYCODE_ESCAPE) && !level.KeyDown(board, Sexy::KEYCODE_F7));
	CHECK(level.KeyDown(board, '2') && once && playing && filePlayed == file);
	auto onceLabel = status(level);
	CHECK(onceLabel != loopLabel);
	int stops = stopped;
	board->mPaused = music->mPaused = true;
	CHECK(!level.KeyDown(board, '1') && !level.KeyDown(board, Sexy::KEYCODE_RETURN));
	CHECK(status(level) != onceLabel && stopped == stops);
	board->mPaused = false;
	r.edx = 1234;
	callbacks.at(0x45ADB0)(r);
	CHECK(playing && once && offsetPlayed == 1234 && stopped == stops && status(level) == onceLabel);
	playing = false;
	CHECK(level.Update(board) == MINIGAME_PLAYING && !playing && status(level) != onceLabel);
	CHECK(level.KeyDown(board, Sexy::KEYCODE_NUMPAD2) && playing && once && offsetPlayed == 0);
	CHECK(level.KeyDown(board, '1') && playing && !once && status(level) == loopLabel);
	CHECK(level.KeyDown(board, Sexy::KEYCODE_NUMPAD3) && !playing && status(level) != loopLabel);
	CHECK(level.KeyDown(board, Sexy::KEYCODE_NUMPAD1) && playing && !once);
	CHECK(level.KeyDown(board, '3') && !playing);
	app->mGameScene = SCENE_LEVEL_INTRO;
	CHECK(!level.KeyDown(board, '2') && !playing);
	app->mGameScene = SCENE_PLAYING;

	// A missing file or leaving after the game has changed tunes must not stop other music.
	resources.PlayNewMusic(other, true);
	stops = stopped;
	MusicTestGame absent(&resources, missing, false);
	CHECK(absent.KeyDown(board, '1') && status(absent) != loopLabel);
	CHECK(musicLabels[1].find("MusicFile -1") != std::string::npos);
	CHECK(absent.KeyDown(board, '3') && absent.KeyDown(board, Sexy::KEYCODE_RETURN));
	CHECK(absent.Update(board) == MINIGAME_WIN);
	absent.EndLevel(board, true);
	level.EndLevel(board, false);
	CHECK(playing && stopped == stops && music->mCurMusicTune == other);
	level.Initialize(board);
	CHECK(!board->mSeedBank->mVisible);
	level.StartLevel(board);
	CHECK(level.KeyDown(board, '2') && playing && once);
	CHECK(level.KeyDown(board, Sexy::KEYCODE_RETURN) && level.Update(board) == MINIGAME_WIN);
	level.EndLevel(board, true);
	CHECK(!playing);
	// Save the mode, then simulate a fresh game process where another Mod owns the old number.
	auto reload = [&](bool expectPlayback, bool expectOnce) {
		IMiniGameSave* save = level.GetMiniGameSave();
		uint8_t* data = nullptr;
		int size = 0;
		save->SavingData(data, size, board, nullptr);
		CHECK(size == 1 && data);
		level.EndLevel(board, false);
		level.Initialize(board);
		board->mSeedBank->mVisible = true;
		music->mCurMusicTune = other;
		music->mCurMusicFileMain = resources.GetMusicFile(other);
		music->mPaused = true;
		save->ReadingData(data, size, board, nullptr);
		save->SavingDataFree(data);
		level.OnLoaded(board);
		CHECK(!board->mSeedBank->mVisible && !playing && music->mCurMusicTune == MUSIC_TUNE_NONE);
		CHECK(level.Update(board) == MINIGAME_PLAYING && playing == expectPlayback);
		if (playing)
			CHECK(music->mCurMusicTune == tune && filePlayed == file && offsetPlayed == 0 && once == expectOnce);
		int count = stopped;
		CHECK(level.Update(board) == MINIGAME_PLAYING && stopped == count);
	};
	level.Initialize(board);
	CHECK(level.KeyDown(board, '1'));
	reload(true, false);
	CHECK(status(level) == loopLabel);
	CHECK(level.KeyDown(board, '2'));
	reload(true, true);
	CHECK(status(level) == onceLabel);
	playing = false;
	CHECK(level.Update(board) == MINIGAME_PLAYING && music->mCurMusicTune == MUSIC_TUNE_NONE);
	auto endedLabel = status(level);
	reload(false, false);
	CHECK(status(level) == endedLabel);
	CHECK(level.KeyDown(board, '3'));
	reload(false, false);
	CHECK(status(level) != endedLabel);
	uint8_t invalid = 255;
	level.ReadingData(&invalid, 1, board, nullptr);
	level.OnLoaded(board);
	CHECK(level.Update(board) == MINIGAME_PLAYING && !playing);
	level.EndLevel(board, false);
	musicFont = nullptr;
	puts("PASS: MusicTest level, dynamic IDs, loop, one-shot, replay, pause, stop, labels, completion, changed IDs, saved modes and missing file");
}
