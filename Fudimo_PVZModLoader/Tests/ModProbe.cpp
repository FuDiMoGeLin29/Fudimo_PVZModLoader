// Minimal native Mods for ModLoadingTests. No game address is used.
#include <Windows.h>
#ifdef TEST_BLOCKED
BOOL WINAPI DllMain(HINSTANCE, DWORD reason, LPVOID)
{
	if (reason == DLL_PROCESS_ATTACH) SetEnvironmentVariableA("FUDIMO_TEST_UNEXPECTED_DLL", "loaded");
	return TRUE;
}
#else
#include "ModInterface/ModInterfaceIncludes.h"
#include <cstring>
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
API void DependModIds(const char*** ids, int* count)
{
	static const char* required[] = { "Provider>=1.1", "?LawnPatrol", "?NotInstalled" };
	*ids = provider ? nullptr : required;
	*count = provider ? 0 : 3;
}

static IObjectRegistry* registry;
static bool ok = true;
static int stage = 0;
static int messages = 0;
static int configs = 2;
static bool readData = false;
static int events = 0;

class Item : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual bool IsProvider() { return provider; }
	int value = 5;
};
static Item item;

class First : public INewPlant
{
public:
	const char* GetTypeId() override { return "First"; }
	PlantDefinition GetPlantDef() override { return {}; }
};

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
		auto value = static_cast<Item*>(data);
		ok &= !strcmp(name, "Provider:Hit") && value->IsProvider();
		value->value = value->value * 10 + (provider ? 1 : 2);
		return false;
	}
};

class Events : public IModEvent
{
public:
	void AfterRegistration(IModInformation* info) override
	{
		ok &= ++stage == 1 && provider == readData;
		auto other = static_cast<Item*>(info->getModEntry("Provider:Entries", provider ? "Customer:Item" : "Provider:Item"));
		ok &= other && other->IsProvider() != provider;
		int payload = provider ? 63 : 57;
		ok &= registry->SendModMessage(provider ? "Customer" : "Provider", "Hello", &payload, sizeof(payload));
	}
	void OnMessage(const ModMessage& message) override
	{
		int payload = 0;
		if (message.mData && message.mSize == sizeof(int)) memcpy(&payload, message.mData, sizeof(int));
		ok &= stage == 1 && !strcmp(message.mSender, provider ? "Customer" : "Provider") && !strcmp(message.mKey, "Hello");
		ok &= payload == (provider ? 57 : 63);
		++messages;
	}
	void AfterDefinitions(IModInformation*) override { ok &= ++stage == 2 && messages == 1; }
	void LoadingCompleted(LawnApp*) override
	{
		ok &= ++stage == 3;
		if (provider)
			ok &= registry->PostCustomEvent("Provider:Hit", &item) == ModEventResult::Continue && item.value == 521;
	}
	void Shutdown(LawnApp*) override { ok &= ++stage == 4; }
};

API bool ModInit(IObjectRegistry* r)
{
	registry = r;
	static Events callbacks;
	static Reader reader;
	static Handler handler;
	static First plant;
	ok &= r->GetVTableVersion() >= 8 && r->getIModInformation()->GetVTableVersion() >= 3 &&
		r->getIModInformation()->hasModExtensions();
	if (provider)
	{
		r->RegisterPlant(&plant);
		ok &= r->RegisterDataSection("Rewards", &reader);
		ok &= r->RegisterConfigInt("Count", configs, 1, 4);
	}
	ok &= r->RegisterModEvent(&callbacks);
	ok &= r->RegisterModEntry("Provider:Entries", "Item", &item);
	ok &= r->RegisterCustomEvent("Provider:Hit", &handler, 1, provider ? EventPriority::Normal : EventPriority::High);
	return true;
}
API bool ProbeOk() { return ok && stage == 4 && events == 1 && messages == 1; }
#endif
