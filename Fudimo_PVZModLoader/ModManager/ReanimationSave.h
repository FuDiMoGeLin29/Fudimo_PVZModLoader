#pragma once
#include "ExtraClassSyncFuncs.h"
#include "../ModInterface/INewReanimation.h"
#include <map>
#include "NewImageSaveHook.h"
#include "ModTypeManager.h"

//旧档只保存每个 Mod 的起始编号。新档对正在使用的新增动画另外记录稳定标识。
//只在保存和读取时建立索引，运行中仍然使用原版的连续编号。
namespace ReanimationSave
{
	// RAN2 记录了定义的轨道数，卸载 Mod 后仍可精确跳过它的轨道数据。
	using MissingTracks = std::map<int, int>;
	using AnimationKey = std::pair<std::string, std::string>;

	inline std::map<int, AnimationKey> GetKeys(ReanimationParams* theParams)
	{
		std::map<int, AnimationKey> aKeys;
		const auto& aAnimations = gModManager->getINewReanimations();
		for (auto& aMod : gModManager->getMods())
		{
			std::map<std::string, int> aFileCounts;
			for (int i = 0; i < aMod.mNewReanimationCount; i++)
			{
				int aType = aMod.mNewReanimationStartType + i;
				auto aNew = aAnimations[aType - NUM_REANIMS];
				const char* aId = aNew->GetVTableVersion() >= 2 ? aNew->GetReanimationId() : nullptr;
				std::string aName;
				if (aId && *aId)
				{
					aName = std::string("id:") + aId;
				}
				else
				{
					const char* aFile = theParams[aType].mReanimFileName;
					if (!aFile || !*aFile) continue;
					std::string aPath = aFile;
					for (char& c : aPath)
					{
						if (c == '/') c = '\\';
						if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
					}
					aName = "file:" + std::to_string(aFileCounts[aPath]++) + ":" + aPath;
				}
				aKeys[aType] = { aMod.mModId, aName };
			}
		}
		return aKeys;
	}

	inline bool SyncName(SaveGameContext* theSave, std::string& theName)
	{
		if (theSave->mReading) return SyncReadModId(theSave, theName) && !theSave->mFailed;
		if (theName.size() > MAX_SYNCED_MOD_ID_SIZE) return false;
		int aLength = (int)theName.size();
		theSave->SyncInt(aLength);
		if (aLength) theSave->SyncBytes(theName.data(), aLength);
		return !theSave->mFailed;
	}

	inline bool SyncTypes(SaveGameContext* theSave, DataArray<Reanimation>& theAnimations,
		ReanimationParams* theParams, ReanimatorDefinition* theDefs, void (*theLoad)(int),
		std::vector<ObjectTypeRange>& theTypes, MissingTracks* theMissing = nullptr)
	{
		theTypes.clear();
		if (theMissing) theMissing->clear();
		std::map<int, int> aUsed;
		if (!theSave->mReading)
		{
			Reanimation* aReanim = nullptr;
			while (theAnimations.IterateNext(aReanim))
			{
				if (aReanim->mReanimationType >= NUM_REANIMS)
				{
					// -1 表示目前只有类型引用，尚未找到使用该定义的实例。0 则表示定义确实没有轨道。
					aUsed.emplace(aReanim->mReanimationType, -1);
				}
				//定义编号和对象类型是两份独立的数据，原版按定义的轨道数读写后续字节。
				if (!aReanim->mDefinition) return false;
				uintptr_t aOffset = (uintptr_t)aReanim->mDefinition - (uintptr_t)theDefs;
				size_t aType = aOffset / sizeof(ReanimatorDefinition);
				if (aOffset % sizeof(ReanimatorDefinition) ||
					aType >= NUM_REANIMS + gModManager->getINewReanimations().size()) return false;
				if (aReanim->mDefinition->mTrackCount < 0 ||
					(aReanim->mDefinition->mTrackCount && !aReanim->mTrackInstances)) return false;
				if (aType >= NUM_REANIMS) aUsed[(int)aType] = aReanim->mDefinition->mTrackCount;
			}
		}
		if (!SyncOptionalHeader(theSave, 0x324E4152, !aUsed.empty())) return !theSave->mFailed; // RAN2
		auto aKeys = GetKeys(theParams);
		std::map<AnimationKey, int> aCurrent;
		for (const auto& aPair : aKeys)
		{
			if (!aCurrent.emplace(aPair.second, aPair.first).second) aCurrent[aPair.second] = -1;
		}
		int aCount = (int)aUsed.size();
		theSave->SyncInt(aCount);
		if (aCount <= 0 || aCount > DATA_ARRAY_MAX_SIZE * 2) return false;
		auto aNext = aUsed.begin();
		for (int i = 0; i < aCount; i++)
		{
			int aOld = 0;
			int aTracks = 0;
			AnimationKey aKey;
			if (!theSave->mReading)
			{
				aOld = aNext->first;
				aTracks = aNext->second;
				++aNext;
				auto aFound = aKeys.find(aOld);
				if (aFound == aKeys.end()) return false;
				aKey = aFound->second;
			}
			theSave->SyncInt(aOld);
			theSave->SyncInt(aTracks);
			if (aOld < NUM_REANIMS || aTracks < -1 || (!theTypes.empty() && aOld <= theTypes.back().mOldStart) ||
				!SyncName(theSave, aKey.first) || !SyncName(theSave, aKey.second)) return false;
			if (theSave->mReading && aKey.second.compare(0, 3, "id:") == 0)
			{
				auto anId = ModTypeManager::GetAlias(ModType::Reanimation, aKey.first, aKey.second.substr(3));
				if (anId) aKey.second = "id:" + *anId;
			}
			auto aFound = aCurrent.find(aKey);
			// 重复标识无法确定归属。缺少定义或轨道布局变化时，可以按存档中的旧轨道数跳过。
			if (aFound != aCurrent.end() && aFound->second < NUM_REANIMS) return false;
			if (!theSave->mReading)
			{
				if (aFound == aCurrent.end()) return false;
				continue;
			}
			bool aMissing = aFound == aCurrent.end();
			if (!aMissing && aTracks >= 0)
			{
				theLoad(aFound->second);
				aMissing = theDefs[aFound->second].mTrackCount != aTracks;
			}
			if (aMissing)
			{
				if (!theMissing || aTracks > DATA_ARRAY_MAX_SIZE || !HasWarning::ConfirmCleanup()) return false;
				theMissing->emplace(aOld, aTracks);
				theTypes.push_back({ aOld, 0, 0 });
			}
			else theTypes.push_back({ aOld, aFound->second, 1 });
		}
		return !theSave->mFailed;
	}

	// 原版还要逐个读取动画定义和轨道。这里只标记待删除的 ID，等 FinishRead 再释放槽位，以免后续数据错位。
	inline void MarkRemoved(DataArray<Reanimation>& theAnimations, const MissingTracks& theMissing)
	{
		if (!theAnimations.mBlock || theAnimations.mMaxUsedCount > theAnimations.mMaxSize) return;
		Reanimation* aReanim = nullptr;
		while (theAnimations.IterateNext(aReanim))
		{
			if (theMissing.count(aReanim->mReanimationType))
			{
				BoardTypeSave::RemoveAnimation(theAnimations.DataArrayGetID(aReanim));
				aReanim->mReanimationType = REANIM_NONE;
			}
		}
	}

	// 原版单独保存 mDefinition 的数组下标。它可以与 mReanimationType 不同。
	// 只重绑定义，后面的原版逻辑负责按新定义分配轨道、恢复播放进度和贴图。
	inline void ReadDefinition(SaveGameContext* theSave, Reanimation* theAnimation,
		ReanimatorDefinition* theDefs, int theCount, void (*theLoad)(int),
		const std::vector<ObjectTypeRange>& theTypes, const MissingTracks& theMissing, unsigned int theId)
	{
		int aType = -1;
		theSave->SyncInt(aType);
		auto aMissing = theMissing.find(aType);
		if (aType >= NUM_REANIMS && aMissing == theMissing.end()) aType = GetNewObjectType(theTypes, aType);

		// 刚读入的是上次进程的裸指针。失败时也不能让原版按旧指针释放轨道。
		theAnimation->mTrackInstances = nullptr;
		int aTracks = -1;
		if (aMissing != theMissing.end())
		{
			BoardTypeSave::RemoveAnimation(theId);
			aTracks = aMissing->second;
		}
		else if (!theSave->mFailed && theDefs && aType >= 0 && aType < theCount)
		{
			theLoad(aType);
			auto& aDef = theDefs[aType];
			if (aDef.mTrackCount >= 0 && (!aDef.mTrackCount || aDef.mTracks))
			{
				if (!BoardTypeSave::DiscardAnimation(theId))
				{
					theAnimation->mDefinition = &aDef;
					return;
				}
				aTracks = aDef.mTrackCount;
			}
		}
		static ReanimatorDefinition aEmpty = {};
		theAnimation->mDefinition = &aEmpty;
		theAnimation->mDead = true;
		if (theSave->mFailed || aTracks < 0 || aTracks > DATA_ARRAY_MAX_SIZE)
		{
			theSave->mFailed = true;
			return;
		}
		if (!aTracks) return;
		static_assert(sizeof(ReanimatorTrackInstance) == 0x60);
		std::vector<uint8_t> aBytes(aTracks * sizeof(ReanimatorTrackInstance));
		theSave->SyncBytes(aBytes.data(), (int)aBytes.size());
		for (int i = 0; i < aTracks && !theSave->mFailed; i++)
		{
			unsigned int aAttachment = 0;
			memcpy(&aAttachment, aBytes.data() + i * sizeof(ReanimatorTrackInstance) +
				offsetof(ReanimatorTrackInstance, mAttachmentID), sizeof(aAttachment));
			BoardTypeSave::RemoveAttachment(aAttachment);
			NewImageSaveHook::SkipImage(theSave);
		}
	}

	using PendingReads = std::vector<PendingObjectRead<Reanimation>>;

	// 等原版恢复完轨道和贴图，再回收缺失的动画并分发剩余实例的自定义存档。
	inline void FinishRead(SaveGameContext* theSave, DataArray<Reanimation>& theAnimations, PendingReads& thePending)
	{
		PendingReads aReads;
		aReads.swap(thePending);
		if (theSave->mFailed) return;
		Reanimation* aRemoved = nullptr;
		while (theAnimations.IterateNext(aRemoved))
		{
			if (BoardTypeSave::DiscardAnimation(theAnimations.DataArrayGetID(aRemoved)))
				theAnimations.DataArrayFree(aRemoved);
		}
		for (auto& aRead : aReads)
		{
			// 前一个 Mod 的回调可能已经删除、复用了同一槽位。
			auto* aReanim = theAnimations.DataArrayTryToGet(aRead.mId);
			if (!aReanim) continue;
			aRead.mSave->ReadingData(aRead.mData.data(), (int)aRead.mData.size(), aReanim, gModManager->getIExtraClass());
		}
	}
}
