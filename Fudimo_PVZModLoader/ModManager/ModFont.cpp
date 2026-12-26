#include "ModFont.h"
#include "../PVZ/PVZ.h"

namespace ModFont
{
	static_assert(sizeof(Sexy::Font) == 0x14 && sizeof(Sexy::SysFont) == 0x20 && sizeof(Sexy::ImageFont) == 0x50);
	static_assert(offsetof(Sexy::FontData, mInitialized) == 0x6C && offsetof(Sexy::SysFont, mHFont) == 0x14);

	Sexy::Font* LoadNative(LawnApp* app, const Registration& entry)
	{
		const char* name = entry.mName.c_str();
		switch (entry.mSource)
		{
		case Source::Resource:
			// 原版 LoadFont 会先查 mFontMap，资源组尚未加载时再调用 DoLoadFont。
			return app->mResourceManager ? app->mResourceManager->LoadFont(name) : nullptr;
		case Source::File:
		{
			// FontData::Load 内部会报描述文件错误。缺文件时先走游戏的 pak / 目录查找。
			auto pak = GetPakPtr();
			auto file = pak ? pak->FOpen(name, "rb") : nullptr;
			if (!file) return nullptr;
			pak->FClose(file);
			auto font = new Sexy::ImageFont(app, name);
			if (font && font->mFontData && font->mFontData->mInitialized)
			{
				font->Prepare();
				return font;
			}
			delete font;
			return nullptr;
		}
		case Source::System:
		{
			const auto& s = entry.mSettings;
			auto font = new Sexy::SysFont(name, s.mPointSize, s.mBold, s.mItalic, s.mUnderline);
			if (!font || !font->mHFont)
			{
				delete font;
				return nullptr;
			}
			font->mDrawShadow = s.mShadow;
			return font;
		}
		default:
			return nullptr;
		}
	}
}
