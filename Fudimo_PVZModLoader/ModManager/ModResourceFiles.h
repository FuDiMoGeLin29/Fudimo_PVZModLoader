#pragma once
#include "ModInformation.h"
#include "ModResourcePacks.h"
#include <cstring>
#include <algorithm>

// 相对路径保留原目录层次。配置文件可能在启动时解析，图片则直到进关才读取。
namespace ModResourceFiles
{
	inline thread_local const ModInformation* gOwner = nullptr;

	class Scope
	{
		const ModInformation* mPrevious;
	public:
		explicit Scope(const ModInformation* theMod) : mPrevious(gOwner) { gOwner = theMod; }
		explicit Scope(const ModInformation& theMod) : Scope(&theMod) {}
		~Scope() { gOwner = mPrevious; }
		Scope(const Scope&) = delete;
		Scope& operator=(const Scope&) = delete;
	};

	inline bool IsRelative(const char* name)
	{
		return name && *name && *name != '!' && *name != '\\' && *name != '/' && !strchr(name, ':');
	}

	inline std::string Normalize(const char* name)
	{
		std::string path(name);
		std::replace(path.begin(), path.end(), '/', '\\');
		while (path.starts_with(".\\")) path.erase(0, 2);
		return path;
	}

	inline const char* Folder(const ModInformation& mod)
	{
		// LoadMods 构造的路径为 <游戏目录>\mods\<文件夹>，目录名可能含有双字节字符。
		auto path = mod.mDllDirectory.c_str();
		if (!mod.mGameDirectory.empty() && mod.mDllDirectory.size() > mod.mGameDirectory.size() + 6)
			return path + mod.mGameDirectory.size() + 6;
		auto slash = strrchr(path, '\\');
		return slash ? slash + 1 : path;
	}

	// 按登记的目录名长度匹配，避免把双字节字符中的 0x5C 当成分隔符。
	inline size_t FolderPrefixLength(const ModInformation& mod, const std::string& path, size_t start)
	{
		if (_strnicmp(path.c_str() + start, "mods\\", 5)) return 0;
		auto folder = Folder(mod);
		size_t length = strlen(folder);
		size_t end = start + 5 + length;
		if (end >= path.size() || path[end] != '\\' || _strnicmp(path.c_str() + start + 5, folder, length))
			return 0;
		return 5 + length + 1;
	}

	// 不同 Mod 的同名图片和音效需要不同的缓存键。重复传入当前 Mod 的路径时保留原前缀。
	inline std::string Qualify(const ModInformation& mod, const char* name)
	{
		if (!IsRelative(name)) return name ? name : "";
		auto path = Normalize(name);
		if (FolderPrefixLength(mod, path, 0)) return path;
		return std::string("mods\\") + Folder(mod) + "\\" + path;
	}

	// DSoundManager 会按自己的顺序补扩展名。传入 tap.wav 会被拼成 tap.wav.wav。
	// 注册、运行时加载和 Mod 直接调用两个原版重载时使用相同的缓存键。
	inline void StripSoundExtension(std::string& thePath)
	{
		auto aDot = thePath.rfind('.');
		if (aDot == std::string::npos) return;
		auto anExt = thePath.c_str() + aDot;
		if (!_stricmp(anExt, ".wav") || !_stricmp(anExt, ".ogg") ||
			!_stricmp(anExt, ".mp3") || !_stricmp(anExt, ".au"))
			thePath.resize(aDot);
	}

	inline std::string ResourcePath(const ModInformation& theMod, const char* theName, bool theSound = false)
	{
		if (!IsRelative(theName))
			return {};
		auto aPath = Normalize(theName);
		auto aPrefix = FolderPrefixLength(theMod, aPath, 0);
		if (aPrefix) aPath.erase(0, aPrefix);
		if (theSound) StripSoundExtension(aPath);
		if (!IsRelative(aPath.c_str()) || aPath.back() == '\\' ||
			aPath == ".." || aPath.starts_with("..\\") || aPath.find("\\..\\") != std::string::npos ||
			aPath.ends_with("\\.."))
			return {};

		return Qualify(theMod, aPath.c_str());
	}

	// 原版将动画定义的路径再包成 compiled\<路径>.compiled。
	// 只剥离本加载器登记的目录名，不拿当前资源去其他 Mod 的目录试读。
	inline const ModInformation* SplitOwner(std::string& path, const std::vector<ModInformation>& mods)
	{
		size_t start = !_strnicmp(path.c_str(), "compiled\\", 9) ? 9 : 0;
		if (_strnicmp(path.c_str() + start, "mods\\", 5)) return nullptr;
		for (const auto& mod : mods)
		{
			auto length = FolderPrefixLength(mod, path, start);
			if (!length) continue;
			path.erase(start, length);
			return &mod;
		}
		return nullptr;
	}

	inline const char* PakName(const char* name, const std::vector<ModInformation>& mods, const ModInformation* caller = nullptr)
	{
		if (ModResourcePacks::Active() && IsRelative(name))
		{
			auto relative = Normalize(name);
			auto owner = SplitOwner(relative, mods);
			if (!owner) owner = caller ? caller : gOwner;
			// 仅显式覆盖项改用包中不存在的键，使 FOpen 继续走只读磁盘分支。
			if (ModResourcePacks::Override(owner, relative)) return "__FUDIMO_PACK_FILE__";
		}
		if (!name || (_strnicmp(name, "mods", 4) && _strnicmp(name, "compiled", 8))) return name;
		static thread_local std::string key;
		key = Normalize(name);
		return SplitOwner(key, mods) ? key.c_str() : name;
	}

	// 仅由查包失败的只读分支调用。实际 fopen、PFILE 构造和关闭仍然由游戏执行。
	inline const char* Resolve(const char* name, const std::vector<ModInformation>& mods,
		const ModInformation* caller = nullptr)
	{
		if (!IsRelative(name)) return name;
		auto relative = Normalize(name);
		auto owner = SplitOwner(relative, mods);
		if (!owner) owner = caller ? caller : gOwner;
		if (ModResourcePacks::Active())
			if (auto overridePath = ModResourcePacks::Override(owner, relative)) return overridePath;
		if (!owner) return name;
		if (!IsRelative(relative.c_str()) || relative.starts_with("..\\") ||
			relative.find("\\..\\") != std::string::npos) return name;
		static thread_local std::string path;
		path = owner->mDllDirectory + "\\" + relative;
		DWORD attr = GetFileAttributesA(path.c_str());
		if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY))
			path = owner->mGameDirectory.empty() ? relative : owner->mGameDirectory + "\\" + relative;
		return path.c_str();
	}
}
