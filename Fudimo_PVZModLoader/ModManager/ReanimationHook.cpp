#include "ReanimationHook.h"
#include "../HookAsm/HookAsm.h"
#include "../PVZ/PVZ.h"
#include "ModManager.h"
#include "../ModInterface/INewReanimation.h"
#include "FudimoIExtraClass.h"
#include "../ModInterface/IReanimationEvent.h"
#include "../ModInterface/IReanimationSave.h"
#include "ExtraClassSyncFuncs.h"
#include "ModInformation.h"

void ReanimationHook::InitHooks()
{
	auto ReanimationInitialize = [](Register& reg) {
		Reanimation* aReanim = (Reanimation*)reg.ebp;
		auto& aINewReanims = gModManager->getINewReanimations();
		auto& aIReanimEvents = gModManager->getIReanimationEvents();
		if (aReanim->mReanimationType >= NUM_REANIMS)
		{
			aINewReanims[aReanim->mReanimationType - NUM_REANIMS]->Initialize(aReanim, gModManager->getIExtraClass());
		}
		for (size_t i = 0; i < aIReanimEvents.size(); i++)
		{
			if (aIReanimEvents[i]->getReanimationType() == (int)aReanim->mReanimationType)
			{
				aIReanimEvents[i]->Initialize(aReanim, gModManager->getIExtraClass());
			}
		}
		};
	HookBegin((LPVOID)0x00471BA0, ReanimationInitialize);
	HookBegin((LPVOID)0x00471BAE, ReanimationInitialize);
	HookBegin((LPVOID)0x471BC0, [](Register& reg) {
		Reanimation* aReanim = (Reanimation*)reg.ecx;
		auto& aINewReanims = gModManager->getINewReanimations();
		auto& aIReanimEvents = gModManager->getIReanimationEvents();
		if (aReanim->mReanimationType >= NUM_REANIMS)
		{
			aINewReanims[aReanim->mReanimationType - NUM_REANIMS]->Update(aReanim, gModManager->getIExtraClass());
		}
		for (size_t i = 0; i < aIReanimEvents.size(); i++)
		{
			if (aIReanimEvents[i]->getReanimationType() == (int)aReanim->mReanimationType)
			{
				aIReanimEvents[i]->Update(aReanim, gModManager->getIExtraClass());
			}
		}
		});
	HookBegin((LPVOID)0x00481ABA, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		SaveGameContext* aSaveGame = (SaveGameContext*)reg.ebx;
		DataArray<Reanimation>* theReanimations = &aBoard->mApp->mEffectSystem->mReanimationHolder->mReanimations;
		SyncNewObjectStartType<Reanimation>(aSaveGame, aBoard->mApp,
			[](ModInformation& theMod) {
				return theMod.mNewReanimationStartType;
			},
			[&](Reanimation*& theReanimation) {
				return aBoard->IterateReanimations(theReanimation);
			},
			[](Reanimation* theReanimation) {
				return theReanimation->mReanimationType;
			},
			NUM_REANIMS,
			[](Reanimation* theReanimation) {
				theReanimation->ReanimationDie();
			},
			[](Reanimation* theReanimation, int theType) {
				theReanimation->mReanimationType = (ReanimationType)theType;
			});
		SyncObjectExtraClassData<Reanimation>(aSaveGame, theReanimations,
			[](const char* theModId) {
				return gModManager->getIExtraClass()->getModReanimationExtraClassSize(theModId);
			},
			[](int theObjectIndex, const char* theModId) {
				return gModManager->getIExtraClass()->getReanimationExtraClassPointer(theObjectIndex, theModId);
			},
			[](const char* theModId)->std::vector<IReanimationSave*>&{
				return gModManager->getReanimationSaves(theModId);
			},
			[](size_t theSize, const char* theModId) {
				gModManager->getIExtraClass()->setModReanimationExtraClassSize(theSize, theModId);
			},
			[](int theReanimationIndex, const void* theData, size_t theSize, const char* theModId) {
				gModManager->getIExtraClass()->setReanimationExtraClassData(theReanimationIndex, theData, theSize, theModId);
			});
		});
}
