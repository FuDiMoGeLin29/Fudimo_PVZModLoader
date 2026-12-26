#include "ModConfigManager.h"
#include "ModIni.h"
#include "ModLoaderLogger.h"
#include <charconv>
#include <cmath>
#include <set>
#include <variant>

namespace ModConfigManager
{
	using Value = std::variant<bool, int, float, std::string>;
	struct Entry
	{
		void* mAddress;
		Value mDefault;
		double mMin = 0;
		double mMax = 0;
		std::string mDescription;
	};

	using Key = std::pair<std::string, std::string>;
	using Settings = std::map<Key, Entry>;
	static std::map<ModInformation*, Settings> gSettings;
	static std::map<std::string, int> gKeys;
	static bool gReloading = false;

	static bool Add(ModInformation* theMod, const char* theName, Entry theEntry, const char* theDescription, const char* theSection = "Config")
	{
		if (!theMod || !ModIni::ValidKey(theName)) return false;
		if (theDescription)
		{
			theEntry.mDescription = theDescription;
			if (theEntry.mDescription.size() > 512 || theEntry.mDescription.find_first_of("\r\n") != std::string::npos) return false;
		}
		return gSettings[theMod].emplace(Key(theSection, theName), std::move(theEntry)).second;
	}

	bool RegisterBool(ModInformation* theMod, const char* theName, bool& theValue, const char* theDescription)
	{
		return Add(theMod, theName, { &theValue, theValue }, theDescription);
	}

	bool RegisterInt(ModInformation* theMod, const char* theName, int& theValue, int theMin, int theMax, const char* theDescription)
	{
		return theValue >= theMin && theValue <= theMax &&
			Add(theMod, theName, { &theValue, theValue, (double)theMin, (double)theMax }, theDescription);
	}

	bool RegisterFloat(ModInformation* theMod, const char* theName, float& theValue, float theMin, float theMax, const char* theDescription)
	{
		return std::isfinite(theMin) && std::isfinite(theMax) && theValue >= theMin && theValue <= theMax &&
			Add(theMod, theName, { &theValue, theValue, theMin, theMax }, theDescription);
	}

	bool RegisterString(ModInformation* theMod, const char* theName, char* theBuffer, int theCapacity, const char* theDescription)
	{
		if (!theBuffer || theCapacity <= 0 || theCapacity > 65536 || !memchr(theBuffer, 0, theCapacity)) return false;
		std::string aText(theBuffer);
		if (aText.find_first_of("\r\n") != std::string::npos || ModIni::Trim(aText) != aText) return false;
		return Add(theMod, theName, { theBuffer, std::move(aText), 0, (double)theCapacity - 1 }, theDescription);
	}

	bool RegisterKey(ModInformation* theMod, const char* theName, int theDefaultKey, IKeyBinding* theBinding, EventPriority thePriority, const char* theDescription)
	{
		if (!theMod || !ModIni::ValidKey(theName) || !theBinding || theBinding->GetVTableVersion() < 1 ||
			theDefaultKey < 0 || theDefaultKey > 255 || !ModEventManager::ValidPriority(thePriority)) return false;
		auto aResult = gKeys.emplace(theMod->mModId + ":" + theName, theDefaultKey);
		if (!aResult.second) return false;
		auto aKey = &aResult.first->second;
		if (!Add(theMod, theName, { aKey, theDefaultKey, 0, 255 }, theDescription, "Keys"))
		{
			gKeys.erase(aResult.first);
			return false;
		}
		gBindings.push_back({ theMod, theBinding, thePriority, aKey });
		return true;
	}

	int GetKey(const char* theName)
	{
		if (!theName) return -1;
		auto it = gKeys.find(theName);
		return it == gKeys.end() ? -1 : it->second;
	}

	static std::string Text(const Value& theValue)
	{
		if (auto a = std::get_if<bool>(&theValue)) return *a ? "true" : "false";
		if (auto a = std::get_if<int>(&theValue)) return std::to_string(*a);
		if (auto a = std::get_if<float>(&theValue))
		{
			char aBuffer[64];
			auto aResult = std::to_chars(aBuffer, aBuffer + sizeof(aBuffer), *a);
			return std::string(aBuffer, aResult.ptr);
		}
		return std::get<std::string>(theValue);
	}

	static std::string Defaults(const Settings& theSettings, bool theHints = true)
	{
		std::string aText, aSection;
		for (const auto& [aKey, anEntry] : theSettings)
		{
			if (aSection != aKey.first)
			{
				aSection = aKey.first;
				if (!aText.empty()) aText += "\r\n";
				aText += "[" + aSection + "]\r\n";
			}
			auto value = Text(anEntry.mDefault);
			if (!theHints)
			{
				aText += aKey.second + "=" + value + "\r\n";
				if (aText.size() > 65536) return {};
				continue;
			}
			// 启动器只读文本。将类型、范围和默认值放在注释中，手工编辑仍按普通 INI 处理。
			if (!anEntry.mDescription.empty()) aText += "; @Label " + anEntry.mDescription + "\r\n";
			aText += "; @Fudimo " + aKey.second + " ";
			if (aSection == "Keys") aText += "key 0 255";
			else if (std::holds_alternative<bool>(anEntry.mDefault)) aText += "bool 0 1";
			else if (std::holds_alternative<int>(anEntry.mDefault))
				aText += "int " + Text((int)anEntry.mMin) + " " + Text((int)anEntry.mMax);
			else if (std::holds_alternative<float>(anEntry.mDefault))
				aText += "float " + Text((float)anEntry.mMin) + " " + Text((float)anEntry.mMax);
			else aText += "string 0 " + Text((int)anEntry.mMax);
			aText += " " + value + "\r\n" + aKey.second + "=" + value + "\r\n";
			if (aText.size() > 65536) return {};
		}
		return aText;
	}

	static bool Parse(const Entry& theEntry, const std::string& theText, Value& theValue)
	{
		if (auto a = std::get_if<bool>(&theValue)) return ModIni::ParseBool(theText, *a);
		if (auto a = std::get_if<int>(&theValue))
			return ModIni::ParseInt(theText, *a) && *a >= theEntry.mMin && *a <= theEntry.mMax;
		if (auto a = std::get_if<float>(&theValue))
			return ModIni::ParseFloat(theText, *a) && *a >= theEntry.mMin && *a <= theEntry.mMax;
		if (theText.size() > theEntry.mMax) return false;
		theValue = theText;
		return true;
	}

	using Pending = std::map<const Entry*, Value>;

	static bool Read(ModInformation* theMod, const Settings& theSettings, Pending& theChanges, bool theCreate)
	{
		std::string aPath = theMod->mDllDirectory + "\\FudimoConfig.ini";
		std::vector<ModIni::Entry> aLines;
		auto aResult = ModIni::Read(aPath, aLines);
		if (aResult == ModIni::Result::Missing && theCreate)
		{
			auto aDefaults = Defaults(theSettings);
			if (aDefaults.empty() || !ModIni::Create(aPath, aDefaults))
			{
				// 说明和长字符串可能使带注释的版本超过 64 KiB。保留可读写的键值，仍使用 CREATE_NEW。
				auto aValues = Defaults(theSettings, false);
				if (aValues.empty() || !ModIni::Create(aPath, aValues))
					ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Cannot create %s", aPath.c_str());
			}
		}
		else if (aResult != ModIni::Result::Ok)
		{
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Cannot read config %s", aPath.c_str());
			return false;
		}

		for (const auto& aSetting : theSettings)
			theChanges.emplace(&aSetting.second, aSetting.second.mDefault);
		std::set<Key> aSeen;
		for (const auto& aLine : aLines)
		{
			Key aKey(aLine.mSection, aLine.mKey);
			auto it = theSettings.find(aKey);
			if (it == theSettings.end()) continue; // 保留旧版本及 Mod 自行使用的字段
			if (!aSeen.insert(aKey).second || !Parse(it->second, aLine.mValue, theChanges.at(&it->second)))
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s(%d): invalid or duplicate [%s] %s",
					aPath.c_str(), aLine.mLine, aLine.mSection.c_str(), aLine.mKey.c_str());
				return false;
			}
		}
		return true;
	}

	static void Apply(const Pending& theChanges)
	{
		for (const auto& [anEntry, aValue] : theChanges)
		{
			void* p = anEntry->mAddress;
			if (auto a = std::get_if<bool>(&aValue)) *(bool*)p = *a;
			else if (auto a = std::get_if<int>(&aValue)) *(int*)p = *a;
			else if (auto a = std::get_if<float>(&aValue)) *(float*)p = *a;
			else
			{
				const auto& s = std::get<std::string>(aValue);
				memcpy(p, s.c_str(), s.size() + 1);
			}
		}
	}

	void Init()
	{
		std::stable_sort(gBindings.begin(), gBindings.end(), [](const auto& a, const auto& b) { return a.mPriority < b.mPriority; });
		// 启动时坏配置只影响它所属的 Mod。整个文件均回退到作者的默认值。
		for (const auto& [aMod, aSettings] : gSettings)
		{
			Pending aChanges;
			if (Read(aMod, aSettings, aChanges, true)) Apply(aChanges);
		}
	}

	bool Reload()
	{
		if (GetCurrentThreadId() != ModEventManager::gGameThread.load() || gReloading) return false;
		Pending aChanges;
		for (const auto& [aMod, aSettings] : gSettings)
			if (!Read(aMod, aSettings, aChanges, false)) return false;
		Apply(aChanges);
		gReloading = true;
		ModEventManager::ForEach(ModEventManager::gModEvents, [](IModEvent* e) { e->OnConfigReloaded(); });
		gReloading = false;
		return true;
	}
}
