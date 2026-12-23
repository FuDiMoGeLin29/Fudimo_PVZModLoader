#include "MiniGameManager.h"
#include "ModResourceManager.h"
#include "ModManager.h"
#include "NewZombieManager.h"
#include "GameCalls.h"
#include "ExtraClassSyncFuncs.h"
#include "../PVZ/CursorObject.h"
#include "../ModInterface/INewMiniGame.h"
#include "../PVZ/PVZ.h"
#include "../HookAsm/HookAsm.h"
#include <algorithm>
#include <map>
#include <string>

namespace
{
	static_assert(offsetof(Board, mZombiesInWave) == 0x6B4);
	static_assert(offsetof(Board, mNumWaves) == 0x5564);
	static_assert(offsetof(Board, mLevelComplete) == 0x55FC);
	static_assert(offsetof(Challenge, mBoard) == 4);
	static_assert(offsetof(LawnApp, mGameMode) == 0x7F8);
	static_assert(sizeof(SeedPacket) == 0x50 && SEEDBANK_MAX == 10);

	//只有当前场地使用这些规则。重新开始时保留关卡编号，重新初始化场地数据。
	struct MiniGameState
	{
		Board* mBoard = nullptr;
		const ModMiniGameInfo* mInfo = nullptr;
		int mSeedIndex = 0;
		int mNativeBackground = BACKGROUND_1_DAY;
		bool mStarted = false;
		bool mWon = false;
	};
	MiniGameState gGame;
	const ModMiniGameInfo* gPending = nullptr;

	//读档时场地里的指针尚未修复，数据留到 Board::LoadGame 成功后再交给 Mod。
	struct MiniGameLoad
	{
		Board* mBoard = nullptr;
		int mSeedIndex = 0;
		int mNativeBackground = BACKGROUND_1_DAY;
		std::vector<uint8_t> mData;
		std::vector<ObjectTypeRange> mSeedRanges;
	};
	MiniGameLoad gLoad;
	bool gLoadFailed = false;

	const ModMiniGameInfo* GetGame(Board* theBoard)
	{
		return theBoard && theBoard == gGame.mBoard ? gGame.mInfo : nullptr;
	}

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
		gGame.mNativeBackground = theBoard->mBackground;
		if (theInfo.mBackground >= 0x1000)
		{
			theBoard->mBackground = (BackgroundType)theInfo.mBackground;
		}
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

	void ShowLoadError(LawnApp* theApp)
	{
		MessageBoxA(nullptr, "小游戏存档读取失败，请检查 Mod 和关卡版本。已保留原存档。", "Fudimo", MB_ICONWARNING);
		uintptr_t func = 0x44FC30;
		_asm
		{
			mov esi, theApp
			push 1
			call func
		}
	}
}

void MiniGameManager::SyncGame(SaveGameContext* theSave, Board* theBoard)
{
	const bool aReading = theSave->mReading;
	const auto* aInfo = aReading ? gPending : GetGame(theBoard);
	if (!aInfo || theSave->mFailed) return;
	if (aReading && gLoad.mBoard != theBoard)
	{
		theSave->mFailed = true;
		return;
	}

	//MG01 位于原版 Board 数据之前。先验证关卡和玩法格式，避免把别的关卡读进当前场地。
	int aMagic = 0x3130474D;
	int aTemplate = aInfo->mTemplateMode;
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
	if (aMagic != 0x3130474D || aTemplate != aInfo->mTemplateMode || aVersion != aInfo->mSaveVersion ||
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
	gLoadFailed = false;
	gPending = &aGames[theIndex];
	GameCalls::KillChallengeScreen(theApp);
	GameCalls::PreNewGame(theApp, (GameMode)gPending->mTemplateMode, true);
}

bool MiniGameManager::HandleLoadError(LawnApp* theApp)
{
	if (!gLoadFailed || !gPending) return false;
	gLoadFailed = false;
	gPending = nullptr;
	ShowLoadError(theApp);
	return true;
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

	//Board::InitLevel，必须早于 PickBackground 与 InitZombieWaves。
	Install((LPVOID)0x40AF90, [](Register& reg) {
		Board* aBoard = *(Board**)(reg.esp + 4);
		if (gPending && aBoard->mApp->mBoard == aBoard && aBoard->mApp->mGameMode == gPending->mTemplateMode)
		{
			gGame = {};
			gGame.mBoard = aBoard;
			gGame.mInfo = gPending;
			const auto& aSettings = gPending->mSettings;
			if (aSettings.mBoardRandSeed >= 0) aBoard->mBoardRandSeed = aSettings.mBoardRandSeed;
			if (aSettings.mSurvivalStage >= 0) aBoard->mChallenge->mSurvivalStage = aSettings.mSurvivalStage;
		}
		gPending = nullptr;
		});

	//原版背景在加载资源、建立地形之前切换。自定义图片保留模板地形。
	Install((LPVOID)0x40A635, [](Register& reg) {
		Board* aBoard = (Board*)reg.esi;
		const auto* aInfo = GetGame(aBoard);
		if (aInfo && aInfo->mBackground >= 0 && aInfo->mBackground <= BACKGROUND_6_BOSS)
		{
			aBoard->mBackground = (BackgroundType)aInfo->mBackground;
		}
		});
	Install((LPVOID)0x40B00D, [](Register& reg) {
		Board* aBoard = (Board*)reg.ebp;
		const auto* aInfo = GetGame(aBoard);
		if (aInfo && aInfo->mMiniGame)
		{
			aInfo->mMiniGame->Initialize(aBoard);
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
			//部分原版模板在 Challenge::StartLevel 又写入了阳光和倒计时。
			ApplySettings(aBoard, *aInfo);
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
		if (aInfo && aInfo->mMiniGame && !aInfo->mMiniGame->CanPlantAt(aBoard, reg.ebx, reg.edi, *(SeedType*)(reg.esp + 4)))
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
		if (gGame.mStarted && aInfo && aInfo->mMiniGame && aInfo->mMiniGame->KeyDown(aBoard, *(int*)(reg.esp + 4)))
		{
			reg.eip = Asm_Ret(4);
		}
		});

	//GetSavedGameName 调用 StrFormat 前，栈上依次为格式、玩家编号和模式。
	//读、写、继续、重开和删除都走同一路径，不能使用会随注册顺序改变的 mGameMode。
	Install((LPVOID)0x4568FD, [](Register& reg) {
		const auto* aInfo = gPending ? gPending : gGame.mInfo;
		int* aArgs = (int*)reg.esp;
		if (aInfo && aArgs[2] == aInfo->mTemplateMode)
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
	//个别原版模板按模式禁用存档。保留场景和过关动画检查，跳过模板编号检查。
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
		if (gPending && aApp->mGameMode == gPending->mTemplateMode)
		{
			gLoad = {};
			gLoad.mBoard = aApp->mBoard;
		}
		});
	Install((LPVOID)0x481C57, [](Register& reg) {
		auto aSave = (SaveGameContext*)reg.ebx;
		auto aBoard = (Board*)reg.ebp;
		if (aSave->mReading && !aSave->mFailed && gLoad.mBoard == aBoard && gPending)
		{
			//原版先按保存的地形加载资源。自定义图片编号由本次注册决定。
			aBoard->mBackground = (BackgroundType)gLoad.mNativeBackground;
		}
		}, OriginalCodeLocation_Front);
	Install((LPVOID)0x44F817, [](Register& reg) {
		Board* aBoard = ((LawnApp*)reg.ebp)->mBoard;
		if (!gPending || gLoad.mBoard != aBoard) return;
		gGame = {};
		gGame.mBoard = aBoard;
		gGame.mInfo = gPending;
		gGame.mStarted = true;
		gGame.mSeedIndex = gLoad.mSeedIndex;
		gGame.mNativeBackground = gLoad.mNativeBackground;
		if (gPending->mBackground >= 0x1000) aBoard->mBackground = (BackgroundType)gPending->mBackground;
		gPending = nullptr;
		const auto* aInfo = gGame.mInfo;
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
	Install((LPVOID)0x44F851, [](Register& reg) {
		if (gLoad.mBoard && gLoad.mBoard == ((LawnApp*)reg.edi)->mBoard)
		{
			gLoad = {};
			gLoadFailed = true;
		}
		});
	//CheckForGameEnd 已确认通关，跳过原版模板的解锁和计分，返回小游戏页。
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
		const auto* aInfo = GetGame(aApp->mBoard);
		if (!aInfo)
		{
			return;
		}
		DWORD aReturn = *(DWORD*)reg.esp;
		//暂停菜单重开、失败后重试、NewGame 直接替换场地。
		if (aReturn == 0x45151E || aReturn == 0x43C92E || aReturn == 0x457EFE || aReturn == 0x44F60E)
		{
			gPending = aInfo;
		}
		if (aInfo->mMiniGame)
		{
			aInfo->mMiniGame->EndLevel(aApp->mBoard, gGame.mWon);
		}
		gGame = {};
		});
	return aSuccess;
}
