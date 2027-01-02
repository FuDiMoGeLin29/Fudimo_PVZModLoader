// 1051 Win32 offline checks. Only test doubles can access the game or audio device.
#define MODLOADOR_EXPORTS
#include "ModManager/ModManager.h"
#include "ModManager/ModLoaderLogger.h"
#include "ModManager/FudimoIModResource.h"
#include "ModManager/AlmanacDemoAudio.h"
#include "PVZ/PVZ.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <thread>
#include <deque>
#include "ModManager/ModSoundManager.cpp"

#define CHECK(expr) do { if (!(expr)) { printf("FAIL line %d: %s\n", __LINE__, #expr); exit(1); } } while (0)

namespace TestNativeAudio
{
	FoleyParams stock[NUM_FOLEY];
	FoleyParams* table = stock;
	int count = NUM_FOLEY, capacity = 0;
	bool device = true;
	bool HasBass(const Music&) { return device; }
	FoleyParams*& FoleyTable() { return table; }
	int& FoleyCount() { return count; }
	bool ReserveFoley(int n) { capacity = n; return true; }
}
#define NativeAudio TestNativeAudio
#include "ModManager/FudimoIModResource.cpp"
#undef NativeAudio
#include "ModManager/ModUIManager.cpp"
// Subscription teardown is covered by the separate event dispatcher fixture.
void ModEventManager::CloseSubscriptions() {}
void NewScreenManager::Added(const UIScreenContext&) {}
bool NewScreenManager::NeedsUIHooks() { return false; }
bool NewScreenManager::IsGameScene(const Sexy::Widget*) { return false; }
bool LawnApp::KillGameScene(bool) { return false; }
void NewScreenManager::Removing(const UIScreenContext&) {}
#include "ModManager/UserProfiles.h"
#include "PVZ/TodLib/TodTextLayout.h"

using namespace HookAsm;
static std::map<uintptr_t, HookCallBack> callbacks;
static std::map<uintptr_t, OriginalCodeLocation> locations;
HookError HookAsm::HookBegin(LPVOID p, HookCallBack h, OriginalCodeLocation location, size_t, LPCVOID)
{
	CHECK(callbacks.emplace((uintptr_t)p, h).second);
	locations[(uintptr_t)p] = location;
	return ErrorOk;
}
int32_t HookAsm::Asm_Ret() { return 100; }
int32_t HookAsm::Asm_Ret(int16_t n) { return 100 + n; }
ModManager* gModManager;
static ModInformation first, second;
static ModInformation* caller = &first;
static FudimoIModResource resources;
static bool haveMissingSound = false;
static int warnings;
ModLoaderLogger::ModLoaderLogger() {}
ModLoaderLogger::~ModLoaderLogger() {}
ModLoaderLogger& ModLoaderLogger::GetInstance() { static ModLoaderLogger log; return log; }
void ModLoaderLogger::Log(LogLevel, const char*, ...) { ++warnings; }
ModManager::ModManager() : mLogger(ModLoaderLogger::GetInstance()) {}
ModManager::~ModManager() {}
FudimoIModResource* ModManager::getIModResource() { return &resources; }
ModInformation* ModManager::getCurrentMod(LPVOID) { return caller; }

// The production string wrappers call functions in the game. Borrow the string for this call only.
std_string_PVZ::std_string_PVZ() = default;
std_string_PVZ::std_string_PVZ(const char* p) { memcpy(data, &p, sizeof(p)); }
std_string_PVZ::~std_string_PVZ() {}
const char* std_string_PVZ::c_str() const { const char* p; memcpy(&p, data, sizeof(p)); return p; }

extern "C" uintptr_t TestAppVTable[], TestHostVTable[], TestMusicVTable[], TestSoundVTable[];
template<class T> struct Fixture
{
	alignas(T) unsigned char bytes[sizeof(T)] = {};
	T* get(uintptr_t* table = nullptr)
	{
		if (table) memcpy(bytes, &table, sizeof(table));
		return reinterpret_cast<T*>(bytes);
	}
};
static Fixture<LawnApp> appData;
static auto app = appData.get(TestAppVTable);
static int sampleId = -1, loaded = 0, stopped = 0, unloaded = 0, nextSong = -1;
static int filePlayed = -1, offsetPlayed = -1;
static bool playing = false, once = false;
static std::vector<std::string> paths;

extern "C" void __fastcall TestPlaySample(LawnApp* self, void*, int id)
{
	CHECK(self == app);
	sampleId = id;
}
extern "C" bool __fastcall TestInitialized(Sexy::SoundManager*, void*) { return true; }
#include "SoundSlotTests.inl"
#include "FontTests.inl"
extern "C" void __fastcall TestPlayMusic(Sexy::MusicInterface*, void*, int file, int offset, bool noLoop)
{
	filePlayed = file;
	offsetPlayed = offset;
	once = noLoop;
	playing = true;
}
extern "C" void __fastcall TestUnloadMusic(Sexy::MusicInterface*, void*, int file)
{
	CHECK(file >= NUM_MUSIC_FILES);
	++unloaded;
}
extern "C" bool __fastcall TestIsPlaying(Sexy::MusicInterface*, void*, int file)
{
	CHECK(filePlayed == file);
	return playing;
}
void Music::StopAllMusic()
{
	mCurMusicTune = MUSIC_TUNE_NONE;
	mCurMusicFileMain = mCurMusicFileDrums = mCurMusicFileHihats = MUSIC_FILE_NONE;
	mPaused = false;
	playing = false;
	++stopped;
}
void Music::PlayFromOffset(MusicFile file, int offset, double volume)
{
	CHECK(volume == 1.0);
	auto source = resources.GetCatalog().FindFile(file);
	auto song = resources.GetCatalog().FindTune(mCurMusicTune);
	CHECK(source && song && song->mFile == file);
	bool noLoop = false;
	if (!source->mStreamData)
	{
		Register r = {};
		r.ecx = r.ebp = file;
		callbacks.at(0x45A6C0)(r);
		CHECK(r.eip == 104);
		unsigned flags = 0x8204;
		r.esp = (int)&flags;
		CHECK(locations.at(0x45AD63) == OriginalCodeLocation_Front);
		callbacks.at(0x45AD63)(r);
		CHECK(flags == (song->mPlayingLoop ? 0x8204 : 0x8200));
		noLoop = !(flags & 4);
	}
	mMusicInterface->PlayMusic(file, offset, noLoop);
}
void Music::PlayMusic(MusicTune tune, int offset, int)
{
	Register r{};
	r.esi = (int)this;
	r.ecx = tune;
	r.edx = offset;
	callbacks.at(0x45ADB0)(r);
	CHECK(r.eip == 100);
}
void Music::MakeSureMusicIsPlaying(MusicTune tune) { nextSong = tune; }
bool Music::TodLoadMusic(MusicFile file, const std_string_PVZ& path)
{
	CHECK(ModResourceFiles::gOwner && file >= NUM_MUSIC_FILES);
	paths.push_back(path.c_str());
	if (strstr(path.c_str(), "missing")) return false;
	if (strstr(path.c_str(), ".ogg"))
	{
		Register r = {};
		r.ecx = file;
		r.edi = (int)new unsigned char[32];
		callbacks.at(0x45A62B)(r);
		CHECK(r.eip == 0x45A632 && resources.GetCatalog().FindFile(file)->mStreamData.get() == (void*)r.edi);
	}
	++loaded;
	return true;
}

static void TestCatalog()
{
	ModAudio::Catalog c;
	int click = 87, other = 5, missing = -1, invalid = 256;
	CHECK(!c.AddMusic(nullptr, "a.ogg", true, 0));
	for (auto path : { "", "./", "C:\\a", "\\foo", "../x.wav", "sub\\..\\foo", "sub/..", "sub/" })
	{
		CHECK(!c.AddMusic(&first, path, true, 0));
		CHECK(!c.AddSound(&first, path, &click));
	}
	CHECK(!c.AddMusic(&first, "a.ogg", true, -1));
	CHECK(c.AddSound(&first, "./sounds/click.WAV", &click) && click == -1);
	CHECK(c.AddSound(&first, "SOUNDS\\CLICK", &click) && c.mSounds[0].mOutputs.size() == 1);
	CHECK(!c.AddSound(&first, "other", &click));
	CHECK(c.AddSound(&first, "mods\\First\\sounds\\click.ogg", &other));
	CHECK(c.mSounds.size() == 1 && c.mSounds[0].mOutputs.size() == 2);
	CHECK(c.AddMusic(&first, "a.ogg", true, 0)->mTune == NUM_MUSIC_TUNES);
	CHECK(c.AddMusic(&first, "A.OGG", true, 0)->mFile == NUM_MUSIC_FILES);
	CHECK(c.AddMusic(&second, "a.ogg", true, 0)->mTune == NUM_MUSIC_TUNES + 1);
	CHECK(c.AddMusic(&first, "a.ogg", false, 8)->mTune == NUM_MUSIC_TUNES + 2);
	CHECK(c.mSongs[2].mFile == c.mSongs[0].mFile && c.mSongs[1].mFile != c.mSongs[0].mFile);
	CHECK(c.mFiles.size() == 2 && !c.FindFile(NUM_MUSIC_FILES + 2) && c.FindFile(NUM_MUSIC_FILES) == &c.mFiles.front());
	CHECK(c.ValidTune(-1) && c.ValidTune(1) && !c.ValidTune(0) && !c.ValidTune(-2));
	CHECK(c.ValidTune(NUM_MUSIC_TUNES + 2) && !c.ValidTune(NUM_MUSIC_TUNES + 3));
	CHECK(!c.FindFile(-1) && !c.FindTune(INT_MAX) && !c.FindLoadedTune(-1));
	CHECK(c.AddMusic(&first, "a.ogg", true, 8)->mFile == NUM_MUSIC_FILES);
	CHECK(c.AddMusic(&first, "other.ogg", true, 0)->mFile == NUM_MUSIC_FILES + 2);
	CHECK(c.mFiles.size() == 3 && c.mSongs.size() == 5);
	c.mFiles[0].mLoaded = true;
	CHECK(c.FindLoadedTune(c.mSongs[0].mTune) && c.FindLoadedTune(c.mSongs[2].mTune) &&
		c.FindLoadedTune(c.mSongs[3].mTune) && !c.FindLoadedTune(c.mSongs[1].mTune));
	c.mFiles[0].mLoaded = false;
	CHECK(!c.FindLoadedTune(c.mSongs[2].mTune));
	FoleyParams f;
	CHECK(c.AddFoley(f) == FOLEY_NONE);
	f.mSfxID[0] = &missing;
	f.mSfxID[1] = &invalid;
	f.mSfxID[2] = &click;
	f.mPitchRange = std::numeric_limits<float>::infinity();
	CHECK(c.AddFoley(f) == FOLEY_NONE);
	f.mPitchRange = 1;
	f.mFoleyFlags = 0x20;
	CHECK(c.AddFoley(f) == FOLEY_NONE);
	click = 0;
	f.mFoleyFlags = 1u << FOLEYFLAGS_DONT_REPEAT;
	auto compact = c.ResolveFoley(f, [](int id) { return id >= 0 && id < 256; });
	CHECK(!compact.mFoleyFlags && compact.mSfxID[0] == &click && !compact.mSfxID[1]);
	for (int i = 0; i < 1024; ++i)
	{
		CHECK(c.AddFoley(f) == NUM_FOLEY + i);
		CHECK(c.FoleyCapacity() == (std::max)(MAX_FOLEY_TYPES, NUM_FOLEY + i + 1));
	}
	puts("PASS: registration, resource ownership, stable outputs, invalid inputs and 1024 Foley types");
}

#include "MusicTestGameTests.inl"

static int demoResetCount;
void AlmanacDemo::Reset()
{
	CHECK(app->mSoundManager && TestNativeAudio::table != TestNativeAudio::stock);
	++demoResetCount;
}

FoleyTypeData::FoleyTypeData() : mLastVariationPlayed(-1) {}
static TodFoley* pausedSystem;
static int pauseCount;
void TodFoley::GamePause(bool entering)
{
	CHECK(this == pausedSystem && entering == (pauseCount == 0));
	++pauseCount;
}

extern "C" uintptr_t TestFoleyVTable[];
static std::vector<Sexy::SoundInstance*> releasedFoley;
extern "C" void __fastcall TestReleaseFoleyInstance(Sexy::SoundInstance* sound, void*)
{
	releasedFoley.push_back(sound);
}

static void CheckFoleyHooks(TodFoley* receiver, bool allowed)
{
	const int count = TestNativeAudio::count;
	TodFoley* args[] = { nullptr, receiver };
	for (int id : { -1, 0, NUM_FOLEY - 1, (int)NUM_FOLEY, count - 1, count, INT_MAX })
	{
		// The first registered type has only a missing sample.
		bool valid = allowed && id >= 0 && id < count && id != NUM_FOLEY;
		for (int addr : { 0x515240, 0x515020, 0x515290, 0x515560 })
		{
			Register r = {};
			r.esp = (int)args;
			r.ecx = r.edi = (int)receiver;
			r.esi = r.eax = id;
			callbacks.at(addr)(r);
			CHECK(r.eip == (valid ? 0 : addr == 0x515240 || addr == 0x515020 ? 104 : 100));
			if (!valid && addr == 0x515560) CHECK(!r.eax);
		}
	}
}

static void CheckAlmanacAudio()
{
	auto live = app->mSoundSystem;
	int count = TestNativeAudio::count;
	Fixture<Sexy::SoundInstance> loop, pitched;
	{
		AlmanacDemo::DemoAudio audio(count);
		AlmanacDemo::gBoard = (Board*)1;
		pausedSystem = app->mSoundSystem = audio.System();
		CHECK(resources.GetFoleyCapacity(pausedSystem) == count);
		CheckFoleyHooks(pausedSystem, true);
		CheckFoleyHooks(live, false);
		CheckFoleyHooks(nullptr, false);
		auto manager = app->mSoundManager;
		app->mSoundManager = nullptr;
		CheckFoleyHooks(pausedSystem, false);
		app->mSoundManager = manager;

		auto& first = pausedSystem->mFoleyTypeData[FOLEY_DIGGER];
		auto& last = pausedSystem[(count - 1) / MAX_FOLEY_TYPES].mFoleyTypeData[(count - 1) % MAX_FOLEY_TYPES];
		CHECK(first.mLastVariationPlayed == -1 && last.mLastVariationPlayed == -1);
		first.mFoleyInstances[0] = { loop.get(TestFoleyVTable), 3, false };
		last.mFoleyInstances[MAX_FOLEY_INSTANCES - 1] = { pitched.get(TestFoleyVTable), 1, true };
		AlmanacDemo::gBoard = nullptr;
		app->mSoundSystem = live;
		for (bool pause : { false, true, true, false, false }) audio.SetPaused(pause);
		CHECK(pauseCount == 2 && releasedFoley.empty());
	}
	CHECK(releasedFoley.size() == 2 && releasedFoley[0] == loop.get() && releasedFoley[1] == pitched.get());
	CheckFoleyHooks(live, true);
	puts("PASS: almanac Foley, cached level pointers, pause transitions and shared/extended instance cleanup");
}

static void TestAudio()
{
	using namespace TestNativeAudio;
	auto& c = resources.GetCatalog();
	int a, b, missing, alias;
	CHECK(c.AddSound(&first, "sounds/a.wav", &a) && c.AddSound(&first, "sounds/b", &b));
	CHECK(c.AddSound(&first, "sounds/missing", &missing) && c.AddSound(&first, "sounds/a", &alias));
	FoleyParams f = {};
	f.mSfxID[0] = &missing;
	CHECK(c.AddFoley(f) == NUM_FOLEY);
	f.mSfxID[1] = &a;
	f.mSfxID[2] = &b;
	f.mFoleyFlags = 1u << FOLEYFLAGS_DONT_REPEAT;
	for (int i = 1; i <= 32; ++i)
		CHECK(c.AddFoley(f) == NUM_FOLEY + i);
	auto song = c.AddMusic(&first, "music/loop.ogg", true, 10)->mTune;
	auto bad = c.AddMusic(&first, "missing.mp3", false, 0)->mTune;
	auto single = c.AddMusic(&second, "once.ogg", false, 0)->mTune;
	auto demo = c.AddMusic(&second, "new.ogg", true, 0)->mTune;
	auto demoOnce = c.AddMusic(&second, "NEW.ogg", false, 0)->mTune;
	auto module = c.AddMusic(&second, "tracker.mo3", false, 0)->mTune;
	auto moduleLoop = c.AddMusic(&second, "tracker.mo3", true, 0)->mTune;
	auto badLoop = c.AddMusic(&first, "missing.mp3", true, 0)->mTune;
	CHECK(c.mFiles.size() == 5 && badLoop != bad && c.FindTune(badLoop)->mFile == c.FindTune(bad)->mFile);
	CHECK(!c.FindLoadedTune(song) && resources.LoadNewSound("x") == -1);
	CHECK(demo != demoOnce && c.FindTune(demo)->mFile == c.FindTune(demoOnce)->mFile);
	CHECK(module != moduleLoop && c.FindTune(module)->mFile == c.FindTune(moduleLoop)->mFile);
	CHECK(resources.Init() && !resources.Init() && capacity == NUM_FOLEY + 33);
	CHECK(!c.AddSound(&first, "sounds/c", &b) && !c.AddMusic(&first, "x", true, 0));
	CHECK(c.AddFoley(f) == FOLEY_NONE);
	Register r = {};
	TodFoley* foleyArgs[] = { nullptr, (TodFoley*)1 };
	r.esp = (int)foleyArgs;
	r.esi = NUM_FOLEY + 1;
	callbacks.at(0x515240)(r);
	CHECK(r.eip == 104); // no access before publication
	r.eip = 0;
	r.ecx = MUSIC_FILE_CREDITS_ZOMBIES_ON_YOUR_LAWN;
	callbacks.at(0x45A62B)(r);
	CHECK(!r.eip);

	Fixture<Sexy::MusicInterface> bass;
	Fixture<Sexy::DSoundManager> samples;
	Fixture<Music> musicData;
	auto music = app->mMusic = musicData.get();
	app->mMusicInterface = music->mMusicInterface = bass.get(TestMusicVTable);
	music->mApp = app;
	auto manager = samples.get(TestSoundVTable);
	app->mSoundManager = manager;
	manager->mDirectSound = (void*)123;
	FillUntil(manager, 255);
	app->mSoundSystem = (TodFoley*)1;
	stock[0].mPitchRange = 4.0f;
	r.ecx = (int)app;
	callbacks.at(0x452CB0)(r);
	callbacks.at(0x452CB0)(r);
	CHECK(a == 255 && alias == a && b == 256 && missing == -1);
	CHECK(paths.size() == 8 && paths[0] == "mods\\First\\sounds\\a" && paths[5] == "mods\\Second\\once.ogg");
	CHECK(!ModResourceFiles::gOwner && loaded == 4 && warnings == 4);
	CheckFonts();
	CHECK(resources.GetFoleyCapacity(app->mSoundSystem) == capacity);
	CHECK(resources.GetFoleyCapacity((TodFoley*)2) == MAX_FOLEY_TYPES);
	CHECK(table != stock && table[0].mPitchRange == 4 && count == capacity);
	CHECK(table[count - 1].mFoleyType == count - 1 && table[count - 1].mSfxID[0] == &a);
	CHECK(table[count - 1].mSfxID[1] == &b && table[count - 1].mFoleyFlags == f.mFoleyFlags);
	CheckAlmanacAudio();
	CHECK(!ModSoundManager::IsValid(manager, -1) && !ModSoundManager::IsValid(manager, 257));
	app->PlaySample(alias);
	CHECK(sampleId == a && resources.LoadNewSound("sounds/a.OGG") == a);
	noIds = true;
	CHECK(resources.LoadNewSound("extra.wav") == -1 && c.mSounds.size() == 3);
	noIds = false;
	app->PlaySample(b);
	CHECK(sampleId == 256);
	manager->ReleaseSound(b);
	CHECK(b == -1 && !table[count - 1].mSfxID[1] && !table[count - 1].mFoleyFlags);
	app->PlaySample(a);
	haveMissingSound = true;
	CHECK(resources.LoadNewSound("sounds/missing.ogg") == 256 && missing == 256);
	CHECK(resources.LoadNewSound("sounds/b.WAV") == 257 && b == 257);
	CHECK(table[NUM_FOLEY].mSfxID[0] == &missing && table[count - 1].mSfxID[2] == &b);

	CHECK(c.FindTune(song)->mFile == NUM_MUSIC_FILES && c.FindLoadedTune(song) && !c.FindLoadedTune(bad));
	CHECK(!resources.StartGameMusic(music, bad) && !resources.StartGameMusic(music, -1) && nextSong == -1);
	CHECK(!resources.StartGameMusic(music, badLoop) && !c.FindLoadedTune(badLoop) && nextSong == -1);
	CHECK(resources.StartGameMusic(music, 4) && nextSong == 4);
	CHECK(resources.StartGameMusic(music, song) && nextSong == song);
	music->mCurMusicTune = MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME;
	r.eip = 0;
	r.esi = r.eax = (int)music;
	r.ecx = r.edi = bad;
	callbacks.at(0x45B750)(r);
	CHECK(r.eip == 100 && !stopped);
	r.eip = 0;
	callbacks.at(0x45ADB0)(r);
	CHECK(r.eip == 100 && music->mCurMusicTune == MUSIC_TUNE_TITLE_CRAZY_DAVE_MAIN_THEME && !stopped);
	r.ecx = song;
	r.edx = -1;
	callbacks.at(0x45ADB0)(r);
	CHECK(stopped == 1 && playing && !once && filePlayed == NUM_MUSIC_FILES && offsetPlayed == 10);
	CHECK(music->mCurMusicTune == song && music->mCurMusicFileMain == filePlayed);
	CHECK(music->mCurMusicFileDrums == MUSIC_FILE_NONE && music->mCurMusicFileHihats == MUSIC_FILE_NONE);
	music->mPaused = true;
	r.edx = 789;
	callbacks.at(0x45ADB0)(r);
	CHECK(stopped == 1 && !music->mPaused && !once && offsetPlayed == 789);
	music->PlayMusic(single);
	r.ecx = single;
	CHECK(playing && once);
	music->mPaused = true;
	callbacks.at(0x45ADB0)(r);
	CHECK(playing && once && offsetPlayed == 789 && !music->mPaused);
	r.eax = (int)music;
	r.edi = single;
	r.eip = 0;
	callbacks.at(0x45B750)(r);
	CHECK(!r.eip && music->mCurMusicTune == single);
	playing = false;
	music->mPaused = true;
	callbacks.at(0x45B750)(r);
	CHECK(music->mCurMusicTune == single);
	music->mPaused = false;
	callbacks.at(0x45B750)(r);
	CHECK(music->mCurMusicTune == MUSIC_TUNE_NONE);
	r.ecx = single;
	r.edx = -1;
	callbacks.at(0x45ADB0)(r);
	CHECK(once && filePlayed == NUM_MUSIC_FILES + 2);
	r.ecx = MUSIC_TUNE_DAY_GRASSWALK;
	r.eip = 0;
	callbacks.at(0x45ADB0)(r);
	CHECK(!r.eip && !playing && music->mCurMusicTune == MUSIC_TUNE_NONE);
	// Registering another file after initialization must leave the catalog unchanged.
	CHECK(!c.AddMusic(&first, "late.ogg", true, 0) && c.mSongs.size() == 8);
	std::thread worker([&] { CHECK(resources.LoadNewSound("sounds/a") == -1); });
	worker.join();
	CHECK(!playing && sampleId == a);
	TestSoundPages(manager, missing, a, alias);
	caller = &second;
	TestMusicLevel(demo, demoOnce, bad, single);
	music->PlayMusic(module);
	CHECK(once);
	music->mPaused = true;
	r.ecx = module;
	r.edx = 0x59000B;
	callbacks.at(0x45ADB0)(r);
	CHECK(once && offsetPlayed == 0x59000B && !music->mPaused);
	music->PlayMusic(moduleLoop);
	CHECK(!once);
	unsigned flags = 0x8204;
	r.ebp = MUSIC_FILE_MAIN_MUSIC;
	r.esp = (int)&flags;
	callbacks.at(0x45AD63)(r);
	CHECK(flags == 0x8204);
	r.eip = 0;
	r.ecx = MUSIC_FILE_MAIN_MUSIC;
	callbacks.at(0x45A6C0)(r);
	CHECK(r.eip == 0);
	music->PlayMusic(single);
	r.ecx = (int)app;
	callbacks.at(0x44F200)(r);
	callbacks.at(0x44F200)(r);
	CHECK(!playing && unloaded == loaded && !c.FindLoadedTune(song));
	CHECK(demoResetCount == 1 && table == stock && count == NUM_FOLEY);
	CHECK(resources.GetFoleyCapacity(app->mSoundSystem) == MAX_FOLEY_TYPES);
	CheckReleasedFonts();
	for (auto& entry : c.mFiles) CHECK(!entry.mStreamData && !entry.mLoaded);
	puts("PASS: native sample slots, extended Foley table, music fallback, offsets, replay and shutdown");

	// Retry the same music catalog against the game's silent interface, without sound or font registrations.
	c.mSounds.clear();
	resources.GetFonts() = {};
	device = false;
	auto loadedBefore = loaded;
	auto warningsBefore = warnings;
	callbacks.at(0x452CB0)(r);
	CHECK(loaded == loadedBefore && warnings == warningsBefore + (int)c.mFiles.size());
	CHECK(!resources.StartGameMusic(music, demo) && !resources.StartGameMusic(music, demoOnce));
	music->PlayMusic(demoOnce);
	CHECK(!playing && music->mCurMusicTune == MUSIC_TUNE_NONE);
	callbacks.at(0x44F200)(r);
	CHECK(unloaded == loadedBefore && demoResetCount == 2 && table == stock);
	device = true;
	puts("PASS: silent device and failed file shared by several tunes, one load attempt per file");
}

using Sexy::Widget;
static std::vector<Widget*> freed;
extern "C" void __fastcall TestAddWidget(Widget* host, void*, Widget* child)
{
	CHECK(!child->mWidgetManager && !child->mParent);
	child->mParent = host;
	child->mWidgetManager = host->mWidgetManager;
	ModUIManager::Attach(host, UIScreen::Board); // Reentry must not add the controls twice.
}
extern "C" void __fastcall TestRemoveWidget(Widget* host, void*, Widget* child)
{
	CHECK(child->mParent == host && child->mWidgetManager);
	ModUIManager::Removing(child);
	child->mParent = nullptr;
	child->mWidgetManager = nullptr;
}
extern "C" void __fastcall TestSafeDeleteWidget(LawnApp* self, void*, Widget* child)
{
	CHECK(self == app && !child->mParent);
	freed.push_back(child);
}

struct TestExtension : IUIExtension
{
	Fixture<Widget> child;
	ModInformation* owner = &first;
	int created = 0, removed = 0, dialog = -1;
	bool skip = false, close = false, external = false;
	Widget* CreateWidget(const UIScreenContext& c) override
	{
		CHECK(c.mHost && c.mApp == app && c.mWidgetManager == c.mHost->mWidgetManager);
		CHECK(ModResourceFiles::gOwner == owner);
		++created;
		dialog = c.mDialogId;
		if (close) ModUIManager::Removing(c.mHost);
		return skip ? nullptr : child.get();
	}
	void OnRemoved(const UIScreenContext& c, Widget* w) override
	{
		CHECK(w == child.get() && (external || !w->mParent));
		CHECK(ModResourceFiles::gOwner == owner && c.mDialogId == dialog);
		++removed;
	}
};

static void TestModDescription()
{
	using TodText::Wrap;
	using Lines = std::vector<std::string>;
	const std::string aChar = "\xD6\xD0"; // GBK, one glyph
	auto aWidth = [](const std::string& s) {
		int w = 0;
		for (size_t i = 0; i < s.size(); ++i)
		{
			unsigned char c = s[i];
			if (c >= 0x81)
			{
				CHECK(i + 1 < s.size() && (unsigned char)s[i + 1] >= 0x40);
				++i;
				w += 16;
			}
			else
				w += c == ' ' ? 4 : c == 'i' ? 3 : 9;
		}
		return w;
	};

	// The bitmap scratch surface must cover the measured pixels including any overhang.
	const std::string aPair = "\x81\x41";
	CHECK(TodText::PadBitmapLine(aPair + " Wi", 9, 56) == aPair + " Wi  ");
	CHECK(TodText::PadBitmapLine(aChar, 9, 18) == aChar);
	CHECK(TodText::PadBitmapLine(aChar, 9, 19) == aChar + " ");
	CHECK(Wrap("", 20, aWidth, 936).empty());
	CHECK(Wrap("a\r\n\r\nb\nc\rd", 20, aWidth, 936) == Lines({"a", "", "b", "c", "d"}));
	CHECK(Wrap(aChar + aChar + aChar, 32, aWidth, 936) == Lines({aChar + aChar, aChar}));
	CHECK(Wrap(aChar + " 12", 31, aWidth, 936) == Lines({aChar, "12"}));
	const std::string aStop = "\xA1\xA3"; // full-width period
	CHECK(Wrap(aChar + "123" + aStop, 43, aWidth, 936) == Lines({aChar, "123" + aStop}));
	CHECK(Wrap(aChar + "ABC!", 43, aWidth, 936) == Lines({aChar, "ABC!"}));
	const std::string aQuote = "\xA1\xB6";
	CHECK(Wrap(aChar + aQuote + aChar, 32, aWidth, 936) == Lines({aChar, aQuote + aChar}));
	CHECK(Wrap("WiWiWi", 24, aWidth, 936) == Lines({"WiWi", "Wi"}));
	CHECK(Wrap("one two three", 45, aWidth, 936) == Lines({"one", "two", "three"}));
	CHECK(Wrap(aChar + "1", 1, aWidth, 936) == Lines({aChar, "1"}));
	const std::string aList = aChar + aChar + aChar + aChar + "\xA1\xA2"; // ideographic comma
	CHECK(Wrap(aList + "23 " + aChar, 100, aWidth, 936) == Lines({aList, "23 " + aChar}));
	const std::string aGB18030 = "\x81\x30\x81\x30";
	CHECK(Wrap(aGB18030 + aChar, 4, [](const std::string& s) { return (int)s.size(); }, 936)
		== Lines({aGB18030, aChar}));
	const std::string aUtf8 = "\xE4\xB8\xAD\xF0\x9F\x8C\xBB";
	CHECK(Wrap(aUtf8, 4, [](const std::string& s) { return (int)s.size(); }, CP_UTF8)
		== Lines({aUtf8.substr(0, 3), aUtf8.substr(3)}));

	// Long, space-free Chinese descriptions must stay within the panel and round-trip.
	std::string aText;
	for (int i = 0; i < 1000; ++i)
		aText += aChar;
	auto aLines = Wrap(aText, 490, aWidth, 936);
	CHECK(aLines.size() == 34);
	std::string aJoined;
	for (const auto& line : aLines)
	{
		CHECK(!line.empty() && aWidth(line) <= 490);
		aJoined += line;
	}
	CHECK(aJoined == aText);
	puts("PASS: Mod descriptions, GBK/GB18030/UTF-8, mixed text, explicit breaks and long lines");
}

static void TestProfiles()
{
	using namespace UserProfiles;
	CHECK(ScrollRange(8, 8, 196).mLast == 0);
	for (int count : { 9, 10, 201, 65536, 1000000 })
	{
		ScrollRange range(count, 8, 196);
		CHECK(range.mLast == count - 8 && range.mThumbHeight >= 16);
		CHECK(range.Top(0) == range.Arrow && range.First(-100) == 0);
		CHECK(range.Top(range.mLast) + range.mThumbHeight == 196 - range.Arrow);
		CHECK(range.First(range.Top(range.mLast)) == range.mLast && range.First(500) == range.mLast);
		int previous = 0;
		for (int y = 0; y <= 196; ++y)
		{
			int row = range.First(y);
			CHECK(previous <= row && row <= range.mLast);
			previous = row;
		}
	}

	// Summary lengths are measured in bytes. The reader starts just after the 16-bit count.
	std::vector<char> records;
	for (unsigned int i = 0; i < 65537; ++i)
	{
		uint16_t len = (i % 12) + 1;
		size_t start = records.size();
		records.resize(start + 10 + len);
		memcpy(records.data() + start, &len, 2);
		if (i >= 65534) CHECK(ReadCount(MaxShortCount, records.data(), records.size()) == i + 1);
	}
	CHECK(ReadCount(8, records.data(), records.size()) == 8);
	CHECK(ReadCount(MaxShortCount, records.data(), records.size() - 1) == MaxShortCount);
	puts("PASS: profile count, scroll bounds, thumb size and drag endpoints");
}

static void TestUI()
{
	using namespace ModUIManager;
	Fixture<Sexy::WidgetManager> manager;
	Fixture<Sexy::Dialog> screen;
	auto host = screen.get(TestHostVTable);
	host->mWidgetManager = manager.get();
	host->mWidgetManager->mApp = app;
	host->mId = 77;
	TestExtension all, board, dialogs, overlay, skip, close, menu;
	board.owner = &second;
	skip.skip = true;
	close.close = true;
	CHECK(!ModUIManager::Register(UIScreen::Board, nullptr, &first));
	CHECK(!ModUIManager::Register((UIScreen)400, &all, &first));
	CHECK(ModUIManager::Register(UIScreen::Any, &all, &first));
	CHECK(ModUIManager::Register(UIScreen::Board, &board, &second));
	CHECK(!ModUIManager::Register(UIScreen::Board, &board, &second));
	CHECK(ModUIManager::Register(UIScreen::AllDialogs, &dialogs, &first));
	CHECK(ModUIManager::Register(UIScreen::GameSelector, &menu, &first));
	CHECK(ModUIManager::Register(UIScreen::GameSelectorOverlay, &overlay, &first));
	CHECK(ModUIManager::Register(UIScreen::Any, &skip, &first));
	CHECK(ModUIManager::Register(UIScreen::CreditScreen, &close, &first));
	CHECK(Init() && !Init() && !ModUIManager::Register(UIScreen::GameSelector, &all, &first));
	CHECK(locations.at(0x537B2B) == OriginalCodeLocation_Front);
	CHECK(GetType(0x665540) == UIScreen::GameSelector && GetType(0x66D698) == UIScreen::ImitaterDialog);
	CHECK(GetType(0x66DAF0) == UIScreen::StoreScreen && GetType(0x66F794) == UIScreen::Any);
	HookAsm::Register r = {};
	r.ecx = (int)host;
	for (int n = 1; n <= 100; ++n)
	{
		Attach(host, UIScreen::Board);
		Attach(host, UIScreen::Board);
		CHECK(gScreens.size() == 1 && all.created == n && board.created == n && dialogs.created == 0);
		CHECK(all.dialog == -1 && board.child.get()->mParent == host && !ModResourceFiles::gOwner);
		callbacks.at(0x5397E0)(r);
		callbacks.at(0x5397E0)(r);
		CHECK(gScreens.empty() && board.removed == n && all.removed == n);
		CHECK(freed.size() == n * 2 && freed.back() == all.child.get() && !skip.removed);
	}
	Attach(host, UIScreen::StoreScreen);
	CHECK(dialogs.dialog == 77 && dialogs.created == 1 && all.dialog == 77 && all.created == 101);
	Removing(host);
	Attach(host, UIScreen::GameSelectorOverlay);
	CHECK(overlay.created == 1 && all.created == 101);
	overlay.external = true;
	TestRemoveWidget(host, nullptr, overlay.child.get());
	Removing(host);
	CHECK(overlay.removed == 1 && freed.size() == 202);
	Attach(host, UIScreen::CreditScreen);
	CHECK(gScreens.empty() && !ModResourceFiles::gOwner && freed.size() == 204);
	CHECK(close.created == 1 && close.removed == 1 && freed.back() == close.child.get());
	// Both layers are live simultaneously and own separate widgets.
	Fixture<Sexy::Widget> layer;
	auto front = layer.get(TestHostVTable);
	front->mWidgetManager = manager.get();
	CHECK(GetType(0x665678) == UIScreen::GameSelectorOverlay);
	Attach(host, UIScreen::GameSelector);
	Attach(front, UIScreen::GameSelectorOverlay);
	CHECK(menu.child.get()->mParent == host && overlay.child.get()->mParent == front);
	CHECK(all.created == 103 && menu.created == 1 && overlay.created == 2);
	Removing(front);
	CHECK(overlay.removed == 2 && !menu.removed && menu.child.get()->mParent == host);
	Removing(host);
	CHECK(menu.removed == 1 && gScreens.empty() && !ModResourceFiles::gOwner);
	puts("PASS: UI routing, 100 opens, multiple mods, reverse cleanup, early child removal and reentry");
}

int main()
{
	ModManager manager;
	gModManager = &manager;
	first.mDllDirectory = "C:\\game\\mods\\First";
	second.mDllDirectory = "C:\\game\\mods\\Second";
	TestCatalog();
	RegisterFonts();
	TestAudio();
	TestModDescription();
	TestProfiles();
	TestUI();
}
