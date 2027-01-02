// Link the loader's Win32 objects, excluding DllMain, startup and game allocation.
// This test does not install hooks, start PVZ or load any user DLL.
#include "PVZ/PVZ.h"
#include "ModInterface/ModInterfaceIncludes.h"
#include "ModManager/ModManager.h"
#include "ModManager/FudimoIExtraClass.h"
#include "ModManager/FudimoIModInformation.h"
#include "ModManager/Memory64.h"
#include "ModManager/FudimoIModResource.h"
#include "ModManager/ModEventManager.h"
#include "ModManager/ModResourceManager.h"
#include "ModManager/ModResourceFiles.h"
#include "ModManager/ModConfigManager.h"
#include "ModManager/ModTypeManager.h"
#include "ModManager/ModLoaderLogger.h"
#include "ModManager/BoardEvents.h"
#include "ModManager/AlmanacDemoPlan.h"
#include "ModManager/ModIni.h"
#include "ModManager/ModArtwork.h"
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>

namespace fs = std::filesystem;
#define CHECK(c) do { if (!(c)) { std::fprintf(stderr, "FAIL: %d %s\n", __LINE__, #c); std::exit(2); } } while (0)

static void CheckTypeQueries(IModInformation* info)
{
	int native = 0, registered = 0, tables = 0;
	for (int k = 0; k < (int)ModType::Count; ++k)
	{
		std::map<std::string, int> first;
		auto kind = (ModType)k;
		for (int i = 0, n = info->getTypeCount(kind); i < n; ++i)
		{
			auto type = info->getTypeAt(kind, i);
			auto text = info->getTypeName(kind, type);
			CHECK(type >= 0 && text && info->getType(kind, text) == type);
			std::string name(text);
			auto split = name.find(':');
			CHECK(split != std::string::npos);
			auto owner = name.substr(0, split);
			auto local = name.substr(split + 1);
			CHECK(info->getNewType(kind, text) == type);
			CHECK(info->getNewType(kind, owner.c_str(), local.c_str()) == type);
			if (owner == "pvz") { ++native; continue; }
			++registered;
			if (!first.count(owner) || type < first[owner]) first[owner] = type;
		}
		for (auto& entry : first)
			CHECK(info->getNewStartType(kind, entry.first.c_str()) == entry.second);
		if (!first.empty()) ++tables;
	}
	CHECK(registered && native && tables);
	std::printf("PASS: type lookup round-trip for %d native and %d registered IDs in %d extension tables\n",
		native, registered, tables);
}

static void Text(const fs::path& path, const char* text)
{
	std::ofstream stream(path, std::ios::binary);
	CHECK(stream && (stream << text));
}

static void CopyPack(const fs::path& source, const fs::path& dest)
{
	fs::create_directories(dest / "data");
	fs::copy(source / "images", dest / "images", fs::copy_options::recursive);
	fs::copy_file(source / "FudimoPack.ini", dest / "FudimoPack.ini");
	fs::copy_file(source / "data" / "Fudimo.ini", dest / "data" / "Fudimo.ini");
}

// The probe process owns this directory and only loads the DLLs built by the test target.
static void Finish(const fs::path& here, const fs::path& root)
{
	fs::current_path(here);
	ModLoaderLogger::GetInstance().SetOutputFile("NUL");
	CHECK(fs::equivalent(root.parent_path(), fs::temp_directory_path()) && root.filename().string().starts_with("ModTest_"));
	fs::remove_all(root);
}

// Drive the template's public callbacks without running 1051's collision code in the test host.
static void TestLightningPea(ModManager& manager, Board* board)
{
	auto info = manager.getIModInformation();
	int mode = info->getType(ModType::GameMode, "ExampleMod:LightningRelay");
	int bolt = info->getType(ModType::Projectile, "ExampleMod:TestProjectile");
	CHECK(mode >= NUM_GAME_MODES && bolt >= NUM_PROJECTILES);
	auto game = ModResourceManager::GetMiniGame(mode);
	CHECK(game && game->mMiniGame && game->mBackground == BACKGROUND_2_NIGHT);
	CHECK(game->mStartingSun == 400 && game->mWaveCount == 10 && game->mSettings.mWavesPerFlag == 5);
	CHECK(game->mSeedTypes.size() == 4 && game->mSeedTypes.front() == SEED_PEASHOOTER);

	auto api = manager.getIExtraClass();
	auto app = (LawnApp*)std::calloc(1, sizeof(LawnApp));
	auto plant = (Plant*)std::calloc(1, sizeof(Plant));
	CHECK(app && plant);
	app->mBoard = board;
	plant->mApp = app;
	plant->mBoard = board;
	plant->mSeedType = SEED_PEASHOOTER;
	auto fire = [&](int level) {
		app->mGameMode = (GameMode)level;
		int type = PROJECTILE_PEA;
		for (auto event : manager.getIPlantEvents())
		{
			if (event->getPlantType() != SEED_PEASHOOTER) continue;
			auto replacement = event->GetFireProjectileType(plant, api);
			if (replacement >= 0) type = replacement;
		}
		return type;
	};
	CHECK(fire(GAMEMODE_ADVENTURE) == PROJECTILE_PEA);
	CHECK(fire(mode) == bolt);
	CHECK(fire(info->getType(ModType::GameMode, "ExampleMod:LeftThree")) == PROJECTILE_PEA);
	CHECK(fire(mode) == bolt);

	auto& shots = board->mProjectiles;
	shots.mBlock = (DataArray<Projectile>::DataArrayItem*)std::calloc(1, sizeof(*shots.mBlock));
	CHECK(shots.mBlock);
	shots.mMaxSize = shots.mSize = shots.mMaxUsedCount = shots.mFreeListHead = 1;
	shots.mBlock->mID = DATA_ARRAY_KEY_FIRST << DATA_ARRAY_KEY_SHIFT;
	shots.mNextKey = DATA_ARRAY_KEY_FIRST + 1;
	auto& pea = shots.mBlock->mItem;
	pea.mBoard = board;
	pea.mApp = app;
	pea.mPosX = 213.0f;
	pea.mProjectileType = (ProjectileType)bolt;
	auto& extra = manager.getProjectileExtraClass();
	extra.Alloc(shots);
	auto projectile = manager.getINewProjectiles().at(bolt - NUM_PROJECTILES);
	auto def = projectile->GetProjectileDef();
	CHECK(def.mProjectileType == bolt && def.mDamage == 40);
	projectile->Initialize(&pea, api);
	auto launchX = (float*)api->getProjectileExtraClassPointer(&pea, "ExampleMod");
	CHECK(launchX && *launchX == pea.mPosX);
	int handlers = 0;
	for (auto event : manager.getIProjectileEvents())
	{
		CHECK(event->getProjectileType() != PROJECTILE_PEA);
		if (event->getProjectileType() != bolt) continue;
		++handlers;
		CHECK(event->OnImpact(&pea, api, nullptr));
	}
	CHECK(handlers == 1 && !shots.CanAlloc());
	projectile->Update(&pea, api);
	CHECK(shots.mSize == 1 && !pea.mDead);
	extra.Free(shots);
	std::free(shots.mBlock);
	shots.mBlock = nullptr;
	shots.mSize = shots.mMaxSize = shots.mMaxUsedCount = shots.mFreeListHead = 0;
	std::free(plant);
	std::free(app);
	puts("PASS: LightningRelay type lookup, level isolation, full projectile pool and ground impact");
}

// Use the template's real providers so stale role names and missing Mod registrations fail here.
static void TestMowerDemo(IModInformation* info)
{
	auto scenes = AlmanacDemo::Configure(false, info->getType(ModType::Plant, "ExampleMod:TestPlant"));
	CHECK(scenes.size() == 3);
	CHECK(scenes[1].FindActor("WaveTarget") >= 0);
	const auto& scene = scenes[2];
	CHECK(scene.actors.size() == 8 && scene.order.size() == scene.actors.size() && scene.duration == 500);
	CHECK(scene.updates.size() == 1 && scene.draws.size() == 1);
	AlmanacDemoActorInfo actor;
	CHECK(scene.GetActorInfo(scene.FindActor("TestMower"), actor) &&
		actor.mKind == AlmanacDemoActorKind::LawnMower && !actor.mStart &&
		actor.mType == info->getType(ModType::LawnMower, "ExampleMod:TestMower"));
	CHECK(scene.GetActorInfo(scene.FindActor("MowerMarker"), actor) &&
		actor.mKind == AlmanacDemoActorKind::Attachment && actor.mDelay == 120);
	CHECK(scene.GetActorInfo(scene.FindActor("StartMower"), actor) &&
		actor.mKind == AlmanacDemoActorKind::Action && actor.mDelay == 180);
	// The marker was registered after the action, but must appear before it.
	CHECK(scene.order[scene.order.size() - 2] == scene.FindActor("MowerMarker"));
	CHECK(scene.order.back() == scene.FindActor("StartMower"));
}

static void Template(const fs::path& here, const fs::path& examples, bool expectPea)
{
	fs::create_directories("mods/ModTemplete/music");
	fs::copy_file(here / "music/fudimo_marimba.ogg", "mods/ModTemplete/music/fudimo_marimba.ogg");
	fs::create_directories("mods/ModTemplete/sounds");
	fs::copy_file(here / "sounds/fudimo_zap.wav", "mods/ModTemplete/sounds/fudimo_zap.wav");
	fs::copy_file(here / "FudimoMod.ini", "mods/ModTemplete/FudimoMod.ini");
	fs::copy_file(here / "TestTemplate.dll", "mods/ModTemplete/ModTemplete.dll");
	for (auto name : { "LawnPatrol", "PeaWorkshop", "SeedBankPages" })
		CopyPack(examples / name, fs::path("mods") / name);
	fs::copy(examples / "ShotPractice", "mods/ShotPractice", fs::copy_options::recursive);
	Text("Fudimo_PVZModLoader_DisableMods.txt", "");
	ModManager manager;
	gModManager = &manager;
	manager.LoadMods();
	IModInformation* info = manager.getIModInformation();
	auto mod = manager.getModInformation("ExampleMod");
	CHECK(mod && mod->mModuleHandle && info->getModCount() == 5 && info->hasModExtensions());
	CHECK(info->IsRegistryFrozen());
	ModRegistry<ModInterface> rules{ "ExampleMod:ShotRules", "Fudimo:IShotRule" };
	CHECK(info->getRegistryEntry(rules, "ExampleMod:Practice"));
	rules.mContract = "Fudimo:Wrong";
	CHECK(!info->getRegistryEntry(rules, "ExampleMod:Practice"));
	CHECK(ModTypeManager::ResolveSaveId(ModType::Plant, "ExampleMod", "OldTestPlant") == "TestPlant");
	CHECK(ModTypeManager::ResolveSaveId(ModType::Plant, "ExampleMod", "Unknown") == "Unknown");
	CHECK(mod->mModIcon == "images/fudimo_mod_icon.png" && mod->mModCover == "images/fudimo_mod_cover.png");
	CheckTypeQueries(info);
	CHECK(info->getType(ModType::Plant, "ExampleMod:TestPlant") == mod->mNewPlantStartType);
	int boundPea = info->getType(ModType::Plant, "ExampleMod:BoundPea");
	if (expectPea)
	{
		CHECK(boundPea == mod->mNewPlantStartType + 1 && boundPea < mod->mNewSpecialSeedCardStartType);
		CHECK(info->isInTag(ModType::Plant, "shared:peas", boundPea));
	}
	else CHECK(boundPea == -1);
	CHECK(info->getType(ModType::SpecialSeedCard, "ExampleMod:TestSpecialCard") == mod->mNewSpecialSeedCardStartType);
	CHECK(info->getType(ModType::Coin, "ExampleMod:TestCoin") == mod->mNewCoinStartType);
	CHECK(info->getType(ModType::GameMode, "ExampleMod:TerraceHeights") >= NUM_GAME_MODES);
	const auto levelCount = ModResourceManager::GetMiniGames().size();
	CHECK(levelCount == 19);
	auto level = [&](const char* id) -> const ModMiniGameInfo& {
		auto game = ModResourceManager::GetMiniGame(info->getType(ModType::GameMode, id));
		CHECK(game);
		return *game;
	};
	CHECK(info->hasObjectExtensions() && info->isModLoaded("pvz:ModAPI>=2"));
	CHECK(info->hasBoardExtensions() && info->isModLoaded("pvz:ModAPI>=6"));
	CHECK(info->isModLoaded("pvz:ModAPI>=9") && !info->isModLoaded("pvz:ModAPI>=10"));
	CHECK(info->GetVTableVersion() == 8 && info->getIMemory64Api() && !info->getIMemory64Api()->GetMemory64());
	CHECK(info->getIModResource() && info->getIModResource()->GetVTableVersion() == 4);
	SeedBankPage page;
	CHECK(!info->getBoardMap(nullptr) && !info->getSeedBankPage(nullptr, page) && page.mPage == -1);
	CHECK(!info->setSeedBankPage(nullptr, 0) && !info->getSeedPacket(nullptr, 0));
	CHECK(info->hasStateExtensions() && info->isModLoaded("pvz:ModAPI>=3"));
	CHECK(info->hasAlmanacDemos() && !info->isAlmanacDemo() && info->isModLoaded("pvz:ModAPI>=5"));
	CHECK(info->hasShadowExtensions() && info->isModLoaded("pvz:ModAPI>=4"));
	CHECK(info->getNewCursorType("ExampleMod", "GridRuler") == info->getNewCursorStartType("ExampleMod"));
	CHECK(info->getNewZombieType("ExampleMod:WaveZombie") >= NUM_ZOMBIE_TYPES);
	CHECK(info->getNewPlantType("ExampleMod", "TestPlant") == mod->mNewPlantStartType);
	CHECK(info->getNewSpecialSeedCardType("ExampleMod", "TestSpecialCard") == mod->mNewSpecialSeedCardStartType);
	CHECK(info->getNewGameModeType("ExampleMod:TerraceHeights") == info->getType(ModType::GameMode, "ExampleMod:TerraceHeights"));
	const auto& fireflies = level("ExampleMod:FireflyLawn");
	CHECK(fireflies.mRegisteredPage && fireflies.mPage == info->getType(ModType::ChallengePage, "ExampleMod:Objects"));
	CHECK(fireflies.mSettings.mSeedSlots == 6 && fireflies.mSeedTypes.size() == 6);
	CHECK(fireflies.mBackground == BACKGROUND_3_POOL && fireflies.mStartingSun == 300);
	CHECK(info->getType(ModType::GameScene, "ExampleMod:FireflyGuide") > SCENE_CHALLENGE);
	CHECK(info->getType(ModType::GridSquare, "ExampleMod:FireflyMeadow") > GRIDSQUARE_HIGH_GROUND);
	CHECK(info->getType(ModType::GameObject, "ExampleMod:Firefly") > OBJECT_TYPE_TREE_OF_WISDOM);
	CHECK(info->getType(ModType::Particle, "ExampleMod:FireflySpark") >= NUM_PARTICLES);
	CHECK(info->getType(ModType::PoolEffect, "ExampleMod:FireflyPool") > POOL_EFFECT_NONE);
	CHECK(info->getType(ModType::Advice, "ExampleMod:FireflyHint") >= NUM_ADVICE_TYPES);
	CHECK(info->getType(ModType::PlantingReason, "ExampleMod:FireflyBlock") > PLANTING_NEEDS_SLEEPING);
	CHECK(info->getType(ModType::RenderItem, "ExampleMod:FireflyCounter") > RENDER_ITEM_MOD_OBJECT);
	const auto& lesson = level("ExampleMod:DaveLesson");
	CHECK(lesson.mMiniGame && lesson.mSettings.mChooseSeeds == 0 && lesson.mSettings.mShowShovel == 1);
	CHECK(lesson.mStartingSun == 75 && lesson.mSeedTypes.size() == 2 && lesson.mSeedTypes[0] == SEED_PEASHOOTER);
	int guide = info->getType(ModType::CrazyDaveDialog, "ExampleMod:FirstLesson");
	CHECK(guide > 0 && guide == info->getNewCrazyDaveDialogType("ExampleMod", "FirstLesson"));
	const auto& boardTest = level("ExampleMod:BoardApiTest");
	CHECK(boardTest.mMiniGame && boardTest.mMapCallbacks == boardTest.mMiniGame && boardTest.mMap.Enabled());
	CHECK(boardTest.mMap.GetColumns() == 12 && boardTest.mMap.GetRows() == 8);
	CHECK(boardTest.mFlags == (MINIGAME_MANUAL_SPAWN | MINIGAME_NO_SUN) && boardTest.mConveyorBelt == 0);
	CHECK(boardTest.mSettings.mChooseSeeds == 0 && boardTest.mSettings.mSeedSlots == 23);
	CHECK(boardTest.mSeedTypes.size() == 23 && boardTest.mSeedTypes.front() == SEED_SUNFLOWER &&
		boardTest.mSeedTypes[10] == SEED_TALLNUT && boardTest.mSeedTypes[20] == SEED_CABBAGEPULT &&
		boardTest.mSeedTypes.back() == SEED_MELONPULT);
	const auto& music = level("ExampleMod:MusicTest");
	const auto& left = level("ExampleMod:LeftThree");
	CHECK(music.mMiniGame && music.mGameMode != left.mGameMode && music.mSettings.mMusicTune == left.mSettings.mMusicTune);
	CHECK(music.mSave && music.mSave == music.mMiniGame->GetMiniGameSave() && music.mSaveVersion == 1);
	CHECK(music.mSettings.mChooseSeeds == 0 && music.mSettings.mSeedSlots == 0 && music.mSettings.mShowShovel == 0);
	CHECK(music.mFlags == (MINIGAME_MANUAL_SPAWN | MINIGAME_NO_SUN | MINIGAME_NO_MOWERS));
	auto& catalog = manager.getIModResource()->GetCatalog();
	bool foundZap = false;
	for (const auto& sound : catalog.mSounds)
	{
		// DSoundManager appends the extension at load time.
		if (sound.mMod != mod || fs::path(sound.mPath).filename() != "fudimo_zap") continue;
		const auto path = sound.mPath + ".wav";
		CHECK(fs::equivalent(path, "mods/ModTemplete/sounds/fudimo_zap.wav"));
		char riff[12]{};
		CHECK(std::ifstream(path, std::ios::binary).read(riff, sizeof(riff)) &&
			!memcmp(riff, "RIFF", 4) && !memcmp(riff + 8, "WAVE", 4));
		foundZap = true;
	}
	CHECK(foundZap);
	auto song = catalog.FindTune(music.mSettings.mMusicTune);
	CHECK(song && song->mLoop && song->mOffset == 0 && catalog.mSongs.size() == 2);
	auto once = catalog.FindTune(info->getNewMusicType("ExampleMod:MarimbaOnce"));
	CHECK(once && !once->mLoop && once->mTune != song->mTune && once->mFile == song->mFile);
	auto file = catalog.FindFile(once->mFile);
	CHECK(file && file->mMod == mod && catalog.mFiles.size() == 1);
	CHECK(fs::equivalent(file->mPath, "mods/ModTemplete/music/fudimo_marimba.ogg"));
	char header[4]{};
	CHECK(std::ifstream(file->mPath, std::ios::binary).read(header, sizeof(header)) && !memcmp(header, "OggS", 4));
	const auto& choose = level("SeedBankPages:Choose");
	CHECK(choose.mSettings.mSeedSlots == 12 && choose.mSettings.mChooseSeeds == 1 && choose.mSeedTypes.empty());
	CHECK(level("SeedBankPages:All").mSettings.mSeedSlots == 64);
	const auto& deck = level("SeedBankPages:Fixed");
	CHECK(deck.mSeedTypes.size() == 23 && deck.mSeedTypes[10] == SEED_SPIKEWEED &&
		deck.mSeedTypes[20] == SEED_CHOMPER && deck.mSeedTypes.back() == SEED_MARIGOLD);
	const auto& belt = level("SeedBankPages:Belt");
	CHECK(belt.mConveyorBelt == 1 && belt.mSettings.mSeedSlots == 12 && belt.mSeedTypes == deck.mSeedTypes);
	int supply = info->getType(ModType::SpecialSeedCard, "PeaWorkshop:Supply");
	CHECK(supply > SEED_ZOMBIE_IMP && supply != mod->mNewSpecialSeedCardStartType);
	int trial = info->getType(ModType::GameMode, "PeaWorkshop:Trial");
	CHECK(trial >= NUM_GAME_MODES && (size_t)(trial - NUM_GAME_MODES) < ModResourceManager::GetMiniGames().size());
	auto& seeds = ModResourceManager::GetMiniGames()[trial - NUM_GAME_MODES].mSeedTypes;
	CHECK(seeds.size() == 6 && seeds.back() == supply);
	int shot = info->getType(ModType::Plant, "PeaWorkshop:CrystalPea");
	CHECK(shot > SEED_ZOMBIE_IMP && info->isInTag(ModType::Plant, "shared:peas", shot));
	CHECK(info->getTagCount(ModType::Plant, "shared:peas") == (expectPea ? 8 : 7));
	CHECK(info->getKeyBinding("ExampleMod:ToggleStats") == VK_F7);
	CHECK(info->getKeyBinding("ExampleMod:ReloadConfig") == VK_F8);
	CHECK(info->getKeyBinding("ExampleMod:ReloadData") == VK_F9);
	CHECK(info->getKeyBinding("ExampleMod:ReloadResources") == VK_F11);
	std::vector<ModIni::Entry> entries;
	const char* config = "mods\\ModTemplete\\FudimoConfig.ini";
	CHECK(ModIni::Read(config, entries) == ModIni::Result::Ok && entries.size() == 11);
	ModEventManager::AfterDefinitions(info);
	ModEventManager::LoadingCompleted(nullptr);
	TestMowerDemo(info);
	auto board = (Board*)std::calloc(1, sizeof(Board));
	CHECK(board);
	TestLightningPea(manager, board);
	BoardEvents::Begin(board);
	BoardEvents::Dispatch(board, [=](IBoardEvent* e) { e->Initialize(board); });
	auto stats = info->getModInterface("ExampleMod:Stats");
	CHECK(stats && info->getCapability(CapabilityTarget::Board, board, "ExampleMod:Stats") == stats);
	CHECK(ModConfigManager::KeyDown(board, VK_F7));
	auto values = [&](SeedType type, SeedType target, int cost, int time) {
		int price = 100, refresh = 750;
		ModEventManager::ForEach(ModEventManager::gSeedPacketEvents, [&](ISeedPacketEvent* e) {
			e->GetPlantCost(board, type, target, price);
			e->GetRefreshTime(type, target, refresh);
			});
		CHECK(price == cost && refresh == time);
		};
	values(SEED_PEASHOOTER, SEED_NONE, 100, 750);
	Text(config, "[Config]\nBonusEvery=3\nPeaDiscount=25\nPeaRefreshPercent=50\n[Keys]\nToggleStats=121\n");
	CHECK(ModConfigManager::KeyDown(board, VK_F8) && info->getKeyBinding("ExampleMod:ToggleStats") == VK_F10);
	values(SEED_PEASHOOTER, SEED_NONE, 75, 375);
	values(SEED_IMITATER, (SeedType)shot, 75, 375);
	values(SEED_SUNFLOWER, SEED_NONE, 100, 750);
	if (expectPea) values((SeedType)boundPea, SEED_NONE, 75, 375);
	CHECK(!ModConfigManager::KeyDown(board, VK_F7) && ModConfigManager::KeyDown(board, VK_F10));
	CHECK(ModConfigManager::KeyDown(board, VK_F9));
	auto blocked = [](SeedType plant) {
		PlantEventContext frame{ PlantEventStage::FireBeforeProjectile };
		ModEventManager::Dispatch event({ ModEventKind::Plant, (int)frame.mStage, plant, nullptr, &frame });
		return event.Finish();
	};
	CHECK(blocked(SEED_PEASHOOTER) && !blocked(SEED_SNOWPEA));
	const char* practice = "mods/ShotPractice/data/Fudimo.ini";
	Text(practice, "[ExampleMod:ShotPractice]\nPlant=bad\nBlockFire=false\n");
	CHECK(ModConfigManager::KeyDown(board, VK_F9) && blocked(SEED_PEASHOOTER));
	Text(practice, "[ExampleMod:ShotPractice]\nPlant=pvz:SEED_PEASHOOTER\nBlockFire=false\n");
	CHECK(ModConfigManager::KeyDown(board, VK_F9) && !blocked(SEED_PEASHOOTER));
	CHECK(info->getResourceRevision() == 1 && ModResourcePacks::Snapshot()->mText.count({ "EXAMPLEMOD", "PACKSRELOADED" }));
	Text("mods/ShotPractice/resources/Fudimo.ini", "[Strings.ExampleMod]\nPacksReloaded=Refreshed\n");
	CHECK(ModConfigManager::KeyDown(board, VK_F11) && info->getResourceRevision() == 2);
	CHECK(ModResourcePacks::Snapshot()->mText.at({ "EXAMPLEMOD", "PACKSRELOADED" }).mValue == "Refreshed");
	puts("PASS: ShotPractice typed registry, missing IDs, staged fire, F9 rollback and F11 resource refresh");
	BoardEvents::End(board);
	CHECK(!info->getCapability(CapabilityTarget::Board, board, "ExampleMod:Stats"));
	std::free(board);
	ModEventManager::Shutdown(nullptr);
	gModManager = nullptr;
	CHECK(FreeLibrary(mod->mModuleHandle));
	printf("PASS: ModTemplete registration, four packs, %zu levels including LightningRelay, DaveLesson, FireflyLawn and BoardApiTest, "
		"named mower demo and timing, shared music registration and packaged Ogg, paged decks, named card, "
		"tag, card costs, cooldown, capabilities and real F7/F8/F9 bindings\n", levelCount);
}

int main(int argc, char** argv)
{
	SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
	bool expectPea = argc == 3 && !strcmp(argv[2], "--template-pea");
	CHECK(argc == 2 || (argc == 3 && !strcmp(argv[2], "--template")) || expectPea);
	auto here = fs::current_path();
	auto examples = fs::absolute(argv[1]);
	auto root = fs::temp_directory_path() / ("ModTest_" + std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount64()));
	CHECK(fs::create_directory(root));
	fs::current_path(root);
	CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA", root.c_str()));
	if (argc == 3)
	{
		Template(here, examples, expectPea);
		if (expectPea) puts("PASS: optional BoundPea registration, shared:peas and independent card IDs");
		Finish(here, root);
		return 0;
	}
	SetEnvironmentVariableA("FUDIMO_TEST_UNEXPECTED_DLL", nullptr);
	for (auto name : { "ACustomer", "ZProvider", "Disabled", " Padded", " LegacyName", "Invalid", "LawnPatrol", "PeaWorkshop", "BadFolder" })
	{
		auto dir = fs::path("mods") / name;
		fs::create_directories(dir);
		auto dll = std::string(name) + ".dll";
		if (name == std::string("ACustomer") || name == std::string("ZProvider"))
			fs::copy_file(here / dll, dir / dll);
		else fs::copy_file(here / "ShouldNotLoad.dll", dir / dll);
	}
	// The trail byte of U+4E57 in CP936 is 0x5C. The whole folder is the DLL basename.
	auto wide = fs::path(L"mods/A\u4E57B");
	fs::create_directory(wide);
	fs::copy_file(here / "ShouldNotLoad.dll", wide / L"B.dll");
	fs::copy_file(here / "ShouldNotLoad.dll", wide / L"A\u4E57B.dll");
	const wchar_t disabled[] = L"\xFEFFunused\rdisabled\ra\u4E57b\r\" Padded\"\r LegacyName\r";
	std::ofstream("Fudimo_PVZModLoader_DisableMods.txt", std::ios::binary)
		.write((const char*)disabled, sizeof(disabled) - sizeof(wchar_t));
	Text("mods/ZProvider/FudimoMod.ini", "ModIcon=images\\new.png\nDataPriority=-3\nResourcePriority=8\n"
		"DependModCount=1\nDependModId=BEFORE:Customer[1,2)\n");
	Text("mods/ACustomer/FudimoMod.ini", "DependModCount=2\nDependModId=Provider>=1.1\nDependModId=AFTER:Provider\n");
	Text("mods/Invalid/FudimoPack.ini", "ModId=bad:id\n");
	fs::create_directory("mods/BadFolder/FudimoPack.ini");
	CopyPack(examples / "LawnPatrol", "mods/LawnPatrol");
	CopyPack(examples / "PeaWorkshop", "mods/PeaWorkshop");
	fs::create_directory("mods/ACustomer/data");
	Text("mods/ACustomer/data/Fudimo.ini",
		"[NewBackground.Meadow]\nImage=images\\test.jpg\nTerrain=pvz:BACKGROUND_1_DAY\nMap.Rows=5\n"
		"[NewPlant.Nut]\nBase=pvz:SEED_WALLNUT\nHealth=4321\n"
		"[NewSpecialSeedCard.Seal]\nName=Seal\nImage=icons\\seal.png\nGridItem=PeaWorkshop:Seal\n"
		"[NewSpecialSeedCard.Bad]\nName=No\nCoin=pvz:COIN_SUN\nGridItem=PeaWorkshop:Seal\n"
		"[NewProjectile.Lime]\nImage=images/fruit/lime.png\n"
		"[NewProjectile.Bad]\nImage=../escape.png\n"
		"[Provider:Rewards]\nMode=LawnPatrol:Patrol\n"
		"[Tag.Plant]\ncommon:plants=Provider:First,Customer:Nut,PeaWorkshop:Shell\n");
	{
		ModManager manager;
		gModManager = &manager;
		CHECK(Memory64::Start((here / "out" / "Fudimo_Memory64.exe").c_str()));
		manager.LoadMods();
		char buf[16] = {};
		CHECK(!GetEnvironmentVariableA("FUDIMO_TEST_UNEXPECTED_DLL", buf, sizeof(buf)));
		CHECK(manager.getMods().size() == 4 && manager.Initialized());
		IModInformation* info = manager.getIModInformation();
		CheckTypeQueries(info);
		// Host code is not a registered Mod, even when two DLLs and two data packs are present.
		CHECK(!info->getModId() && !info->getModName() && !info->getModVersion() && !info->getModuleHandle());
		CHECK(!info->getModDescription() && !info->getModAuthor() && !info->getModDllName() && !info->getModDllDirectory());
		CHECK(!info->isModLoaded() && !info->isDataPack());
		CHECK(!info->getModInterface("Stats") && info->getModInterface("Provider:Stats"));
		CHECK(info->getKeyBinding("TestKey") == -1 && info->getKeyBinding("Customer:TestKey") == 66);
		CHECK(info->getType(ModType::Cursor, "Ruler") == -1 && !info->getTagCount(ModType::Cursor, "tools"));
		CHECK(!info->getModEntryCount("Local") && !info->getModEntry("Provider:Entries", "Item"));
		CHECK(info->getModCount() == 4 && info->isDataPack("PeaWorkshop") && info->isDataPack("LawnPatrol"));
		CHECK(info->isModLoaded("Provider>=1.1") && info->isModLoaded("Customer") && !info->isModLoaded("Disabled"));
		auto a = manager.getModInformation("Provider");
		auto b = manager.getModInformation("Customer");
		CHECK(a && b && a->mModuleHandle && b->mModuleHandle && a->mNewPlantCount == 1 && b->mNewPlantCount == 1);
		CHECK(a->mNewPlantStartType < b->mNewPlantStartType);
		CHECK(a->mModIcon == "images\\new.png" && a->mModCover == "@101");
		CHECK(b->mModIcon.empty() && b->mModCover.empty());
	CHECK(a->mDataPriority == -3 && a->mResourcePriority == 8 && a->mDependModIds.size() == 1);
	CHECK(b->mDependModIds.size() == 4 && b->mDependModIds.back() == "AFTER:Provider");
		ModArtwork::Picture icon, picture;
		CHECK(ModArtwork::LoadDefaultIcon(icon) && icon.mWidth == 40 && icon.mHeight == 40);
		CHECK(icon.mPixels.front() == 0 && std::any_of(icon.mPixels.begin(), icon.mPixels.end(), [](auto pixel) { return pixel >> 24; }));
		CHECK(ModArtwork::Load(*a, a->mModCover, 40, 40, picture) && picture.mPixels == icon.mPixels);
		auto pack = manager.getModInformation("LawnPatrol");
		CHECK(pack && pack->mModIcon == "images/lawnpatrol_icon.png" && pack->mModCover == "images/lawnpatrol_cover.png");
		CHECK(ModArtwork::Load(*pack, pack->mModIcon, 40, 40, picture) && picture.mPixels != icon.mPixels);
		CHECK(ModArtwork::Load(*pack, pack->mModCover, 490, 164, picture) && picture.mWidth == 490 && picture.mHeight == 163);
		CHECK(!ModArtwork::Load(*pack, "@101", 40, 40, picture));
		Text("mods/ZProvider/corrupt.png", "\x89PNG\r\n\x1a\ninvalid");
		Text("mods/ZProvider/huge.png", "test");
		fs::resize_file("mods/ZProvider/huge.png", 8 * 1024 * 1024 + 1);
		for (auto bad : { "", "corrupt.png", "huge.png", "missing.png", "../LawnPatrol/images/lawnpatrol_icon.png",
			"@0", "@-1", "@999", "@65536", "@101extra" })
			CHECK(!ModArtwork::Load(*a, bad, 40, 40, picture));
		puts("PASS: optional Mod artwork, manifest override, PNG scaling, resource IDs, alpha and invalid input");
		// Both DLLs receive the same API. Identify each caller even with /O2 and no active ModInit.
		auto api = info->getIMemory64Api();
		CHECK(api && !api->GetMemory64());
		auto firstMemory = (IMemory64*(*)())GetProcAddress(a->mModuleHandle, "ProbeMemory");
		auto secondMemory = (IMemory64*(*)())GetProcAddress(b->mModuleHandle, "ProbeMemory");
		CHECK(firstMemory && secondMemory);
		auto first = firstMemory();
		auto second = secondMemory();
		CHECK(first && second && first != second && first == Memory64::gHost.load()->GetAccess(a));
		CHECK(second == Memory64::gHost.load()->GetAccess(b));
		auto id = first->Allocate(32);
		unsigned value = 42, copy = 0;
		CHECK(id && first->Write(id, 4, &value, sizeof(value)));
		CHECK(!second->GetSize(id) && !second->Release(id) && !second->Read(id, 4, &copy, sizeof(copy)));
		CHECK(firstMemory()->Read(id, 4, &copy, sizeof(copy)) && copy == value && first->Release(id));
		Memory64::Stop();
		CHECK(!firstMemory() && !secondMemory() && !first->Allocate(4));
		puts("PASS: IMemory64Api ownership across two DLLs, unregistered host, isolated IDs and shutdown");
		CHECK(!strcmp(ModResourceFiles::Folder(*b), "ACustomer"));
		CHECK(info->getType(ModType::Plant, "Provider:First") == a->mNewPlantStartType);
		CHECK(info->getType(ModType::Plant, "Customer:Nut") == b->mNewPlantStartType);
		CHECK(b->mNewBackgroundCount == 1 && info->getType(ModType::Background, "Customer:Meadow") == b->mNewBackgroundStartType);
		CHECK(b->mNewSpecialSeedCardCount == 1 && b->mNewProjectileCount == 1);
		CHECK(info->getType(ModType::SpecialSeedCard, "Customer:Seal") == b->mNewSpecialSeedCardStartType);
		CHECK(info->getType(ModType::SpecialSeedCard, "Customer:Bad") < 0 && info->getType(ModType::Projectile, "Customer:Bad") < 0);
		CHECK(info->getNewPlantType("Provider", "First") == a->mNewPlantStartType);
		CHECK(info->getNewSpecialSeedCardType("Customer", "Seal") == b->mNewSpecialSeedCardStartType);
		CHECK(info->getNewBackgroundType("Customer:Meadow") == b->mNewBackgroundStartType);
		CHECK(info->getNewCursorType("Customer", "OldRuler") == b->mNewCursorStartType);
		CHECK(info->getNewCursorType(nullptr, "Ruler") == CURSOR_TYPE_INVALID);
		CHECK(info->getNewCursorType("Provider", nullptr) == CURSOR_TYPE_INVALID);
		auto& catalog = manager.getIModResource()->GetCatalog();
		CHECK(catalog.mSongs.size() == 2 && catalog.mFiles.size() == 2 && catalog.mFoley.size() == 2 && catalog.mSounds.size() == 2);
		auto& sample = catalog.mSounds.front();
		CHECK(info->getNewSoundType("Provider:Sample") == -1);
		sample.mId = 107;
		CHECK(info->getNewSoundType("Provider:Sample") == 107 && info->getNewSoundStartType("Provider") == 107);
		CHECK(!strcmp(info->getTypeName(ModType::Sound, 107), "Provider:Sample"));
		sample.mId = -1;
		CHECK(info->getNewSoundType("Provider:Sample") == -1 && !info->getTypeName(ModType::Sound, 107));
		CHECK(manager.getNewImages().size() == 3);
		for (auto& image : manager.getNewImages())
		{
			CHECK(image.mModId == "Customer" && image.mIsUseFilename && image.mReturnNewImage);
			if (image.mImageIdOrFilename == "icons\\seal.png") *image.mReturnNewImage = (Sexy::Image*)0x1111;
			else if (image.mImageIdOrFilename == "images/fruit/lime.png") *image.mReturnNewImage = (Sexy::Image*)0x2222;
			else CHECK(image.mImageIdOrFilename == "images\\test.jpg");
		}
		int index = b->mNewSpecialSeedCardStartType - SEED_ZOMBIE_IMP - 1 - (int)manager.getINewPlants().size();
		auto card = manager.getNewSpecialSeedCard(index);
		auto projectile = manager.getNewProjectile(b->mNewProjectileStartType - NUM_PROJECTILES);
		CHECK(card && card->GetCardDef().mImage == (Sexy::Image*)0x1111);
		CHECK(projectile && projectile->GetProjectileImage(nullptr, nullptr) == (Sexy::Image*)0x2222);
		CHECK(info->getTagCount(ModType::Plant, "common:plants") == 3);
		CHECK(info->getModEntryCount("Provider:Entries") == 2);
		CHECK(!strcmp(info->getModEntryName("Provider:Entries", 0), "Provider:Item"));
		CHECK(!strcmp(info->getModEntryName("Provider:Entries", 1), "Customer:Item"));
		CHECK(ModResourceManager::GetMiniGames().size() == 2);
		CHECK(!manager.getModInformation("LawnPatrol")->mModuleHandle);
		CHECK(!manager.getModInformation("PeaWorkshop")->mModuleHandle);
		CHECK(fs::exists("mods/ZProvider/FudimoConfig.ini"));
		ModEventManager::AfterDefinitions(info);
		ModEventManager::LoadingCompleted(nullptr);
		ModEventManager::Shutdown(nullptr);
		for (auto mod : { a, b })
		{
			auto ok = (bool(*)())GetProcAddress(mod->mModuleHandle, "ProbeOk");
			CHECK(ok && ok());
		}
		gModManager = nullptr;
		CHECK(FreeLibrary(b->mModuleHandle) && FreeLibrary(a->mModuleHandle));
	}
	Finish(here, root);
	puts("PASS: production loader with SDK DLLs, dependencies, data-only folders, registration, IMC, runtime events and shutdown");
}
