#pragma once
#include "../ModInterface/INewFont.h"
#include "../ModInterface/Internal/SysFontSettings.h"
#include "ModResourceFiles.h"
#include "ModLoaderLogger.h"

namespace ModFont
{
	enum class Source { Resource, File, System, Custom };

	struct Registration
	{
		ModInformation* mMod;
		Source mSource;
		std::string mName;
		SysFontSettings mSettings;
		INewFont* mFactory;
		Sexy::Font** mOutput;
		Sexy::Font* mFont = nullptr;
	};

	Sexy::Font* LoadNative(LawnApp* theApp, const Registration& theFont);

	class Catalog
	{
		std::vector<Registration> mFonts;
		bool mClosed = false;
		bool mLoaded = false;

	public:
		bool Add(ModInformation* mod, Source source, const char* name, Sexy::Font*& output,
			const SysFontSettings& settings = {}, INewFont* factory = nullptr)
		{
			if (mClosed || !mod) return false;
			if (source == Source::Custom)
			{
				if (!factory || factory->GetVTableVersion() != 1) return false;
			}
			else if (!name || !*name) return false;
			if (source == Source::System && settings.mPointSize <= 0) return false;

			std::string key = name ? name : "";
			if (source == Source::File)
			{
				key = ModResourceFiles::ResourcePath(*mod, name);
				if (key.empty()) return false;
			}
			// 同一个回填位置只能有一个所有者。退出时按登记的原指针释放。
			for (const auto& font : mFonts)
				if (font.mOutput == &output) return false;
			output = nullptr;
			mFonts.push_back({ mod, source, std::move(key), settings, factory, &output });
			return true;
		}

		void Close() { mClosed = true; }
		const std::vector<Registration>& GetRegistrations() const { return mFonts; }

		void Load(LawnApp* app)
		{
			if (!app || mLoaded) return;
			mLoaded = mClosed = true;
			for (auto& font : mFonts)
			{
				ModResourceFiles::Scope scope(*font.mMod);
				auto result = font.mFactory ? font.mFactory->CreateFont(app) : LoadNative(app, font);
				if (result && font.mFactory)
				{
					// 工厂误返回已登记的对象时，不让两个条目重复释放它。
					for (const auto& prev : mFonts)
						if (prev.mFont == result) { result = nullptr; break; }
				}
				*font.mOutput = font.mFont = result;
				if (!result)
					ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s 字体加载失败：%s",
						font.mMod->mModId.c_str(), font.mFactory ? "CreateFont" : font.mName.c_str());
			}
		}

		void Release()
		{
			if (!mLoaded) return;
			mLoaded = false;
			for (auto it = mFonts.rbegin(); it != mFonts.rend(); ++it)
			{
				// XML 声明的字体归 1051 ResourceManager::DeleteResources 管理。
				*it->mOutput = nullptr;
				if (it->mSource != Source::Resource && it->mFont)
				{
					ModResourceFiles::Scope scope(*it->mMod);
					delete it->mFont;
				}
				it->mFont = nullptr;
			}
		}
	};
}
