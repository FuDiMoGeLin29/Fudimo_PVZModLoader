#include "EventStages.h"
#include "MiniGameManager.h"
#include "AlmanacDemoPlan.h"
#include "SeedBankPages.h"
#include "SeedChooserScreenHook.h"
#include "ModResourceManager.h"
#include "ModManager.h"
#include "ModLoaderLogger.h"
#include "BoardEvents.h"
#include "TypeSave.h"
#include "../PVZ/SexyAppFramework/Common.h"
#include "../PVZ/std_string_PVZ.h"
#include "NewZombieManager.h"
#include "NewRenderManager.h"
#include "GameCalls.h"
#include "ExtraClassSyncFuncs.h"
#include "../PVZ/Lawn/CursorObject.h"
#include "../ModInterface/INewMiniGame.h"
#include "../ModInterface/INewBackground.h"
#include "../PVZ/PVZ.h"
#include "../PVZ/Lawn/Cutscene.h"
#include "../PVZ/TodLib/TodStringFile.h"
#include "../HookAsm/HookAsm.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <string>
#include "TerrainEvents.inl"

namespace
{
	static_assert(offsetof(Board, mZombiesInWave) == 0x6B4);
	static_assert(offsetof(Board, mNumWaves) == 0x5564);
	static_assert(offsetof(Board, mLevelComplete) == 0x55FC);
	static_assert(offsetof(Challenge, mBoard) == 4);
	static_assert(offsetof(CutScene, mBoard) == 4 && offsetof(CutScene, mCrazyDaveTime) == 0x20);
	static_assert(offsetof(LawnMower, mVisible) == 0x31);
	static_assert(offsetof(LawnApp, mGameMode) == 0x7F8);
	static_assert(sizeof(SeedPacket) == 0x50 && SEEDBANK_MAX == 10);

	//只有当前场地使用这些规则。重新开始时保留关卡编号，重新初始化场地数据。
	struct MiniGameState
	{
		MiniGameMap mMap;
		Board* mBoard = nullptr;
		const ModMiniGameInfo* mInfo = nullptr;
		int mSeedIndex = 0;
		int mNativeBackground = BACKGROUND_1_DAY;
		bool mStreetReady = false;
		bool mSeedBankAllocationFailed = false;
		bool mStarted = false;
		bool mWon = false;
	};
	MiniGameState gGame;

	//读档时场地里的指针尚未修复，数据留到 Board::LoadGame 成功后再交给 Mod。
	struct MiniGameLoad
	{
		MiniGameMap mMap;
		const ModMiniGameInfo* mInfo = nullptr;
		Board* mBoard = nullptr;
		int mSeedIndex = 0;
		int mNativeBackground = BACKGROUND_1_DAY;
		int mRestoredBackground = -1;
		std::vector<uint8_t> mData;
		std::vector<ObjectTypeRange> mSeedRanges;
	};
	MiniGameLoad gLoad;

	const ModMiniGameInfo* GetGame(Board* theBoard)
	{
		return theBoard && theBoard == gGame.mBoard ? gGame.mInfo : nullptr;
	}


	MiniGameMap* ActiveMap(Board* b)
	{
		return GetGame(b) && gGame.mMap.Enabled() ? &gGame.mMap : nullptr;
	}

	// 旧档中扩展行的推车可能还停在初始化位置。只补入场，不创建或复活推车。
	void FinishMapMowerIntro(Board* b, const MiniGameMap& map)
	{
		if (map.GetRows() <= MAX_GRID_SIZE_Y || !b->mLawnMowers.mBlock ||
			(gGame.mInfo->mFlags & MINIGAME_NO_MOWERS)) return;

		LawnMower* mower = nullptr;
		while (b->mLawnMowers.IterateNext(mower))
		{
			int row = mower->mRow;
			if (row < MAX_GRID_SIZE_Y || !map.Contains(0, row) || map.Row(row) == PLANTROW_DIRT ||
				map.mMowered[row] >= 0 || mower->mDead || mower->mVisible ||
				mower->mMowerState != MOWER_READY || mower->mPosX != -160.0f) continue;
			mower->mVisible = true;
			mower->mPosX = -21.0f;
		}
	}

	void BindMap(Board* b, bool loading)
	{
		if (auto* map = ActiveMap(b))
		{
			map->Bind(b);
			if (loading) FinishMapMowerIntro(b, *map);
			if (auto game = gGame.mInfo->mMapCallbacks) game->OnMapReady(b, map, loading);
		}
	}
}

#include "MiniGameMapHooks.inl"

namespace
{
	//原版 mChallengeRecords 只有 100 项。单独按玩家、Mod 和关卡标识保存。
	std::map<std::string, int> gRecords;

	// 旧文件名是散列值，无法从文件名还原原关卡名。只有明确登记的旧名可以定位文件。
	std::vector<std::string> OldLevelIds(const ModMiniGameInfo& game)
	{
		std::vector<std::string> ids;
		auto prefix = game.mModId + ":";
		for (const auto& [key, target] : ModTypeManager::gAliases)
			if (key.first == ModType::GameMode && target == game.mLevelId && key.second.starts_with(prefix))
				ids.push_back(key.second.substr(prefix.size()));
		return ids;
	}

	std::string SelectLevelSaveId(const ModMiniGameInfo& game, int player, const std::string& folder)
	{
		auto exists = [&](const std::string& id) {
			std::string path = folder;
			if (!path.empty() && path.back() != '\\' && path.back() != '/') path += '\\';
			path += "userdata\\fudimo_" + std::to_string(player) + "_" + id + ".dat";
			DWORD flags = GetFileAttributesA(path.c_str());
			return flags != INVALID_FILE_ATTRIBUTES && !(flags & FILE_ATTRIBUTE_DIRECTORY);
		};
		if (exists(game.mSaveId)) return game.mSaveId;
		std::string found;
		for (const auto& old : OldLevelIds(game))
		{
			auto id = ModResourceManager::GameSaveId(game.mModId, old);
			if (!exists(id)) continue;
			// 多份旧存档不能随意覆盖其中一份。
			if (!found.empty()) return game.mSaveId;
			found = id;
		}
		return found.empty() ? game.mSaveId : found;
	}

	std::string GetRecordKey(PlayerInfo* thePlayer, const ModMiniGameInfo& theInfo, const std::string* theLevel = nullptr)
	{
		std::string aKey = std::to_string(thePlayer->mId);
		const char* aDigits = "0123456789ABCDEF";
		for (const auto* aText : { &theInfo.mModId, theLevel ? theLevel : &theInfo.mLevelId })
		{
			aKey += '_';
			for (unsigned char c : *aText)
			{
				aKey += aDigits[c >> 4];
				aKey += aDigits[c & 15];
			}
		}
		return aKey;
	}

	const std::string& GetRecordFile()
	{
		static const std::string aFile = []() -> std::string {
			char aPath[MAX_PATH] = {};
			DWORD aLength = GetEnvironmentVariableA("LOCALAPPDATA", aPath, MAX_PATH);
			if (!aLength || aLength >= MAX_PATH)
			{
				return {};
			}
			std::string aFolder = std::string(aPath) + "\\Fudimo_PVZModLoader";
			CreateDirectoryA(aFolder.c_str(), nullptr);
			return aFolder + "\\MiniGames.ini";
		}();
		return aFile;
	}

	int* Record(PlayerInfo* thePlayer, const ModMiniGameInfo& theInfo, const int* theValue)
	{
		if (!thePlayer) return nullptr;
		std::string aKey = GetRecordKey(thePlayer, theInfo);
		auto [it, inserted] = gRecords.try_emplace(aKey);
		int& aRecord = it->second;
		if (theValue)
		{
			aRecord = *theValue;
			if (!GetRecordFile().empty() &&
				!WritePrivateProfileStringA("Won", aKey.c_str(), std::to_string(aRecord).c_str(), GetRecordFile().c_str()))
				OutputDebugStringA("Fudimo: could not save MiniGames.ini\n");
		}
		else if (inserted && !GetRecordFile().empty())
		{
			aRecord = (int)GetPrivateProfileIntA("Won", aKey.c_str(), -1, GetRecordFile().c_str());
			if (aRecord < 0)
			{
				aRecord = 0;
				for (const auto& old : OldLevelIds(theInfo))
				{
					int value = (int)GetPrivateProfileIntA("Won", GetRecordKey(thePlayer, theInfo, &old).c_str(), 0, GetRecordFile().c_str());
					aRecord = (std::max)(aRecord, value);
				}
			}
		}
		return &aRecord;
	}

	// 1051 在这两处调用 Board::AddCoin 前，都可能把第 48 个原版奖杯换成金向日葵。
	// 新关卡不占原版奖杯名额。是否已经通关仍由 HasBeatenChallenge 判断。
	void __stdcall PrepareLevelAward(Register& reg)
	{
		auto aInfo = GetGame((Board*)reg.ecx);
		if (!aInfo || aInfo->mGameMode < NUM_GAME_MODES) return;
		auto& aType = *(CoinType*)(reg.esp + 8);
		if (aType == COIN_AWARD_GOLD_SUNFLOWER) aType = COIN_TROPHY;
	}

	void SpawnLevelAward(Board* theBoard)
	{
		// Update 也可能已经在指定格子生成了奖励。否则沿用原版小游戏的中心格。
		if (theBoard->mLevelAwardSpawned || theBoard->mLevelComplete) return;
		auto aMap = ActiveMap(theBoard);
		int aCol = aMap ? (std::min)(4, aMap->GetColumns() - 1) : 4;
		int aRow = aMap ? (std::min)(2, aMap->GetRows() - 1) : 2;
		theBoard->mChallenge->SpawnLevelAward(aCol, aRow);
	}

	void FinishGame(LawnApp* theApp)
	{
		if (gGame.mWon) return;
		gGame.mWon = true;
		if (theApp->mBoard == BoardEvents::gBoard) BoardEvents::gWon = true;
		// 不覆盖 Mod 记录的更高分数。
		int* aRecord = Record(theApp->mPlayerInfo, *gGame.mInfo, nullptr);
		const int aWon = 1;
		if (aRecord && !*aRecord) Record(theApp->mPlayerInfo, *gGame.mInfo, &aWon);
		// 跳过原版的解锁和计分后，仍须保存拾取奖励及回收推车所得的金币。
		theApp->WriteCurrentUserConfig();
	}

	bool CanSaveMiniGame(Board* theBoard)
	{
		// 奖励未领取时可续关，拾取后则由原版结清剩余掉落物和推车。
		return !gGame.mWon && (gGame.mStarted || theBoard->mLevelAwardSpawned);
	}

	void SetAllowedZombies(Board* theBoard, const ModMiniGameInfo& theInfo)
	{
		if (theInfo.mZombieTypes.empty())
		{
			return;
		}
		memset(theBoard->mZombieAllowed, 0, sizeof(theBoard->mZombieAllowed));
		std::vector<unsigned char>* aExtra = nullptr;
		if (NUM_ZOMBIE_TYPES + gModManager->getINewZombies().size() > sizeof(theBoard->mZombieAllowed))
		{
			aExtra = &NewZombieManager::GetExtraZombieAllowed(theBoard);
			std::fill(aExtra->begin(), aExtra->end(), 0);
		}
		for (int aType : theInfo.mZombieTypes)
		{
			if (aType < (int)sizeof(theBoard->mZombieAllowed))
			{
				theBoard->mZombieAllowed[aType] = true;
			}
			else if (aExtra && aType - sizeof(theBoard->mZombieAllowed) < aExtra->size())
			{
				(*aExtra)[aType - sizeof(theBoard->mZombieAllowed)] = 1;
			}
		}
	}

	void PrepareWaves(Board* theBoard, const ModMiniGameInfo& theInfo)
	{
		if (theInfo.mWaveCount)
		{
			theBoard->mNumWaves = theInfo.mWaveCount;
		}
		SetAllowedZombies(theBoard, theInfo);
		//全是高费僵尸时，原版第一波可能没有合法候选。生成后再按名单替换保底项。
		if (!theInfo.mZombieTypes.empty())
		{
			theBoard->mZombieAllowed[ZOMBIE_NORMAL] = true;
		}
	}

	void FinishWaves(Board* theBoard, const ModMiniGameInfo* theInfo)
	{
		if (!theInfo && (theBoard != BoardEvents::gBoard || (ModEventManager::gBoardEvents.empty() && !ModEventManager::Listening(ModEventKind::Board)))) return;
		if (theBoard->mNumWaves < 0 || theBoard->mNumWaves > MAX_ZOMBIE_WAVES) return;
		static const std::vector<int> anEmptyPool;
		const auto& aPool = theInfo ? theInfo->mZombieTypes : anEmptyPool;
		if (theInfo) SetAllowedZombies(theBoard, *theInfo);
		int aTypeCount = NUM_ZOMBIE_TYPES + (int)gModManager->getINewZombies().size();
		for (int i = 0; i < theBoard->mNumWaves; i++)
		{
			MiniGameWave aWave = {};
			ZombieType* aList = theBoard->mZombiesInWave[i];
			for (int j = 0; j < MAX_ZOMBIES_IN_WAVE && aList[j] != ZOMBIE_INVALID; j++)
			{
				ZombieType aType = aList[j];
				if (!aPool.empty() && std::find(aPool.begin(), aPool.end(), (int)aType) == aPool.end())
				{
					aType = (ZombieType)aPool[(i + j) % aPool.size()];
				}
				aWave.Add(aType);
			}
			BoardEventContext aStep{ .mStage = BoardEventStage::EditWaveBegin, .mWave = i, .mZombies = &aWave };
			bool aHandled = EventStages::Dispatch(theBoard, aStep);
			if (!aHandled && theInfo && theInfo->mMiniGame)
				theInfo->mMiniGame->PickZombieWave(theBoard, i, aWave);
			aStep.mStage = BoardEventStage::EditWaveAfterGame;
			if (!aHandled && !EventStages::Dispatch(theBoard, aStep))
				BoardEvents::Dispatch(theBoard, [&](IBoardEvent* e) {
				aWave.mCount = std::clamp(aWave.mCount, 0, (int)MAX_ZOMBIES_IN_WAVE);
				e->PickZombieWave(theBoard, i, aWave);
				});
			int aCount = 0;
			for (int j = 0; j < aWave.mCount && j < MAX_ZOMBIES_IN_WAVE; j++)
			{
				if (aWave.mZombies[j] >= 0 && aWave.mZombies[j] < aTypeCount)
				{
					aList[aCount++] = aWave.mZombies[j];
				}
			}
			std::fill(aList + aCount, aList + MAX_ZOMBIES_IN_WAVE, ZOMBIE_INVALID);
		}
	}

	bool HasConveyor(Board* theBoard, const ModMiniGameInfo& theInfo)
	{
		if (theInfo.mConveyorBelt >= 0)
		{
			return theInfo.mConveyorBelt == 1;
		}
		return theBoard->HasConveyorBeltSeedBank();
	}

	void ApplySettings(Board* theBoard, const ModMiniGameInfo& theInfo)
	{
		if (theInfo.mStartingSun >= 0)
		{
			theBoard->mSunMoney = theInfo.mStartingSun;
		}
		const auto& aSettings = theInfo.mSettings;
		Challenge* aChallenge = theBoard->mChallenge;
		if (aSettings.mShowShovel >= 0) theBoard->mShowShovel = aSettings.mShowShovel != 0;
		if (aSettings.mShowBowlingLine >= 0) aChallenge->mShowBowlingLine = aSettings.mShowBowlingLine != 0;
		if (aSettings.mSunCountDown >= 0) theBoard->mSunCountDown = aSettings.mSunCountDown;
		if (aSettings.mMaxSunPlants >= 0) theBoard->mMaxSunPlants = aSettings.mMaxSunPlants;
		if (aSettings.mChallengeScore >= 0) aChallenge->mChallengeScore = aSettings.mChallengeScore;
		if (aSettings.mChallengeStateCounter >= 0) aChallenge->mChallengeStateCounter = aSettings.mChallengeStateCounter;
		if (aSettings.mFirstWaveDelay > 0)
		{
			theBoard->mZombieCountDown = theBoard->mZombieCountDownStart = aSettings.mFirstWaveDelay;
		}
		if (aSettings.mChallengeState >= 0) aChallenge->mChallengeState = (ChallengeState)aSettings.mChallengeState;
		if (aSettings.mConveyorBeltCounter >= 0) aChallenge->mConveyorBeltCounter = aSettings.mConveyorBeltCounter;
		if (aSettings.mLastConveyorSeedType >= 0) aChallenge->mLastConveyorSeedType = (SeedType)aSettings.mLastConveyorSeedType;
		if (aSettings.mSlotMachineRollCount >= 0) aChallenge->mSlotMachineRollCount = aSettings.mSlotMachineRollCount;
		if (aSettings.mScaryPotterPots >= 0) aChallenge->mScaryPotterPots = aSettings.mScaryPotterPots;
		if (aSettings.mRainCounter >= 0) aChallenge->mRainCounter = aSettings.mRainCounter;
		if (aSettings.mFogBlownCountDown >= 0) theBoard->mFogBlownCountDown = aSettings.mFogBlownCountDown;
		if (aSettings.mRiseFromGraveCounter >= 0) theBoard->mRiseFromGraveCounter = aSettings.mRiseFromGraveCounter;
		if (aSettings.mTimeStopCounter >= 0) theBoard->mTimeStopCounter = aSettings.mTimeStopCounter;
		if (aSettings.mNumSunsFallen >= 0) theBoard->mNumSunsFallen = aSettings.mNumSunsFallen;
		if (aSettings.mMustacheMode >= 0) theBoard->mMustacheMode = aSettings.mMustacheMode != 0;
		if (aSettings.mSuperMowerMode >= 0) theBoard->mSuperMowerMode = aSettings.mSuperMowerMode != 0;
		if (aSettings.mFutureMode >= 0) theBoard->mFutureMode = aSettings.mFutureMode != 0;
		if (aSettings.mPinataMode >= 0) theBoard->mPinataMode = aSettings.mPinataMode != 0;
		if (aSettings.mDanceMode >= 0) theBoard->mDanceMode = aSettings.mDanceMode != 0;
		if (aSettings.mDaisyMode >= 0) theBoard->mDaisyMode = aSettings.mDaisyMode != 0;
		if (aSettings.mSukhbirMode >= 0) theBoard->mSukhbirMode = aSettings.mSukhbirMode != 0;
	}

	// 固定卡组不能丢卡。传送带的 mSeedTypes 是出卡顺序，只有显式指定更多槽时才扩大传送带。
	int SeedSlotCount(Board* theBoard, const ModMiniGameInfo& theInfo)
	{
		if (gGame.mStarted && SeedBankPages::Paged(theBoard->mSeedBank))
			return theBoard->mSeedBank->mNumPackets;
		int aCount = theInfo.mSettings.mSeedSlots;
		if (!theInfo.mSeedTypes.empty() || theInfo.mConveyorBelt == 1)
		{
			int aDefault = HasConveyor(theBoard, theInfo) ? SEEDBANK_MAX : (int)theInfo.mSeedTypes.size();
			if (aCount <= SEEDBANK_MAX || aCount < aDefault) aCount = aDefault;
		}
		if (aCount <= SEEDBANK_MAX) return aCount;
		if (gGame.mSeedBankAllocationFailed || !theBoard->mSeedBank) return SEEDBANK_MAX;
		if (SeedBankPages::Prepare(theBoard, aCount)) return aCount;

		// 不能把尚未分配的槽数交给原版的内嵌数组循环，也不要在同一局反复尝试分配。
		gGame.mSeedBankAllocationFailed = true;
		gModManager->getLogger().Log(LogLevel::WARNING, "无法分配 %d 个卡槽，本局使用原版 10 槽", aCount);
		return SEEDBANK_MAX;
	}

	void SetLevelData(Board* theBoard, const ModMiniGameInfo& theInfo)
	{
		ApplySettings(theBoard, theInfo);
		SeedBank* aBank = theBoard->mSeedBank;
		bool aDefaultCards = theInfo.mSettings.mChooseSeeds == 0 && theInfo.mSettings.mSeedSlots > SEEDBANK_MAX;
		if (!aBank || (theInfo.mSeedTypes.empty() && theInfo.mConveyorBelt != 1 && !aDefaultCards))
		{
			return;
		}
		bool aConveyor = HasConveyor(theBoard, theInfo);
		aBank->mNumPackets = SeedSlotCount(theBoard, theInfo);
		aBank->UpdateWidth();
		if (aConveyor && theInfo.mSettings.mConveyorBeltCounter < 0)
		{
			theBoard->mChallenge->mConveyorBeltCounter = 0;
		}
		for (int i = 0; i < aBank->mNumPackets; i++)
		{
			auto p = SeedBankPages::Packet(aBank, i);
			if (!aConveyor && i < (int)theInfo.mSeedTypes.size())
				p->SetPacketType((SeedType)theInfo.mSeedTypes[i]);
			else if (!aConveyor && theInfo.mSeedTypes.empty() && i < SEED_IMITATER)
				p->SetPacketType((SeedType)i);
			else
				p->mPacketType = p->mImitaterType = SEED_NONE;
		}
	}

	void UpdateConveyor(Board* theBoard, const ModMiniGameInfo& theInfo)
	{
		SeedBank* aBank = theBoard->mSeedBank;
		if (!aBank || theBoard->mLevelAwardSpawned || !gGame.mStarted)
		{
			return;
		}
		aBank->UpdateConveyorBelt();
		int& aCounter = theBoard->mChallenge->mConveyorBeltCounter;
		if (aCounter > 0) aCounter--;
		if (aCounter > 0 || aBank->GetNumSeedsOnConveyorBelt() >= aBank->mNumPackets)
		{
			return;
		}
		const auto& aSeeds = theInfo.mSeedTypes;
		SeedType aType = aSeeds.empty() ? SEED_PEASHOOTER : (SeedType)aSeeds[gGame.mSeedIndex];
		if (!aSeeds.empty())
		{
			gGame.mSeedIndex = (gGame.mSeedIndex + 1) % (int)aSeeds.size();
		}
		int aDelay = theInfo.mSettings.mConveyorDelay > 0 ? theInfo.mSettings.mConveyorDelay : 400;
		if (theInfo.mMiniGame)
		{
			aType = theInfo.mMiniGame->PickConveyorSeed(theBoard, aType, aDelay);
		}
		aCounter = aDelay > 0 ? aDelay : 1;
		if (ModResourceManager::IsValidMiniGameSeed(aType))
		{
			aBank->AddSeed(aType);
			theBoard->mChallenge->mLastConveyorSeedType = aType;
		}
	}

	bool SyncLevelId(SaveGameContext* theSave, const std::string& theId, const std::string* theModId = nullptr)
	{
		int aLength = (int)theId.size();
		theSave->SyncInt(aLength);
		if (theSave->mFailed || aLength < 0 ||
			(aLength != (int)theId.size() && (!theModId || aLength > MAX_SYNCED_MOD_ID_SIZE))) return false;
		if (!aLength) return theId.empty();
		std::string aText = theId;
		aText.resize(aLength);
		theSave->SyncBytes(aText.data(), aLength);
		if (theSave->mFailed || aText.find('\0') != std::string::npos) return false;
		if (aText == theId) return true;
		return theModId && theSave->mReading &&
			ModTypeManager::ResolveSaveId(ModType::GameMode, *theModId, aText) == theId;
	}

	//卡槽、鼠标拿起的卡和传送带记录中也含有本次启动分配的类型编号。
	void SyncSeedRanges(SaveGameContext* theSave)
	{
		auto& aMods = gModManager->getMods();
		int aCount = (int)aMods.size();
		theSave->SyncInt(aCount);
		if (aCount < 0 || aCount > MAX_SYNCED_MOD_COUNT)
		{
			theSave->mFailed = true;
			return;
		}
		for (int i = 0; i < aCount && !theSave->mFailed; i++)
		{
			ModInformation* aMod;
			if (theSave->mReading)
			{
				std::string aModId;
				if (!SyncReadModId(theSave, aModId) || theSave->mFailed) return;
				aMod = gModManager->getModInformation(aModId.c_str());
			}
			else
			{
				aMod = &aMods[i];
				if (aMod->mModId.size() > MAX_SYNCED_MOD_ID_SIZE || !SyncLevelId(theSave, aMod->mModId))
				{
					theSave->mFailed = true;
					return;
				}
			}
			auto SyncRange = [&](int ModInformation::*theStart, int ModInformation::*theCount) {
				int aStart = aMod ? aMod->*theStart : 0;
				int aCount = aMod ? aMod->*theCount : 0;
				int aSavedStart = aStart;
				int aSavedCount = aCount;
				theSave->SyncInt(aSavedStart);
				theSave->SyncInt(aSavedCount);
				if (aSavedCount == 0) return;
				if (aSavedCount < 0 || aSavedStart <= SEED_ZOMBIE_IMP || aSavedStart > INT_MAX - aSavedCount)
				{
					theSave->mFailed = true;
					return;
				}
				if (theSave->mReading)
				{
					gLoad.mSeedRanges.push_back({ aSavedStart, aStart, (std::min)(aCount, aSavedCount) });
				}
			};
			SyncRange(&ModInformation::mNewPlantStartType, &ModInformation::mNewPlantCount);
			if (theSave->mFailed) return;
			SyncRange(&ModInformation::mNewSpecialSeedCardStartType, &ModInformation::mNewSpecialSeedCardCount);
		}
	}

	constexpr int MG01 = 0x3130474D, MG02 = 0x3230474D, MG03 = 0x3330474D, MG04 = 0x3430474D;
	constexpr int MG05 = 0x3530474D;

	void SyncMapFloat(SaveGameContext* save, float& value)
	{
		int bits;
		static_assert(sizeof(bits) == sizeof(value));
		std::memcpy(&bits, &value, sizeof(bits));
		save->SyncInt(bits);
		std::memcpy(&value, &bits, sizeof(value));
		if (!std::isfinite(value)) save->mFailed = true;
	}

	// MG02～04 的两次间隔是 int，不能把旧档的整数位模式解释成 float。
	void SyncPick(SaveGameContext* save, TodSmoothArray& pick, bool extended)
	{
		if (extended)
		{
			save->SyncInt(pick.mItem);
			SyncMapFloat(save, pick.mWeight);
			SyncMapFloat(save, pick.mLastPicked);
			SyncMapFloat(save, pick.mSecondLastPicked);
		}
		else
		{
			int last = pick.mLastPicked >= (float)INT_MAX ? INT_MAX : (int)pick.mLastPicked;
			int second = pick.mSecondLastPicked >= (float)INT_MAX ? INT_MAX : (int)pick.mSecondLastPicked;
			save->SyncInt(last);
			save->SyncInt(second);
			pick.mLastPicked = (float)last;
			pick.mSecondLastPicked = (float)second;
		}
		if (pick.mLastPicked < 0 || pick.mSecondLastPicked < 0) save->mFailed = true;
	}

	// MG05 只写原版数组外的格子。尺寸已和关卡定义比对，不以存档中的任意长度分配内存。
	void SyncVisuals(SaveGameContext* save, MiniGameMap& map)
	{
		int present = !map.mVisuals.empty();
		save->SyncInt(present);
		if (present != 0 && present != 1) save->mFailed = true;
		if (save->mFailed || !present) return;
		for (int y = 0; y <= map.GetRows() && !save->mFailed; ++y)
			for (int x = 0; x < map.GetColumns() && !save->mFailed; ++x)
			{
				if (x < MAX_GRID_SIZE_X && y < MAX_GRID_SIZE_Y) continue;
				auto& cell = map.Visual(x, y);
				if (y < map.GetRows())
				{
					save->SyncInt(cell.mLook);
					save->SyncInt(cell.mOffset[0]);
					save->SyncInt(cell.mOffset[1]);
				}
				if (x >= MAX_GRID_SIZE_X || y > MAX_GRID_SIZE_Y) save->SyncInt(cell.mFog);
			}
	}

	// 非默认倍率使用 MG04，在原有地图数据前记录地形格式和倍率。先恢复倍率再校验镜头边界。
	void SyncMap(SaveGameContext* save, const ModMiniGameInfo& info, int format)
	{
		if (!info.mMap.Enabled() || save->mFailed) return;
		auto& map = save->mReading ? gLoad.mMap : gGame.mMap;
		if (save->mReading) map = info.mMap;
		const bool extended = format == MG05;
		if (format == MG04 || extended)
		{
			format = map.HasRelief() ? MG03 : MG02;
			save->SyncInt(format);
			float zoom = map.GetZoom();
			SyncMapFloat(save, zoom);
			if (save->mFailed || (format != MG03 && (format != MG02 || info.mMap.HasRelief())) ||
				!std::isfinite(zoom) || zoom < 0.1f || zoom > 4.0f)
			{
				save->mFailed = true;
				return;
			}
			if (save->mReading) map.SetZoom(zoom, map.mViewX, map.mViewY);
		}
		bool relief = format == MG03;
		int version = map.mVersion, cols = map.GetColumns(), rows = map.GetRows();
		int x = map.GetCameraX(), y = map.GetCameraY();
		save->SyncInt(version);
		save->SyncInt(cols);
		save->SyncInt(rows);
		save->SyncInt(x);
		save->SyncInt(y);
		if (save->mFailed || version != info.mMap.mVersion || cols != info.mMap.GetColumns() ||
			rows != info.mMap.GetRows() || x < 0 || x > map.MaxX() || y < 0)
		{
			save->mFailed = true;
			return;
		}
		for (int row = 0; row < rows && !save->mFailed; row++)
		{
			SyncPick(save, map.mPicks[row], extended);
			if (extended)
			{
				map.mHasRowFields = true;
				int type = map.mRowTypes[row];
				if (!TypeSave::Sync(save, ModType::PlantRow, NewTerrainManager::FIRST_ROW, type)) save->mFailed = true;
				else if (save->mReading)
				{
					if (type < 0 && HasWarning::Cleaning()) type = info.mMap.mRowTypes[row];
					if (!map.SetRow(row, (PlantRowType)type, true)) save->mFailed = true;
				}
				if (row >= MAX_GRID_SIZE_Y)
				{
					int id = map.IceParticle(row);
					save->SyncInt(id);
					map.IceParticle(row) = (ParticleSystemID)id;
				}
			}
			if (row >= MAX_GRID_SIZE_Y)
			{
				save->SyncInt(map.mMowered[row]);
				save->SyncInt(map.IceTimer(row));
				save->SyncInt(map.IceMinX(row));
				if (map.IceTimer(row) < 0 || map.IceMinX(row) < -4096 || map.IceMinX(row) > map.RightEdge())
					save->mFailed = true;
				for (int i = 0; i < 12 && !save->mFailed; i++)
				{
					auto& id = map.mFwoosh[row * 12 + i];
					int value = id;
					save->SyncInt(value);
					id = (ReanimationID)value;
				}
			}
			for (int col = 0; col < cols && !save->mFailed; col++)
			{
				auto tile = map.Tile(col, row);
				int ground = tile.mGround;
				int plant = tile.mCanPlant;
				save->SyncInt(tile.mType);
				if (!TypeSave::Sync(save, ModType::GridSquare, NewTerrainManager::FIRST_SQUARE, ground))
					save->mFailed = true;
				if (ground < 0 && HasWarning::Cleaning()) ground = info.mMap.Tile(col, row).mGround;
				save->SyncInt(plant);
				if (relief)
				{
					save->SyncInt(tile.mGroundHeight);
					save->SyncInt(tile.mSlopeHeight);
				}
				tile.mGround = (GridSquareType)ground;
				tile.mCanPlant = plant != 0;
				if (plant < 0 || plant > 1 || !MiniGameMap::Valid(tile)) save->mFailed = true;
				else if (save->mReading && !save->mFailed) map.RestoreTile(col, row, tile);
			}
		}
		if (relief && !save->mFailed)
		{
			if (save->mReading) map.MeasureTerrain();
			int count = (int)map.mLaunchHeights.size();
			save->SyncInt(count);
			if (save->mFailed || count < 0 || count > DATA_ARRAY_MAX_SIZE)
			{
				save->mFailed = true;
				return;
			}
			if (save->mReading) map.mLaunchHeights.resize(count);
			for (auto& height : map.mLaunchHeights)
			{
				save->SyncInt(height);
				if (height < -196608 || height > 65536) save->mFailed = true;
				if (save->mFailed) break;
			}
		}
		if (!map.HasLane()) save->mFailed = true;
		if (extended && !save->mFailed) SyncVisuals(save, map);
		if (y > map.MaxY()) save->mFailed = true;
		if (!save->mFailed) map.SetCamera(x, y);
	}

}

void MiniGameManager::SyncGame(SaveGameContext* theSave, Board* theBoard)
{
	const bool aReading = theSave->mReading;
	if (!NewGameObjectManager::Sync(theSave, theBoard) || !NewTerrainManager::SyncNative(theSave, theBoard) ||
		!NewSceneManager::Sync(theSave, theBoard) || !NewCrazyDaveManager::Sync(theSave, theBoard))
	{
		theSave->mFailed = true;
		return;
	}
	const auto* aInfo = aReading ? gLoad.mInfo : GetGame(theBoard);
	if (!aInfo || theSave->mFailed) return;
	if (aReading && gLoad.mBoard != theBoard)
	{
		theSave->mFailed = true;
		return;
	}

	//MG01 位于原版 Board 数据之前。先验证关卡和玩法格式，避免把别的关卡读进当前场地。
	const auto& aMap = aReading ? aInfo->mMap : gGame.mMap;
	const int aFormat = !aMap.Enabled() ? MG01 : aMap.HasRelief() ? MG03 : MG02;
	int aMagic = aMap.Enabled() && aMap.GetZoom() != 1 ? MG04 : aFormat;
	if (aMap.Enabled() && (aMap.mHasRowFields || aMap.HasIceParticles() || !aMap.mVisuals.empty() || aMap.mRowTypes != aInfo->mMap.mRowTypes))
		aMagic = MG05;
	// 保持旧 MG01 字段布局。关卡身份只依赖稳定标识，不写入本次注册的 GameMode。
	int aTemplate = aInfo->mLegacyTemplate;
	int aVersion = aInfo->mSaveVersion;
	int aHasSave = aInfo->mSave != nullptr;
	int aSeedIndex = gGame.mSeedIndex;
	int aBackground = gGame.mNativeBackground;
	theSave->SyncInt(aMagic);
	theSave->SyncInt(aTemplate);
	theSave->SyncInt(aVersion);
	theSave->SyncInt(aHasSave);
	theSave->SyncInt(aSeedIndex);
	theSave->SyncInt(aBackground);
	// 初始地图为平地的关卡也可能通过 SetTile 在运行时创建高地。
	const bool validFormat = aMagic == aFormat || (aFormat == MG02 && aMagic == MG03) ||
		(aMap.Enabled() && (aMagic == MG04 || aMagic == MG05));
	// 旧版仅传定义的关卡写入版本 0。迁移到默认版本 1 时，两边都没有玩法数据才兼容。
	const bool legacyDefinition = aReading && aVersion == 0 && aInfo->mSaveVersion == 1 && !aHasSave && !aInfo->mSave;
	if (theSave->mFailed || !validFormat || aTemplate != aInfo->mLegacyTemplate ||
		(aVersion != aInfo->mSaveVersion && !legacyDefinition) ||
		aHasSave != (aInfo->mSave != nullptr) || aSeedIndex < 0 ||
		aBackground < BACKGROUND_1_DAY || aBackground > BACKGROUND_TREEOFWISDOM ||
		(aSeedIndex && (size_t)aSeedIndex >= aInfo->mSeedTypes.size()) ||
		!SyncLevelId(theSave, aInfo->mModId) || !SyncLevelId(theSave, aInfo->mLevelId, &aInfo->mModId))
	{
		theSave->mFailed = true;
		return;
	}
	if (aReading)
	{
		gLoad.mSeedIndex = aSeedIndex;
		gLoad.mNativeBackground = aBackground;
	}
	SyncMap(theSave, *aInfo, aMagic);
	if (theSave->mFailed) return;
	SyncSeedRanges(theSave);
	if (aReading) BoardTypeSave::SetLegacySeeds(gLoad.mSeedRanges);
	auto aSave = aInfo->mSave;
	if (!aSave || theSave->mFailed) return;

	int aSize = 0;
	uint8_t* aData = nullptr;
	if (!aReading)
	{
		aSave->SavingData(aData, aSize, theBoard, gModManager->getIExtraClass());
	}
	theSave->SyncInt(aSize);
	if (aSize < 0 || aSize > MAX_SYNCED_OBJECT_SAVE_SIZE || (!aReading && aSize && !aData))
	{
		theSave->mFailed = true;
	}
	if (!theSave->mFailed && aSize)
	{
		if (aReading)
		{
			const auto& aBuffer = theSave->mBuffer;
			//SyncBytes 会再读一次块长度。
			if (aBuffer.mReadBitPos < 0 || aBuffer.mDataBitSize < aBuffer.mReadBitPos ||
				(aBuffer.mDataBitSize - aBuffer.mReadBitPos) / 8 < aSize + 4)
			{
				theSave->mFailed = true;
				return;
			}
			gLoad.mData.resize(aSize);
			aData = gLoad.mData.data();
		}
		theSave->SyncBytes(aData, aSize);
	}
	if (!aReading && aData) aSave->SavingDataFree(aData);
}

// 底图、门洞和门框共用地图坐标。门洞在 DrawBackdrop 内，缩放时已套用镜头。
// 门框由后续的 RENDER_ITEM_DOOR_MASK 单独绘制，须在这里补上同一变换。
template<class Draw>
static bool DrawSceneLayer(Board* b, MiniGameMap* map, Sexy::Graphics* g, Draw draw)
{
	auto previous = gMapGraphics;
	g->PushState();
	if (map)
	{
		if (previous == g)
		{
			g->mTransX += map->mViewX;
			g->mTransY += map->mViewY;
		}
		else
		{
			PrepareMapTerrain(g, *map);
			BeginMapView(g, MapViewTransform(b, *map));
		}
	}
	bool drawn = draw();
	gMapGraphics = previous;
	g->PopState();
	return drawn;
}

bool MiniGameManager::DrawMapBackdrop(Board* theBoard, Sexy::Graphics* g)
{
	auto map = ActiveMap(theBoard);
	if (!map || !g) return false;

	auto draw = [&](auto source, int version) {
		if (!source || source->GetVTableVersion() < version) return false;
		return DrawSceneLayer(theBoard, map, g, [&]() {
			return source->DrawMapBackdrop(theBoard, map, g);
		});
	};
	return draw(gGame.mInfo->mMapCallbacks, 6) || draw(gGame.mInfo->mMapBackground, 5);
}

bool MiniGameManager::DrawHouseDoor(Board* theBoard, Sexy::Graphics* g, bool theTop)
{
	if (!theBoard || !g) return false;
	auto map = ActiveMap(theBoard);
	auto info = GetGame(theBoard);
	auto game = info ? info->mMiniGame : nullptr;
	if (game && game->GetVTableVersion() >= 7)
	{
		if (DrawSceneLayer(theBoard, map, g, [&]() {
			return theTop ? game->DrawHouseDoorTop(theBoard, map, g) :
				game->DrawHouseDoorBottom(theBoard, map, g);
		})) return true;
	}

	// 按实际背景查找，不把昼夜或水池等地形规则当成门的美术资源。
	auto background = ModResourceManager::GetBackground(theBoard->mBackground);
	if (background && background->GetVTableVersion() >= 6)
	{
		return DrawSceneLayer(theBoard, map, g, [&]() {
			if (theTop) background->DrawHouseDoorTop(theBoard, map, g);
			else background->DrawHouseDoorBottom(theBoard, map, g);
			return true;
		});
	}
	// 旧版新增背景也默认无门。使用原版背景的自定义地图同样不能套用固定坐标的门。
	return map || background;
}

MiniGameMap* MiniGameManager::GetBoardMap(Board* theBoard)
{
	return ActiveMap(theBoard);
}

void MiniGameManager::PlaceLevelAward(Coin* theCoin)
{
	auto aMap = ActiveMap(theCoin->mBoard);
	if (!aMap || !theCoin->mBoard->mLevelAwardSpawned || theCoin->mCoinMotion != COIN_MOTION_COIN) return;

	// 原版按固定的 80 像素列宽生成奖励。自定义胜利没有最后一只僵尸作为落点，
	// 放在当前视口中央。正常打完最后一波时，只移动落在视口之外的奖励。
	int aLeft = aMap->mViewX + aMap->GetCameraX();
	int aTop = aMap->mViewY + aMap->GetCameraY();
	int aWidth = aMap->GetVisibleWidth();
	int aHeight = aMap->GetVisibleHeight();
	if (gGame.mStarted && theCoin->mPosX >= aLeft && theCoin->mPosX + theCoin->mWidth <= aLeft + aWidth &&
		theCoin->mGroundY >= aTop && theCoin->mGroundY + theCoin->mHeight <= aTop + aHeight) return;

	int aDrop = std::clamp(theCoin->mGroundY - (int)theCoin->mPosY, 0, aHeight / 2);
	theCoin->mPosX = (float)(aLeft + (aWidth - theCoin->mWidth) / 2);
	theCoin->mGroundY = aTop + (aHeight - theCoin->mHeight) / 2;
	theCoin->mPosY = (float)(theCoin->mGroundY - aDrop);
}

const MiniGameMap* MiniGameManager::GetCurrentMap(int theBackground)
{
	if (!gGame.mInfo || gGame.mInfo->mBackground != theBackground) return nullptr;
	return gGame.mMap.Enabled() ? &gGame.mMap : nullptr;
}

// 普通植物和特殊卡共用场景、小游戏和关卡事件的种植限制。
PlantingReason MiniGameManager::GetPlantingReason(Board* theBoard, int theGridX, int theGridY, SeedType theType)
{
	if (NewCrazyDaveManager::BlockPlant(theBoard, theGridX, theGridY, theType)) return PLANTING_NOT_HERE;
	auto map = ActiveMap(theBoard);
	if (map && (!map->Contains(theGridX, theGridY) || !map->Tile(theGridX, theGridY).mCanPlant)) return PLANTING_NOT_HERE;
	if (!NewTerrainManager::CanPlant(theBoard, map, theGridX, theGridY, theType)) return PLANTING_NOT_HERE;
	const auto* aInfo = GetGame(theBoard);
	if (aInfo && aInfo->mMiniGame && !aInfo->mMiniGame->CanPlantAt(theBoard, theGridX, theGridY, theType)) return PLANTING_NOT_HERE;
	if (theBoard == BoardEvents::gBoard && ModEventManager::Consumed([=](IBoardEvent* e) {
		return !e->CanPlantAt(theBoard, theGridX, theGridY, theType);
		})) return PLANTING_NOT_HERE;
	return NewTerrainManager::CheckPlanting(theBoard, theGridX, theGridY, theType);
}

int MiniGameManager::GetCurrentMiniGame(Board* theBoard)
{
	const auto* aInfo = GetGame(theBoard);
	return aInfo ? aInfo->mGameMode : -1;
}

int* MiniGameManager::GameRecord(PlayerInfo* thePlayer, int theIndex, const int* theValue)
{
	const auto& aGames = ModResourceManager::GetMiniGames();
	if ((size_t)theIndex >= aGames.size()) return nullptr;
	return Record(thePlayer, aGames[theIndex], theValue);
}

bool MiniGameManager::HasBeaten(LawnApp* theApp, int theIndex)
{
	auto aRecord = theApp ? GameRecord(theApp->mPlayerInfo, theIndex, nullptr) : nullptr;
	return aRecord && *aRecord != 0;
}

void MiniGameManager::StartGame(LawnApp* theApp, int theIndex)
{
	const auto& aGames = ModResourceManager::GetMiniGames();
	if (!theApp || !theApp->mChallengeScreen || (size_t)theIndex >= aGames.size())
	{
		return;
	}
	GameMode aMode = (GameMode)aGames[theIndex].mGameMode;
	GameCalls::KillChallengeScreen(theApp);
	GameCalls::PreNewGame(theApp, aMode, true);
}

namespace
{
	MiniGameState gPreview;
	ModMiniGameInfo gPreviewInfo;
	NewTerrainManager::BoardTerrain gPreviewTerrain;
}

void MiniGameManager::SwapAlmanacMap()
{
	std::swap(gGame, gPreview);
	std::swap(NewTerrainManager::gNative, gPreviewTerrain);
	NewGameObjectManager::SwapAlmanacPool();
}

void MiniGameManager::BindAlmanacMap(Board* board, const MiniGameMap& layout)
{
	NewTerrainManager::gNative = { board };
	NewGameObjectManager::ResetPool(board);
	if (!layout.Enabled()) return;
	gPreviewInfo.mBackground = board->mBackground;
	gPreviewInfo.mMapBackground = ModResourceManager::GetBackground(board->mBackground);
	gPreviewInfo.mGameMode = -1;
	gPreviewInfo.mFlags = MINIGAME_NO_MOWERS;
	gGame.mBoard = board;
	gGame.mInfo = &gPreviewInfo;
	gGame.mMap = layout;
	BindMap(board, false);
}

void MiniGameManager::UpdateAlmanacMap(Board* board)
{
	NewTerrainManager::Dispatch(board, ActiveMap(board));
	NewGameObjectManager::Update(board);
}

void MiniGameManager::ClearAlmanacMap()
{
	// Dispose custom actors while their board, effects and ExtraClass data still exist.
	NewGameObjectManager::ResetPool(nullptr);
	NewTerrainManager::gNative = {};
	gGame = {};
}

#include "BoardEventStages.inl"

INewMiniGame* MiniGameManager::GetStageListener(Board* theBoard)
{
	const auto* aGame = GetGame(theBoard);
	return aGame ? aGame->mMiniGame : nullptr;
}

bool MiniGameManager::NeedsBoardHooks()
{
	return ModEventManager::MaySubscribe(ModEventKind::Board) || AlmanacDemo::HasProviders() || !ModEventManager::gBoardEvents.empty() || !ModConfigManager::gBindings.empty() || BoardSave::HasSaves() ||
		NewTerrainManager::Enabled() || !NewTerrainManager::gReasons.Empty() ||
		NewGameObjectManager::Enabled() || NewTypingCheckManager::Enabled() ||
		NewCrazyDaveManager::Enabled() || NewSceneManager::Enabled() || !gModManager->getINewBackgrounds().empty() ||
		!NewMessageManager::gAdvice.Empty() || !NewMessageManager::gStyles.Empty();
}

bool MiniGameManager::InitHooks()
{
	bool aSuccess = true;
	auto Install = [&](LPVOID theAddress, HookCallBack theCallback,
		OriginalCodeLocation theLocation = OriginalCodeLocation_Behind) {
		if (aSuccess && HookBegin(theAddress, theCallback, theLocation) != ErrorOk)
		{
			aSuccess = false;
		}
	};

	bool hasPagedBank = false;
	for (const auto& aGame : ModResourceManager::GetMiniGames())
	{
		if (aGame.mSettings.mSeedSlots <= SEEDBANK_MAX && aGame.mSeedTypes.size() <= SEEDBANK_MAX) continue;
		if (!SeedChooserScreenHook::InitBankHooks() || !SeedBankPages::InitHooks()) return false;
		hasPagedBank = true;
		break;
	}
	// A demo can supply its own layout even without registering a mini-game.
	bool hasMap = AlmanacDemo::HasProviders();
	for (const auto& game : ModResourceManager::GetMiniGames())
		if (game.mMap.Enabled()) hasMap = true;
	if (hasMap || ModEventManager::MaySubscribe(ModEventKind::Board) || !ModEventManager::gBoardEvents.empty() || !ModResourceManager::GetMiniGames().empty()) InstallBoardWheel(Install);
	if (hasMap || hasPagedBank) Install((LPVOID)0x4871FC, SeedPacketParticleCreated, OriginalCodeLocation_Front);
	if (hasMap) InstallMapHooks(Install);
	if (!hasMap && NewTerrainManager::Enabled())
		Install((LPVOID)0x4172CC, [](Register& r) {
			NewTerrainManager::Dispatch(*(Board**)(r.ebp + 8), nullptr, *(Sexy::Graphics**)(r.ebp + 12));
		}, OriginalCodeLocation_Front);

	// 原版按 GameMode - 1 访问 PlayerInfo::mChallengeRecords[100]。
	// 新关卡读取独立记录，奖励掉落时尚未写入本次成绩。
	Install((LPVOID)0x454120, [](Register& reg) {
		if (reg.eax >= NUM_GAME_MODES)
		{
			reg.eax = HasBeaten((LawnApp*)reg.ecx, reg.eax - NUM_GAME_MODES);
			reg.eip = Asm_Ret();
		}
		});
	if (!ModResourceManager::GetMiniGames().empty())
	{
		Install((LPVOID)0x424BC8, PrepareLevelAward); // Challenge::SpawnLevelAward
		Install((LPVOID)0x530156, PrepareLevelAward); // Zombie::TrySpawnLevelAward

		// 从奖杯、钱袋弹出的钻石和金币要到第 80 帧才开始收集。提前退出时，
		// 在 CompleteEndLevelSequenceForSaving 检查 mIsBeingCollected 之前交给原版收集和计分。
		Install((LPVOID)0x40C364, [](Register& reg) {
			auto aCoin = (Coin*)reg.edi;
			if (!aCoin->mDead && !aCoin->mIsBeingCollected && aCoin->mCoinMotion == COIN_MOTION_FROM_PRESENT &&
				(aCoin->mType == COIN_GOLD || aCoin->mType == COIN_DIAMOND) &&
				GetGame(aCoin->mBoard) && aCoin->mBoard->mLevelAwardSpawned)
				aCoin->Collect();
			});
	}
	Install((LPVOID)0x452310, [](Register& reg) {
		auto aApp = (LawnApp*)reg.eax;
		if (aApp->mGameMode >= NUM_GAME_MODES)
		{
			// 过关动画中退出时，CompleteEndLevelSequenceForSaving 不经过 CheckForGameEnd。
			auto aBoard = aApp->mBoard;
			if (GetGame(aBoard) && aBoard->mLevelAwardSpawned && aBoard->mBoardFadeOutCounter >= 0)
				FinishGame(aApp);
			reg.eax = false;
			reg.eip = Asm_Ret();
		}
		});

	// 原版水面和反光的条件在 Board::Update / DrawBackdrop 内联。
	// 放在背景映射取值之后，让自定义效果也能用在没有原版水池的场地。
	Install((LPVOID)0x415F88, [](Register& reg) {
		if (NewSceneManager::UpdatePool((Board*)reg.ebp)) reg.eip = 0x41600E;
		});
	Install((LPVOID)0x416545, [](Register& reg) {
		auto b = (Board*)reg.esi;
		if (b->GetPoolEffectType() == POOL_EFFECT_DEFAULT) return;
		auto g = (Sexy::Graphics*)reg.ebp;
		if (DrawSceneLayer(b, ActiveMap(b), g, [=]() { return NewSceneManager::DrawPool(b, g); }))
			reg.eip = 0x41658A;
		});

	// 新开局和重开都由当前 GameMode 绑定场地，不依赖选关界面或重开的调用地址。
	Install((LPVOID)0x40AF90, [](Register& reg) {
		Board* aBoard = *(Board**)(reg.esp + 4);
		if (aBoard->mApp->mBoard != aBoard) return;
		SeedBankPages::Clear();
		BoardEvents::Begin(aBoard);
		NewTerrainManager::gNative = { aBoard };
		gGame = {};
		const auto* aInfo = ModResourceManager::GetMiniGame(aBoard->mApp->mGameMode);
		if (aInfo)
		{
			gGame.mBoard = aBoard;
			gGame.mInfo = aInfo;
		}
		if (EventStages::Dispatch(aBoard, { BoardEventStage::InitializeBegin }))
		{
			reg.eip = Asm_Ret(4);
			return;
		}
		if (!aInfo) return;
		const auto& aSettings = aInfo->mSettings;
		if (aSettings.mBoardRandSeed >= 0) aBoard->mBoardRandSeed = aSettings.mBoardRandSeed;
		if (aSettings.mSurvivalStage >= 0) aBoard->mChallenge->mSurvivalStage = aSettings.mSurvivalStage;
		});

	// PickBackground 按基础地形初始化原版行列和资源，初始化完成后恢复新增类型。
	Install((LPVOID)0x40A635, [](Register& reg) {
		Board* aBoard = (Board*)reg.esi;
		if (const auto* aInfo = GetGame(aBoard))
		{
			aBoard->mBackground = ModResourceManager::GetTerrain(aInfo->mBackground);
			gGame.mNativeBackground = aBoard->mBackground;
		}
		});
	Install((LPVOID)0x40B00D, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		if (EventStages::Dispatch(aBoard, { BoardEventStage::InitializeAfterBackground }))
		{
			reg.eip = 0x40B9B5;
			return;
		}
		const auto* aInfo = GetGame(aBoard);
		// 原版已按地形建立行列。让 Initialize 和后续事件都能读到分配的 BackgroundType。
		if (aInfo && ModResourceManager::GetBackground(aInfo->mBackground))
			aBoard->mBackground = (BackgroundType)aInfo->mBackground;
		if (aInfo)
		{
			gGame.mMap = aInfo->mMap;
			BindMap(aBoard, false);
		}
		auto background = ModResourceManager::GetBackground(aBoard->mBackground);
		if (background && background->GetVTableVersion() >= 7) background->Initialize(aBoard);
		if (aInfo && aInfo->mMiniGame) aInfo->mMiniGame->Initialize(aBoard);
		BoardEvents::Dispatch(aBoard, [=](IBoardEvent* e) { e->Initialize(aBoard); });
		});
	//原版已确定默认波数，尚未进入选怪循环。
	Install((LPVOID)0x4094CB, [](Register& reg) {
		Board* aBoard = (Board*)reg.edi;
		if (EventStages::Dispatch(aBoard, { BoardEventStage::PickZombieWaveAfterCount }))
		{
			reg.eip = 0x40A10A;
			return;
		}
		if (const auto* aInfo = GetGame(aBoard))
		{
			PrepareWaves(aBoard, *aInfo);
		}
		});
	Install((LPVOID)0x40ABF4, [](Register& reg) {
		Board* aBoard = (Board*)reg.edi;
		FinishWaves(aBoard, GetGame(aBoard));
		});
	//原版进度条使用 mNumWaves - 1 作除数。
	Install((LPVOID)0x414270, [](Register& reg) {
		Board* aBoard = (Board*)reg.eax;
		if (GetGame(aBoard) && aBoard->mNumWaves == 1)
		{
			aBoard->mProgressMeterWidth = aBoard->mCurrentWave ? 150 : 0;
			reg.eip = Asm_Ret();
		}
		});

	Install((LPVOID)0x41BE50, [](Register& reg) {
		const auto* aInfo = GetGame((Board*)reg.eax);
		if (aInfo && aInfo->mConveyorBelt >= 0)
		{
			reg.eax = aInfo->mConveyorBelt;
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x40BD30, [](Register& reg) {
		const auto* aInfo = GetGame((Board*)reg.edi);
		if (aInfo && (!aInfo->mSeedTypes.empty() || aInfo->mConveyorBelt == 1 || aInfo->mSettings.mChooseSeeds >= 0 ||
			aInfo->mSettings.mSeedSlots > SEEDBANK_MAX))
		{
			reg.eax = aInfo->mSettings.mChooseSeeds == 1 ||
				(aInfo->mSettings.mChooseSeeds == -1 && aInfo->mSeedTypes.empty() && aInfo->mConveyorBelt != 1);
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x41BEE0, [](Register& reg) {
		Board* aBoard = (Board*)reg.edi;
		const auto* aInfo = GetGame(aBoard);
		if (aInfo && (!aInfo->mSeedTypes.empty() || aInfo->mConveyorBelt == 1 || aInfo->mSettings.mSeedSlots >= 0))
		{
			reg.eax = SeedSlotCount(aBoard, *aInfo);
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x40B9B0, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		if (EventStages::Dispatch(aBoard, { BoardEventStage::InitializeAfterChallenge })) return;
		if (const auto* aInfo = GetGame(aBoard))
		{
			SetLevelData(aBoard, *aInfo);
			if (aInfo->mMiniGame)
			{
				aInfo->mMiniGame->InitLevel(aBoard, aBoard->mChallenge);
			}
		}
		BoardEvents::Dispatch(aBoard, [=](IBoardEvent* e) { e->InitLevel(aBoard, aBoard->mChallenge); });
		}, OriginalCodeLocation_Front);
	Install((LPVOID)0x422CD0, [](Register& reg) {
		Board* aBoard = (*(Challenge**)(reg.esp + 4))->mBoard;
		const auto* aInfo = GetGame(aBoard);
		if (aInfo && (!aInfo->mSeedTypes.empty() || aInfo->mConveyorBelt == 1))
		{
			UpdateConveyor(aBoard, *aInfo);
			reg.eip = Asm_Ret(4);
		}
		});
	Install((LPVOID)0x40BC70, [](Register& reg) {
		const auto* aInfo = GetGame(*(Board**)(reg.esp + 4));
		if (aInfo && (aInfo->mFlags & MINIGAME_NO_MOWERS))
		{
			reg.eip = Asm_Ret(4);
		}
		});
	Install((LPVOID)0x40BE2E, [](Register& reg) {
		Board* aBoard = (Board*)reg.edi;
		if (TakeStartLevel(aBoard, BoardEventStage::StartLevelAfterChallenge))
		{
			// 1051 共用出口 pop edi / je 40BF0B / add esp,1C / ret。
			reg.eflags |= 0x40;
			reg.eip = 0x40BEDD;
			return;
		}
		if (const auto* aInfo = GetGame(aBoard))
		{
			//Challenge::StartLevel 之后再次应用阳光和倒计时。
			ApplySettings(aBoard, *aInfo);
			if (auto map = ActiveMap(aBoard)) FinishMapMowerIntro(aBoard, *map);
			gGame.mStarted = true;
			if (aInfo->mMiniGame)
			{
				aInfo->mMiniGame->StartLevel(aBoard);
			}
		}
		BoardEvents::Start(aBoard);
		});

	Install((LPVOID)0x41C040, [](Register& reg) {
		const auto* aInfo = GetGame((Board*)reg.edx);
		if (aInfo && aInfo->mSettings.mGraveStones >= 0)
		{
			reg.eax = aInfo->mSettings.mGraveStones;
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x41C170, [](Register& reg) {
		const auto* aInfo = GetGame((Board*)reg.edx);
		if (aInfo && aInfo->mSettings.mFog >= 0)
		{
			reg.eax = aInfo->mSettings.mFog;
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x4140E0, [](Register& reg) {
		Board* aBoard = (Board*)reg.edi;
		const auto* aInfo = GetGame(aBoard);
		if (aInfo && aInfo->mSettings.mWaveInterval > 0 && aBoard->mCurrentWave < aBoard->mNumWaves)
		{
			aBoard->mZombieCountDown = aInfo->mSettings.mWaveInterval;
			aBoard->mZombieHealthToNextWave = -1;
		}
		});
	Install((LPVOID)0x409050, [](Register& reg) {
		const auto* aInfo = GetGame((Board*)reg.ecx);
		if (aInfo && aInfo->mSettings.mWavesPerFlag > 0)
		{
			reg.eax = aInfo->mSettings.mWavesPerFlag;
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x409080, [](Register& reg) {
		const auto* aInfo = GetGame((Board*)reg.edx);
		if (aInfo && aInfo->mSettings.mWavesPerFlag > 0)
		{
			reg.eax = (*(int*)(reg.esp + 4) + 1) % aInfo->mSettings.mWavesPerFlag == 0;
			reg.eip = Asm_Ret(4);
		}
		});

	InstallBoardStages(Install);
	// 戴夫仍由原版画，保留标签处理、气泡和“点击继续”。仅替换当前教程的换行调用。
	if (NewCrazyDaveManager::Enabled())
		Install((LPVOID)0x455568, [](Register& reg) {
			if (!NewCrazyDaveManager::HasBubble()) return;
			TodDrawStringWarppedFix(*(Sexy::Graphics**)reg.esp, *(SexyString*)reg.edx, *(Sexy::Rect*)reg.ebx,
				*(Sexy::Font**)(reg.esp + 4), *(Sexy::Color*)reg.esi, *(DrawStringJustification*)(reg.esp + 8));
			reg.eip = 0x45556D;
			});

	//Board::UpdateGame，暂停和选卡期间不推进玩法计时。
	Install((LPVOID)0x415B2F, [](Register& reg) {
		Board* aBoard = (Board*)reg.esi;
		if (EventStages::Dispatch(aBoard, { BoardEventStage::UpdateBeforeSun }))
		{
			reg.eip = 0x415D2A;
			return;
		}
		if (BoardEvents::Playing(aBoard))
		{
			NewTerrainManager::Dispatch(aBoard, ActiveMap(aBoard));
			NewGameObjectManager::Update(aBoard);
			BoardEvents::Dispatch(aBoard, [=](IBoardEvent* e) { e->Update(aBoard); });
		}
		const auto* aInfo = GetGame(aBoard);
		if (!aInfo)
		{
			return;
		}
		if (aInfo->mFlags & MINIGAME_NO_SUN)
		{
			reg.eip = 0x415B34;
		}
		if (!gGame.mStarted || !aInfo->mMiniGame || aBoard->mPaused || aBoard->mLevelComplete ||
			aBoard->mApp->mGameScene != SCENE_PLAYING || aBoard->mLevelAwardSpawned)
		{
			return;
		}
		MiniGameResult aResult = aInfo->mMiniGame->Update(aBoard);
		if (GetGame(aBoard) != aInfo) return; // 回调可能已经退出或切换关卡。
		if (aResult == MINIGAME_WIN || aResult == MINIGAME_LOSE)
		{
			gGame.mStarted = false;
			if (aResult == MINIGAME_WIN)
			{
				// 原版负责清场、掉落和拾取。拾取后的淡出结束才置 mLevelComplete。
				SpawnLevelAward(aBoard);
			}
			else
			{
				aBoard->ZombiesWon(nullptr);
			}
			reg.eip = 0x415D2A;
		}
		});
	Install((LPVOID)0x413D00, [](Register& reg) {
		const auto* aInfo = GetGame((Board*)reg.ecx);
		if (aInfo && (aInfo->mFlags & MINIGAME_MANUAL_SPAWN))
		{
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x412EE0, [](Register& reg) {
		Board* aBoard = (Board*)reg.edi;
		if (EventStages::Dispatch(aBoard, { .mStage = BoardEventStage::SpawnWaveBegin, .mWave = aBoard->mCurrentWave }))
		{
			reg.eip = Asm_Ret();
			return;
		}
		const auto* aInfo = GetGame(aBoard);
		if (aInfo && aInfo->mMiniGame)
		{
			aInfo->mMiniGame->OnWave(aBoard, aBoard->mCurrentWave);
		}
		BoardEvents::Dispatch(aBoard, [=](IBoardEvent* e) { e->OnWave(aBoard, aBoard->mCurrentWave); });
		});
	Install((LPVOID)0x425550, [](Register& reg) {
		Board* aBoard = ((Challenge*)reg.ecx)->mBoard;
		auto type = *(SeedType*)(reg.esp + 4);
		auto reason = GetPlantingReason(aBoard, reg.ebx, reg.edi, type);
		if (EventStages::Dispatch(aBoard, { .mStage = BoardEventStage::CanPlantAtBeforeChallenge,
			.mX = reg.ebx, .mY = reg.edi, .mSeedType = type, .mReason = &reason }) || reason != PLANTING_OK)
		{
			reg.eax = reason;
			reg.eip = Asm_Ret(4);
		}
		});
	if (!NewTerrainManager::gReasons.Empty())
		Install((LPVOID)0x40FE35, [](Register& reg) {
			// 跳过原版按原因选择提示的分支，沿用其取消种植、退卡和播放音效流程。
			if (NewTerrainManager::Reject((PlantingReason)reg.eax, (Board*)reg.ebp, reg.ebx, reg.esi, (SeedType)reg.edi))
				reg.eip = 0x410719;
		});
	Install((LPVOID)0x41AE33, [](Register& reg) {
		Board* aBoard = (Board*)reg.esi;
		if (EventStages::Dispatch(aBoard, { BoardEventStage::DrawAfterObjects, (Sexy::Graphics*)reg.edi })) return;
		const auto* aInfo = GetGame(aBoard);
		if (aInfo && aInfo->mMiniGame && gGame.mStarted)
		{
			Sexy::Graphics* g = (Sexy::Graphics*)reg.edi;
			g->PushState();
			aInfo->mMiniGame->Draw(aBoard, g);
			g->PopState();
		}
		NewSceneManager::DrawCutScene(aBoard, (Sexy::Graphics*)reg.edi);
		BoardEvents::Draw(aBoard, (Sexy::Graphics*)reg.edi);
		NewCrazyDaveManager::Draw(aBoard, (Sexy::Graphics*)reg.edi);
		}, OriginalCodeLocation_Front);

	// 原版未命中时才检查新增对象。此处的栈坐标已由 MouseHitTest 转换至场地坐标。
	if (NewGameObjectManager::Enabled())
		Install((LPVOID)0x411BEF, [](Register& reg) {
			auto b = (Board*)reg.ebp;
			if (!BoardEvents::Playing(b)) return;
			auto args = (int*)(reg.esp + 0x2C);
			if (NewGameObjectManager::HitTest(b, args[0], args[1], (HitResult*)args[2]))
				reg.eip = 0x411BE3;
		});

	Install((LPVOID)0x421F10, [](Register& reg) {
		int* aStack = (int*)reg.esp;
		Board* aBoard = ((Challenge*)aStack[1])->mBoard;
		if (BoardEvents::Input(aBoard, [&](IBoardEvent* e) {
			return e->MouseDown(aBoard, aStack[2], aStack[3], aStack[4], (HitResult*)reg.eax);
			}))
		{
			reg.eax = 1;
			reg.eip = Asm_Ret(16);
			return;
		}
		const auto* aInfo = GetGame(aBoard);
		if (aInfo && aBoard->mLevelAwardSpawned) return; // 拾取奖励交给原版，玩法不能吞掉点击。
		auto map = ActiveMap(aBoard);
		MiniGameCell cell;
		if (BoardEvents::Playing(aBoard) && NewGameObjectManager::Enabled())
		{
			int x = map ? map->mViewX + map->WorldX(aStack[2]) : aStack[2];
			int y = map ? map->mViewY + map->WorldY(aStack[3]) : aStack[3];
			if (NewGameObjectManager::MouseDown(aBoard, (HitResult*)reg.eax, x, y, aStack[4]))
			{
				reg.eax = 1;
				reg.eip = Asm_Ret(16);
				return;
			}
		}
		if (map && aInfo->mMapCallbacks && gGame.mStarted && !aBoard->mPaused && map->ScreenToCell(aStack[2], aStack[3], cell) &&
			aInfo->mMapCallbacks->MapMouseDown(aBoard, map, cell, aStack[4]))
		{
			reg.eax = 1;
			reg.eip = Asm_Ret(16);
			return;
		}
		if (gGame.mStarted && aInfo && aInfo->mMiniGame &&
			aInfo->mMiniGame->MouseDown(aBoard, aStack[2], aStack[3], aStack[4], (HitResult*)reg.eax))
		{
			reg.eax = 1;
			reg.eip = Asm_Ret(16);
		}
		});
	Install((LPVOID)0x4221E0, [](Register& reg) {
		Board* aBoard = ((Challenge*)reg.edi)->mBoard;
		const auto* aInfo = GetGame(aBoard);
		if (BoardEvents::Input(aBoard, [=](IBoardEvent* e) { return e->MouseUp(aBoard); }) ||
			(gGame.mStarted && aInfo && aInfo->mMiniGame && aInfo->mMiniGame->MouseUp(aBoard)))
		{
			reg.eax = 1;
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x421920, [](Register& reg) {
		Board* aBoard = ((Challenge*)reg.esi)->mBoard;
		if (EventStages::Dispatch(aBoard, { .mStage = BoardEventStage::MouseMoveBeforeChallenge, .mX = reg.eax, .mY = reg.edx }))
		{
			reg.eip = Asm_Ret();
			return;
		}
		if (BoardEvents::Playing(aBoard))
			BoardEvents::Dispatch(aBoard, [&](IBoardEvent* e) { e->MouseMove(aBoard, reg.eax, reg.edx); });
		const auto* aInfo = GetGame(aBoard);
		if (gGame.mStarted && aInfo && aInfo->mMiniGame)
		{
			aInfo->mMiniGame->MouseMove(aBoard, reg.eax, reg.edx);
		}
		});
	Install((LPVOID)0x41B820, [](Register& reg) {
		Board* aBoard = (Board*)reg.ecx;
		if (EventStages::Dispatch(aBoard, { .mStage = BoardEventStage::KeyDownBegin, .mKey = *(int*)(reg.esp + 4) }))
		{
			reg.eip = Asm_Ret(4);
			return;
		}
		const auto* aInfo = GetGame(aBoard);
		int key = *(int*)(reg.esp + 4);
		auto map = ActiveMap(aBoard);
		if (NewCrazyDaveManager::KeyDown(aBoard, key) || BoardEvents::KeyDown(aBoard, key) ||
			(gGame.mStarted && aInfo && ((aInfo->mMiniGame && aInfo->mMiniGame->KeyDown(aBoard, key)) ||
				(map && !aBoard->mPaused && map->Scroll(key)))))
		{
			reg.eip = Asm_Ret(4);
		}
		});

	//GetSavedGameName 调用 StrFormat 前，栈上依次为格式、玩家编号和模式。
	//读、写、继续、重开和删除都走同一路径，不能使用会随注册顺序改变的 mGameMode。
	Install((LPVOID)0x4568FD, [](Register& reg) {
		int* aArgs = (int*)reg.esp;
		if (const auto* aInfo = ModResourceManager::GetMiniGame(aArgs[2]))
		{
			aArgs[0] = (int)"userdata\\fudimo_%d_%s.dat";
			aArgs[2] = (int)aInfo->mSaveId.c_str();
			if (!ModTypeManager::gAliases.empty() && !OldLevelIds(*aInfo).empty())
			{
				static thread_local std::string saveId;
				saveId = SelectLevelSaveId(*aInfo, aArgs[1], Sexy::GetAppDataFolder().c_str());
				aArgs[2] = (int)saveId.c_str();
			}
		}
		});
	// 失败、已结算和初始化中的场地不写入半局。
	Install((LPVOID)0x408C30, [](Register& reg) {
		auto aBoard = *(Board**)(reg.esp + 4);
		if (GetGame(aBoard) && !CanSaveMiniGame(aBoard))
		{
			reg.eip = Asm_Ret(4);
		}
		});
	//保留场景和过关动画检查，使用 Mod 关卡的存档条件。
	Install((LPVOID)0x408C85, [](Register& reg) {
		if (GetGame((Board*)reg.ebp)) reg.eip = 0x408CB2;
		});
	Install((LPVOID)0x408DA0, [](Register& reg) {
		Board* aBoard = (Board*)reg.eax;
		if (GetGame(aBoard))
		{
			reg.eax = CanSaveMiniGame(aBoard) && aBoard->mApp->mGameScene == SCENE_PLAYING;
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x408D6C, [](Register& reg) {
		if (GetGame((Board*)reg.ebp)) reg.eip = 0x408D73;
		});

	//TryLoadGame 只在找到文件后建立场地，不经过 Board::InitLevel。
	Install((LPVOID)0x44F804, [](Register& reg) {
		auto aApp = (LawnApp*)reg.ebp;
		SeedBankPages::Clear();
		BoardEvents::Begin(nullptr);
		gLoad = {};
		gLoad.mInfo = ModResourceManager::GetMiniGame(aApp->mGameMode);
		if (gLoad.mInfo) gLoad.mBoard = aApp->mBoard;
		});
	Install((LPVOID)0x481C57, [](Register& reg) {
		auto aSave = (SaveGameContext*)reg.ebx;
		auto aBoard = (Board*)reg.ebp;
		if (aSave->mReading && !aSave->mFailed && gLoad.mBoard == aBoard && gLoad.mInfo)
		{
			// TID2 已经换算到本次的背景类型。局中可能换过底图，资源应随实际背景加载。
			// 旧档没有背景标识时仍保留存档头的原版地形。
			if (ModResourceManager::GetBackground(aBoard->mBackground))
			{
				gLoad.mRestoredBackground = aBoard->mBackground;
				gLoad.mNativeBackground = ModResourceManager::GetTerrain(aBoard->mBackground);
			}
			aBoard->mBackground = (BackgroundType)gLoad.mNativeBackground;
		}
		}, OriginalCodeLocation_Front);
	Install((LPVOID)0x44F817, [](Register& reg) {
		Board* aBoard = ((LawnApp*)reg.ebp)->mBoard;
		SeedBankPages::Restore(aBoard);
		NewTerrainManager::RestoreNative(aBoard);
		if (!gLoad.mInfo || gLoad.mBoard != aBoard)
		{
			ExtendedState::Restore(aBoard, ExtendedState::Phase::Board);
			NewSceneManager::Restore(aBoard);
			NewCrazyDaveManager::Restore(aBoard);
			NewGameObjectManager::Restore(aBoard);
			BoardEvents::Loaded(aBoard);
			return;
		}
		gGame = {};
		gGame.mBoard = aBoard;
		gGame.mInfo = gLoad.mInfo;
		gGame.mMap = std::move(gLoad.mMap);
		gGame.mStarted = !aBoard->mLevelAwardSpawned;
		gGame.mSeedIndex = gLoad.mSeedIndex;
		gGame.mNativeBackground = gLoad.mNativeBackground;
		int aBackground = gLoad.mRestoredBackground >= 0 ? gLoad.mRestoredBackground : gLoad.mInfo->mBackground;
		if (ModResourceManager::GetBackground(aBackground)) aBoard->mBackground = (BackgroundType)aBackground;
		const auto* aInfo = gGame.mInfo;
		BindMap(aBoard, true);
		ExtendedState::Restore(aBoard, ExtendedState::Phase::Board);
		NewSceneManager::Restore(aBoard);
		NewCrazyDaveManager::Restore(aBoard);
		NewGameObjectManager::Restore(aBoard);
		if (aInfo->mSave)
		{
			aInfo->mSave->ReadingData(gLoad.mData.empty() ? nullptr : gLoad.mData.data(),
				(int)gLoad.mData.size(), aBoard, gModManager->getIExtraClass());
		}
		gLoad = {};
		BoardEvents::Loaded(aBoard);
		if (aInfo->mMiniGame && aInfo->mMiniGame->GetVTableVersion() >= 2)
		{
			aInfo->mMiniGame->OnLoaded(aBoard);
		}
		});
	//CheckForGameEnd 已确认通关，跳过原版的解锁和计分，返回小游戏页。
	Install((LPVOID)0x452510, [](Register& reg) {
		LawnApp* aApp = (LawnApp*)reg.esi;
		if (GetGame(aApp->mBoard))
		{
			FinishGame(aApp);
			reg.edi = reg.esi;
			reg.ebx = 0;
			reg.eip = 0x452620;
		}
		else if (aApp->mBoard == BoardEvents::gBoard)
		{
			BoardEvents::gWon = true;
		}
		});
	Install((LPVOID)0x44F380, [](Register& reg) {
		LawnApp* aApp = (LawnApp*)reg.edi;
		BoardEvents::End(aApp->mBoard);
		NewTerrainManager::gNative = {};
		BoardSave::Clear();
		if (gLoad.mBoard && gLoad.mBoard == aApp->mBoard) gLoad = {};
		const auto* aInfo = GetGame(aApp->mBoard);
		if (aInfo && aInfo->mMiniGame)
			aInfo->mMiniGame->EndLevel(aApp->mBoard, gGame.mWon);
		SeedBankPages::Clear(aApp->mBoard);
		if (aInfo) gGame = {};
		});
	return aSuccess;
}
