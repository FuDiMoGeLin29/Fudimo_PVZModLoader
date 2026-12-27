// Verify both SDK overloads for every kind and every registration spelling.
static void TestTypeQueries()
{
	ModManager manager;
	gModManager = &manager;
	manager.getMods().resize(2);
	auto& self = manager.getMods().front();
	auto& other = manager.getMods().back();
	self.mModId = "ExampleMod";
	other.mModId = "ExampleMod2";
	FudimoIModInformation api;
	IModInformation& info = api;
	CHECK(info.GetVTableVersion() >= 4);
	NamedType<INewPlant> pea("First"), copy("First");
	manager.getINewPlants() = { &pea };
	self.mNewPlantStartType = SEED_ZOMBIE_IMP + 1;
	ModTypeManager::BeginRegistration();
	testRegistering = true;
	CHECK(info.getNewPlantType("pvz:SEED_PEASHOOTER") == SEED_PEASHOOTER);
	CHECK(info.getNewCursorType("pvz", "CURSOR_TYPE_NORMAL") == CURSOR_TYPE_NORMAL);
	CHECK(info.getNewMusicType("pvz:MUSIC_TUNE_DAY_GRASSWALK") == MUSIC_TUNE_DAY_GRASSWALK);
	CHECK(info.getNewFoleyType("pvz", "FOLEY_SUN") == FOLEY_SUN);
	CHECK(info.getNewMusicType("pvz:MUSIC_TUNE_NONE") == -1);
	CHECK(info.getNewFoleyType("pvz:NUM_FOLEY") == -1);
	auto nativeMusic = info.getTypeName(ModType::Music, MUSIC_TUNE_DAY_GRASSWALK);
	CHECK(nativeMusic && !strcmp(nativeMusic, "pvz:MUSIC_TUNE_DAY_GRASSWALK"));
	CHECK(info.getNewPlantType("First") == SEED_ZOMBIE_IMP + 1);
	manager.getINewPlants().push_back(&copy);
	CHECK(info.getNewPlantType("First") == -1);
	manager.getINewPlants().clear();
	CHECK(info.getNewSpecialSeedCardType("First") == -1 && info.getNewSpecialSeedCardStartType() == -1);
	TestCursor tool;
	self.mNewCursorStartType = NUM_CURSOR_TYPES;
	other.mNewCursorStartType = NUM_CURSOR_TYPES + 1;
	CHECK(NewCursorManager::Register(&tool, &self) == NUM_CURSOR_TYPES);
	CHECK(NewCursorManager::Register(&tool, &other) == NUM_CURSOR_TYPES + 1);
	CHECK(info.getNewCursorType("ruler") == NUM_CURSOR_TYPES);
	CHECK(info.getNewCursorType("ExampleMod2", "ruler") == NUM_CURSOR_TYPES + 1);
	CHECK(info.getNewCursorStartType() == NUM_CURSOR_TYPES);
	CHECK(info.getNewCursorStartType("ExampleMod2") == NUM_CURSOR_TYPES + 1);

	auto id = [](ModType kind) { return 18000 + (int)kind * 10; };
	for (int i = 0; i < (int)ModType::Count; ++i)
	{
		auto k = (ModType)i;
		if (k == ModType::Cursor || k == ModType::Sound) continue;
		ModTypeManager::gRegisteredTypes[{ k, "ExampleMod:item" }] = id(k) + 1;
		ModTypeManager::gRegisteredTypes[{ k, "ExampleMod:zzz" }] = id(k);
		ModTypeManager::gRegisteredTypes[{ k, "ExampleMod2:item" }] = id(k) + 3;
	}
	CHECK(info.getNewTrailType("item") == id(ModType::Trail) + 1);
	CHECK(info.getNewTrailStartType() == id(ModType::Trail));
	CHECK(info.getNewTrailType("ExampleMod2", "item") == id(ModType::Trail) + 3);
	int sample = -1, sample2 = id(ModType::Sound) + 3, first = id(ModType::Sound);
	ModTypeManager::AddSound("ExampleMod:item", &sample);
	ModTypeManager::AddSound("ExampleMod2:item", &sample2);
	CHECK(info.getNewSoundType("item") == -1 && info.getNewSoundStartType() == -1);
	sample = first + 1;
	ModTypeManager::AddSound("ExampleMod:other", &first);
	CHECK(ModTypeManager::AudioName(ModType::Music, &self, "item").empty());
	CHECK(ModTypeManager::AudioName(ModType::Music, &self, nullptr) == "ExampleMod:@0");
	CHECK(ModTypeManager::AudioName(ModType::Foley, &self, "invalid:key").empty());
	CHECK(ModTypeManager::AudioName(ModType::Sound, &self, "other").empty());

#define FUDIMO_EXISTING_START(Name, Kind) \
	self.mNew##Name##StartType = id(ModType::Kind); \
	other.mNew##Name##StartType = id(ModType::Kind) + 3;
#define FUDIMO_CURSOR_QUERY(Name, Kind)
#define FUDIMO_TYPE_QUERY(Name, Kind)
#include "ModInterface/Internal/ModTypeQueries.inl"
#undef FUDIMO_TYPE_QUERY
#undef FUDIMO_CURSOR_QUERY
#undef FUDIMO_EXISTING_START
	self.mNewSpecialSeedCardStartType = id(ModType::SpecialSeedCard);
	other.mNewSpecialSeedCardStartType = id(ModType::SpecialSeedCard) + 3;
	testRegistering = false;
	ModTypeManager::FinishRegistration();
	CHECK(info.getTypeName(ModType::Music, MUSIC_TUNE_DAY_GRASSWALK) == nativeMusic);
	for (int i = 1; i < NUM_MUSIC_TUNES; ++i)
		CHECK(info.getNewMusicType(info.getTypeName(ModType::Music, i)) == i);
	for (int i = 0; i < NUM_FOLEY; ++i)
		CHECK(info.getNewFoleyType(info.getTypeName(ModType::Foley, i)) == i);
	int checked = 0;
#define FUDIMO_CURSOR_QUERY(Name, Kind) \
	CHECK(info.getNewCursorType("ruler") == NUM_CURSOR_TYPES); \
	CHECK(info.getNewCursorType("ExampleMod2", "ruler") == NUM_CURSOR_TYPES + 1); ++checked;
#define FUDIMO_TYPE_QUERY(Name, Kind) \
	CHECK(info.getNew##Name##Type("item") == id(ModType::Kind) + 1); \
	CHECK(info.getNew##Name##Type("ExampleMod2", "item") == id(ModType::Kind) + 3); \
	CHECK(info.getNew##Name##StartType() == id(ModType::Kind)); \
	CHECK(info.getNew##Name##StartType("ExampleMod2") == id(ModType::Kind) + 3); \
	CHECK(info.getNew##Name##Type("ExampleMod2:item") == id(ModType::Kind) + 3); \
	CHECK(info.getNew##Name##Type("unknown") == -1); ++checked;
#define FUDIMO_EXISTING_START FUDIMO_TYPE_QUERY
#define FUDIMO_TYPE_ALIASES
#include "ModInterface/Internal/ModTypeQueries.inl"
#undef FUDIMO_TYPE_ALIASES
#undef FUDIMO_TYPE_QUERY
#undef FUDIMO_CURSOR_QUERY
#undef FUDIMO_EXISTING_START
	CHECK(checked == (int)ModType::Count + 5);
	CHECK(info.getNewPlantType("pvz:SEED_PEASHOOTER") == SEED_PEASHOOTER);
	CHECK(info.getNewPlantType("pvz", "SEED_PEASHOOTER") == SEED_PEASHOOTER);
	CHECK(info.getNewCursorType("pvz", "CURSOR_TYPE_NORMAL") == CURSOR_TYPE_NORMAL);
	CHECK(info.getNewPlantType("pvz", "pvz:SEED_PEASHOOTER") == -1);
	CHECK(info.getNewCursorType("pvz", "unknown") == CURSOR_TYPE_INVALID);
	CHECK(info.getNewPlantType(nullptr) == -1 && info.getNewPlantType("", "item") == -1);
	CHECK(info.getNewType(ModType::Count, "item") == -1 && info.getNewStartType((ModType)-1) == -1);
	sample = -1;
	CHECK(info.getNewSoundType("item") == -1 && info.getTypeName(ModType::Sound, first + 1) == nullptr);
	ModTypeManager::gRegisteredTypes.clear();
	ModTypeManager::gSoundIds.clear();
	NewCursorManager::gCursors.clear();
	ModTypeManager::Init();
	gModManager = nullptr;
	printf("PASS: %d type tables, 5 alternate names, current/other Mod and pending IDs\n", (int)ModType::Count);
}
