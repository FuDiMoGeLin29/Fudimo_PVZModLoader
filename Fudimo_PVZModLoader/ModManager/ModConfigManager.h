#pragma once
#include "ModEventManager.h"
#include <map>

namespace ModConfigManager
{
	struct KeyBinding
	{
		ModInformation* mMod;
		IKeyBinding* mBinding;
		EventPriority mPriority;
		int* mKey;
	};
	inline std::vector<KeyBinding> gBindings;

	inline bool KeyDown(Board* theBoard, int theKey)
	{
		if (theKey <= 0 || theKey > 255) return false;
		for (const auto& aBinding : gBindings)
		{
			if (*aBinding.mKey != theKey) continue;
			ModResourceFiles::Scope aScope(*aBinding.mMod);
			if (aBinding.mBinding->KeyDown(theBoard, theKey)) return true;
		}
		return false;
	}

	bool RegisterBool(ModInformation* theMod, const char* theName, bool& theValue, const char* theDescription = nullptr);
	bool RegisterInt(ModInformation* theMod, const char* theName, int& theValue, int theMin, int theMax, const char* theDescription = nullptr);
	bool RegisterFloat(ModInformation* theMod, const char* theName, float& theValue, float theMin, float theMax, const char* theDescription = nullptr);
	bool RegisterString(ModInformation* theMod, const char* theName, char* theBuffer, int theCapacity, const char* theDescription = nullptr);
	bool RegisterKey(ModInformation* theMod, const char* theName, int theDefaultKey, IKeyBinding* theBinding, EventPriority thePriority, const char* theDescription = nullptr);
	int GetKey(const char* theName);
	void Init();
	bool Reload();
}
