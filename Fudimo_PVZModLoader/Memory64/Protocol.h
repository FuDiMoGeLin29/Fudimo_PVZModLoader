#pragma once
#include <cstdint>
#include <type_traits>

// 只在加载器及其创建的 x64 子进程间传递。不能把本机指针或 size_t 放进通信结构。
namespace Memory64
{
	constexpr uint32_t Protocol = 0x314D4446; // FDM1
	constexpr uint32_t WindowSize = 4 * 1024 * 1024;
	enum class Operation : uint32_t { Start, Create, Attach, Commit, Release, Read, Write };
	enum class Kind : uint32_t { Mod, Archive, Map, Frame, File, Count };

	struct Channel
	{
		uint32_t mProtocol;
		uint32_t mSequence;
		Operation mOperation;
		Kind mKind;
		uint64_t mId;
		uint64_t mOffset;
		uint64_t mSize;
		uint64_t mSection;
		uint32_t mError;
		uint32_t mCompleted;
	};
	static_assert(sizeof(Channel) == 56 && std::is_trivial_v<Channel>);

	// 只占一个 Win32 分配粒度。游戏找不到新的连续地址时，使用已映射的缓冲区。
	constexpr uint32_t RelaySize = 65536 - sizeof(Channel);
	struct SharedPage
	{
		Channel mCommand;
		unsigned char mRelay[RelaySize];
	};
	static_assert(sizeof(SharedPage) == 65536);
}
