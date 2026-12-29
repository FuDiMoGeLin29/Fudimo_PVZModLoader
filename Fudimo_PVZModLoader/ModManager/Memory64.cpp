#include "Memory64.h"
#include <cwchar>
#include <map>
#include <mutex>
#include <new>
#include <string>
#include <vector>

namespace Memory64
{
	namespace
	{
		struct Handle
		{
			HANDLE value = nullptr;
			Handle() = default;
			Handle(const Handle&) = delete;
			Handle& operator=(const Handle&) = delete;
			operator HANDLE() const { return value; }
			void Reset(HANDLE h = nullptr)
			{
				if (value) CloseHandle(value);
				value = h;
			}
			~Handle() { Reset(); }
		};

		// 每个 Mod 有自己的 ID 表，不能把另一张表的 ID 当作本地块读写。
		class Access final : public IMemory64
		{
			std::mutex mMutex;
			std::map<Memory64ID, Block> mBlocks;
			const void* mOwner;
			ResourceReader mReader;

			Memory64ID Add(Block block)
			{
				if (!block) return 0;
				auto id = block->mId;
				std::lock_guard guard(mMutex);
				return mBlocks.emplace(id, std::move(block)).second ? id : 0;
			}

			Block Find(Memory64ID id)
			{
				std::lock_guard guard(mMutex);
				auto it = mBlocks.find(id);
				return it == mBlocks.end() ? Block{} : it->second;
			}

		public:
			Access(const void* owner, ResourceReader reader) : mOwner(owner), mReader(reader) {}

			void Clear()
			{
				std::lock_guard guard(mMutex);
				mBlocks.clear();
			}

			Memory64ID Allocate(uint64_t bytes) override
			{
				try { return Add(Create(Kind::Mod, bytes)); }
				catch (const std::bad_alloc&) { return 0; }
			}

			Memory64ID OpenResource(const char* name) override
			{
				if (!mReader || !name || !*name || !gHost.load()) return 0;
				try { return Add(mReader(mOwner, name)); }
				catch (const std::bad_alloc&) { return 0; }
			}

			uint64_t GetSize(Memory64ID id) override
			{
				auto block = Find(id);
				return block ? block->mSize : 0;
			}

			bool Read(Memory64ID id, uint64_t offset, void* buffer, uint32_t bytes) override
			{
				auto block = Find(id);
				return block && block->Transfer(offset, buffer, bytes, false);
			}

			bool Write(Memory64ID id, uint64_t offset, const void* buffer, uint32_t bytes) override
			{
				auto block = Find(id);
				return block && block->Transfer(offset, const_cast<void*>(buffer), bytes, true);
			}

			bool Release(Memory64ID id) override
			{
				Block block;
				{
					std::lock_guard guard(mMutex);
					auto it = mBlocks.find(id);
					if (it == mBlocks.end()) return false;
					block = std::move(it->second);
					mBlocks.erase(it);
				}
				return true;
			}

			bool GetStats(Memory64Stats& stats) override
			{
				auto host = gHost.load();
				if (host) return host->Stats(stats);
				stats = {};
				return false;
			}
		};

		class Client final : public Host
		{
			Handle mProcess, mRequest, mDone, mStop;
			SharedPage* mPage = nullptr;
			uint32_t mSequence = 0;
			uint64_t mNext = 0;
			Reporter mReport = nullptr;
			ResourceReader mReader = nullptr;
			Memory64Stats mStats{};
			std::mutex mMutex;
			std::map<const void*, Access> mClients;
			bool mOnline = false;

			uint64_t& Total(Kind kind)
			{
				switch (kind)
				{
				case Kind::Archive: return mStats.mArchiveBytes;
				case Kind::Map: return mStats.mMapBytes;
				case Kind::Frame: return mStats.mFrameBytes;
				case Kind::File: return mStats.mFileBytes;
				default: return mStats.mModBytes;
				}
			}

			void Offline(DWORD error)
			{
				if (!mOnline) return;
				mOnline = false;
				mStats.mProcessId = 0;
				SetEvent(mStop);
				if (mReport) mReport("Memory64: service unavailable, retaining existing sections", error);
			}

			bool Alive()
			{
				if (mOnline && WaitForSingleObject(mProcess, 0) != WAIT_TIMEOUT) Offline(ERROR_BROKEN_PIPE);
				return mOnline;
			}

			// 控制页一次只容纳一个请求，传输内容本身使用独立的共享区。
			bool WaitForReply()
			{
				HANDLE events[] = { mDone, mProcess };
				auto wait = WaitForMultipleObjects(2, events, FALSE, 10000);
				if (wait != WAIT_OBJECT_0 || mPage->mCommand.mCompleted != mSequence)
				{
					Offline(wait == WAIT_TIMEOUT ? WAIT_TIMEOUT : ERROR_BROKEN_PIPE);
					return false;
				}
				return mPage->mCommand.mError == ERROR_SUCCESS;
			}

			bool Exchange(Operation op, uint64_t id, Kind kind = Kind::Mod, uint64_t size = 0,
				uint64_t offset = 0, HANDLE section = nullptr)
			{
				if (!Alive()) return false;
				mPage->mCommand = { Protocol, ++mSequence, op, kind, id, offset, size,
					reinterpret_cast<uintptr_t>(section), ERROR_IO_PENDING, 0 };
				if (SetEvent(mRequest)) return WaitForReply();
				Offline(GetLastError());
				return false;
			}

			bool Connect(const wchar_t* server)
			{
				SECURITY_ATTRIBUTES sa{ sizeof(sa), nullptr, TRUE };
				Handle command, parent;
				command.Reset(CreateFileMappingW(INVALID_HANDLE_VALUE, &sa, PAGE_READWRITE, 0, sizeof(SharedPage), nullptr));
				if (!command) return false;
				mPage = static_cast<SharedPage*>(MapViewOfFile(command, FILE_MAP_WRITE, 0, 0, sizeof(SharedPage)));
				if (!mPage) return false;
				mPage->mCommand = { Protocol, ++mSequence, Operation::Start, Kind::Mod, 0, 0, 0, 0, ERROR_IO_PENDING, 0 };
				mRequest.Reset(CreateEventW(&sa, FALSE, FALSE, nullptr));
				mDone.Reset(CreateEventW(&sa, FALSE, FALSE, nullptr));
				mStop.Reset(CreateEventW(&sa, TRUE, FALSE, nullptr));
				if (!mRequest || !mDone || !mStop ||
					!DuplicateHandle(GetCurrentProcess(), GetCurrentProcess(), GetCurrentProcess(),
						&parent.value, SYNCHRONIZE, TRUE, 0)) return false;

				// 仅继承本次会话的五个句柄，不传递游戏文件、标准流或其他 Mod 的句柄。
				HANDLE inherited[] = { command, mRequest, mDone, parent, mStop };
				std::wstring args = L"\"";
				args += server;
				args += L"\"";
				for (auto h : inherited) args += L" " + std::to_wstring(reinterpret_cast<uintptr_t>(h));
				SIZE_T bytes = 0;
				InitializeProcThreadAttributeList(nullptr, 1, 0, &bytes);
				if (!bytes) return false;
				std::vector<unsigned char> storage(bytes);
				STARTUPINFOEXW startup{};
				startup.StartupInfo.cb = sizeof(startup);
				startup.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(storage.data());
				if (!InitializeProcThreadAttributeList(startup.lpAttributeList, 1, 0, &bytes)) return false;
				PROCESS_INFORMATION process{};
				bool started = UpdateProcThreadAttribute(startup.lpAttributeList, 0,
					PROC_THREAD_ATTRIBUTE_HANDLE_LIST, inherited, sizeof(inherited), nullptr, nullptr) &&
					// 助手仅使用共享通道，不需要单独的控制台宿主。
					CreateProcessW(server, args.data(), nullptr, nullptr, TRUE, DETACHED_PROCESS | EXTENDED_STARTUPINFO_PRESENT,
						nullptr, nullptr, &startup.StartupInfo, &process);
				auto error = GetLastError();
				DeleteProcThreadAttributeList(startup.lpAttributeList);
				if (!started) { SetLastError(error); return false; }
				for (auto h : inherited) SetHandleInformation(h, HANDLE_FLAG_INHERIT, 0);
				CloseHandle(process.hThread);
				mProcess.Reset(process.hProcess);
				mStats.mProcessId = process.dwProcessId;
				mOnline = true;
				return WaitForReply();
			}

			void Disconnect(bool wait)
			{
				mOnline = false;
				if (mStop) SetEvent(mStop);
				if (wait && mProcess) WaitForSingleObject(mProcess, 2000);
				if (mPage) UnmapViewOfFile(mPage);
				mPage = nullptr;
				mProcess.Reset();
				mRequest.Reset();
				mStop.Reset();
				mDone.Reset();
				mStats = {};
			}
			uint64_t mFirst = 1;

		public:
			~Client()
			{
				gHost.store(nullptr);
				Disconnect(false);
			}

			bool Open(const wchar_t* path, Reporter report, ResourceReader reader)
			{
				std::lock_guard guard(mMutex);
				if (mOnline || !path || !*path) return false;
				mReport = report;
				mReader = reader;
				mFirst = mNext + 1;
				try
				{
					if (Connect(path))
					{
						gHost.store(this);
						return true;
					}
				}
				catch (const std::bad_alloc&) { SetLastError(ERROR_NOT_ENOUGH_MEMORY); }
				auto error = GetLastError();
				Disconnect(false);
				if (mReport) mReport("Memory64: failed to start shared storage", error);
				return false;
			}

			void Close() override
			{
				std::lock_guard guard(mMutex);
				gHost.store(nullptr);
				// 保留接口本身，避免退出回调暂存的接口变成悬空指针。
				for (auto& entry : mClients) entry.second.Clear();
				Disconnect(true);
			}

			bool Running() override
			{
				std::lock_guard guard(mMutex);
				return Alive();
			}

			Block Create(Kind kind, uint64_t size, HANDLE fileMapping) override
			{
				if (!size || size > INT64_MAX || kind >= Kind::Count) return {};
				Block result;
				try { result = std::make_shared<Region>(); }
				catch (const std::bad_alloc&) { return {}; }
				std::lock_guard guard(mMutex);
				if (!Alive() || size > UINT64_MAX - Total(kind)) return {};

				// 仅交换共享区句柄，不传递文件名或本机地址。进程双方各持有一个引用。
				HANDLE attached = nullptr;
				if (fileMapping && !DuplicateHandle(GetCurrentProcess(), fileMapping,
					mProcess, &attached, FILE_MAP_READ, FALSE, 0)) return {};
				auto id = ++mNext;
				if (!Exchange(fileMapping ? Operation::Attach : Operation::Create, id, kind, size, 0, attached))
					return {};
				auto remote = reinterpret_cast<HANDLE>(static_cast<uintptr_t>(mPage->mCommand.mSection));
				if (!DuplicateHandle(mProcess, remote, GetCurrentProcess(), &result->mSection,
					fileMapping ? FILE_MAP_READ : FILE_MAP_READ | FILE_MAP_WRITE, FALSE, 0))
				{
					Exchange(Operation::Release, id);
					return {};
				}
				result->mId = id;
				result->mSize = size;
				result->mReadOnly = fileMapping != nullptr;
				result->mKind = kind;
				result->mOwner = this;
				Total(kind) += size;
				++mStats.mBlockCount;
				return result;
			}

			void Drop(const Region& region) override
			{
				std::lock_guard guard(mMutex);
				if (region.mId < mFirst || !mStats.mBlockCount) return;
				Exchange(Operation::Release, region.mId);
				Total(region.mKind) -= region.mSize;
				--mStats.mBlockCount;
			}

			bool Relay(uint64_t id, uint64_t offset, void* data, uint32_t length, bool write) override
			{
				std::lock_guard guard(mMutex);
				if (!data || !length || length > RelaySize || id < mFirst || !Alive()) return false;
				if (write) std::memcpy(mPage->mRelay, data, length);
				if (!Exchange(write ? Operation::Write : Operation::Read, id, Kind::Mod, length, offset)) return false;
				if (!write) std::memcpy(data, mPage->mRelay, length);
				return true;
			}

			bool Commit(uint64_t id, uint64_t offset, uint32_t length) override
			{
				std::lock_guard guard(mMutex);
				return id >= mFirst && Exchange(Operation::Commit, id, Kind::Mod, length, offset);
			}

			IMemory64* GetAccess(const void* owner) override
			{
				std::lock_guard guard(mMutex);
				if (!owner || !Alive()) return nullptr;
				try { return &mClients.try_emplace(owner, owner, mReader).first->second; }
				catch (const std::bad_alloc&) { return nullptr; }
			}

			bool Stats(Memory64Stats& stats) override
			{
				std::lock_guard guard(mMutex);
				bool live = Alive();
				stats = mStats;
				return live;
			}
		};

		Client& Service()
		{
			static Client client;
			return client;
		}
	}

	bool Start(const wchar_t* server, Reporter report, ResourceReader reader)
	{
		return Service().Open(server, report, reader);
	}
}
