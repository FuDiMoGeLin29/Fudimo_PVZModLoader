#include "../PVZ/PVZ.h"
#include "../ModInterface/ModInterfaceIncludes.h"
#include "ModManager.h"
#include "ModEventManager.h"
#include "ModTypeManager.h"
#include <map>

namespace ModEventManager
{
	struct PendingMessage
	{
		ModInformation* mSender;
		ModInformation* mTarget;
		std::string mKey;
		std::vector<unsigned char> mData;
	};
	static std::vector<PendingMessage> gMessages;
	static size_t gMessageBytes = 0;
	static ModInformation* gSender = nullptr;
	static std::map<ModInterface*, Listener<ModInterface>> gObjectEvents;
	static std::map<std::pair<CapabilityTarget, std::string>, Listener<ICapabilityProvider>> gProviders;

	void Track(ModInformation* theMod, ModInterface* theEvent)
	{
		if (theMod && theEvent)
			gObjectEvents.emplace(theEvent, Listener<ModInterface>{ theMod, theEvent, EventPriority::Normal });
	}

	bool SetPriority(ModInformation* theMod, ModInterface* theEvent, EventPriority thePriority)
	{
		auto it = gObjectEvents.find(theEvent);
		if (!theMod || it == gObjectEvents.end() || it->second.mMod != theMod || !ValidPriority(thePriority)) return false;
		it->second.mPriority = thePriority;
		return true;
	}

	static EventPriority Priority(ModInterface* theEvent)
	{
		auto it = gObjectEvents.find(theEvent);
		return it == gObjectEvents.end() ? EventPriority::Normal : it->second.mPriority;
	}

	template<typename T>
	static void Sort(std::vector<T*>& theList)
	{
		std::stable_sort(theList.begin(), theList.end(), [](T* a, T* b) { return Priority(a) < Priority(b); });
	}

	template<typename T>
	static void Sort(std::vector<Listener<T>>& theList)
	{
		std::stable_sort(theList.begin(), theList.end(), [](const auto& a, const auto& b) { return a.mPriority < b.mPriority; });
	}

	// 表通过 ModId:名称 区分。让扩展 Mod 在定义表的 Mod 之前注册也能按名称取得条目。
	struct Group
	{
		std::map<std::string, ModInterface*> mEntries;
		std::vector<const char*> mNames;
	};

	struct CustomListener
	{
		ModInformation* mMod;
		ICustomEvent* mEvent;
		int mMinVersion;
		EventPriority mPriority;
	};
	static std::map<std::string, Group> gGroups;
	static std::map<std::string, std::vector<CustomListener>> gCustom;
	static constexpr const char* INTERFACES = "pvz:interfaces";

	bool RegisterEntry(ModInformation* theMod, const char* theGroup, const char* theName, ModInterface* theEntry)
	{
		if (!theMod || !ModTypeManager::LocalName(theMod->mModId.c_str()) || theMod->mModId == "pvz" ||
			!ModTypeManager::ValidName(theGroup) || !ModTypeManager::LocalName(theName) ||
			!theEntry || theEntry->GetVTableVersion() < 1) return false;
		auto& aGroup = gGroups[theGroup];
		auto [it, inserted] = aGroup.mEntries.emplace(theMod->mModId + ":" + theName, theEntry);
		if (inserted) aGroup.mNames.push_back(it->first.c_str());
		return inserted;
	}

	int EntryCount(const char* theGroup)
	{
		if (!theGroup) return 0;
		auto it = gGroups.find(theGroup);
		return it == gGroups.end() ? 0 : (int)it->second.mNames.size();
	}

	const char* EntryName(const char* theGroup, int theIndex)
	{
		if (!theGroup) return nullptr;
		auto it = gGroups.find(theGroup);
		if (it == gGroups.end() || (size_t)theIndex >= it->second.mNames.size()) return nullptr;
		return it->second.mNames[theIndex];
	}

	ModInterface* FindEntry(const char* theGroup, const char* theName, int theMinVersion)
	{
		if (!theGroup || !theName || theMinVersion < 1) return nullptr;
		auto aGroup = gGroups.find(theGroup);
		if (aGroup == gGroups.end()) return nullptr;
		auto it = aGroup->second.mEntries.find(theName);
		if (it == aGroup->second.mEntries.end() || it->second->GetVTableVersion() < theMinVersion) return nullptr;
		return it->second;
	}

	bool RegisterCustom(ModInformation* theMod, const char* theName, ICustomEvent* theEvent,
		int theMinVersion, EventPriority thePriority)
	{
		if (!theMod || !ModTypeManager::ValidName(theName) || !theEvent || theEvent->GetVTableVersion() < 1 ||
			theMinVersion < 1 || !ValidPriority(thePriority)) return false;
		auto& aList = gCustom[theName];
		for (const auto& e : aList) if (e.mEvent == theEvent) return false;
		aList.push_back({ theMod, theEvent, theMinVersion, thePriority });
		return true;
	}

	ModEventResult Post(const char* theName, ModInterface* theData)
	{
		if (GetCurrentThreadId() != gGameThread.load() || !theData || !ModTypeManager::ValidName(theName))
			return ModEventResult::Invalid;
		auto it = gCustom.find(theName);
		if (it == gCustom.end()) return ModEventResult::Continue;

		// 允许串联不同事件，但不允许 A -> B -> A。异常退出时也要恢复外层的分发状态。
		static std::vector<const void*> aStack;
		if (aStack.size() >= 16 || std::find(aStack.begin(), aStack.end(), &it->second) != aStack.end())
			return ModEventResult::Invalid;
		aStack.push_back(&it->second);
		struct Pop { ~Pop() { aStack.pop_back(); } } aPop;
		int aVersion = theData->GetVTableVersion();
		if (aVersion < 1) return ModEventResult::Invalid;
		for (const auto& e : it->second)
		{
			if (aVersion < e.mMinVersion) continue;
			ModResourceFiles::Scope aScope(*e.mMod);
			if (e.mEvent->OnEvent(it->first.c_str(), theData)) return ModEventResult::Cancelled;
		}
		return ModEventResult::Continue;
	}

	bool RegisterInterface(ModInformation* theMod, const char* theName, ModInterface* theInterface)
	{
		return RegisterEntry(theMod, INTERFACES, theName, theInterface);
	}

	bool RegisterCapability(ModInformation* theMod, CapabilityTarget theTarget, const char* theName, ICapabilityProvider* theProvider)
	{
		if (!theMod || !ModTypeManager::LocalName(theMod->mModId.c_str()) || !ModTypeManager::LocalName(theName) ||
			theTarget < CapabilityTarget::Board || theTarget >= CapabilityTarget::TargetCount ||
			!theProvider || theProvider->GetVTableVersion() < 1) return false;
		auto aKey = std::make_pair(theTarget, theMod->mModId + ":" + theName);
		return gProviders.emplace(aKey, Listener<ICapabilityProvider>{ theMod, theProvider, EventPriority::Normal }).second;
	}

	ModInterface* FindInterface(const char* theName, int theMinVersion)
	{
		return FindEntry(INTERFACES, theName, theMinVersion);
	}

	ModInterface* GetCapability(CapabilityTarget theTarget, void* theObject, const char* theName, int theMinVersion)
	{
		if (!theObject || !theName || theMinVersion < 1) return nullptr;
		auto it = gProviders.find({ theTarget, theName });
		if (it == gProviders.end()) return nullptr;
		ModResourceFiles::Scope aScope(*it->second.mMod);
		auto aResult = it->second.mEvent->GetCapability(theObject);
		return aResult && aResult->GetVTableVersion() >= theMinVersion ? aResult : nullptr;
	}

	bool Send(ModInformation* theSender, const char* theModId, const char* theKey, const void* theData, int theSize)
	{
		if (!gModManager->IsMainThread()) return false;
		if (!theSender) theSender = gSender;
		if (!theSender || !theModId || !ModTypeManager::LocalName(theKey) || theSize < 0 || theSize > 65536 ||
			(theSize && !theData) || gMessages.size() >= 4096 || gMessageBytes + theSize > 4 * 1024 * 1024) return false;
		auto aTarget = gModManager->getModInformation(theModId);
		if (!aTarget) return false;
		PendingMessage aMessage{ theSender, aTarget, theKey, {} };
		if (theSize)
		{
			auto aData = (const unsigned char*)theData;
			aMessage.mData.assign(aData, aData + theSize);
		}
		gMessageBytes += theSize;
		gMessages.push_back(std::move(aMessage));
		return true;
	}

	void AfterRegistration(IModInformation* theInformation)
	{
		for (auto& [aName, aList] : gCustom)
			std::stable_sort(aList.begin(), aList.end(), [](const auto& a, const auto& b) { return a.mPriority < b.mPriority; });
		Sort(gBoardEvents);
		Sort(gSeedPacketEvents);
		Sort(gLootModifiers);
		Sort(gModManager->getIPlantEvents());
		Sort(gModManager->getIProjectileEvents());
		Sort(gModManager->getIZombieEvents());
		Sort(gModManager->getIReanimationEvents());
		Sort(gModManager->getILawnMowerEvents());
		Sort(gModManager->getICoinEvents());
		Sort(gModManager->getIGridItemEvents());
		gObjectEvents.clear();

		for (const auto& aListener : gModEvents)
		{
			ModResourceFiles::Scope aScope(*aListener.mMod);
			gSender = aListener.mMod;
			aListener.mEvent->AfterRegistration(theInformation);
			gSender = nullptr;
		}

		// 发送阶段已经结束，OnMessage 不能再次向队列中添加消息。
		for (const auto& aMessage : gMessages)
		{
			ModMessage aView{ aMessage.mSender->mModId.c_str(), aMessage.mKey.c_str(),
				aMessage.mData.empty() ? nullptr : aMessage.mData.data(), (int)aMessage.mData.size() };
			for (const auto& aListener : gModEvents)
			{
				if (aListener.mMod != aMessage.mTarget) continue;
				ModResourceFiles::Scope aScope(*aListener.mMod);
				aListener.mEvent->OnMessage(aView);
			}
		}
		gMessages.clear();
		gMessageBytes = 0;
	}

	void AfterDefinitions(IModInformation* theInformation)
	{
		ModTypeManager::gDefinitionsReady = true;
		ForEach(gModEvents, [=](IModEvent* e) { e->AfterDefinitions(theInformation); });
	}
}
