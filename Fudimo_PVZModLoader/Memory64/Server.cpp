#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdlib>
#include <cstring>
#include <map>
#include <new>
#include "Protocol.h"

using namespace Memory64;
static_assert(sizeof(void*) == 8);

namespace
{
	// 完整视图只驻留在此进程。文件由系统分页，私有数据按访问区间提交。
	struct Block
	{
		HANDLE mSection = nullptr;
		void* mView = nullptr;
		uint64_t mSize = 0;
		bool mReserved = false;
		bool mReadOnly = false;

		~Block()
		{
			if (mView) UnmapViewOfFile(mView);
			if (mSection) CloseHandle(mSection);
		}

		DWORD Open(Channel& request)
		{
			mSize = request.mSize;
			bool file = request.mOperation == Operation::Attach;
			mReadOnly = file;
			mReserved = !file && mSize > WindowSize;
			if (file)
				mSection = reinterpret_cast<HANDLE>(request.mSection);
			else
				mSection = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr,
					PAGE_READWRITE | (mReserved ? SEC_RESERVE : 0), DWORD(mSize >> 32), DWORD(mSize), nullptr);
			if (!mSection) return GetLastError();
			mView = MapViewOfFile(mSection, file ? FILE_MAP_READ : FILE_MAP_WRITE, 0, 0, mSize);
			if (!mView) return GetLastError();
			request.mSection = reinterpret_cast<uint64_t>(mSection);
			return ERROR_SUCCESS;
		}

		DWORD Commit(uint64_t start, uint64_t size)
		{
			if (!mReserved || !size || start > mSize || size > mSize - start)
				return ERROR_INVALID_PARAMETER;
			if (!VirtualAlloc(static_cast<unsigned char*>(mView) + start, size, MEM_COMMIT, PAGE_READWRITE))
				return GetLastError();
			return ERROR_SUCCESS;
		}
	};

	class Store
	{
		std::map<uint64_t, Block> mBlocks;
	public:
		DWORD Execute(Channel& request, unsigned char* relay)
		{
			if (request.mProtocol != Protocol || request.mKind >= Kind::Count || !request.mId)
				return ERROR_INVALID_DATA;
			switch (request.mOperation)
			{
			case Operation::Create:
			case Operation::Attach:
			{
				if (!request.mSize) return ERROR_INVALID_PARAMETER;
				auto [it, added] = mBlocks.try_emplace(request.mId);
				if (!added) return ERROR_ALREADY_EXISTS;
				auto error = it->second.Open(request);
				if (error != ERROR_SUCCESS) mBlocks.erase(it);
				return error;
			}
			case Operation::Commit:
			{
				auto it = mBlocks.find(request.mId);
				return it == mBlocks.end() ? ERROR_INVALID_HANDLE : it->second.Commit(request.mOffset, request.mSize);
			}
			case Operation::Read:
			case Operation::Write:
			{
				auto it = mBlocks.find(request.mId);
				if (it == mBlocks.end()) return ERROR_INVALID_HANDLE;
				auto& block = it->second;
				if (!request.mSize || request.mSize > RelaySize || request.mOffset > block.mSize ||
					request.mSize > block.mSize - request.mOffset) return ERROR_INVALID_PARAMETER;
				if (block.mReadOnly && request.mOperation == Operation::Write) return ERROR_ACCESS_DENIED;
				if (block.mReserved)
				{
					auto error = block.Commit(request.mOffset, request.mSize);
					if (error != ERROR_SUCCESS) return error;
				}
				auto data = static_cast<unsigned char*>(block.mView) + request.mOffset;
				if (request.mOperation == Operation::Write) std::memcpy(data, relay, request.mSize);
				else std::memcpy(relay, data, request.mSize);
				return ERROR_SUCCESS;
			}
			case Operation::Release:
				return mBlocks.erase(request.mId) ? ERROR_SUCCESS : ERROR_INVALID_HANDLE;
			default: return ERROR_INVALID_FUNCTION;
			}
		}
	};

	HANDLE Argument(const wchar_t* text)
	{
		wchar_t* end = nullptr;
		auto value = wcstoull(text, &end, 10);
		return end && !*end && value && value <= UINT32_MAX ? reinterpret_cast<HANDLE>(value) : nullptr;
	}
}

// 共享控制页、两个自动复位事件、停止事件和只带 SYNCHRONIZE 权限的父进程句柄均由加载器继承。
// 游戏异常退出时父进程也会变成有信号状态，无需启动器常驻或轮询 PID。
int wmain(int argc, wchar_t* argv[])
{
	if (argc != 6) return ERROR_BAD_ARGUMENTS;
	HANDLE channel = Argument(argv[1]), ready = Argument(argv[2]), done = Argument(argv[3]), parent = Argument(argv[4]);
	HANDLE stop = Argument(argv[5]);
	if (!channel || !ready || !done || !parent || !stop) return ERROR_INVALID_HANDLE;
	auto page = static_cast<SharedPage*>(MapViewOfFile(channel, FILE_MAP_WRITE, 0, 0, sizeof(SharedPage)));
	if (!page) return GetLastError();
	auto shared = &page->mCommand;
	if (shared->mProtocol != Protocol || shared->mOperation != Operation::Start) return ERROR_INVALID_DATA;
	Store store;
	const HANDLE wait[] = { parent, stop, ready };
	shared->mError = ERROR_SUCCESS;
	shared->mCompleted = shared->mSequence;
	while (SetEvent(done) && WaitForMultipleObjects(3, wait, FALSE, INFINITE) == WAIT_OBJECT_0 + 2)
	{
		auto request = *shared;
		try { request.mError = store.Execute(request, page->mRelay); }
		catch (const std::bad_alloc&) { request.mError = ERROR_NOT_ENOUGH_MEMORY; }
		shared->mSection = request.mSection;
		shared->mError = request.mError;
		shared->mCompleted = request.mSequence;
	}
	UnmapViewOfFile(page);
	CloseHandle(stop);
	CloseHandle(parent);
	CloseHandle(done);
	CloseHandle(ready);
	CloseHandle(channel);
	return 0;
}
