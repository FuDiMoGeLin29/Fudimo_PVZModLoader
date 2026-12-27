#include "ExtendedState.h"
#include "BoardSave.h"
#include "ExtraClassSyncFuncs.h"
#include "ModResourceFiles.h"
#include "ModTypeManager.h"
#include "../ModInterface/IBoardSave.h"
#include <set>

namespace BoardSave
{
	using Key = std::pair<std::string, std::string>;
	struct Registration
	{
		ModInformation* mMod;
		int mVersion;
		IBoardSave* mSave;
		Stage mStage = nullptr;
	};
	static constexpr int HEADER = 0x31445242; // BRD1
	static std::map<Key, Registration> gSaves;
	static std::vector<Key> gOrder;
	static Board* gBoard = nullptr;
	static std::map<Key, std::vector<uint8_t>> gPending;

	bool Register(ModInformation* theMod, const char* theName, int theVersion, IBoardSave* theSave, Stage stage)
	{
		if (!theMod || theMod->mModId.empty() || theMod->mModId.size() > MAX_SYNCED_MOD_ID_SIZE ||
			!ModTypeManager::LocalName(theName) || theVersion < 1 || !theSave ||
			theSave->GetVTableVersion() != 1 || gSaves.size() >= MAX_SYNCED_MOD_COUNT) return false;
		Key aKey(theMod->mModId, theName);
		if (!gSaves.emplace(aKey, Registration{ theMod, theVersion, theSave, stage }).second) return false;
		gOrder.push_back(aKey);
		return true;
	}

	bool HasSaves() { return !gSaves.empty(); }

	void Clear()
	{
		gBoard = nullptr;
		gPending.clear();
	}

	static void WriteName(SaveGameContext* theSave, std::string theName)
	{
		int aSize = (int)theName.size();
		theSave->SyncInt(aSize);
		theSave->SyncBytes(theName.data(), aSize);
	}

	static bool ValidSize(int theSize, int& theRemaining)
	{
		if (theSize < 0 || theSize > MAX_SYNCED_OBJECT_SAVE_SIZE || theSize > theRemaining) return false;
		theRemaining -= theSize;
		return true;
	}

	static bool Write(SaveGameContext* theSave, Board* theBoard, int theRemaining)
	{
		std::vector<const Key*> aSelected;
		for (const auto& aKey : gOrder)
		{
			const auto& aRegistration = gSaves.at(aKey);
			ModResourceFiles::Scope aScope(*aRegistration.mMod);
			if (aRegistration.mSave->ShouldSave(theBoard)) aSelected.push_back(&aKey);
		}
		if (!SyncOptionalHeader(theSave, HEADER, !aSelected.empty())) return !theSave->mFailed;
		int aCount = (int)aSelected.size();
		theSave->SyncInt(aCount);
		for (const auto* aSelectedKey : aSelected)
		{
			const auto& aKey = *aSelectedKey;
			const auto& aRegistration = gSaves.at(aKey);
			ModResourceFiles::Scope aScope(*aRegistration.mMod);
			auto aSave = aRegistration.mSave;
			WriteName(theSave, aKey.first);
			WriteName(theSave, aKey.second);
			int aVersion = aRegistration.mVersion;
			theSave->SyncInt(aVersion);
			int aSize = 0;
			uint8_t* aData = nullptr;
			aSave->SavingData(aData, aSize, theBoard, gModManager->getIExtraClass());
			bool aValid = ValidSize(aSize, theRemaining) && (!aSize || aData);
			if (aValid)
			{
				theSave->SyncInt(aSize);
				if (aSize) theSave->SyncBytes(aData, aSize);
			}
			if (aData) aSave->SavingDataFree(aData);
			if (!aValid || theSave->mFailed) return false;
		}
		return !theSave->mFailed;
	}

	static bool Read(SaveGameContext* theSave, Board* theBoard, int theRemaining)
	{
		int aCount = 0;
		theSave->SyncInt(aCount);
		if (theSave->mFailed || aCount < 1 || aCount > MAX_SYNCED_MOD_COUNT) return false;
		std::set<Key> aSeen;
		decltype(gPending) aPending;
		bool aMissing = false;
		for (int i = 0; i < aCount; ++i)
		{
			Key aKey;
			if (!SyncReadModId(theSave, aKey.first) || !SyncReadModId(theSave, aKey.second) ||
				aKey.first.empty() || aKey.second.empty() || aKey.first.find('\0') != std::string::npos ||
				aKey.second.find('\0') != std::string::npos || !aSeen.insert(aKey).second) return false;
			int aVersion = 0, aSize = 0;
			theSave->SyncInt(aVersion);
			theSave->SyncInt(aSize);
			if (theSave->mFailed || aVersion < 1 || !ValidSize(aSize, theRemaining)) return false;
			const auto& aBuffer = theSave->mBuffer;
			if (aBuffer.mReadBitPos < 0 || aBuffer.mDataBitSize < aBuffer.mReadBitPos ||
				(aSize && (aBuffer.mDataBitSize - aBuffer.mReadBitPos) / 8 < aSize + 4)) return false;
			std::vector<uint8_t> aData(aSize);
			if (aSize) theSave->SyncBytes(aData.data(), aSize);
			if (theSave->mFailed) return false;
			auto it = gSaves.find(aKey);
			if (it == gSaves.end() || it->second.mVersion != aVersion) aMissing = true;
			else aPending.emplace(aKey, std::move(aData));
		}
		if (aMissing && !HasWarning::ConfirmCleanup()) return false;
		for (auto& [key, data] : aPending)
		{
			auto& entry = gSaves.at(key);
			if (entry.mStage && !entry.mStage(entry.mSave, theBoard, data.data(), (int)data.size())) return false;
		}
		gPending.swap(aPending);
		gBoard = gPending.empty() ? nullptr : theBoard;
		return true;
	}

	bool Sync(SaveGameContext* theSave, Board* theBoard)
	{
		if (theSave->mReading)
		{
			Clear();
			ExtendedState::Begin(theBoard);
		}
		if (theSave->mFailed || !theBoard) return false;
		if (theSave->mReading && !SyncOptionalHeader(theSave, HEADER, false)) return !theSave->mFailed;
		constexpr int MAX_TOTAL = 16 << 20;
		if (!theSave->mReading) return Write(theSave, theBoard, MAX_TOTAL);
		if (Read(theSave, theBoard, MAX_TOTAL)) return true;
		ExtendedState::Begin(nullptr);
		return false;
	}

	// 成功恢复原版对象和地图之后，按本次的依赖顺序回调，不按旧存档中的顺序回调。
	void Restore(Board* theBoard)
	{
		if (!theBoard || gBoard != theBoard) return;
		ExtendedState::Restore(theBoard, ExtendedState::Phase::All);
		decltype(gPending) aPending;
		aPending.swap(gPending);
		gBoard = nullptr;
		for (const auto& aKey : gOrder)
		{
			auto it = aPending.find(aKey);
			if (it == aPending.end()) continue;
			const auto& aRegistration = gSaves.at(aKey);
			if (aRegistration.mStage) continue;
			ModResourceFiles::Scope aScope(*aRegistration.mMod);
			auto& aData = it->second;
			aRegistration.mSave->ReadingData(aData.empty() ? nullptr : aData.data(), (int)aData.size(),
				theBoard, gModManager->getIExtraClass());
		}
	}
}
