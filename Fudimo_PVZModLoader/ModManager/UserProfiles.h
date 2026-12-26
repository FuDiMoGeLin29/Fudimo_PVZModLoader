#pragma once

#include <algorithm>
#include <cstdint>
#include <cstring>

// UserDialog 的列表包含所有玩家，最后一行始终是原版的「新建用户」。
namespace UserProfiles
{
	// 1051 的 users.dat 版本 14。原版按 ushort 读写人数，但保存时遍历整个 map。
	// 人数超过 65535 后将计数字段饱和，仍逐条使用原版摘要，不插入额外字段。
	constexpr unsigned int MaxShortCount = 0xffff;

	inline unsigned int ReadCount(unsigned int theCount, const char* theData, size_t theBytes)
	{
		if (theCount != MaxShortCount || !theData) return theCount;
		unsigned int aCount = 0;
		while (theBytes)
		{
			// 名字的字节数、名字、使用顺序、玩家 ID。
			constexpr size_t aHeaderSize = sizeof(uint16_t) + 2 * sizeof(uint32_t);
			if (theBytes < aHeaderSize) return theCount;
			uint16_t aLength;
			std::memcpy(&aLength, theData, sizeof(aLength));
			size_t aSize = aHeaderSize + aLength;
			if (theBytes < aSize) return theCount;
			theData += aSize;
			theBytes -= aSize;
			++aCount;
		}
		return (std::max)(theCount, aCount);
	}

	struct ScrollRange
	{
		static constexpr int Arrow = 13;
		int mRows;
		int mLast;
		int mThumbHeight;
		int mTravel;

		ScrollRange(int theCount, int theRows, int theHeight)
		{
			mRows = (std::max)(1, theRows);
			mLast = (std::max)(0, theCount - mRows);
			int aTrack = (std::max)(0, theHeight - 2 * Arrow);
			mThumbHeight = (std::min)(aTrack, (std::max)(16, aTrack * mRows / (mRows + mLast)));
			mTravel = aTrack - mThumbHeight;
		}

		int Top(int theFirst) const
		{
			return Arrow + (mLast ? (int)((int64_t(theFirst) * mTravel + mLast / 2) / mLast) : 0);
		}

		int First(int theTop) const
		{
			int aY = std::clamp(theTop - Arrow, 0, mTravel);
			return mTravel ? (int)((int64_t(aY) * mLast + mTravel / 2) / mTravel) : 0;
		}
	};
}
