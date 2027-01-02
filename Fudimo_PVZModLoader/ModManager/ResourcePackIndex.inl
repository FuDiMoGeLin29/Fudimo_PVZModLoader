#include "ModResourcePacks.h"

namespace ModResourcePacks
{
	static std::vector<ModInformation*> gOrder;
	static std::vector<std::pair<ModInformation*, IResourceReloadListener*>> gListeners;
	// 两种热重载共用游戏线程和重入保护，避免在资源预览中提交数据规则。
	using ModDataManager::gReloading;
	using ModDataManager::CallReload;

	static std::string Extension(const std::string& path)
	{
		auto dot = path.rfind('.');
		return dot == std::string::npos ? "" : path.substr(dot);
	}

	static bool ValidPath(std::string& path)
	{
		if (!ModResourceFiles::IsRelative(path.c_str()) || path.size() >= MAX_PATH ||
			path.find_first_of("\"<>|?*") != std::string::npos) return false;
		path = ModResourceFiles::Normalize(path.c_str());
		if (path.empty()) return false;
		for (size_t start = 0;;)
		{
			auto end = path.find('\\', start);
			auto part = path.substr(start, end - start);
			if (part.empty() || part.back() == '.' || part.back() == ' ' || part.front() == ' ') return false;
			if (end == std::string::npos) break;
			start = end + 1;
		}
		FoldPath(path);
		static const std::set<std::string> extensions{
			".png", ".jpg", ".jpeg", ".gif", ".bmp", ".tga", ".dds", ".webp", ".wav", ".ogg", ".mp3", ".au",
			".mo3", ".xm", ".mod", ".it", ".s3m", ".reanim", ".compiled", ".xml", ".txt", ".fnt", ".font", ".trail"
		};
		return extensions.count(Extension(path)) != 0;
	}

	static bool Inspect(const std::string& root, const std::string& relative, Resource& file)
	{
		std::string path = root;
		for (size_t i = 0;;)
		{
			DWORD attr = GetFileAttributesA(path.c_str());
			if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_REPARSE_POINT) || !(attr & FILE_ATTRIBUTE_DIRECTORY))
				return false;
			size_t next = relative.find('\\', i);
			path += "\\" + relative.substr(i, next - i);
			if (next == std::string::npos) break;
			i = next + 1;
		}
		WIN32_FILE_ATTRIBUTE_DATA data{};
		if (path.size() >= MAX_PATH || !GetFileAttributesExA(path.c_str(), GetFileExInfoStandard, &data) ||
			(data.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DEVICE))) return false;
		file.mSize = ((uint64_t)data.nFileSizeHigh << 32) | data.nFileSizeLow;
		file.mWriteTime = ((uint64_t)data.ftLastWriteTime.dwHighDateTime << 32) | data.ftLastWriteTime.dwLowDateTime;
		file.mValue = std::move(path);
		return file.mSize != 0;
	}

	static bool ParseEntry(ModInformation& mod, const ModIni::Entry& line, Index& index)
	{
		bool text = line.mSection.starts_with("Strings.");
		std::string target = text ? line.mSection.substr(8) : line.mSection;
		if (target != "pvz" && std::none_of(gOrder.begin(), gOrder.end(), [&](auto m) { return m->mModId == target; }))
			return false;
		std::string name = line.mKey;
		Resource source{ mod.mModId, line.mValue };
		if (text)
		{
			source.mTextTarget = target;
			if (!ModIni::ValidKey(name.c_str()) || line.mValue.empty())
				return false;
			for (char& c : name) if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
			if (target != "pvz")
				for (char& c : target) if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
			for (size_t pos = 0; (pos = source.mValue.find("\\n", pos)) != std::string::npos; ++pos)
				source.mValue.replace(pos, 2, "\n");
		}
		else
		{
			std::string file = line.mValue;
			if (!ValidPath(name) || !ValidPath(file) || Extension(name) != Extension(file) ||
				!Inspect(mod.mDllDirectory + "\\resources", file, source)) return false;
		}
		auto& entries = text ? index.mText : index.mFiles;
		return entries.emplace(Key{ target, name }, std::move(source)).second;
	}

	static void Merge(std::map<Key, Resource>& entries, std::map<Key, Resource>& additions)
	{
		for (auto& [key, value] : additions)
		{
			auto it = entries.find(key);
			if (it != entries.end())
				ModLoaderLogger::GetInstance().Log(LogLevel::INFO, "Resource override %s:%s: %s -> %s",
					key.first.c_str(), key.second.c_str(), it->second.mProvider.c_str(), value.mProvider.c_str());
			entries.insert_or_assign(key, std::move(value));
		}
	}

	static bool ReadPack(ModInformation& mod, Index& index)
	{
		auto path = mod.mDllDirectory + "\\resources\\Fudimo.ini";
		std::vector<ModIni::Entry> lines;
		auto status = ModIni::Read(path, lines, 1024 * 1024);
		if (status == ModIni::Result::Missing) return true;
		if (status != ModIni::Result::Ok || !ModDataManager::FilterConditions(mod, lines, path.c_str()))
		{
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Cannot read resource pack %s", path.c_str());
			return false;
		}
		Index additions;
		for (auto& line : lines)
			if (!ParseEntry(mod, line, additions))
			{
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s(%d): missing, duplicate or invalid resource [%s] %s = %s",
					path.c_str(), line.mLine, line.mSection.c_str(), line.mKey.c_str(), line.mValue.c_str());
				return false;
			}
		Merge(index.mFiles, additions.mFiles);
		Merge(index.mText, additions.mText);
		return true;
	}

	static void Publish(std::shared_ptr<const Index> index)
	{
		bool files = !index->mFiles.empty(), text = !index->mText.empty();
		if (text) gHasText.store(true);
		if (files) gHasFiles.store(true);
		gPublished.store(std::move(index));
		if (!files) gHasFiles.store(false);
		if (!text) gHasText.store(false);
	}

	void Mount(const std::vector<ModInformation*>& order)
	{
		gOrder = order;
		std::stable_sort(gOrder.begin(), gOrder.end(), [](auto a, auto b) { return a->mResourcePriority < b->mResourcePriority; });
		auto index = std::make_shared<Index>();
		for (auto mod : gOrder) if (mod->mUseResources) ReadPack(*mod, *index);
		Publish(std::move(index));
	}

	bool Register(ModInformation* owner, IResourceReloadListener* listener)
	{
		if (!owner || !listener || listener->GetVTableVersion() < 1 || gReloading) return false;
		for (auto& entry : gListeners) if (entry.second == listener) return false;
		gListeners.emplace_back(owner, listener);
		return true;
	}

	static void Changes(std::vector<ResourceChange>& delta, ResourceChangeKind kind,
		const std::map<Key, Resource>& old, const std::map<Key, Resource>& next)
	{
		for (auto& [key, item] : old)
			if (!next.count(key)) delta.push_back({ kind, (item.mTextTarget.empty() ? key.first : item.mTextTarget).c_str(), key.second.c_str(), nullptr });
		for (auto& [key, item] : next)
		{
			auto previous = old.find(key);
			if (previous != old.end() && previous->second == item) continue;
			delta.push_back({ kind, (item.mTextTarget.empty() ? key.first : item.mTextTarget).c_str(), key.second.c_str(), item.mProvider.c_str() });
		}
	}

	bool Reload()
	{
		if (GetCurrentThreadId() != ModEventManager::gGameThread.load() || gReloading) return false;
		auto old = Snapshot();
		if (!old) return false;
		gReloading = true;
		struct Reset { ~Reset() { gPreview.reset(); gReloading = false; } } reset;
		auto next = std::make_shared<Index>();
		next->mRevision = old->mRevision + 1;
		for (auto mod : gOrder)
			if (mod->mUseResources && !ReadPack(*mod, *next)) return false;
		std::vector<ResourceChange> changes;
		Changes(changes, ResourceChangeKind::File, old->mFiles, next->mFiles);
		Changes(changes, ResourceChangeKind::Text, old->mText, next->mText);
		ResourceReload reload{ next->mRevision, changes.data(), (int)changes.size() };
		gPreview = next;
		size_t prepared = 0;
		bool runtime = false;
		auto rollback = [&]() {
			gPreview.reset();
			if (runtime) gRuntime->Rollback();
			while (prepared)
			{
				auto& entry = gListeners[--prepared];
				CallReload(entry.first, "resource Rollback", [&] { entry.second->Rollback(); });
			}
			return false;
		};
		try
		{
			for (auto& [owner, listener] : gListeners)
			{
				++prepared;
				if (CallReload(owner, "resource Prepare", [&] { return listener->Prepare(reload); })) continue;
				ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "%s declined resource reload", owner->mModId.c_str());
				return rollback();
			}
			// Stage game objects last. No Mod callbacks can invalidate their pointers before Commit.
			if (gRuntime)
			{
				runtime = true;
				if (!gRuntime->Prepare(reload)) return rollback();
			}
		}
		catch (...)
		{
			ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Exception preparing resource reload");
			return rollback();
		}
		Publish(next);
		gPreview.reset();
		if (gRuntime) gRuntime->Commit();
		for (auto& [owner, listener] : gListeners)
		{
			CallReload(owner, "resource Commit", [&] { listener->Commit(); });
		}
		return true;
	}

	const char* Provider(const ModInformation* owner, const char* name)
	{
		if (!name || !*name) return nullptr;
		auto index = Snapshot();
		if (!index) return nullptr;
		std::string path(name);
		auto sep = path.find(':');
		if (sep == std::string::npos && !owner) return nullptr;
		auto target = sep == std::string::npos ? owner->mModId : path.substr(0, sep);
		if (sep != std::string::npos) path.erase(0, sep + 1);
		if (!ValidPath(path)) return nullptr;
		auto found = index->mFiles.find({ target, path });
		if (found == index->mFiles.end()) return nullptr;
		static thread_local std::string id;
		id = found->second.mProvider;
		return id.c_str();
	}

	unsigned int Revision()
	{
		auto index = Snapshot();
		return index ? index->mRevision : 0;
	}
}
