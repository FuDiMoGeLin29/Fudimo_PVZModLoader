#include "MiniGameManager.h"
#include "ModResourceManager.h"
#include "ModManager.h"
#include "NewZombieManager.h"
#include "GameCalls.h"
#include "ExtraClassSyncFuncs.h"
#include "../PVZ/CursorObject.h"
#include "../ModInterface/INewMiniGame.h"
#include "../ModInterface/INewBackground.h"
#include "../PVZ/PVZ.h"
#include "../PVZ/CutScene.h"
#include "../HookAsm/HookAsm.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <string>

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
	std::map<std::string, bool> gRecords;

	std::string GetRecordKey(LawnApp* theApp, const ModMiniGameInfo& theInfo)
	{
		std::string aKey = std::to_string(theApp->mPlayerInfo->mId);
		const char* aDigits = "0123456789ABCDEF";
		for (const auto* aText : { &theInfo.mModId, &theInfo.mLevelId })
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

	void FinishGame(LawnApp* theApp)
	{
		gGame.mWon = true;
		if (theApp->mPlayerInfo)
		{
			std::string aKey = GetRecordKey(theApp, *gGame.mInfo);
			gRecords[aKey] = true;
			if (!GetRecordFile().empty() && !WritePrivateProfileStringA("Won", aKey.c_str(), "1", GetRecordFile().c_str()))
			{
				OutputDebugStringA("Fudimo: could not save MiniGames.ini\n");
			}
		}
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

	void FinishWaves(Board* theBoard, const ModMiniGameInfo& theInfo)
	{
		const auto& aPool = theInfo.mZombieTypes;
		SetAllowedZombies(theBoard, theInfo);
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
			if (theInfo.mMiniGame)
			{
				theInfo.mMiniGame->PickZombieWave(theBoard, i, aWave);
			}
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

	void SetLevelData(Board* theBoard, const ModMiniGameInfo& theInfo)
	{
		ApplySettings(theBoard, theInfo);
		SeedBank* aBank = theBoard->mSeedBank;
		if (!aBank || (theInfo.mSeedTypes.empty() && theInfo.mConveyorBelt != 1))
		{
			return;
		}
		bool aConveyor = HasConveyor(theBoard, theInfo);
		aBank->mNumPackets = aConveyor ? SEEDBANK_MAX : (int)theInfo.mSeedTypes.size();
		aBank->UpdateWidth();
		if (aConveyor && theInfo.mSettings.mConveyorBeltCounter < 0)
		{
			theBoard->mChallenge->mConveyorBeltCounter = 0;
		}
		for (int i = 0; i < aBank->mNumPackets; i++)
		{
			if (aConveyor)
			{
				aBank->mSeedPackets[i].mPacketType = SEED_NONE;
			}
			else
			{
				aBank->mSeedPackets[i].SetPacketType((SeedType)theInfo.mSeedTypes[i]);
			}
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
		if (aCounter > 0 || aBank->GetNumSeedsOnConveyorBelt() >= SEEDBANK_MAX)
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

	void PlayMusic(Music* theMusic, int theTune)
	{
		uintptr_t aFunc = 0x45B750;
		_asm
		{
			mov eax, theMusic
			mov edi, theTune
			call aFunc
		}
	}

	bool SyncLevelId(SaveGameContext* theSave, const std::string& theId)
	{
		int aLength = (int)theId.size();
		theSave->SyncInt(aLength);
		if (theSave->mFailed || aLength != (int)theId.size()) return false;
		if (!aLength) return true;
		std::string aText = theId;
		theSave->SyncBytes(aText.data(), aLength);
		return !theSave->mFailed && aText == theId;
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
	// 非默认倍率使用 MG04，在原有地图数据前记录地形格式和倍率。先恢复倍率再校验镜头边界。
	void SyncMap(SaveGameContext* save, const ModMiniGameInfo& info, int format)
	{
		if (!info.mMap.Enabled() || save->mFailed) return;
		auto& map = save->mReading ? gLoad.mMap : gGame.mMap;
		if (save->mReading) map = info.mMap;
		if (format == MG04)
		{
			format = map.HasRelief() ? MG03 : MG02;
			save->SyncInt(format);
			float zoom = map.GetZoom();
			int bits;
			static_assert(sizeof(bits) == sizeof(zoom));
			std::memcpy(&bits, &zoom, sizeof(bits));
			save->SyncInt(bits);
			std::memcpy(&zoom, &bits, sizeof(zoom));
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
			auto& pick = map.mPicks[row];
			save->SyncInt(pick.mLastPicked);
			save->SyncInt(pick.mSecondLastPicked);
			if (pick.mLastPicked < 0 || pick.mSecondLastPicked < 0) save->mFailed = true;
			if (row >= MAX_GRID_SIZE_Y)
			{
				save->SyncInt(map.mMowered[row]);
				save->SyncInt(map.mIceTimer[row]);
				save->SyncInt(map.mIceMinX[row]);
				if (map.mIceTimer[row] < 0 || map.mIceMinX[row] < -4096 || map.mIceMinX[row] > map.RightEdge())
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
				save->SyncInt(ground);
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
		if (y > map.MaxY()) save->mFailed = true;
		if (!save->mFailed) map.SetCamera(x, y);
	}

}

void MiniGameManager::SyncGame(SaveGameContext* theSave, Board* theBoard)
{
	const bool aReading = theSave->mReading;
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
		(aMap.Enabled() && aMagic == MG04);
	// 旧版仅传定义的关卡写入版本 0。迁移到默认版本 1 时，两边都没有玩法数据才兼容。
	const bool legacyDefinition = aReading && aVersion == 0 && aInfo->mSaveVersion == 1 && !aHasSave && !aInfo->mSave;
	if (theSave->mFailed || !validFormat || aTemplate != aInfo->mLegacyTemplate ||
		(aVersion != aInfo->mSaveVersion && !legacyDefinition) ||
		aHasSave != (aInfo->mSave != nullptr) || aSeedIndex < 0 ||
		aBackground < BACKGROUND_1_DAY || aBackground > BACKGROUND_TREEOFWISDOM ||
		(aSeedIndex && (size_t)aSeedIndex >= aInfo->mSeedTypes.size()) ||
		!SyncLevelId(theSave, aInfo->mModId) || !SyncLevelId(theSave, aInfo->mLevelId))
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

const MiniGameMap* MiniGameManager::GetCurrentMap(int theBackground)
{
	if (!gGame.mInfo || gGame.mInfo->mBackground != theBackground) return nullptr;
	return gGame.mMap.Enabled() ? &gGame.mMap : nullptr;
}

int MiniGameManager::GetCurrentMiniGame(Board* theBoard)
{
	const auto* aInfo = GetGame(theBoard);
	return aInfo ? aInfo->mGameMode : -1;
}

bool MiniGameManager::HasBeaten(LawnApp* theApp, int theIndex)
{
	const auto& aGames = ModResourceManager::GetMiniGames();
	if (!theApp || !theApp->mPlayerInfo || (size_t)theIndex >= aGames.size())
	{
		return false;
	}
	std::string aKey = GetRecordKey(theApp, aGames[theIndex]);
	auto aRecord = gRecords.find(aKey);
	if (aRecord != gRecords.end())
	{
		return aRecord->second;
	}
	return gRecords[aKey] = !GetRecordFile().empty() &&
		GetPrivateProfileIntA("Won", aKey.c_str(), 0, GetRecordFile().c_str()) != 0;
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

	for (const auto& aGame : ModResourceManager::GetMiniGames())
	{
		if (!aGame.mMap.Enabled()) continue;
		InstallMapHooks(Install);
		break;
	}

	// 原版按 GameMode - 1 访问 PlayerInfo::mChallengeRecords[100]。
	// 新关卡读取独立记录，通关写入由 CheckForGameEnd 统一处理。
	Install((LPVOID)0x454120, [](Register& reg) {
		if (reg.eax >= NUM_GAME_MODES)
		{
			reg.eax = HasBeaten((LawnApp*)reg.ecx, reg.eax - NUM_GAME_MODES);
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x452310, [](Register& reg) {
		if (((LawnApp*)reg.eax)->mGameMode >= NUM_GAME_MODES)
		{
			reg.eax = false;
			reg.eip = Asm_Ret();
		}
		});

	// 新开局和重开都由当前 GameMode 绑定场地，不依赖选关界面或重开的调用地址。
	Install((LPVOID)0x40AF90, [](Register& reg) {
		Board* aBoard = *(Board**)(reg.esp + 4);
		if (aBoard->mApp->mBoard != aBoard) return;
		gGame = {};
		const auto* aInfo = ModResourceManager::GetMiniGame(aBoard->mApp->mGameMode);
		if (!aInfo) return;
		gGame.mBoard = aBoard;
		gGame.mInfo = aInfo;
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
		const auto* aInfo = GetGame(aBoard);
		// 原版已按地形建立行列。让 Initialize 和后续事件都能读到分配的 BackgroundType。
		if (aInfo && ModResourceManager::GetBackground(aInfo->mBackground))
			aBoard->mBackground = (BackgroundType)aInfo->mBackground;
		if (aInfo)
		{
			gGame.mMap = aInfo->mMap;
			BindMap(aBoard, false);
			if (aInfo->mMiniGame) aInfo->mMiniGame->Initialize(aBoard);
		}
		});
	//原版已确定默认波数，尚未进入选怪循环。
	Install((LPVOID)0x4094CB, [](Register& reg) {
		Board* aBoard = (Board*)reg.edi;
		if (const auto* aInfo = GetGame(aBoard))
		{
			PrepareWaves(aBoard, *aInfo);
		}
		});
	Install((LPVOID)0x40ABF4, [](Register& reg) {
		Board* aBoard = (Board*)reg.edi;
		if (const auto* aInfo = GetGame(aBoard))
		{
			FinishWaves(aBoard, *aInfo);
		}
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
		if (aInfo && (!aInfo->mSeedTypes.empty() || aInfo->mConveyorBelt == 1 || aInfo->mSettings.mChooseSeeds >= 0))
		{
			reg.eax = aInfo->mSettings.mChooseSeeds == 1;
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x41BEE0, [](Register& reg) {
		Board* aBoard = (Board*)reg.edi;
		const auto* aInfo = GetGame(aBoard);
		if (aInfo && (!aInfo->mSeedTypes.empty() || aInfo->mConveyorBelt == 1))
		{
			reg.eax = HasConveyor(aBoard, *aInfo) ? SEEDBANK_MAX : (int)aInfo->mSeedTypes.size();
			reg.eip = Asm_Ret();
		}
		else if (aInfo && aInfo->mSettings.mSeedSlots >= 0)
		{
			reg.eax = aInfo->mSettings.mSeedSlots;
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x40B9B0, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		if (const auto* aInfo = GetGame(aBoard))
		{
			SetLevelData(aBoard, *aInfo);
			if (aInfo->mMiniGame)
			{
				aInfo->mMiniGame->InitLevel(aBoard, aBoard->mChallenge);
			}
		}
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
	Install((LPVOID)0x45B770, [](Register& reg) {
		if (gGame.mInfo && gGame.mInfo->mSettings.mMusicTune > 0 && gGame.mBoard->mApp->mMusic == (Music*)reg.eax)
		{
			PlayMusic((Music*)reg.eax, gGame.mInfo->mSettings.mMusicTune);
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

	//Board::UpdateGame，暂停和选卡期间不推进玩法计时。
	Install((LPVOID)0x415B2F, [](Register& reg) {
		Board* aBoard = (Board*)reg.esi;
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
		if (auto map = ActiveMap(aBoard)) map->UpdateIce();
		MiniGameResult aResult = aInfo->mMiniGame->Update(aBoard);
		if (aResult == MINIGAME_WIN || aResult == MINIGAME_LOSE)
		{
			gGame.mStarted = false;
			if (aResult == MINIGAME_WIN)
			{
				aBoard->mLevelComplete = true;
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
		const auto* aInfo = GetGame(aBoard);
		if (aInfo && aInfo->mMiniGame)
		{
			aInfo->mMiniGame->OnWave(aBoard, aBoard->mCurrentWave);
		}
		});
	Install((LPVOID)0x425550, [](Register& reg) {
		Board* aBoard = ((Challenge*)reg.ecx)->mBoard;
		const auto* aInfo = GetGame(aBoard);
		auto map = ActiveMap(aBoard);
		if ((map && (!map->Contains(reg.ebx, reg.edi) || !map->Tile(reg.ebx, reg.edi).mCanPlant)) ||
			(aInfo && aInfo->mMiniGame && !aInfo->mMiniGame->CanPlantAt(aBoard, reg.ebx, reg.edi, *(SeedType*)(reg.esp + 4))))
		{
			reg.eax = PLANTING_NOT_HERE;
			reg.eip = Asm_Ret(4);
		}
		});
	Install((LPVOID)0x41AE33, [](Register& reg) {
		Board* aBoard = (Board*)reg.esi;
		const auto* aInfo = GetGame(aBoard);
		if (aInfo && aInfo->mMiniGame && gGame.mStarted)
		{
			Sexy::Graphics* g = (Sexy::Graphics*)reg.edi;
			g->PushState();
			aInfo->mMiniGame->Draw(aBoard, g);
			g->PopState();
		}
		}, OriginalCodeLocation_Front);

	Install((LPVOID)0x421F10, [](Register& reg) {
		int* aStack = (int*)reg.esp;
		Board* aBoard = ((Challenge*)aStack[1])->mBoard;
		const auto* aInfo = GetGame(aBoard);
		auto map = ActiveMap(aBoard);
		MiniGameCell cell;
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
		if (gGame.mStarted && aInfo && aInfo->mMiniGame && aInfo->mMiniGame->MouseUp(aBoard))
		{
			reg.eax = 1;
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x421920, [](Register& reg) {
		Board* aBoard = ((Challenge*)reg.esi)->mBoard;
		const auto* aInfo = GetGame(aBoard);
		if (gGame.mStarted && aInfo && aInfo->mMiniGame)
		{
			aInfo->mMiniGame->MouseMove(aBoard, reg.eax, reg.edx);
		}
		});
	Install((LPVOID)0x41B820, [](Register& reg) {
		Board* aBoard = (Board*)reg.ecx;
		const auto* aInfo = GetGame(aBoard);
		int key = *(int*)(reg.esp + 4);
		auto map = ActiveMap(aBoard);
		if (gGame.mStarted && aInfo && ((aInfo->mMiniGame && aInfo->mMiniGame->KeyDown(aBoard, key)) ||
			(map && !aBoard->mPaused && map->Scroll(key))))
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
		}
		});
	//只在正在游玩的场地保存，避免失败、通关和初始化过程中写入半局。
	Install((LPVOID)0x408C30, [](Register& reg) {
		if (GetGame(*(Board**)(reg.esp + 4)) && (!gGame.mStarted || gGame.mWon))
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
			reg.eax = gGame.mStarted && !gGame.mWon && aBoard->mApp->mGameScene == SCENE_PLAYING;
			reg.eip = Asm_Ret();
		}
		});
	Install((LPVOID)0x408D6C, [](Register& reg) {
		if (GetGame((Board*)reg.ebp)) reg.eip = 0x408D73;
		});

	//TryLoadGame 只在找到文件后建立场地，不经过 Board::InitLevel。
	Install((LPVOID)0x44F804, [](Register& reg) {
		auto aApp = (LawnApp*)reg.ebp;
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
		if (!gLoad.mInfo || gLoad.mBoard != aBoard) return;
		gGame = {};
		gGame.mBoard = aBoard;
		gGame.mInfo = gLoad.mInfo;
		gGame.mMap = std::move(gLoad.mMap);
		gGame.mStarted = true;
		gGame.mSeedIndex = gLoad.mSeedIndex;
		gGame.mNativeBackground = gLoad.mNativeBackground;
		int aBackground = gLoad.mRestoredBackground >= 0 ? gLoad.mRestoredBackground : gLoad.mInfo->mBackground;
		if (ModResourceManager::GetBackground(aBackground)) aBoard->mBackground = (BackgroundType)aBackground;
		const auto* aInfo = gGame.mInfo;
		BindMap(aBoard, true);
		if (aInfo->mSave)
		{
			aInfo->mSave->ReadingData(gLoad.mData.empty() ? nullptr : gLoad.mData.data(),
				(int)gLoad.mData.size(), aBoard, gModManager->getIExtraClass());
		}
		gLoad = {};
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
		});
	Install((LPVOID)0x44F380, [](Register& reg) {
		LawnApp* aApp = (LawnApp*)reg.edi;
		if (gLoad.mBoard && gLoad.mBoard == aApp->mBoard) gLoad = {};
		const auto* aInfo = GetGame(aApp->mBoard);
		if (!aInfo)
		{
			return;
		}
		if (aInfo->mMiniGame)
		{
			aInfo->mMiniGame->EndLevel(aApp->mBoard, gGame.mWon);
		}
		gGame = {};
		});
	return aSuccess;
}
