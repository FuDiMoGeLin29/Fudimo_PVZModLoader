#pragma once

/// <summary>
/// 卡槽栏当前页的快照，含空槽。翻页后请重新查询。
/// </summary>
/// <remarks>页码和全局槽位下标均从 0 开始。</remarks>
struct SeedBankPage
{
	/// <summary>当前页下标，-1 表示尚未取得有效页面。</summary>
	int mPage = -1;
	/// <summary>卡槽栏总页数。</summary>
	int mPageCount = 0;
	/// <summary>当前页第一个槽位在全部卡槽中的下标。</summary>
	int mFirstSlot = 0;
	/// <summary>当前页的槽位数，末页可以少于 10 个。</summary>
	int mSlotCount = 0;
	/// <summary>所有页面合计的槽位数。</summary>
	int mTotalSlots = 0;

	/// <summary>
	/// 检查一个全局槽位是否在此页中。
	/// </summary>
	/// <param name="theIndex">从 0 开始、跨页连续的槽位下标。</param>
	/// <returns>槽位下标在当前页范围内时返回 true，空槽也计入范围。</returns>
	bool Contains(int theIndex) const
	{
		return theIndex >= mFirstSlot && theIndex < mFirstSlot + mSlotCount;
	}
};
