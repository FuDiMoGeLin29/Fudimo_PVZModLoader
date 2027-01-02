#include "ModResourceManager.h"
#include "NewChallengePageManager.h"
#include "SeedBankPages.h"
#include "FudimoIModResource.h"
#include "ModLoaderLogger.h"
#include "MiniGameManager.h"
#include "NewGardenManager.h"
#include "../ModInterface/INewMiniGame.h"
#include "../ModInterface/INewBackground.h"
#include "ModManager.h"
#include "ModInformation.h"
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"
#include <Windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <deque>
#include <initializer_list>
#include <cstring>
#include <string>
#include <vector>

#include "BackgroundHooks.inl"

namespace
{
	// 兼容直接传入图片的接口。deque 保证后续注册不会使已保存的对象地址失效。
	class ImageBackground : public INewBackground
	{
		Sexy::Image* mImage;
		int mOffsetX;
	public:
		ImageBackground(Sexy::Image* image, int x) : mImage(image), mOffsetX(x) {}
		Sexy::Image* GetImage() override { return mImage; }
		int GetOffsetX() override { return mOffsetX; }
	};
	std::deque<ImageBackground> gImageBackgrounds;
	// 旧接口允许开局后才传入图片。临时背景排在所有正式类型之后，不占用 Mod 的类型段。
	std::deque<ImageBackground> gTemporaryBackgrounds;
	struct RegisteredBackground : BackgroundSettings
	{
		MiniGameMap mMap;
	};
	std::vector<RegisteredBackground> gBackgroundSettings;

	bool ValidBackgroundSettings(const BackgroundSettings& s)
	{
		return (s.mTerrain == BACKGROUND_CUSTOM || (s.mTerrain >= BACKGROUND_1_DAY && s.mTerrain <= BACKGROUND_6_BOSS)) &&
			s.mGraveStones >= -1 && s.mGraveStones <= 1 && s.mFog >= -1 && s.mFog <= 1 &&
			s.mSuperMowerMode >= -1 && s.mSuperMowerMode <= 1 &&
			s.mStartingSun >= -1 && s.mStartingSun <= 9990 && s.mSunCountDown >= -1 &&
			s.mFogBlownCountDown >= -1 && s.mRiseFromGraveCounter >= -1 &&
			FudimoIModResource::ValidTune(s.mMusicTune) &&
			!(s.mFlags & ~(MINIGAME_NO_SUN | MINIGAME_NO_MOWERS));
	}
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

int ModResourceManager::RegisterNewBackground(INewBackground* theBackground, ModInformation* theMod)
{
	if (gRegistrationClosed || !theMod || !theBackground) return -1;
	int aVersion = theBackground->GetVTableVersion();
	if (aVersion < 1 || aVersion > 7) return -1;
	RegisteredBackground aSettings;
	if (aVersion >= 2) theBackground->GetBackgroundSettings(aSettings);
	if (!ValidBackgroundSettings(aSettings)) return -1;
	if (aSettings.mTerrain == BACKGROUND_CUSTOM)
	{
		if (aVersion < 3) return -1;
		// 自定义夜间和水路不自动附加墓碑或浓雾。
		if (aSettings.mGraveStones < 0) aSettings.mGraveStones = 0;
		if (aSettings.mFog < 0) aSettings.mFog = 0;
	}
	if (aVersion >= 3)
	{
		LawnMapDefinition aMap;
		// v3 的 MiniGameTile 步长是 12 字节。不可按新版大小读取旧 DLL 的数组。
		if (theBackground->GetMapDefinition(aMap) && (aVersion < 4 || !aSettings.mMap.Build(aMap, aSettings.mTerrain))) return -1;
	}
	auto& aBackgrounds = gModManager->getINewBackgrounds();
	int aStart = theMod->mNewBackgroundStartType;
	int aType = NUM_BACKGROUND_TYPES + (int)aBackgrounds.size();
	if (aStart < NUM_BACKGROUND_TYPES || aStart > aType) return -1;
	const char* aId = theBackground->GetTypeId();
	if (aId && strlen(aId) + 3 > MAX_SYNCED_MOD_ID_SIZE) return -1; // 存档键有 id: 前缀
	for (int i = aStart; i < aType; ++i)
	{
		auto aPrevious = GetBackground(i);
		if (aPrevious == theBackground) return -1;
		const char* aPreviousId = aPrevious->GetTypeId();
		if (aId && *aId && aPreviousId && !strcmp(aPreviousId, aId)) return -1;
	}
	aBackgrounds.push_back(theBackground);
	gBackgroundSettings.push_back(std::move(aSettings));
	return aType;
}

int ModResourceManager::RegisterNewBackground(Sexy::Image* theImage, int theOffsetX, ModInformation* theMod)
{
	if (!theImage) return -1;
	if (gRegistrationClosed)
	{
		int aType = NUM_BACKGROUND_TYPES + (int)gModManager->getINewBackgrounds().size() + (int)gTemporaryBackgrounds.size();
		gTemporaryBackgrounds.emplace_back(theImage, theOffsetX);
		return aType;
	}
	gImageBackgrounds.emplace_back(theImage, theOffsetX);
	int aType = RegisterNewBackground(&gImageBackgrounds.back(), theMod);
	if (aType < 0) gImageBackgrounds.pop_back();
	return aType;
}

INewBackground* ModResourceManager::GetBackground(int theType)
{
	if (theType < NUM_BACKGROUND_TYPES) return nullptr;
	const auto& aBackgrounds = gModManager->getINewBackgrounds();
	size_t aIndex = theType - NUM_BACKGROUND_TYPES;
	if (aIndex < aBackgrounds.size()) return aBackgrounds[aIndex];
	aIndex -= aBackgrounds.size();
	return aIndex < gTemporaryBackgrounds.size() ? &gTemporaryBackgrounds[aIndex] : nullptr;
}

const BackgroundSettings& ModResourceManager::GetBackgroundSettings(int theType)
{
	static const BackgroundSettings aDefault;
	if (theType < NUM_BACKGROUND_TYPES) return aDefault;
	size_t aIndex = theType - NUM_BACKGROUND_TYPES;
	if (aIndex >= gBackgroundSettings.size()) return aDefault;
	return gBackgroundSettings[aIndex];
}

const MiniGameMap* ModResourceManager::GetBackgroundMap(int theType)
{
	if (theType < NUM_BACKGROUND_TYPES) return nullptr;
	size_t index = theType - NUM_BACKGROUND_TYPES;
	if (index >= gBackgroundSettings.size()) return nullptr;
	const auto& map = gBackgroundSettings[index].mMap;
	return map.Enabled() ? &map : nullptr;
}

BackgroundType ModResourceManager::GetTerrain(int theType)
{
	if (theType < 0) return BACKGROUND_1_DAY;
	if (theType < NUM_BACKGROUND_TYPES) return (BackgroundType)theType;
	const auto& settings = GetBackgroundSettings(theType);
	if (settings.mTerrain != BACKGROUND_CUSTOM) return settings.mTerrain;
	// 原版底图、昼夜与屋顶判断仍需要合法的原版编号。水路判断独立读取所选地图。
	if (settings.mHasRoof) return settings.mIsNight ? BACKGROUND_6_BOSS : BACKGROUND_5_ROOF;
	return settings.mIsNight ? BACKGROUND_2_NIGHT : BACKGROUND_1_DAY;
}

Sexy::Image* ModMiniGameInfo::GetCoverImage() const
{
	if (mCoverImage || !mMiniGame)
		return mCoverImage;

	// 注册图片时只登记了指针的地址。进入选关页时图片才已加载，只重读封面。
	const auto aDefinition = mMiniGame->GetMiniGameDefinition();
	if (!aDefinition.mCoverImage)
		return nullptr;

	// 同一对象可以注册多个关卡，不能把最后一次设置的封面用到其他关卡上。
	const char* aLevelId = mMiniGame->GetLevelId();
	if (!aLevelId || !*aLevelId)
		aLevelId = aDefinition.mName;
	return aLevelId && mLevelId == aLevelId ? aDefinition.mCoverImage : nullptr;
}

std::string ModResourceManager::GameSaveId(const std::string& theModId, const std::string& theLevelId)
{
	return MakeSaveId(theModId, theLevelId);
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

int ModResourceManager::RegisterNewMiniGame(INewMiniGame* theMiniGame, ModInformation* theMod)
{
	if (gRegistrationClosed || !theMiniGame) return -1;
	int aVersion = theMiniGame->GetVTableVersion();
	if (aVersion < 1 || aVersion > INewMiniGame::VTableVersion) return -1;

	const auto d = theMiniGame->GetMiniGameDefinition();
	if (!d.mName || !*d.mName || d.mStartingSun < -1 || d.mStartingSun > 9990 ||
		d.mWaveCount < 0 || d.mWaveCount > MAX_ZOMBIE_WAVES || d.mConveyorBelt < -1 || d.mConveyorBelt > 1 ||
		!SeedBankPages::ValidCount(d.mSeedCount) || (d.mSeedCount && !d.mSeedTypes) ||
		d.mZombieTypeCount < 0 || (d.mZombieTypeCount && !d.mZombieTypes) ||
		d.mBackground < -1 || (d.mBackground > BACKGROUND_6_BOSS && !GetBackground(d.mBackground)) ||
		(d.mFlags & ~(MINIGAME_NO_SUN | MINIGAME_NO_MOWERS | MINIGAME_MANUAL_SPAWN)) ||
		(d.mUseCustomPlacement && (d.mPage < -1 || d.mPage >= (INT_MAX / 20) - 1)) ||
		(d.mTemplateMode && d.mTemplateMode != LegacySaveTemplate(d.mTemplateMode)) ||
		d.mTemplateMode == GAMEMODE_TREE_OF_WISDOM || d.mTemplateMode == GAMEMODE_CHALLENGE_ZEN_GARDEN)
	{
		return -1;
	}
	if (d.mUseCustomPlacement == 2)
	{
		if (!NewChallengePageManager::Registered(d.mPage) || d.mRow < -1 || d.mRow >= 4 ||
			d.mCol < -1 || d.mCol >= 5 || (d.mRow == -1) != (d.mCol == -1)) return -1;
		int count = 0;
		for (auto& existing : GetMiniGames())
			if (existing.mRegisteredPage && existing.mPage == d.mPage && ++count >= 20) return -1;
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
	anInfo.mName = d.mName;
	anInfo.mIconIndex = d.mIconIndex;
	anInfo.mCoverImage = d.mCoverImage;
	anInfo.mGameMode = NUM_GAME_MODES + (int)gMiniGames.size();
	anInfo.mLegacyTemplate = LegacySaveTemplate(d.mTemplateMode);
	anInfo.mModId = theMod != nullptr ? theMod->mModId : std::string();
	anInfo.mMiniGame = theMiniGame;
	anInfo.mFirstSpecialSeed = SEED_ZOMBIE_IMP + 1 + (int)gModManager->getINewPlants().size();
	auto& aSettings = anInfo.mSettings;
	theMiniGame->GetLevelSettings(aSettings);
	if (aVersion >= 3)
	{
		anInfo.mMapCallbacks = theMiniGame;
		LawnMapDefinition aMap;
		if (theMiniGame->GetMapDefinition(aMap))
		{
			// 明确设置的关卡地图必须独立校验。无效时拒绝注册，不回退到背景地图。
			auto terrain = GetBackgroundSettings(d.mBackground).mTerrain == BACKGROUND_CUSTOM ?
				BACKGROUND_CUSTOM : GetTerrain(d.mBackground);
			if (aVersion < 4 || !anInfo.mMap.Build(aMap, terrain)) return -1;
		}
	}
	if (aVersion >= 2)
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
		(aSettings.mSeedSlots != -1 && !SeedBankPages::ValidCount(aSettings.mSeedSlots)) ||
		(aSettings.mChooseSeeds == 1 && (aSettings.mSeedSlots == 0 || d.mSeedCount || d.mConveyorBelt == 1)) ||
		aSettings.mWavesPerFlag < -1 || aSettings.mWavesPerFlag == 0 || aSettings.mWavesPerFlag > MAX_ZOMBIE_WAVES ||
		!FudimoIModResource::ValidTune(aSettings.mMusicTune) ||
		aSettings.mFirstWaveDelay == 0 || aSettings.mWaveInterval == 0 || aSettings.mConveyorDelay == 0)
	{
		return -1;
	}
	// 每个关卡复制一份默认地图，进关时再复制到本局，互不共享镜头和格子变化。
	if (!anInfo.mMap.Enabled())
	{
		if (const auto* map = GetBackgroundMap(d.mBackground))
		{
			anInfo.mMap = *map;
			anInfo.mMapBackground = GetBackground(d.mBackground);
		}
	}
	// 沿用背景地图时也会通过 GetCell 回写新版 MiniGameCell。
	if (anInfo.mMap.Enabled() && anInfo.mMapCallbacks && aVersion < 4) return -1;
	const char* aLevelId = theMiniGame->GetLevelId();
	anInfo.mLevelId = aLevelId && *aLevelId ? aLevelId : d.mName;
	anInfo.mSaveId = MakeSaveId(anInfo.mModId, anInfo.mLevelId);
	for (const auto& aGame : gMiniGames)
	{
		if (aGame.mSaveId == anInfo.mSaveId)
		{
			return -1;
		}
	}
	// 关卡未指定的设置继承背景默认值。显式指定的 0 也要保留。
	const auto& aBackground = GetBackgroundSettings(d.mBackground);
	if (aSettings.mGraveStones < 0) aSettings.mGraveStones = aBackground.mGraveStones;
	if (aSettings.mFog < 0) aSettings.mFog = aBackground.mFog;
	if (aSettings.mFogBlownCountDown < 0) aSettings.mFogBlownCountDown = aBackground.mFogBlownCountDown;
	if (aSettings.mRiseFromGraveCounter < 0) aSettings.mRiseFromGraveCounter = aBackground.mRiseFromGraveCounter;
	if (aSettings.mMusicTune < 0) aSettings.mMusicTune = aBackground.mMusicTune;
	if (aSettings.mSunCountDown < 0) aSettings.mSunCountDown = aBackground.mSunCountDown;
	if (aSettings.mSuperMowerMode < 0) aSettings.mSuperMowerMode = aBackground.mSuperMowerMode;
	anInfo.mBackground = d.mBackground;
	anInfo.mStartingSun = d.mStartingSun < 0 ? aBackground.mStartingSun : d.mStartingSun;
	anInfo.mConveyorBelt = d.mConveyorBelt;
	anInfo.mWaveCount = d.mWaveCount;
	anInfo.mFlags = d.mFlags | aBackground.mFlags;
	anInfo.mRegisteredPage = d.mUseCustomPlacement == 2;
	anInfo.mUseCustomPlacement = d.mUseCustomPlacement == 1 || anInfo.mRegisteredPage;
	anInfo.mPage = anInfo.mUseCustomPlacement && d.mPage >= 0 ? d.mPage : -1;
	anInfo.mRow = anInfo.mUseCustomPlacement && d.mRow >= 0 && d.mRow < 4 ? d.mRow : -1;
	anInfo.mCol = anInfo.mUseCustomPlacement && d.mCol >= 0 && d.mCol < 5 ? d.mCol : -1;
	if (d.mSeedTypes != nullptr && d.mSeedCount > 0)
	{
		anInfo.mSeedTypes.assign(d.mSeedTypes, d.mSeedTypes + d.mSeedCount);
	}
	if (d.mZombieTypes != nullptr && d.mZombieTypeCount > 0)
	{
		anInfo.mZombieTypes.assign(d.mZombieTypes, d.mZombieTypes + d.mZombieTypeCount);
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
	// 仅在显式启用分页调试时添加关卡，也走与 Mod 相同的注册和校验流程。
	char aDebugCount[32] = {};
	if (GetEnvironmentVariableA("FUDIMO_DEBUG_MINIGAMES", aDebugCount, sizeof(aDebugCount)) > 0)
	{
		struct DebugMiniGame : INewMiniGame
		{
			char mName[64];
			int mIconIndex;
			explicit DebugMiniGame(int index) : mIconIndex(index % 22)
			{
				sprintf_s(mName, "Test MiniGame %d", index + 1);
			}
			MiniGameDefinition GetMiniGameDefinition() override
			{
				MiniGameDefinition d;
				d.mName = mName;
				d.mIconIndex = mIconIndex;
				return d;
			}
		};
		static std::deque<DebugMiniGame> aGames;
		ModInformation aMod;
		aMod.mModId = "debug";
		int aCount = atoi(aDebugCount);
		for (int i = 0; i < aCount; ++i)
		{
			aGames.emplace_back(i);
			if (RegisterNewMiniGame(&aGames.back(), &aMod) < 0) aGames.pop_back();
		}
	}
	gRegistrationClosed = true;
	for (auto& aGame : gMiniGames) FinalizeMiniGameSeeds(aGame);

	// LoadBackgroundImages 在续关时也会执行。只替换资源选择用的寄存器，保留场地上的真实类型。
	auto aLoad = HookBegin((LPVOID)0x40A175, [](Register& reg) {
		auto aBoard = (Board*)reg.esi;
		if ((unsigned)aBoard->mBackground < NUM_BACKGROUND_TYPES) return;
		reg.eax = GetTerrain(aBoard->mBackground);
		reg.eip = 0x40A17B;
		});

	// 1051 的 DrawBackdrop 对越界类型会把未初始化的栈数据当作图片。
	// 替换底图分支，画完从原版后续图层继续。图片未就绪时走对应地形的原版分支。
	auto aDraw = HookBegin((LPVOID)0x4162D2, [](Register& reg) {
		// 地图也可以使用原版 BackgroundType，须在原版类型判断之前处理。
		if (NewGardenManager::DrawBackdrop((Board*)reg.esi, (Sexy::Graphics*)reg.ebp) ||
			MiniGameManager::DrawMapBackdrop((Board*)reg.esi, (Sexy::Graphics*)reg.ebp))
		{
			reg.eip = 0x416527;
			return;
		}
		if ((unsigned)reg.eax < NUM_BACKGROUND_TYPES) return;
		auto aBackground = GetBackground(reg.eax);
		auto aImage = aBackground ? aBackground->GetImage() : nullptr;
		if (!aImage)
		{
			// 1051 的底图跳转表 0x416664，前六项对应六种关卡地形。
			static constexpr int aDrawTerrain[] = { 0x4162DB, 0x4162E3, 0x4162EB, 0x4162F3, 0x4162FB, 0x416303 };
			reg.eip = aDrawTerrain[GetTerrain(reg.eax)];
			return;
		}
		auto g = (Sexy::Graphics*)reg.ebp;
		g->DrawImage(aImage, aBackground->GetOffsetX(), aBackground->GetOffsetY());
		reg.eip = 0x416527;
		});
	// 1051 的两个调用点均为 ECX = Board，EAX = Graphics。只拦截调用点，
	// 使 Mod 可以直接调用 Board::DrawHouseDoorBottom/Top 复用原版绘制。
	auto aDoorBottom = HookBegin((LPVOID)0x41653A, [](Register& reg) {
		if (MiniGameManager::DrawHouseDoor((Board*)reg.ecx, (Sexy::Graphics*)reg.eax, false))
			reg.eip = 0x41653F;
		});
	auto aDoorTop = HookBegin((LPVOID)0x4172D9, [](Register& reg) {
		if (MiniGameManager::DrawHouseDoor((Board*)reg.ecx, (Sexy::Graphics*)reg.eax, true))
			reg.eip = 0x4172DE;
		});
	// StartGameMusic 既用于 Mod 小游戏，也用于使用新增背景的原版关卡。
	// 在同一处选曲，避免先播默认音乐再切歌。文件不可用时保留原版流程。
	bool aNeedMusic = false;
	for (const auto& aBackground : gBackgroundSettings)
		aNeedMusic |= aBackground.mMusicTune > 0;
	for (const auto& aGame : gMiniGames)
		aNeedMusic |= aGame.mSettings.mMusicTune > 0;
	if (aNeedMusic && HookBegin((LPVOID)0x45B770, [](Register& reg) {
		auto aMusic = (Music*)reg.eax;
		auto aApp = aMusic->mApp;
		if (!aApp || aApp->mMusic != aMusic || !aApp->mBoard) return;
		auto aGame = GetMiniGame(aApp->mGameMode);
		int aTune = aGame ? aGame->mSettings.mMusicTune : GetBackgroundSettings(aApp->mBoard->mBackground).mMusicTune;
		if (FudimoIModResource::StartGameMusic(aMusic, aTune))
			reg.eip = Asm_Ret();
		}) != ErrorOk)
		ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "关卡选曲初始化失败，将沿用原版选曲");

	bool aNeedRules = !gBackgroundSettings.empty();
	for (const auto& game : gMiniGames)
		aNeedRules |= game.mSettings.mFog >= 0 || game.mSettings.mGraveStones >= 0;
	if (aLoad != ErrorOk || aDraw != ErrorOk || aDoorBottom != ErrorOk || aDoorTop != ErrorOk ||
		(aNeedRules && !InstallBackgroundRules()))
	{
		MessageBoxA(nullptr, "关卡背景初始化失败，请检查游戏版本和其他 Mod。", "Fudimo", MB_ICONERROR);
		exit(1);
	}
}
