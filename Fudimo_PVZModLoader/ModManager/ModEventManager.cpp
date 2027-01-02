#include "../PVZ/PVZ.h"
#include "../ModInterface/ModInterfaceIncludes.h"
#include "ModManager.h"
#include "ModEventManager.h"
#include "ModTypeManager.h"
#include "ModLoaderLogger.h"
#undef ERROR
#include <map>
#include <list>
#include "BoardEvents.h"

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

	EventPriority Priority(ModInterface* theEvent)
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
		std::string mContract;
		int mMinVersion = 0;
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

	static bool gFrozen = false;
	static bool gRegisteringDeferred = false;
	static std::vector<IDeferredRegistration*> gDeferred;

	bool RegistryFrozen() { return gFrozen; }

	bool Defer(ModInformation* theMod, IDeferredRegistration* theObjects)
	{
		if (gFrozen || gRegisteringDeferred || !theMod || !theObjects || theObjects->GetVTableVersion() < 1 ||
			std::find(gDeferred.begin(), gDeferred.end(), theObjects) != gDeferred.end()) return false;
		gDeferred.push_back(theObjects);
		return true;
	}

	bool RegisterDeferred(ModInformation* theMod, IObjectRegistry* theRegistry)
	{
		if (!theMod || !theRegistry || gRegisteringDeferred || gFrozen) return false;
		if (gDeferred.empty()) return true;
		struct Finish { ~Finish() { gDeferred.clear(); gRegisteringDeferred = false; } } aFinish;
		gRegisteringDeferred = true;
		ModResourceFiles::Scope aScope(*theMod);
		for (auto aBatch : gDeferred)
			if (!aBatch->RegisterObjects(theRegistry)) return false;
		return true;
	}

	bool CreateRegistry(ModInformation* theMod, const char* theGroup, const char* theContract, int theMinVersion)
	{
		if (gFrozen || !theMod || !ModTypeManager::ValidName(theGroup) || !ModTypeManager::ValidName(theContract) ||
			theMinVersion < 1 || theMod->mModId == "pvz" || !std::string_view(theGroup).starts_with(theMod->mModId + ":")) return false;
		auto& aGroup = gGroups[theGroup];
		if (aGroup.mMinVersion || (!aGroup.mEntries.empty() && aGroup.mContract != theContract)) return false;
		aGroup.mContract = theContract;
		aGroup.mMinVersion = theMinVersion;
		return true;
	}

	bool RegisterEntry(ModInformation* theMod, const char* theGroup, const char* theName, ModInterface* theEntry,
		const char* theContract)
	{
		if (gFrozen || !theMod || !ModTypeManager::LocalName(theMod->mModId.c_str()) || theMod->mModId == "pvz" ||
			!ModTypeManager::ValidName(theGroup) || !ModTypeManager::LocalName(theName) ||
			(theContract && (!ModTypeManager::ValidName(theContract) || !strncmp(theGroup, "pvz:", 4))) ||
			!theEntry || theEntry->GetVTableVersion() < 1) return false;
		auto& aGroup = gGroups[theGroup];
		// 跨 Mod 提前登记的条目先保留，表的所有者必须在冻结前声明同一个接口。
		if (theContract && aGroup.mEntries.empty() && !aGroup.mMinVersion) aGroup.mContract = theContract;
		if (aGroup.mContract != (theContract ? theContract : "") || theEntry->GetVTableVersion() < aGroup.mMinVersion)
			return false;
		auto [it, inserted] = aGroup.mEntries.emplace(theMod->mModId + ":" + theName, theEntry);
		if (inserted) aGroup.mNames.push_back(it->first.c_str());
		else ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Duplicate registry entry %s / %s", theGroup, it->first.c_str());
		return inserted;
	}

	bool FreezeRegistry()
	{
		if (gFrozen) return true;
		if (gRegisteringDeferred || !gDeferred.empty()) return false;
		for (const auto& [name, group] : gGroups)
		{
			if (group.mContract.empty()) continue;
			if (!group.mMinVersion)
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::ERROR, "Missing registry owner for %s (%s)", name.c_str(), group.mContract.c_str());
				return false;
			}
			for (auto& [id, entry] : group.mEntries)
				if (entry->GetVTableVersion() < group.mMinVersion)
				{
					ModLoaderLogger::GetInstance().Log(LogLevel::ERROR, "Incompatible registry entry %s / %s", name.c_str(), id.c_str());
					return false;
				}
		}
		gFrozen = true;
		return true;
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

	ModInterface* FindEntry(const char* theGroup, const char* theName, int theMinVersion, const char* theContract)
	{
		if (!theGroup || !theName || theMinVersion < 1) return nullptr;
		auto aGroup = gGroups.find(theGroup);
		if (aGroup == gGroups.end()) return nullptr;
		if (theContract && (aGroup->second.mContract != theContract || !aGroup->second.mMinVersion)) return nullptr;
		theMinVersion = (std::max)(theMinVersion, aGroup->second.mMinVersion);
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

#include "EventDispatch.inl"

	ModEventResult Post(const char* theName, ModInterface* theData, ModEventDecision* theDecision)
	{
		if (theDecision) *theDecision = ModEventDecision::Default;
		if (GetCurrentThreadId() != gGameThread.load() || !theData || !ModTypeManager::ValidName(theName))
			return ModEventResult::Invalid;
		int version = theData->GetVTableVersion();
		if (version < 1) return ModEventResult::Invalid;
		auto it = gCustom.find(theName);
		if (it == gCustom.end() && !Listening(ModEventKind::Custom)) return ModEventResult::Continue;

		// 保存独立名称。监听者可退订，也可以嵌套发布另一种事件。
		static thread_local std::vector<std::string_view> stack;
		if (stack.size() >= 16 || std::find(stack.begin(), stack.end(), theName) != stack.end()) return ModEventResult::Invalid;
		std::string name(theName);
		stack.emplace_back(name);
		struct Pop { ~Pop() { stack.pop_back(); } } pop;
		Dispatch dispatch({ ModEventKind::Custom, -1, -1, nullptr, nullptr, name.c_str(), theData }, nullptr, version);
		if (it != gCustom.end())
		{
			for (auto& e : it->second)
			{
				if (version < e.mMinVersion || !dispatch.Before(e.mPriority)) continue;
				ModResourceFiles::Scope scope(*e.mMod);
				if (e.mEvent->OnEvent(name.c_str(), theData)) dispatch.Cancel();
			}
		}
		return dispatch.Finish(theDecision) ? ModEventResult::Cancelled : ModEventResult::Continue;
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
		// The staged dispatcher also needs legacy listener priorities after registration.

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
