#pragma once
#include "ModInformation.h"
#include "../ModInterface/IResourceReloadListener.h"
#include <atomic>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace ModResourcePacks
{
	using Key = std::pair<std::string, std::string>;
	struct Resource
	{
		std::string mProvider;
		std::string mValue;
		unsigned long long mSize = 0;
		unsigned long long mWriteTime = 0;
		std::string mTextTarget; // case-preserving namespace for change notifications
		bool operator==(const Resource&) const = default;
	};
	struct Index
	{
		unsigned int mRevision = 1;
		std::map<Key, Resource> mFiles;
		std::map<Key, Resource> mText;
	};

	inline std::atomic<std::shared_ptr<const Index>> gPublished;
	inline std::atomic<bool> gHasFiles = false;
	inline std::atomic<bool> gHasText = false;
	inline thread_local std::shared_ptr<const Index> gPreview;
	inline std::shared_ptr<const Index> Snapshot()
	{
		return gPreview ? gPreview : gPublished.load();
	}

	inline bool Active() { return gHasFiles.load() || gPreview != nullptr; }
	inline void FoldPath(std::string& path)
	{
		if (!path.empty()) CharLowerBuffA(path.data(), (DWORD)path.size());
	}
	inline const char* Override(const ModInformation* owner, std::string relative)
	{
		auto index = Snapshot();
		if (!index) return nullptr;
		FoldPath(relative);
		auto found = index->mFiles.find({ owner ? owner->mModId : "pvz", relative });
		if (found == index->mFiles.end()) return nullptr;
		static thread_local std::string path;
		path = found->second.mValue;
		return path.c_str();
	}

	void Mount(const std::vector<ModInformation*>& order);
	bool Register(ModInformation* owner, IResourceReloadListener* listener);
	bool Reload();
	const char* Provider(const ModInformation* owner, const char* name);
	unsigned int Revision();

	// Runtime callbacks are installed only in the game. The pack index can also be exercised by the offline loader.
	inline IResourceReloadListener* gRuntime = nullptr;
}
