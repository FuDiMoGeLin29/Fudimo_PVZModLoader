#pragma once
#include "ExtraClassSyncFuncs.h"
#include "../ModInterface/INewReanimation.h"
#include <map>

//旧档只保存每个 Mod 的起始编号。新档对正在使用的新增动画另外记录稳定标识。
//只在保存和读取时建立索引，运行中仍然使用原版的连续编号。
namespace ReanimationSave
{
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
		std::vector<ObjectTypeRange>& theTypes)
	{
		theTypes.clear();
		std::map<int, int> aUsed;
		if (!theSave->mReading)
		{
			Reanimation* aReanim = nullptr;
			while (theAnimations.IterateNext(aReanim))
			{
				if (aReanim->mReanimationType >= NUM_REANIMS)
				{
					aUsed.emplace(aReanim->mReanimationType, -1);
				}
				//定义编号和对象类型是两份独立的数据，原版按定义的轨道数读写后续字节。
				if (!aReanim->mDefinition) continue;
				uintptr_t aOffset = (uintptr_t)aReanim->mDefinition - (uintptr_t)theDefs;
				size_t aType = aOffset / sizeof(ReanimatorDefinition);
				if (aOffset % sizeof(ReanimatorDefinition) ||
					aType >= NUM_REANIMS + gModManager->getINewReanimations().size()) return false;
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
			auto aFound = aCurrent.find(aKey);
			if (aFound == aCurrent.end() || aFound->second < NUM_REANIMS) return false;
			if (theSave->mReading)
			{
				int aType = aFound->second;
				if (aTracks >= 0)
				{
					theLoad(aType);
					if (theDefs[aType].mTrackCount != aTracks) return false;
				}
				theTypes.push_back({ aOld, aType, 1 });
			}
		}
		return !theSave->mFailed;
	}
}
