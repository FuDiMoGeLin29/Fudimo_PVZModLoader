#include "ModManager/ChallengePageTabs.h"
#include "ModManager/ModUiStrings.h"
#include <cassert>
#include <cstdio>
#include <cstring>

static void CheckGroup(const ChallengePageTabs& theTabs, int theFirst, int theCount)
{
	assert(theTabs.GetVisibleCount() == theCount);
	assert(theTabs.GetButtonTab(-1) == -1);
	for (int i = 0; i < ChallengePageTabs::MOD_TABS_PER_GROUP; i++)
	{
		assert(theTabs.GetButtonTab(i) == (i < theCount ? theFirst + i : -1));
		if (i > 0 && i < theCount)
			assert(theTabs.GetCenterX(i) - theTabs.GetCenterX(i - 1) >= 60);
	}
}

static void TestReferenceGroups()
{
	ChallengePageTabs aTabs(10);
	CheckGroup(aTabs, 0, 4);
	assert(aTabs.GetCenterX(3) == 550);
	aTabs.Scroll(1);
	CheckGroup(aTabs, 4, 7);
	assert(aTabs.GetCenterX(0) == 213);
	assert(aTabs.GetCenterX(6) == 573);
	aTabs.Scroll(1);
	CheckGroup(aTabs, 11, 3);
	assert(aTabs.GetCenterX(1) == 393);
	aTabs.Scroll(1);
	CheckGroup(aTabs, 0, 4);
	aTabs.Scroll(-1);
	CheckGroup(aTabs, 11, 3);
	aTabs.Scroll(-1);
	CheckGroup(aTabs, 4, 7);
	aTabs.Reset();
	CheckGroup(aTabs, 0, 4);

	char aLabel[48];
	ModUiStrings::FormatPageTab(aLabel, sizeof(aLabel), 13);
	assert(std::strcmp(aLabel, "第 13 页") == 0);
}

int main()
{
	TestReferenceGroups();

	// 覆盖图一的两张 Mod 页、刚好满组和不足一组的情况。
	for (int n = 0; n <= 256; n++)
	{
		ChallengePageTabs aTabs(n);
		assert(aTabs.GetTabCount() == n + 4);
		CheckGroup(aTabs, 0, 4);
		for (int i = 0; i < n; i += 7)
		{
			aTabs.Scroll(1);
			CheckGroup(aTabs, 4 + i, n - i < 7 ? n - i : 7);
		}
		aTabs.Scroll(1);
		CheckGroup(aTabs, 0, 4);
		for (int i = n; i > 0; )
		{
			int aCount = (i - 1) % 7 + 1;
			i -= aCount;
			aTabs.Scroll(-1);
			CheckGroup(aTabs, 4 + i, aCount);
		}
		aTabs.Scroll(-1);
		CheckGroup(aTabs, 0, 4);
	}
	puts("ChallengePageTabsTests passed");
}
