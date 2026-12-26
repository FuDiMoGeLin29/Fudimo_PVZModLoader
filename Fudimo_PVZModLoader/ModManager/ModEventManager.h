#pragma once
#include "../ModInterface/IModEvent.h"
#include "../ModInterface/ICustomEvent.h"
#include "../ModInterface/IBoardEvent.h"
#include "../ModInterface/ISeedPacketEvent.h"
#include "../ModInterface/ILootModifier.h"
#include "../ModInterface/ICapabilityProvider.h"
#include "../ModInterface/IKeyBinding.h"
#include "ModResourceFiles.h"
#include <atomic>
#include <vector>

namespace ModEventManager
{
	template<typename T>
	struct Listener
	{
		ModInformation* mMod;
		T* mEvent;
		EventPriority mPriority;
	};

	inline std::vector<Listener<IModEvent>> gModEvents;
	inline std::vector<Listener<IBoardEvent>> gBoardEvents;
	inline std::vector<Listener<ISeedPacketEvent>> gSeedPacketEvents;
	inline std::vector<Listener<ILootModifier>> gLootModifiers;
	inline std::atomic<DWORD> gGameThread = 0;

	inline bool ValidPriority(EventPriority thePriority)
	{
		return thePriority >= EventPriority::Highest && thePriority <= EventPriority::Lowest;
	}

	template<typename T>
	bool Register(std::vector<Listener<T>>& theList, ModInformation* theMod, T* theEvent,
		EventPriority thePriority = EventPriority::Normal)
	{
		if (!theMod || !theEvent || !ValidPriority(thePriority) || theEvent->GetVTableVersion() < 1) return false;
		for (const auto& aListener : theList)
			if (aListener.mEvent == theEvent) return false;
		theList.push_back({ theMod, theEvent, thePriority });
		return true;
	}

	// 关卡事件不构造临时事件对象。各 Mod 的回调中仍然按其所在目录查找资源。
	template<typename T, typename Func>
	void ForEach(const std::vector<Listener<T>>& theList, Func theFunc)
	{
		for (const auto& aListener : theList)
		{
			ModResourceFiles::Scope aScope(*aListener.mMod);
			theFunc(aListener.mEvent);
		}
	}

	template<typename T, typename Func>
	bool Consumed(const std::vector<Listener<T>>& theList, Func theFunc)
	{
		for (const auto& aListener : theList)
		{
			ModResourceFiles::Scope aScope(*aListener.mMod);
			if (theFunc(aListener.mEvent)) return true;
		}
		return false;
	}

	template<typename Func>
	bool Consumed(Func theFunc)
	{
		return Consumed(gBoardEvents, theFunc);
	}

	inline void LoadingCompleted(LawnApp* theApp)
	{
		gGameThread.store(GetCurrentThreadId());
		ForEach(gModEvents, [=](IModEvent* e) { e->LoadingCompleted(theApp); });
	}

	inline void Shutdown(LawnApp* theApp)
	{
		gGameThread.store(0);
		for (auto it = gModEvents.rbegin(); it != gModEvents.rend(); ++it)
		{
			ModResourceFiles::Scope aScope(*it->mMod);
			it->mEvent->Shutdown(theApp);
		}
	}

	void Track(ModInformation* theMod, ModInterface* theEvent);
	bool SetPriority(ModInformation* theMod, ModInterface* theEvent, EventPriority thePriority);
	bool RegisterEntry(ModInformation* theMod, const char* theGroup, const char* theName, ModInterface* theEntry);
	int EntryCount(const char* theGroup);
	const char* EntryName(const char* theGroup, int theIndex);
	ModInterface* FindEntry(const char* theGroup, const char* theName, int theMinVersion);
	bool RegisterCustom(ModInformation* theMod, const char* theName, ICustomEvent* theEvent, int theMinVersion, EventPriority thePriority);
	ModEventResult Post(const char* theName, ModInterface* theData);
	bool RegisterInterface(ModInformation* theMod, const char* theName, ModInterface* theInterface);
	bool RegisterCapability(ModInformation* theMod, CapabilityTarget theTarget, const char* theName, ICapabilityProvider* theProvider);
	ModInterface* FindInterface(const char* theName, int theMinVersion);
	ModInterface* GetCapability(CapabilityTarget theTarget, void* theObject, const char* theName, int theMinVersion);
	bool Send(ModInformation* theSender, const char* theModId, const char* theKey, const void* theData, int theSize);
	void AfterRegistration(IModInformation* theInformation);
	void AfterDefinitions(IModInformation* theInformation);
}
