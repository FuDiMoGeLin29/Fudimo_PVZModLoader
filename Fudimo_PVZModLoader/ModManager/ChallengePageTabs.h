#pragma once

// 页码组只决定底栏显示哪些页码，当前关卡页由 ChallengeScreen 和 ChallengeHook 管理。
class ChallengePageTabs
{
private:
	int mModPages;
	int mGroup = 0;

public:
	static constexpr int VANILLA_PAGES = 4;
	static constexpr int MOD_TABS_PER_GROUP = 7;
	static constexpr int ARROW_LEFT_X = 130;
	static constexpr int ARROW_RIGHT_X = 594;
	static constexpr int ARROW_Y = 545;

	explicit ChallengePageTabs(int theModPages = 0) : mModPages(theModPages) {}

	void Reset()
	{
		mGroup = 0;
	}

	void Reveal(int theTab)
	{
		if (theTab >= 0 && theTab < GetTabCount())
			mGroup = theTab < VANILLA_PAGES ? 0 : 1 + (theTab - VANILLA_PAGES) / MOD_TABS_PER_GROUP;
	}

	void Scroll(int theDirection)
	{
		int aGroups = 1 + (mModPages + MOD_TABS_PER_GROUP - 1) / MOD_TABS_PER_GROUP;
		mGroup = (mGroup + theDirection + aGroups) % aGroups;
	}

	int GetTabCount() const
	{
		return VANILLA_PAGES + mModPages;
	}

	int GetTab(int theIndex) const
	{
		if (mGroup == 0)
			return theIndex;
		return VANILLA_PAGES + (mGroup - 1) * MOD_TABS_PER_GROUP + theIndex;
	}

	int GetVisibleCount() const
	{
		if (mGroup == 0)
			return VANILLA_PAGES;
		int aRemaining = GetTabCount() - GetTab(0);
		return aRemaining < MOD_TABS_PER_GROUP ? aRemaining : MOD_TABS_PER_GROUP;
	}

	int GetCenterX(int theIndex) const
	{
		// 原版四个位置不变，Mod 组按实际数量在两个箭头之间均匀排开。
		if (mGroup == 0)
			return 250 + 100 * theIndex;
		return 153 + 480 * (theIndex + 1) / (GetVisibleCount() + 1);
	}

	// 只复用可见的七个页码控件，隐藏的控件不能选中其他组的关卡。
	int GetButtonIndex(int theTab) const
	{
		if (theTab < 0 || theTab >= GetTabCount()) return -1;
		int index = theTab - GetTab(0);
		return (unsigned)index < (unsigned)GetVisibleCount() ? index : -1;
	}

	int GetButtonTab(int theIndex) const
	{
		return theIndex >= 0 && theIndex < GetVisibleCount() ? GetTab(theIndex) : -1;
	}
};
