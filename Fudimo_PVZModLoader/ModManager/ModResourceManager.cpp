#include "ModResourceManager.h"
#include "../ModInterface/INewMiniGame.h"
#include "ModManager.h"
#include "ModInformation.h"
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"
#include <Windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <map>
#include <string>
#include <vector>

namespace
{
	int gNextBackgroundId = 0x1000;

	struct BackgroundEntry
	{
		Sexy::Image* mImage;
		int mOffsetX;
	};
	std::map<int, BackgroundEntry> gBackgrounds;
	std::vector<ModMiniGameInfo> gMiniGames;
	bool gRegistrationClosed = false;
	constexpr int LEGACY_DEFAULT_TEMPLATE = (int)GAMEMODE_CHALLENGE_WAR_AND_PEAS;

	//文件名只使用固定长度的十六进制字符。读档时另外核对完整的两个标识。
	std::string MakeSaveId(const std::string& theModId, const std::string& theLevelId)
	{
		uint64_t aHash = 14695981039346656037ULL;
		for (auto aText : { &theModId, &theLevelId })
		{
			for (unsigned char c : *aText)
			{
				aHash = (aHash ^ c) * 1099511628211ULL;
			}
			aHash *= 1099511628211ULL;
		}
		char aName[17];
		sprintf_s(aName, "%016llX", (unsigned long long)aHash);
		return aName;
	}

	//特殊卡编号排在全部植物之后。复制关卡定义时，后面的 Mod 可能还没有注册植物。
	void FinalizeMiniGameSeeds(ModMiniGameInfo& theInfo)
	{
		int aFirst = SEED_ZOMBIE_IMP + 1 + (int)gModManager->getINewPlants().size();
		int aPrevious = theInfo.mFirstSpecialSeed;
		if (aPrevious < 0 || aFirst <= aPrevious) return;
		for (int& aSeed : theInfo.mSeedTypes)
		{
			if (aSeed >= aPrevious) aSeed += aFirst - aPrevious;
		}
		int& aLast = theInfo.mSettings.mLastConveyorSeedType;
		if (aLast >= aPrevious) aLast += aFirst - aPrevious;
		theInfo.mFirstSpecialSeed = aFirst;
	}

	//仅为 MG01 保留旧版模板字段，运行时不再用它作为关卡编号。
	int LegacySaveTemplate(int theTemplateMode)
	{
		if (theTemplateMode >= (int)GAMEMODE_SURVIVAL_NORMAL_STAGE_1 &&
			theTemplateMode <= (int)GAMEMODE_SCARY_POTTER_ENDLESS)
		{
			return theTemplateMode;
		}
		if (theTemplateMode >= (int)GAMEMODE_PUZZLE_I_ZOMBIE_1 &&
			theTemplateMode <= (int)GAMEMODE_PUZZLE_I_ZOMBIE_ENDLESS)
		{
			return theTemplateMode;
		}
		return LEGACY_DEFAULT_TEMPLATE;
	}
}

int ModResourceManager::RegisterNewBackground(Sexy::Image* theImage, int theOffsetX)
{
	if (theImage == nullptr)
	{
		return -1;
	}
	int aBackgroundId = gNextBackgroundId++;
	BackgroundEntry anEntry;
	anEntry.mImage = theImage;
	anEntry.mOffsetX = theOffsetX;
	gBackgrounds[aBackgroundId] = anEntry;
	return aBackgroundId;
}

const std::vector<ModMiniGameInfo>& ModResourceManager::GetMiniGames()
{
	return gMiniGames;
}

const ModMiniGameInfo* ModResourceManager::GetMiniGame(int theGameMode)
{
	if (theGameMode < NUM_GAME_MODES)
		return nullptr;
	size_t anIndex = theGameMode - NUM_GAME_MODES;
	return anIndex < gMiniGames.size() ? &gMiniGames[anIndex] : nullptr;
}

int ModResourceManager::RegisterMiniGame(const MiniGameDefinition& theDefinition, ModInformation* theMod, INewMiniGame* theMiniGame)
{
	const MiniGameDefinition& d = theDefinition;
	if (gRegistrationClosed || !d.mName || !*d.mName || d.mStartingSun < -1 || d.mStartingSun > 9990 ||
		d.mWaveCount < 0 || d.mWaveCount > MAX_ZOMBIE_WAVES || d.mConveyorBelt < -1 || d.mConveyorBelt > 1 ||
		d.mSeedCount < 0 || d.mSeedCount > SEEDBANK_MAX || (d.mSeedCount && !d.mSeedTypes) ||
		d.mZombieTypeCount < 0 || (d.mZombieTypeCount && !d.mZombieTypes) ||
		d.mBackground < -1 || (d.mBackground > BACKGROUND_6_BOSS && !gBackgrounds.count(d.mBackground)) ||
		(d.mFlags & ~(MINIGAME_NO_SUN | MINIGAME_NO_MOWERS | MINIGAME_MANUAL_SPAWN)) ||
		((d.mFlags & MINIGAME_MANUAL_SPAWN) && !theMiniGame) ||
		(d.mUseCustomPlacement && (d.mPage < -1 || d.mPage >= (INT_MAX / 20) - 1)) ||
		(d.mTemplateMode && d.mTemplateMode != LegacySaveTemplate(d.mTemplateMode)) ||
		d.mTemplateMode == GAMEMODE_TREE_OF_WISDOM || d.mTemplateMode == GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		return -1;
	}
	int aZombieCount = NUM_ZOMBIE_TYPES + (int)gModManager->getINewZombies().size();
	if (d.mZombieTypeCount > aZombieCount)
	{
		return -1;
	}
	for (int i = 0; i < d.mZombieTypeCount; i++)
	{
		if (d.mZombieTypes[i] < 0 || d.mZombieTypes[i] >= aZombieCount)
		{
			return -1;
		}
	}
	for (int i = 0; i < d.mSeedCount; i++)
	{
		if (!IsValidMiniGameSeed(d.mSeedTypes[i]))
		{
			return -1;
		}
	}
	ModMiniGameInfo anInfo;
	anInfo.mName = theDefinition.mName;
	anInfo.mIconIndex = theDefinition.mIconIndex;
	anInfo.mCoverImage = theDefinition.mCoverImage;
	anInfo.mGameMode = NUM_GAME_MODES + (int)gMiniGames.size();
	anInfo.mLegacyTemplate = LegacySaveTemplate(theDefinition.mTemplateMode);
	anInfo.mModId = theMod != nullptr ? theMod->mModId : std::string();
	anInfo.mMiniGame = theMiniGame;
	anInfo.mFirstSpecialSeed = SEED_ZOMBIE_IMP + 1 + (int)gModManager->getINewPlants().size();
	if (theMiniGame)
	{
		auto& aSettings = anInfo.mSettings;
		theMiniGame->GetLevelSettings(aSettings);
		if (theMiniGame->GetVTableVersion() >= 3)
		{
			MiniGameMapDefinition aMap;
			if (theMiniGame->GetMapDefinition(aMap) && !anInfo.mMap.Build(aMap, d.mBackground)) return -1;
		}
		if (theMiniGame->GetVTableVersion() >= 2)
		{
			anInfo.mSave = theMiniGame->GetMiniGameSave();
			anInfo.mSaveVersion = theMiniGame->GetSaveVersion();
			if (anInfo.mSaveVersion < 1 || (anInfo.mSave && anInfo.mSave->GetVTableVersion() != 1))
			{
				return -1;
			}
		}
		for (int aValue : { aSettings.mChooseSeeds, aSettings.mShowShovel, aSettings.mShowBowlingLine,
			aSettings.mGraveStones, aSettings.mFog, aSettings.mMustacheMode, aSettings.mSuperMowerMode,
			aSettings.mFutureMode, aSettings.mPinataMode, aSettings.mDanceMode, aSettings.mDaisyMode, aSettings.mSukhbirMode })
		{
			if (aValue < -1 || aValue > 1)
			{
				return -1;
			}
		}
		for (int aValue : { aSettings.mFirstWaveDelay, aSettings.mWaveInterval, aSettings.mConveyorDelay,
			aSettings.mSunCountDown, aSettings.mMaxSunPlants, aSettings.mChallengeScore,
			aSettings.mChallengeStateCounter, aSettings.mSurvivalStage, aSettings.mChallengeState,
			aSettings.mConveyorBeltCounter, aSettings.mLastConveyorSeedType, aSettings.mSlotMachineRollCount,
			aSettings.mScaryPotterPots, aSettings.mRainCounter, aSettings.mBoardRandSeed,
			aSettings.mFogBlownCountDown, aSettings.mRiseFromGraveCounter, aSettings.mTimeStopCounter, aSettings.mNumSunsFallen })
		{
			if (aValue < -1)
			{
				return -1;
			}
		}
		if (aSettings.mChallengeState > STATECHALLENGE_TREE_BABBLING ||
			(aSettings.mLastConveyorSeedType >= 0 && !IsValidMiniGameSeed(aSettings.mLastConveyorSeedType)) ||
			aSettings.mSeedSlots < -1 || aSettings.mSeedSlots > SEEDBANK_MAX ||
			(aSettings.mChooseSeeds == 1 && (aSettings.mSeedSlots == 0 || d.mSeedCount || d.mConveyorBelt == 1)) ||
			aSettings.mWavesPerFlag < -1 || aSettings.mWavesPerFlag == 0 || aSettings.mWavesPerFlag > MAX_ZOMBIE_WAVES ||
			aSettings.mMusicTune < -1 || aSettings.mMusicTune == 0 || aSettings.mMusicTune > 13 ||
			aSettings.mFirstWaveDelay == 0 || aSettings.mWaveInterval == 0 || aSettings.mConveyorDelay == 0)
		{
			return -1;
		}
	}
	const char* aLevelId = theMiniGame ? theMiniGame->GetLevelId() : nullptr;
	anInfo.mLevelId = aLevelId && *aLevelId ? aLevelId : d.mName;
	anInfo.mSaveId = MakeSaveId(anInfo.mModId, anInfo.mLevelId);
	for (const auto& aGame : gMiniGames)
	{
		if (aGame.mSaveId == anInfo.mSaveId)
		{
			return -1;
		}
	}
	anInfo.mBackground = theDefinition.mBackground;
	anInfo.mStartingSun = theDefinition.mStartingSun;
	anInfo.mConveyorBelt = theDefinition.mConveyorBelt;
	anInfo.mWaveCount = theDefinition.mWaveCount;
	anInfo.mFlags = theDefinition.mFlags;
	anInfo.mUseCustomPlacement = (theDefinition.mUseCustomPlacement == 1);
	anInfo.mPage = anInfo.mUseCustomPlacement && theDefinition.mPage >= 0 ? theDefinition.mPage : -1;
	anInfo.mRow = anInfo.mUseCustomPlacement && theDefinition.mRow >= 0 && theDefinition.mRow < 4 ? theDefinition.mRow : -1;
	anInfo.mCol = anInfo.mUseCustomPlacement && theDefinition.mCol >= 0 && theDefinition.mCol < 5 ? theDefinition.mCol : -1;
	if (theDefinition.mSeedTypes != nullptr && theDefinition.mSeedCount > 0)
	{
		anInfo.mSeedTypes.assign(theDefinition.mSeedTypes, theDefinition.mSeedTypes + theDefinition.mSeedCount);
	}
	if (theDefinition.mZombieTypes != nullptr && theDefinition.mZombieTypeCount > 0)
	{
		anInfo.mZombieTypes.assign(theDefinition.mZombieTypes, theDefinition.mZombieTypes + theDefinition.mZombieTypeCount);
	}
	gMiniGames.push_back(std::move(anInfo));
	return gMiniGames.back().mGameMode;
}

bool ModResourceManager::IsValidMiniGameSeed(int theType)
{
	if (theType < 0 || theType == SEED_IMITATER)
	{
		return false;
	}
	return theType <= SEED_ZOMBIE_IMP || theType - SEED_ZOMBIE_IMP - 1 <
		(int)(gModManager->getINewPlants().size() + gModManager->getINewSpecialSeedCards().size());
}

void ModResourceManager::Init()
{
	gRegistrationClosed = true;
	for (auto& aGame : gMiniGames) FinalizeMiniGameSeeds(aGame);
	//调试小游戏分页
	char aDebugCount[32] = {};
	if (GetEnvironmentVariableA("FUDIMO_DEBUG_MINIGAMES", aDebugCount, sizeof(aDebugCount)) > 0)
	{
		int aCount = atoi(aDebugCount);
		for (int i = 0; i < aCount; i++)
		{
			ModMiniGameInfo anInfo;
			char aName[64];
			sprintf_s(aName, sizeof(aName), "Test MiniGame %d", i + 1);
			anInfo.mName = aName;
			anInfo.mIconIndex = i % 22;
			anInfo.mGameMode = NUM_GAME_MODES + (int)gMiniGames.size();
			anInfo.mLegacyTemplate = LEGACY_DEFAULT_TEMPLATE;
			anInfo.mModId = "debug";
			anInfo.mLevelId = aName;
			anInfo.mSaveId = MakeSaveId(anInfo.mModId, anInfo.mLevelId);
			gMiniGames.push_back(anInfo);
		}
	}

	//先画自定义背景，保留原版的水池等附加效果。
	HookBegin((LPVOID)0x416290, [](Register& reg) {
		Board* aBoard = *(Board**)(reg.esp + 4);
		Sexy::Graphics* aGraphics = *(Sexy::Graphics**)(reg.esp + 8);
		if (aBoard == nullptr || aGraphics == nullptr)
		{
			return;
		}
		auto anEntry = gBackgrounds.find((int)aBoard->mBackground);
		if (anEntry == gBackgrounds.end() || anEntry->second.mImage == nullptr)
		{
			return;
		}
		aGraphics->DrawImage(anEntry->second.mImage, anEntry->second.mOffsetX, 0);
		});
}
