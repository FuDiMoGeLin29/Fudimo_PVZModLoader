#pragma once
#include "ModTypeManager.h"
#include "ModResourceFiles.h"
#include <climits>

// 每个类别独立编号。只在 ModInit 期间追加，发布后表和接口地址保持稳定。
template<class T, ModType Kind, int FirstType, int MaxVersion = 1>
class NewTypeTable
{
public:
	struct Entry
	{
		ModInformation* mMod;
		T* mObject;
		std::string mId;
	};
	std::vector<Entry> mEntries;

	int Register(ModInformation* theMod, T* theObject, bool thePersistent = false)
	{
		if (!theMod || !theObject) return -1;
		const int version = theObject->GetVTableVersion();
		if (version < 1 || version > MaxVersion ||
			!ModTypeManager::LocalName(theMod->mModId.c_str()) || theMod->mModId == "pvz" ||
			mEntries.size() >= INT_MAX - FirstType) return -1;
		ModResourceFiles::Scope scope(*theMod);
		const char* id = theObject->GetTypeId();
		if (!ModTypeManager::LocalName(id)) return -1;
		auto key = ModTypeManager::TypeName(Kind, theMod->mModId + ":" + id);
		int type = FirstType + (int)mEntries.size();
		if (thePersistent)
		{
			int saved = PersistentKey(key.second);
			for (const auto& entry : mEntries)
				if (PersistentKey(entry.mMod->mModId + ":" + entry.mId) == saved) return -1;
		}
		if (!ModTypeManager::gRegisteredTypes.emplace(key, type).second) return -1;
		mEntries.push_back({ theMod, theObject, id });
		return type;
	}

	const Entry* Find(int theType) const
	{
		auto index = (unsigned)theType - FirstType;
		return index < mEntries.size() ? &mEntries[index] : nullptr;
	}

	// 盆栽等按原版固定大小保存的对象使用负编号携带名称标识，不挤占别的成员。
	// 若暂时缺少 Mod 则保留标识，重新启用后仍可恢复。发生哈希冲突时拒绝绑定。
	static int PersistentKey(const std::string& name)
	{
		unsigned hash = 2166136261u;
		for (unsigned char c : name) hash = (hash ^ c) * 16777619u;
		return (int)(hash | 0x80000000u);
	}

	template<class Type>
	Type SavedType(Type type) const
	{
		auto e = Find(type);
		return e ? (Type)PersistentKey(e->mMod->mModId + ":" + e->mId) : type;
	}

	template<class Type>
	Type RestoreType(Type type) const
	{
		if ((int)type >= 0) return type;
		int found = -1;
		for (int i = FirstType; i < Size(); ++i)
		{
			if (SavedType((Type)i) != type) continue;
			if (found >= 0) return type;
			found = i;
		}
		for (const auto& [alias, target] : ModTypeManager::gAliases)
		{
			if (alias.first != Kind || PersistentKey(alias.second) != (int)type) continue;
			int candidate = ModTypeManager::Find(Kind, alias.second.c_str());
			if (found >= 0 && found != candidate) return type;
			found = candidate;
		}
		return Find(found) ? (Type)found : type;
	}

	int Size() const { return FirstType + (int)mEntries.size(); }
	bool Empty() const { return mEntries.empty(); }
};
