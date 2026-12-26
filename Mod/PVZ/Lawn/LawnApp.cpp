#include "LawnApp.h"
#include "ChallengeScreen.h"
#include "PlayerInfo.h"
#include "SeedPacket.h"
#include "StoreScreen.h"
#include "Zombie.h"
#include "../TodLib/EffectSystem.h"
#include <stdint.h>
#include "../../PtrAPI.h"
//#include "../PVZMessageSystem/PVZMessageSystem.h"
//#include "../ConsoleInterface.h"

ReanimationParams* gLawnReanimationArray = (ReanimationParams*)0x6A1340;
TodStringListFormat (&gLawnStringFormats)[gLawnStringFormatCount] =
	*reinterpret_cast<TodStringListFormat (*)[gLawnStringFormatCount]>(0x6A5010);

ParticleSystemID LawnApp::ParticleGetID(TodParticleSystem* theParticle)
{
	if (!theParticle)
		return PARTICLESYSTEMID_NULL;

	return static_cast<ParticleSystemID>(mEffectSystem->mParticleHolder->mParticleSystems.DataArrayGetID(theParticle));
}

TodParticleSystem* LawnApp::ParticleGet(ParticleSystemID theParticleID)
{
	return mEffectSystem->mParticleHolder->mParticleSystems.DataArrayGet(theParticleID);
}

TodParticleSystem* LawnApp::ParticleTryToGet(ParticleSystemID theParticleID)
{
	return mEffectSystem->mParticleHolder->mParticleSystems.DataArrayTryToGet(theParticleID);
}

void LawnApp::RemoveParticle(ParticleSystemID theParticleID)
{
	TodParticleSystem* aParticle = ParticleTryToGet(theParticleID);
	if (aParticle)
		aParticle->ParticleSystemDie();
}

ReanimationID LawnApp::ReanimationGetID(Reanimation* theReanimation)
{
	if (!theReanimation)
		return REANIMATIONID_NULL;

	return static_cast<ReanimationID>(mEffectSystem->mReanimationHolder->mReanimations.DataArrayGetID(theReanimation));
}

Reanimation* LawnApp::ReanimationGet(ReanimationID theReanimationID)
{
	return mEffectSystem->mReanimationHolder->mReanimations.DataArrayGet(theReanimationID);
}

Reanimation* LawnApp::ReanimationTryToGet(ReanimationID theReanimationID)
{
	uintptr_t func = 0x453CB0;
	Reanimation* result;

	_asm
	{
		mov ecx, theReanimationID;
		mov eax, this;
		call func;
		mov result, eax;
	}
	return result;
}

Reanimation* LawnApp::AddReanimation(float theX, float theY, int theRenderOrder, ReanimationType theReanimationType)
{
	uintptr_t func = 0x453C30;
	Reanimation* result;

	_asm
	{
		mov ebx, theReanimationType;
		push theRenderOrder;
		push theY;
		push theX;
		mov eax, this;
		call func;
		mov result, eax;
	}
	return result;
}

TodParticleSystem* LawnApp::AddTodParticle(float theX, float theY, int theRenderOrder, ParticleEffect theEffect)
{
	uintptr_t func = 0x453C80;
	TodParticleSystem* result;

	_asm
	{
		push theY;
		push theX;
		mov eax, theEffect;
		mov ecx, theRenderOrder;
		mov edx, this;
		call func;
		mov result, eax;
	}
	return result;
}

void LawnApp::PlayFoley(FoleyType theFoleyType)
{
	uintptr_t func = 0x453630;

	_asm
	{
		mov esi, theFoleyType;
		mov eax, this;
		call func;
	}
}

//void LawnApp::PlaySample(int theSoundNum)
//{
//	uintptr_t func = ReadPtr(uintptr_t, ReadPtr(uintptr_t, this) + 0xD8);
//	_asm
//	{
//		push theSoundNum;
//		mov ecx, this;
//		call func;
//	}
//}

void LawnApp::SetCursor(int theCursorNum)
{
	uintptr_t func = 0x5548C0;
	_asm
	{
		mov eax, theCursorNum;
		mov ecx, this;
		call func;
	}
}

void LawnApp::PlayFoleyPitch(FoleyType theFoleyType, float thePitch)
{
	uintptr_t func = 0x453650;

	_asm
	{
		push thePitch;
		mov eax, theFoleyType;
		mov ecx, this;
		call func;
	}
}

void LawnApp::DoBackToMain()
{
	uintptr_t func = 0x44FEB0;

	_asm
	{
		mov eax, this;
		call func;
	}
}

bool LawnApp::IsWallnutBowlingLevel()
{
	uintptr_t func = 0x453840;
	bool result = false;

	_asm
	{
		mov ecx, this;
		call func;
		mov result, al;
	}
	return result;
}

bool LawnApp::HasFinishedAdventure()
{
	uintptr_t func = 0x454170;
	bool result;
	_asm
	{
		mov eax, this;
		call func;
        mov result, al;
	}
	return result;
}
bool LawnApp::IsFirstTimeAdventureMode()
{
	uintptr_t func = 0x454190;
	bool result;

	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

void LawnApp::KillGameSelector()
{
	uintptr_t func = 0x44F9E0;

	_asm
	{
		mov esi, this;
		call func;
	}
}

int LawnApp::LawnMessageBox(int theDialogId, const SexyChar* theHeaderName, const SexyChar* theLinesName, const SexyChar* theButton1Name, const SexyChar* theButton2Name, int theButtonMode)
{
	uintptr_t func = 0x4504B0;
	int result;
	_asm
	{
		push theButtonMode;
		push theButton2Name;
		push theButton1Name;
		push theLinesName;
		push theHeaderName;
		push theDialogId;
		push this;
		call func;
		mov result, eax;
	}
	return result;
}

bool LawnApp::IsAdventureMode()
{
	return mGameMode == GameMode::GAMEMODE_ADVENTURE;
}

int LawnApp::GetCurrentChallengeIndex()
{
	return (int)mGameMode - (int)GameMode::GAMEMODE_SURVIVAL_NORMAL_STAGE_1;
}

ChallengeDefinition& LawnApp::GetCurrentChallengeDef()
{
	return GetChallengeDefinition(GetCurrentChallengeIndex());
}

bool LawnApp::IsSurvivalNormal(GameMode theGameMode)
{
	return theGameMode >= GAMEMODE_SURVIVAL_NORMAL_STAGE_1 && theGameMode <= GAMEMODE_SURVIVAL_NORMAL_STAGE_5;
}

bool LawnApp::IsSurvivalHard(GameMode theGameMode)
{
	return theGameMode >= GAMEMODE_SURVIVAL_HARD_STAGE_1 && theGameMode <= GAMEMODE_SURVIVAL_HARD_STAGE_5;
}

bool LawnApp::IsSurvivalEndless(GameMode theGameMode)
{
	return theGameMode >= GAMEMODE_SURVIVAL_ENDLESS_STAGE_1 && theGameMode <= GAMEMODE_SURVIVAL_ENDLESS_STAGE_5;
}

bool LawnApp::IsEndlessScaryPotter(GameMode theGameMode)
{
	return theGameMode == GAMEMODE_SCARY_POTTER_ENDLESS;
}

bool LawnApp::IsEndlessIZombie(GameMode theGameMode)
{
	return theGameMode == GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS;
}

bool LawnApp::IsArtChallenge()
{
	return mBoard && (mGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_WALLNUT ||
		mGameMode == GAMEMODE_CHALLENGE_ART_CHALLENGE_SUNFLOWER || mGameMode == GAMEMODE_CHALLENGE_SEEING_STARS);
}

bool LawnApp::IsNight()
{
	if (!mPlayerInfo)
		return false;

	const int aLevel = mPlayerInfo->GetLevel();
	return (aLevel >= 11 && aLevel <= 20) || (aLevel >= 31 && aLevel <= 40) || aLevel == 50;
}

PottedPlant* LawnApp::GetPottedPlantByIndex(int thePottedPlantIndex)
{
	if (!mPlayerInfo || thePottedPlantIndex < 0 || thePottedPlantIndex >= mPlayerInfo->mNumPottedPlants)
		return nullptr;
	return &mPlayerInfo->mPottedPlant[thePottedPlantIndex];
}

bool LawnApp::SeedTypeAvailable(SeedType theSeedType)
{
	if (theSeedType == SEED_GATLINGPEA && mPlayerInfo && mPlayerInfo->mPurchases[STORE_ITEM_PLANT_GATLINGPEA])
		return true;
	return HasSeedType(theSeedType);
}

bool LawnApp::CanSpawnYetis()
{
	return mPlayerInfo && HasFinishedAdventure() && (mPlayerInfo->mFinishedAdventure >= 2 ||
		mPlayerInfo->GetLevel() >= GetZombieDefinition(ZOMBIE_YETI).mStartingLevel);
}
Trail* LawnApp::AddTrail(int theRenderOrder, TrailType theTrailType)
{
	auto holder = mEffectSystem ? mEffectSystem->mTrailHolder : nullptr;
	return holder ? holder->AllocTrail(theRenderOrder, theTrailType) : nullptr;
}

TrailID LawnApp::TrailGetID(Trail* theTrail)
{
	return theTrail && mEffectSystem && theTrail->mTrailHolder && theTrail->mTrailHolder == mEffectSystem->mTrailHolder ?
		(TrailID)theTrail->mTrailHolder->mTrails.DataArrayGetID(theTrail) : TRAILID_NULL;
}

Trail* LawnApp::TrailTryToGet(TrailID theTrailID)
{
	auto holder = mEffectSystem ? mEffectSystem->mTrailHolder : nullptr;
	return holder ? holder->mTrails.DataArrayTryToGet(theTrailID) : nullptr;
}

void LawnApp::RemoveTrail(TrailID theTrailID)
{
	if (auto trail = TrailTryToGet(theTrailID)) trail->mDead = true;
}
