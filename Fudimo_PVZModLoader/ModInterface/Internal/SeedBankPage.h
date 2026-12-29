#pragma once

// 本次查询的快照。槽位和页码均从 0 开始，包含空槽，翻页后重新查询。
struct SeedBankPage
{
	int mPage = -1;
	int mPageCount = 0;
	int mFirstSlot = 0;
	int mSlotCount = 0;	// 本页槽数，最后一页可能小于 10
	int mTotalSlots = 0;

	bool Contains(int theIndex) const
	{
		return theIndex >= mFirstSlot && theIndex < mFirstSlot + mSlotCount;
	}
};
