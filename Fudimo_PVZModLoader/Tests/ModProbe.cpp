// Minimal native Mods for ModLoadingTests. No game address is used.
#include <Windows.h>
#include "ModInterface/Internal/ExtraClassTargets.inl"
#ifdef TEST_BLOCKED
BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID)
{
	if (reason == DLL_PROCESS_ATTACH) SetEnvironmentVariableA("FUDIMO_TEST_UNEXPECTED_DLL", "loaded");
	return TRUE;
}
#else
#include "ModInterface/ModInterfaceIncludes.h"
#include "PVZ/Lawn/Music.h"
#include <cstring>
#include <cstdio>
#define API extern "C" __declspec(dllexport)
#ifdef TEST_PROVIDER
constexpr bool provider = true;
#else
constexpr bool provider = false;
#endif

API const char* ModId() { return provider ? "Provider" : "Customer"; }
API const char* ModName() { return ModId(); }
API const char* ModAuthor() { return "Tests"; }
API const char* ModDescription() { return ""; }
API const char* ModVersion() { return "1.1.2"; }
#ifdef TEST_PROVIDER
API const char* ModIcon() { return "icon-from-dll.png"; }
API const char* ModCover() { return "@101"; }
#endif
API void DependModIds(const char*** ids, int* count)
{
	static const char* required[] = { "Provider>=1.1", "?LawnPatrol", "?NotInstalled" };
	*ids = provider ? nullptr : required;
	*count = provider ? 0 : 3;
}

static IObjectRegistry* registry;
static IMemory64Api* memoryApi;
static IMemory64* memory;

API IMemory64* ProbeMemory() { return memoryApi ? memoryApi->GetMemory64() : nullptr; }
static bool ok = true;
#define PROBE(expr) do { if (!(expr)) { ok = false; std::fprintf(stderr, "FAIL %s:%d %s\n", ModId(), __LINE__, #expr); } } while (0)
// Both DLLs share the interface object. The loader can call this with no active callback owner.
static void CheckCaller(IModInformation* info)
{
	const auto id = info->getModId();
	PROBE(id && !strcmp(id, ModId()));
	PROBE(info->getModName() == info->getModName(ModId()));
	PROBE(info->getModDescription() == info->getModDescription(ModId()));
	PROBE(info->getModAuthor() == info->getModAuthor(ModId()));
	PROBE(info->getModVersion() == info->getModVersion(ModId()));
	PROBE(info->getModDllName() == info->getModDllName(ModId()));
	PROBE(info->getModDllDirectory() == info->getModDllDirectory(ModId()));
	PROBE(info->getModuleHandle() && info->getModuleHandle() == info->getModuleHandle(ModId()));
	PROBE(info->getModuleHandle() != info->getModuleHandle(provider ? "Customer" : "Provider"));
	PROBE(info->isModLoaded() && !info->isDataPack() && info->isDataPack("PeaWorkshop"));
	PROBE(!info->getModName(nullptr) && !info->getModId(-1) && !info->isDataPack(nullptr));
	PROBE(!info->getModuleHandle("Unknown") && !info->getModVersion("Unknown"));
}

static int stage = 0;
static int messages = 0;
static int selfMessages = 0;
static int configs = 2;
static bool readData = false;
static int events = 0;

class Item : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual bool IsProvider() { return provider; }
	// Customer calls the Provider DLL during Customer::ModInit. Its local names still belong to Provider.
	virtual bool CheckLocalStats(IModInformation* info)
	{
		return memory && memoryApi == info->getIMemory64Api() && ProbeMemory() == memory &&
			info->getModInterface("Stats") == this &&
			info->getNewCursorType("Ruler") == info->getNewCursorType(ModId(), "Ruler");
	}
	int value = 5;
};
static Item item;

static ModRegistry<Item> typed{ "Customer:Typed", "Tests:IItem" };
static ModTypeReference late;
static ModEventToken token;
static int typedCalls;

class Deferred : public IDeferredRegistration
{
public:
	bool RegisterObjects(IObjectRegistry* r) override
	{
		// Provider runs before Customer declares the registry and its data pack creates Nut.
		PROBE(!r->getIModInformation()->IsRegistryFrozen() && !late.IsAvailable());
		return r->RegisterRegistryEntry(typed, "Deferred", &item);
	}
};

class Listener : public IModEventListener
{
public:
	ModEventDecision OnEvent(const ModEventContext& e) override
	{
		auto info = registry->getIModInformation();
		PROBE(info->getCurrentEvent() == &e && !strcmp(info->getModId(), ModId()));
		PROBE(e.mName && !strcmp(e.mName, "Provider:New") && e.mKind == ModEventKind::Custom);
		PROBE(e.mData && static_cast<Item*>(e.mData)->IsProvider());
		PROBE(e.IsCancelled() == !provider);
		++typedCalls;
		return provider ? ModEventDecision::Deny : ModEventDecision::Allow;
	}
};


class Capability : public ICapabilityProvider
{
public:
	ModInterface* GetCapability(void* object) override { return &item; }
};

class Binding : public IKeyBinding
{
public:
	bool KeyDown(Board*, int) override { return false; }
};

class First : public INewPlant
{
public:
	const char* GetTypeId() override { return "First"; }
	PlantDefinition GetPlantDef() override { return {}; }
};

class Ruler : public INewCursor
{
public:
	const char* GetTypeId() override { return "Ruler"; }
	void Draw(const CursorContext&, Sexy::Graphics*) override {}
};

template<class T>
class ProbeSave : public IObjectSave<T>
{
public:
	void SavingData(uint8_t*& data, int& size, T*, IExtraClass*) override { data = nullptr; size = 0; }
	void SavingDataFree(uint8_t*) override {}
	void ReadingData(uint8_t*, int, T*, IExtraClass*) override {}
};

// Exercise the public SDK wrappers against the loader's real registry and layout.
static void RegisterStates(IObjectRegistry* r)
{
	auto extra = r->getIModInformation()->getIExtraClass();
	PROBE(r->RegisterBoardExtraClass(4) && extra->getModBoardExtraClassSize() == 4);
	PROBE(r->RegisterPlayerExtraClass(4) && extra->getModPlayerExtraClassSize() == 4);
#define FUDIMO_INSTANCE_STATE(Name, T, Scope) do { \
	static ProbeSave<T> save; \
	auto before = extra->getMod##Name##ExtraClassSize(); \
	PROBE(r->Register##Name##ExtraClass(1)); \
	PROBE(extra->getMod##Name##ExtraClassSize() == before + 1); \
	PROBE(r->Register##Name##Save(&save, 1, #Name)); \
} while (0);
#define FUDIMO_TYPE_STATE(Name, Scope) FUDIMO_INSTANCE_STATE(Name, ModTypeState, Scope)
#define FUDIMO_NAMED_STATE(Name) do { \
	static ProbeSave<ModTypeState> save; \
	PROBE(r->Register##Name##ExtraClass("SDK", 4)); \
	PROBE(extra->getMod##Name##ExtraClassSize("SDK") == 4); \
	PROBE(extra->getMod##Name##ExtraClassSize("SDK", ExtraClassScope::Player) == 4); \
	PROBE(!extra->getMod##Name##ExtraClassSize("SDK", ExtraClassScope::Board)); \
	PROBE(r->Register##Name##Save("SDK", &save, 1, #Name)); \
} while (0);
	FUDIMO_INSTANCE_STATE(GridSquare, ModGridSquareState, Board)
	FUDIMO_INSTANCE_STATE(PlantRow, ModPlantRowState, Board)
	FUDIMO_FOR_EACH_INSTANCE_STATE(FUDIMO_INSTANCE_STATE)
	FUDIMO_FOR_EACH_TYPE_STATE(FUDIMO_TYPE_STATE)
	FUDIMO_FOR_EACH_NAMED_STATE(FUDIMO_NAMED_STATE)
#undef FUDIMO_NAMED_STATE
#undef FUDIMO_TYPE_STATE
#undef FUDIMO_INSTANCE_STATE
	PROBE(extra->getModGameModeExtraClassSize() == 1 && extra->getModParticleEmitterExtraClassSize() == 1);
	PROBE(extra->getModGardenExtraClassSize() == 1 && extra->getModAwardExtraClassSize() == 1);
	static ProbeSave<ModTypeState> generic;
	for (int i = 0; i < (int)ModType::Count; ++i)
	{
		auto kind = (ModType)i;
		PROBE(r->RegisterTypeExtraClass(kind, 3, ExtraClassScope::Player));
		PROBE(r->RegisterTypeSave(kind, &generic, 1, "Generic", ExtraClassScope::Player));
		auto size = extra->getModTypeExtraClassSize(kind, ExtraClassScope::Player);
		PROBE(size >= 3 && size == extra->getModTypeExtraClassSize(kind, ModId(), ExtraClassScope::Player));
	}
}

static int cursor = -1, tune = -1, sound = -1, foley = -1;

static void CheckShortNames(IModInformation* info)
{
	const char* other = provider ? "Customer:Stats" : "Provider:Stats";
	PROBE(info->getModInterface("Stats") == &item && !info->getModInterface("Stats", 2));
	PROBE(info->getModInterface(other) && info->getModInterface(other) != &item);
	PROBE(!info->getModInterface("missing:Stats") && !info->getModInterface(nullptr));
	PROBE(info->getCapability(CapabilityTarget::Board, &item, "Stats") == &item);
	PROBE(info->getCapability(CapabilityTarget::Board, &item, other) == info->getModInterface(other));
	PROBE(info->getKeyBinding("TestKey") == (provider ? 65 : 66));
	PROBE(info->getKeyBinding("Provider:TestKey") == 65);
	PROBE(info->getType(ModType::Cursor, "Ruler") == cursor && info->getType(ModType::Cursor, "OldRuler") == cursor);
	PROBE(info->getType(ModType::Plant, provider ? "Nut" : "First") == -1);
	PROBE(info->getType(ModType::Plant, "pvz:SEED_PEASHOOTER") == SEED_PEASHOOTER);
	PROBE(info->getTagCount(ModType::Cursor, "tools") == 1 && info->getTagType(ModType::Cursor, "tools", 0) == cursor);
	PROBE(info->isInTag(ModType::Cursor, "mine", cursor));
	PROBE(info->isInTag(ModType::Cursor, "shared:all", cursor) && info->getTagCount(ModType::Cursor, "shared:all") == 2);
	PROBE(info->getModEntryCount("Entries") == (provider ? 2 : 0));
	PROBE(info->getModEntry("Provider:Entries", "Item") == &item);
	PROBE(info->getModEntry("Local", "Item") == &item && !info->getModEntry("Local", "Item", 2));
	auto name = info->getModEntryName("Local", 0);
	PROBE(name && !strcmp(name, provider ? "Provider:Item" : "Customer:Item"));
}

class Reader : public IModDataReader
{
public:
	bool ReadData(const ModDataSection& data) override
	{
		readData = provider && !strcmp(data.mModId, "Customer") && data.mCount == 1 &&
			!strcmp(data.mValues[0].mKey, "Mode") &&
			registry->getIModInformation()->getType(ModType::GameMode, data.mValues[0].mValue) >= NUM_GAME_MODES;
		return readData;
	}
};

class Handler : public ICustomEvent
{
public:
	bool OnEvent(const char* name, ModInterface* data) override
	{
		++events;
		CheckShortNames(registry->getIModInformation());
		auto value = static_cast<Item*>(data);
		PROBE(!strcmp(name, "Provider:Hit") && value->IsProvider());
		value->value = value->value * 10 + (provider ? 1 : 2);
		return false;
	}
};

class Events : public IModEvent
{
public:
	void AfterRegistration(IModInformation* info) override
	{
		PROBE(++stage == 1 && provider == readData);
		PROBE(info->IsRegistryFrozen() && late.IsAvailable() && late.Get() == info->getNewPlantType("Customer:Nut"));
		auto entry = info->getRegistryEntry(typed, provider ? "Customer:Deferred" : "Provider:Deferred");
		PROBE(entry && entry->IsProvider() != provider);
		PROBE(!registry->RegisterRegistryEntry(typed, "Late", &item));
		CheckCaller(info);
		CheckShortNames(info);
		// Calls originate in two separately compiled Mod DLLs with identical local IDs.
		PROBE(info->getNewPlantType(provider ? "First" : "Nut") == info->getNewPlantStartType());
		PROBE(info->getNewPlantType("Provider:First") == info->getNewPlantStartType("Provider"));
		PROBE(info->getNewPlantType("Customer", "Nut") == info->getNewPlantStartType("Customer"));
		PROBE(info->getNewPlantType(provider ? "Nut" : "First") == -1);
		PROBE(info->getNewSpecialSeedCardType("Customer:Seal") == info->getNewSpecialSeedCardStartType("Customer"));
		PROBE(info->getNewBackgroundType("Customer", "Meadow") == info->getNewBackgroundStartType("Customer"));
		PROBE(info->getNewCursorStartType() == cursor && info->getNewCursorType("Ruler") == cursor);
		PROBE(info->getNewCursorType("OldRuler") == cursor && info->getNewCursorType(ModId(), "OldRuler") == cursor);
		PROBE(info->getNewCursorType("Provider:Ruler") != info->getNewCursorType("Customer:Ruler"));
		PROBE(info->getNewMusicStartType() == tune && info->getNewMusicType("Song") == tune);
		PROBE(info->getNewFoleyStartType() == foley && info->getNewFoleyType("Click") == foley);
		PROBE(info->getNewSoundType("Sample") == -1 && info->getNewSoundStartType() == -1);
		auto extra = info->getIExtraClass();
		PROBE(extra->GetVTableVersion() >= 2 && extra->getModTrailExtraClassSize() == (provider ? 5 : 9));
		PROBE(extra->getModTrailExtraClassSize("Provider") == 5 && extra->getModTrailExtraClassSize("Customer") == 9);
		PROBE(extra->getModBackgroundExtraClassSize() == 13 && extra->getModImageExtraClassSize("Small") == 16);
		PROBE(extra->getModTrailExtraClassSize("Unknown") == 0);
		auto other = static_cast<Item*>(info->getModEntry("Provider:Entries", provider ? "Customer:Item" : "Provider:Item"));
		PROBE(other && other->IsProvider() != provider);
		int payload = provider ? 63 : 57;
		PROBE(registry->SendModMessage(provider ? "Customer" : "Provider", "Hello", &payload, sizeof(payload)));
		PROBE(registry->SendModMessage("Self", &payload, sizeof(payload)));
		PROBE(!registry->SendModMessage("Unknown", "Self", &payload, sizeof(payload)));
		PROBE(!registry->SendModMessage(nullptr, "Self", &payload, sizeof(payload)));
		PROBE(!registry->SendModMessage("Self", nullptr, 1));
	}
	void OnMessage(const ModMessage& message) override
	{
		int payload = 0;
		if (message.mData && message.mSize == sizeof(int)) memcpy(&payload, message.mData, sizeof(int));
		if (!strcmp(message.mKey, "Self"))
		{
			PROBE(stage == 1 && !strcmp(message.mSender, ModId()));
			PROBE(payload == (provider ? 63 : 57));
			PROBE(!registry->SendModMessage("TooLate", nullptr, 0));
			++selfMessages;
			return;
		}
		PROBE(stage == 1 && !strcmp(message.mSender, provider ? "Customer" : "Provider") && !strcmp(message.mKey, "Hello"));
		PROBE(payload == (provider ? 57 : 63));
		++messages;
	}
	void AfterDefinitions(IModInformation*) override { PROBE(++stage == 2 && messages == 1 && selfMessages == 2); }
	void LoadingCompleted(LawnApp*) override
	{
		PROBE(++stage == 3);
		if (provider)
		{
			PROBE(registry->PostCustomEvent("Hit", &item) == ModEventResult::Continue && item.value == 521);
			ModEventDecision decision{};
			PROBE(registry->PostCustomEventEx("New", &item, decision) == ModEventResult::Continue);
			PROBE(decision == ModEventDecision::Allow && !registry->getIModInformation()->getCurrentEvent());
		}
		ModEventStatistics stats;
		PROBE(registry->getIModInformation()->getEventStatistics(token, stats, true) && stats.mCalls == 1);
		PROBE(stats.mCancelled == (provider ? 1u : 0u));
		PROBE(registry->UnsubscribeEvent(token) && !registry->UnsubscribeEvent(token));
	}
	void Shutdown(LawnApp*) override { PROBE(++stage == 4); }
};

API bool ModInit(IObjectRegistry* r)
{
	registry = r;
	static Events callbacks;
	static Reader reader;
	static Handler handler;
	static First plant;
	static Deferred objects;
	static Listener listener;
	if (!provider) PROBE(r->RegisterModRegistry(typed));
	ModRegistry<Item> invalid{ "Invalid", nullptr };
	PROBE(!r->RegisterRegistryEntry(invalid, "NoContract", &item));
	invalid = { "Customer:Typed", "Tests:IItem", 0 };
	PROBE(!r->RegisterRegistryEntry(invalid, "NoVersion", &item));
	PROBE(r->BindType(ModType::Plant, "Customer:Nut", late));
	PROBE(r->RegisterDeferred(&objects));
	ModEventSubscription settings;
	settings.mName = provider ? "New" : "Provider:New";
	settings.mReceiveCancelled = !provider;
	settings.mPriority = provider ? EventPriority::High : EventPriority::Normal;
	settings.mProfile = true;
	token = r->SubscribeEvent(settings, &listener);
	PROBE(token != 0);
	auto info = r->getIModInformation();
	memoryApi = info->getIMemory64Api();
	memory = ProbeMemory();
	PROBE(memoryApi && memoryApi->GetVTableVersion() == 1 && memory);
	CheckCaller(info);
	int payload = provider ? 63 : 57;
	PROBE(r->SendModMessage("Self", &payload, sizeof(payload)));
	PROBE(r->GetVTableVersion() >= 11 && info->GetVTableVersion() >= 8 &&
		info->hasModExtensions() && info->hasStateExtensions());
	PROBE(info->getNewPlantType("pvz:SEED_PEASHOOTER") == SEED_PEASHOOTER);
	PROBE(info->getNewCursorType("pvz", "CURSOR_TYPE_NORMAL") == CURSOR_TYPE_NORMAL);
	PROBE(info->getNewMusicType("pvz:MUSIC_TUNE_DAY_GRASSWALK") == MUSIC_TUNE_DAY_GRASSWALK);
	PROBE(info->getNewFoleyType("pvz", "FOLEY_SUN") == FOLEY_SUN);
	static Ruler ruler;
	static ProbeSave<Trail> trailSave;
	static ProbeSave<ModTypeState> typeSave;
	// Preserve the additive registration semantics of ExtraClassManager.
	PROBE(r->RegisterTrailExtraClass(provider ? 3 : 7) && r->RegisterTrailExtraClass(1));
	PROBE(!r->RegisterTrailExtraClass(0) && !r->RegisterTrailExtraClass(SIZE_MAX));
	PROBE(r->RegisterTrailSave(&trailSave, 1, "TrailState"));
	// Both overloads must dispatch across the DLL boundary without allocating a type on failure.
	PROBE(r->RegisterNewBackground(nullptr) == -1);
	PROBE(r->RegisterNewBackground(nullptr, -220) == -1);
	PROBE(r->RegisterBackgroundExtraClass(12) && r->RegisterTypeSave(ModType::Background, &typeSave));
	PROBE(r->RegisterImageExtraClass("Small", 16));
	RegisterStates(r);
	cursor = r->RegisterNewCursor(&ruler);
	PROBE(cursor >= NUM_CURSOR_TYPES && cursor == info->getNewCursorStartType() &&
		info->getNewCursorType("Ruler") == cursor);
	PROBE(r->RegisterTypeAlias(ModType::Cursor, "OldRuler", "Ruler"));
	tune = r->RegisterNewMusic("song.ogg", true, 0, "Song");
	PROBE(tune >= NUM_MUSIC_TUNES && info->getNewMusicType("Song") == tune);
	PROBE(r->RegisterNewMusic("two.ogg", true, 0, "Song") == MUSIC_TUNE_NONE);
	PROBE(r->RegisterNewSound("sample.wav", sound, "Sample") && sound == -1);
	FoleyParams params = {};
	params.mSfxID[0] = &sound;
	foley = r->RegisterNewFoley(params, "Click");
	PROBE(foley >= NUM_FOLEY && info->getNewFoleyType("Click") == foley);
	PROBE(info->getNewSpecialSeedCardStartType() == -1);
	if (provider)
	{
		r->RegisterNewPlant(&plant);
		PROBE(info->getNewPlantType("First") == info->getNewPlantStartType());
		PROBE(r->RegisterDataSection("Rewards", &reader));
		PROBE(r->RegisterConfigInt("Count", configs, 1, 4));
	}
	PROBE(r->RegisterModEvent(&callbacks));
	static Capability capability;
	static Binding binding;
	PROBE(r->RegisterModInterface("Stats", &item));
	if (!provider)
	{
		auto other = static_cast<Item*>(info->getModInterface("Provider:Stats"));
		PROBE(other && other->IsProvider() && other->CheckLocalStats(info));
		PROBE(item.CheckLocalStats(info));
	}
	PROBE(r->RegisterCapability(CapabilityTarget::Board, "Stats", &capability));
	PROBE(r->RegisterKeyBinding("TestKey", provider ? 65 : 66, &binding));
	PROBE(r->RegisterTag(ModType::Cursor, "mine", "Ruler"));
	PROBE(r->RegisterTag(ModType::Cursor, "tools", "#mine"));
	PROBE(r->RegisterTag(ModType::Cursor, "tools", "?#missing"));
	PROBE(r->RegisterTag(ModType::Cursor, "tools", "?missing"));
	PROBE(r->RegisterTag(ModType::Cursor, "shared:all", "?#tools"));
	PROBE(!r->RegisterTag(ModType::Cursor, "tools", "##mine"));
	PROBE(!r->RegisterTag(ModType::Cursor, "tools", "?#"));
	PROBE(!r->RegisterTag(ModType::Cursor, "tools", "bad:colon:here"));
	PROBE(!r->RegisterTag(ModType::Cursor, "", "Ruler"));
	PROBE(r->RegisterModEntry(provider ? "Entries" : "Provider:Entries", "Item", &item));
	PROBE(r->RegisterModEntry("Local", "Item", &item));
	PROBE(r->RegisterCustomEvent(provider ? "Hit" : "Provider:Hit", &handler, 1, provider ? EventPriority::Normal : EventPriority::High));
	return true;
}
API bool ProbeOk()
{
	CheckCaller(registry->getIModInformation());
	CheckShortNames(registry->getIModInformation());
	return ok && stage == 4 && typedCalls == 1 && events == 1 && messages == 1 && selfMessages == 2;
}
#endif
