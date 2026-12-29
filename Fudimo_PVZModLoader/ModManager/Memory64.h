#pragma once
#include "../Memory64/Protocol.h"
#include "../ModInterface/IMemory64.h"
#include <windows.h>
#include <atomic>
#include <cstddef>
#include <cstring>
#include <memory>
#include <utility>

namespace Memory64
{
	struct Region;
	using Block = std::shared_ptr<Region>;
	using ResourceReader = Block (*)(const void*, const char*);
	using Reporter = void (*)(const char*, DWORD);
	bool Start(const wchar_t* theServer, Reporter theReport = nullptr, ResourceReader theReader = nullptr);

	// 游戏只持有共享区的句柄。x64 进程停止后，已交给游戏的视图和数据仍然有效。
	struct Host
	{
		virtual void Close() = 0;
		virtual bool Running() = 0;
		virtual Block Create(Kind kind, uint64_t bytes, HANDLE fileMapping) = 0;
		virtual void Drop(const Region& region) = 0;
		virtual bool Relay(uint64_t id, uint64_t offset, void* data, uint32_t length, bool write) = 0;
		virtual bool Commit(uint64_t id, uint64_t offset, uint32_t length) = 0;
		virtual IMemory64* GetAccess(const void* owner) = 0;
		virtual bool Stats(Memory64Stats& stats) = 0;
	};
	inline std::atomic<Host*> gHost = nullptr;

	inline void Stop()
	{
		if (auto host = gHost.load()) host->Close();
	}

	inline Block Create(Kind kind, uint64_t bytes, HANDLE fileMapping = nullptr)
	{
		auto host = gHost.load();
		return host && bytes ? host->Create(kind, bytes, fileMapping) : Block{};
	}

	// 一次映射只占用本次操作所需的 32 位地址空间，粒度对齐产生的前缀不对调用方可见。
	class View
	{
		void* mBase = nullptr;
		unsigned char* mData = nullptr;
	public:
		View() = default;
		View(void* base, unsigned int skip) : mBase(base), mData(static_cast<unsigned char*>(base) + skip) {}
		View(const View&) = delete;
		View& operator=(const View&) = delete;
		View(View&& other) noexcept { *this = std::move(other); }
		View& operator=(View&& other) noexcept
		{
			std::swap(mBase, other.mBase);
			std::swap(mData, other.mData);
			return *this;
		}
		~View() { if (mBase) UnmapViewOfFile(mBase); }
		explicit operator bool() const { return mData != nullptr; }
		unsigned char* Data() const { return mData; }
	};

	struct Region
	{
		HANDLE mSection = nullptr;
		uint64_t mId = 0;
		uint64_t mSize = 0;
		Kind mKind = Kind::Mod;
		bool mReadOnly = false;
		Host* mOwner = nullptr;

		Region() = default;
		Region(const Region&) = delete;
		Region& operator=(const Region&) = delete;

		~Region()
		{
			if (mSection) CloseHandle(mSection);
			if (mOwner && mOwner == gHost.load()) mOwner->Drop(*this);
		}

		View Map(uint64_t offset, uint32_t length) const
		{
			if (!mSection || !length || offset > mSize || length > mSize - offset) return {};
			static const DWORD granularity = [] {
				SYSTEM_INFO info{};
				GetSystemInfo(&info);
				return info.dwAllocationGranularity;
			}();
			auto skip = DWORD(offset % granularity);
			uint64_t begin = offset - skip;
			if (length > SIZE_MAX - skip) return {};
			auto base = MapViewOfFile(mSection, mReadOnly ? FILE_MAP_READ : FILE_MAP_WRITE,
				DWORD(begin >> 32), DWORD(begin), SIZE_T(length) + skip);
			if (!base) return {};
			View result(base, skip);
			if (!mReadOnly && mSize > WindowSize)
			{
				auto host = gHost.load();
				if (!(host && host == mOwner && host->Commit(mId, offset, length)) &&
					!VirtualAlloc(result.Data(), length, MEM_COMMIT, PAGE_READWRITE)) return {};
			}
			return result;
		}

		// 调用方持有缓冲区，不向 Mod 暴露可被换出的地址。较大请求逐窗处理。
		bool Transfer(uint64_t offset, void* buffer, uint32_t bytes, bool write) const
		{
			if ((write && mReadOnly) || (!buffer && bytes) || offset > mSize || bytes > mSize - offset) return false;
			auto cursor = static_cast<unsigned char*>(buffer);
			uint32_t window = WindowSize;
			while (bytes)
			{
				auto count = bytes < window ? bytes : window;
				auto view = Map(offset, count);
				while (!view && count > RelaySize)
				{
					window = count / 2;
					if (window < RelaySize) window = RelaySize;
					count = window;
					view = Map(offset, count);
				}
				if (!view)
				{
					auto host = gHost.load();
					if (!host || host != mOwner || !host->Relay(mId, offset, cursor, count, write)) return false;
				}
				else if (write) std::memcpy(view.Data(), cursor, count);
				else std::memcpy(cursor, view.Data(), count);
				bytes -= count;
				cursor += count;
				offset += count;
			}
			return true;
		}
	};
}
