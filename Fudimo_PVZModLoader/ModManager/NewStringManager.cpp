#include "../PVZ/PVZ.h"
#include "NewStringManager.h"
#include "ModTypeManager.h"
#include "HookInstaller.h"
#include <map>
#include <string_view>

namespace NewStringManager
{
	struct Format
	{
		std::string mLabel;
		TodStringListFormat mValue;
	};
	static std::map<std::string, std::string> gStrings;
	static std::map<std::string, Format, std::less<>> gFormats;

	static std::string Key(ModInformation* mod, const char* name)
	{
		if (!mod || !ModTypeManager::LocalName(mod->mModId.c_str()) || !ModTypeManager::LocalName(name)) return {};
		std::string key = mod->mModId + ":" + name;
		if (key.find_first_of("[]{}") != std::string::npos) return {};
		for (char& c : key)
			if (c >= 'a' && c <= 'z') c += 'A' - 'a';
		return key;
	}

	const char* Register(const char* name, const char* text, ModInformation* mod)
	{
		auto key = Key(mod, name);
		// '[' 会让原版读取器开始解析下一个条目，不能让一项注册隐式改写其他文本。
		if (key.empty() || !text || !*text || strchr(text, '[')) return nullptr;
		auto [it, ok] = gStrings.emplace("[" + key + "]", text);
		return ok ? it->first.c_str() : nullptr;
	}

	const char* Register(const TodStringListFormat& format, ModInformation* mod)
	{
		auto key = Key(mod, format.mFormatName);
		if (key.empty()) return nullptr;
		auto [it, ok] = gFormats.emplace(key, Format{ "{" + key + "}", format });
		if (!ok) return nullptr;
		it->second.mValue.mFormatName = it->first.c_str();
		return it->second.mLabel.c_str();
	}

	void Load()
	{
		for (const auto& [name, text] : gStrings)
			if (!TodStringListExists(std_string_PVZ(name.c_str())))
				TodStringListReadItems((name + "\n" + text).c_str());
	}

	static const TodStringListFormat* Find(const char* start)
	{
		if (!start) return nullptr;
		size_t len = 0;
		while (start[len] && start[len] != '}')
			if (++len > 2 * MAX_SYNCED_MOD_ID_SIZE + 1) return nullptr;
		auto it = gFormats.find(std::string_view(start, len));
		return it == gFormats.end() ? nullptr : &it->second.mValue;
	}

	bool Init()
	{
		if (gFormats.empty()) return true;
		static_assert(sizeof(TodStringListFormat) == 0x20);
		DataArrayHooks::Installer hooks;
		// 原版图鉴会直接改写 12 项原始表中的颜色。保留该表，额外的格式按完整名称匹配。
		// 主动调用 TodWriteStringSetFormat 时参数以零结尾，富文本绘制时指向左花括号后的正文。
		hooks.Add(0x5197D0, [](HookAsm::Register& r) {
			if (r.ebp) return;
			auto format = Find(*(const char**)(r.esp + 0x28));
			if (!format) return;
			// 和原版一样继承上一段的字体，未加载的 Mod 字体不能解引用。
			static thread_local TodStringListFormat current;
			current = *format;
			if (current.mNewFont && !*current.mNewFont) current.mNewFont = nullptr;
			if (TestBit(current.mFormatFlags, TOD_FORMAT_HIDE_UNTIL_MAGNETSHROOM))
			{
				auto app = *(LawnApp**)0x6A9EC0;
				if (app && app->mPlayerInfo && !app->HasSeedType(SEED_MAGNETSHROOM))
				{
					current.mNewColor.mAlpha = 0;
					current.mLineSpacingOffset = -17;
				}
			}
			r.esi = (int)&current;
			r.eip = 0x519814;
		});
		return hooks.Finish();
	}
}
