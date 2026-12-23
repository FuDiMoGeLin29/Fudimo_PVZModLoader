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

	static int GetArrowDirection(int theX, int theY, int theWidth, int theHeight)
	{
		if (theY < ARROW_Y || theY >= ARROW_Y + theHeight)
			return 0;
		if (theX >= ARROW_LEFT_X && theX < ARROW_LEFT_X + theWidth)
			return -1;
		if (theX >= ARROW_RIGHT_X && theX < ARROW_RIGHT_X + theWidth)
			return 1;
		return 0;
	}

	int HitTest(int theX, int theY) const
	{
		if (theY < 566 || theY >= 600)
			return -1;
		for (int i = 0; i < GetVisibleCount(); i++)
		{
			int aCenter = GetCenterX(i);
			if (theX >= aCenter - 30 && theX < aCenter + 30)
				return GetTab(i);
		}
		return -1;
	}
};
