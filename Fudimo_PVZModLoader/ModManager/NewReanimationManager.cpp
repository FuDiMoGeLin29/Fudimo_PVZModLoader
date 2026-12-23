#include "NewReanimationManager.h"
#include "ModManager.h"
#include "../PatchFunction.h"
#include "../ModInterface/INewReanimation.h"
#include "../ModInterface/IReanimationEvent.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include <tchar.h>
#include <stdlib.h>

ReanimationParams* gNewLawnReanimationParams = nullptr;

// ---------------------------------------------------------------------------
// Interface version policy
//
// GetVTableVersion() tells the loader against which header revision a mod was
// built. The loader must only call the virtual methods that existed in that
// revision (selective calling) and must accept older revisions; a mod built
// against a *newer* revision than the loader knows cannot be handled and is
// rejected.
//
// All interfaces are at version 1 until the first public release. When a
// release adds virtual methods, bump the affected interface in its header and
// bump the matching constant below at the same time, then guard the new calls
// with "modVersion >= constantOfTheRevisionThatAddedThem".
// ---------------------------------------------------------------------------
constexpr int SUPPORTED_NEW_REANIMATION_VTABLE = 2;
constexpr int SUPPORTED_REANIMATION_EVENT_VTABLE = 1;

static bool IsVTableVersionSupported(int theModVersion, int theLoaderVersion)
{
	// 0 or negative means the mod did not fill the field: treat it as the
	// oldest revision the loader still understands.
	if (theModVersion <= 0)
	{
		return true;
	}
	return theModVersion <= theLoaderVersion;
}

static void RejectOutdatedMod(const char* theInterfaceName, int theLoaderVersion)
{
	char aMessage[512];
	sprintf_s(aMessage, sizeof(aMessage),
		"A mod uses a newer %s interface than this loader supports (loader: v%d).\n"
		"Please update Fudimo_PVZModLoader, or rebuild that mod against the loader's headers.",
		theInterfaceName, theLoaderVersion);
	MessageBoxA(nullptr, aMessage, "Fudimo PVZ Mod Loader", MB_ICONERROR | MB_OK);
	exit(1);
}

static void ValidateReanimationInterfaces()
{
	auto& aINewReanimations = gModManager->getINewReanimations();
	auto& aIReanimationEvents = gModManager->getIReanimationEvents();
	for (size_t i = 0; i < aINewReanimations.size(); i++)
	{
		if (aINewReanimations[i] == nullptr)
		{
			continue;
		}
		if (!IsVTableVersionSupported(aINewReanimations[i]->GetVTableVersion(), SUPPORTED_NEW_REANIMATION_VTABLE))
		{
			RejectOutdatedMod("INewReanimation", SUPPORTED_NEW_REANIMATION_VTABLE);
		}
	}
	for (size_t i = 0; i < aIReanimationEvents.size(); i++)
	{
		if (aIReanimationEvents[i] == nullptr)
		{
			continue;
		}
		if (!IsVTableVersionSupported(aIReanimationEvents[i]->GetVTableVersion(), SUPPORTED_REANIMATION_EVENT_VTABLE))
		{
			RejectOutdatedMod("IReanimationEvent", SUPPORTED_REANIMATION_EVENT_VTABLE);
		}
	}
}

void NewReanimationManager::InitNewReanimation()
{
	ValidateReanimationInterfaces();

	auto aINewReanimations = gModManager->getINewReanimations();
	gNewLawnReanimationParams = new ReanimationParams[NUM_REANIMS + aINewReanimations.size()];
	memcpy(gNewLawnReanimationParams, gLawnReanimationArray, NUM_REANIMS * sizeof(ReanimationParams));
	WriteMemoryType(0x0047377E, (int)(NUM_REANIMS + aINewReanimations.size()));
	WriteMemoryType(0x4737A5, (uintptr_t)gNewLawnReanimationParams);
	WriteMemoryType(0x004737F5, (uintptr_t)&gNewLawnReanimationParams[0].mReanimFileName);
	WriteMemoryType(0x004814F3, (int)(NUM_REANIMS + aINewReanimations.size() - 1));
	WriteMemoryType(0x0048153C, (int)(NUM_REANIMS + aINewReanimations.size()));
	for (size_t i = 0; i < aINewReanimations.size(); i++)
	{
		gNewLawnReanimationParams[i + NUM_REANIMS] = aINewReanimations[i]->GetReanimationParams();
		gNewLawnReanimationParams[i + NUM_REANIMS].mReanimationType = (ReanimationType)(NUM_REANIMS + i);
	}
}
