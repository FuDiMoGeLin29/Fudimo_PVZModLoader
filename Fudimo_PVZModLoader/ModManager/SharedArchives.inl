#include "Memory64.h"
#include "HookInstaller.h"
#include "ModLoaderLogger.h"
#include <map>
#include <mutex>

namespace
{
	// 原版仍负责登记包内键、覆盖顺序、读取和定位。每个打开的文件只替换自己的
	// PakRecord，不能临时改写全局记录，否则同时打开不同文件时会互相覆盖。
	class SharedArchives
	{
		struct File
		{
			Memory64::View mView;
			PakCollection mCollection;
			PakRecord mRecord;
			PakRecord* mOriginal;

			File(PakRecord* record, Memory64::View&& view) :
				mView(std::move(view)), mCollection(*record->mCollection), mRecord(*record), mOriginal(record)
			{
				mCollection.mDataPtr = mView.Data();
				mRecord.mCollection = &mCollection;
				mRecord.mStartPos = 0;
			}
		};

		std::mutex mMutex;
		std::map<PakCollection*, Memory64::Block> mArchives;
		std::map<PFILE*, File> mFiles;

	public:
		bool Attach(PakCollection* pak)
		{
			LARGE_INTEGER size{};
			if (!pak || !pak->mDataPtr || !GetFileSizeEx(pak->mFileHandle, &size) || size.QuadPart <= 0) return false;
			auto block = Memory64::Create(Memory64::Kind::Archive, size.QuadPart, pak->mMappingHandle);
			if (!block || !block->Map(0, 1)) return false;
			std::lock_guard guard(mMutex);
			try
			{
				auto [it, added] = mArchives.emplace(pak, std::move(block));
				if (!added) return false;
				if (!UnmapViewOfFile(pak->mDataPtr))
				{
					mArchives.erase(it);
					return false;
				}
				pak->mDataPtr = nullptr;
				return true;
			}
			catch (const std::bad_alloc&) { return false; }
		}

		bool Open(PFILE* file)
		{
			auto record = file->mRecord;
			std::lock_guard guard(mMutex);
			auto archive = mArchives.find(record->mCollection);
			if (archive == mArchives.end()) return true;
			auto& block = archive->second;
			if (record->mStartPos < 0 || record->mSize < 0) return false;
			// AddPakFile 最后会给 main.pak 自己的记录也加上目录长度。
			uint32_t length = record->mSize;
			uint64_t start = length == block->mSize ? 0 : record->mStartPos;
			if (start > block->mSize || length > block->mSize - start) return false;
			auto view = record->mSize ? block->Map(start, record->mSize) : block->Map(0, 1);
			if (!view) return false;
			try
			{
				auto [it, added] = mFiles.try_emplace(file, record, std::move(view));
				if (!added) return false;
				file->mRecord = &it->second.mRecord;
				return true;
			}
			catch (const std::bad_alloc&) { return false; }
		}

		void Close(PFILE* file)
		{
			std::lock_guard guard(mMutex);
			auto it = mFiles.find(file);
			if (it == mFiles.end()) return;
			file->mRecord = it->second.mOriginal;
			mFiles.erase(it);
		}
	};

	SharedArchives gArchives;
	bool gShareArchives = false;
	thread_local PakCollection** gOpeningArchive = nullptr;

	void InstallSharedArchives()
	{
		if (!Memory64::gHost.load()) return;
		DataArrayHooks::Installer hooks;
		// 1051 FOpen 的所有成功和失败路径在此汇合，eax 为 PFILE*。
		hooks.Add(0x5D8753, [](HookAsm::Register& r) {
			auto file = reinterpret_cast<PFILE*>(r.eax);
			if (!file || !file->mRecord) return;
			if (gOpeningArchive && !*gOpeningArchive)
			{
				*gOpeningArchive = file->mRecord->mCollection;
				return;
			}
			if (!gArchives.Open(file))
			{
				GetPakPtr()->FClose(file);
				r.eax = 0;
			}
		});
		hooks.Add(0x5D8780, [](HookAsm::Register& r) {
			auto file = *reinterpret_cast<PFILE**>(r.esp + 4);
			if (file && file->mRecord) gArchives.Close(file);
		});
		gShareArchives = hooks.Finish();
		if (!gShareArchives)
			gModManager->getLogger().Log(LogLevel::WARNING, "Memory64: using original PAK mappings");
	}
}

void LoadImageHook::AddModPak()
{
	if (!gShareArchives)
	{
		PakInterface::AddPakFile("main.pak");
		return;
	}

	// AddPakFile 首次打开包本身以读取索引。它完成并关掉文件后再移交整包视图。
	PakCollection* pak = nullptr;
	gOpeningArchive = &pak;
	bool added = PakInterface::AddPakFile("main.pak");
	gOpeningArchive = nullptr;
	if (!added) return;
	if (gArchives.Attach(pak))
		gModManager->getLogger().Log(LogLevel::INFO, "Memory64: mapped Mod PAK on demand");
	else
		gModManager->getLogger().Log(LogLevel::WARNING, "Memory64: retained original Mod PAK mapping");
}

// 调用时间与游戏的其他资源接口一致。包内文件交给 1051 读取，目录文件直接创建只读映射。
// 此处无需在游戏堆上保留完整的贴图、动画或自定义数据文件。
Memory64::Block LoadImageHook::OpenSharedResource(const void* owner, const char* name)
{
	auto& mod = *static_cast<const ModInformation*>(owner);
	auto path = ModResourceFiles::ResourcePath(mod, name);
	if (path.empty() || path.size() >= MAX_PATH) return {};
	auto pak = GetPakPtr();
	if (!pak) return {};
	ModResourceFiles::Scope scope(mod);
	auto close = [pak](PFILE* file) { pak->FClose(file); };
	std::unique_ptr<PFILE, decltype(close)> file(pak->FOpen(path.c_str(), "rb"), close);
	if (!file) return {};
	if (file->mRecord)
	{
		int length = file->mRecord->mSize;
		if (length <= 0) return {};
		auto block = Memory64::Create(Memory64::Kind::File, length);
		if (!block) return {};
		for (int offset = 0; offset < length;)
		{
			auto count = (std::min)(length - offset, int(Memory64::WindowSize));
			auto view = block->Map(offset, count);
			if (!view || pak->FRead(view.Data(), 1, count, file.get()) != unsigned(count)) return {};
			offset += count;
		}
		block->mReadOnly = true;
		return block;
	}

	file.reset();
	auto diskPath = ModResourceFiles::Resolve(path.c_str(), gModManager->getMods(), &mod);
	HANDLE disk = CreateFileA(diskPath, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
		nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
	if (disk == INVALID_HANDLE_VALUE) return {};
	LARGE_INTEGER size{};
	HANDLE mapping = GetFileSizeEx(disk, &size) && size.QuadPart > 0 ?
		CreateFileMappingW(disk, nullptr, PAGE_READONLY, 0, 0, nullptr) : nullptr;
	CloseHandle(disk);
	if (!mapping) return {};
	auto block = Memory64::Create(Memory64::Kind::File, size.QuadPart, mapping);
	CloseHandle(mapping);
	return block;
}
