#include "ModManager/ChallengePageTabs.h"
#include "ModManager/ModUiStrings.h"
#include <cassert>
#include <cstdio>
#include <cstring>

static void CheckGroup(const ChallengePageTabs& theTabs, int theFirst, int theCount)
{
	assert(theTabs.GetVisibleCount() == theCount);
	for (int i = 0; i < theCount; i++)
	{
		int aX = theTabs.GetCenterX(i);
		assert(theTabs.GetTab(i) == theFirst + i);
		assert(theTabs.HitTest(aX, 581) == theFirst + i);
		assert(theTabs.HitTest(aX, 565) == -1);
		assert(theTabs.HitTest(aX, 600) == -1);
		assert(ChallengePageTabs::GetArrowDirection(aX, 581, 60, 60) == 0);
	}
}

static void TestReferenceGroups()
{
	ChallengePageTabs aTabs(10);
	int aRight = ChallengePageTabs::GetArrowDirection(624, 575, 60, 60);
	int aLeft = ChallengePageTabs::GetArrowDirection(160, 575, 60, 60);
	assert(aLeft == -1 && aRight == 1);
	assert(ChallengePageTabs::GetArrowDirection(125, 575, 60, 60) == 0);
	assert(ChallengePageTabs::GetArrowDirection(624, 540, 60, 60) == 0);

	CheckGroup(aTabs, 0, 4);
	assert(aTabs.HitTest(550, 581) == 3);
	aTabs.Scroll(aRight);
	CheckGroup(aTabs, 4, 7);
	assert(aTabs.HitTest(213, 581) == 4);
	assert(aTabs.HitTest(573, 581) == 10);
	aTabs.Scroll(aRight);
	CheckGroup(aTabs, 11, 3);
	assert(aTabs.HitTest(213, 581) == -1);
	assert(aTabs.HitTest(393, 581) == 12);
	assert(aTabs.HitTest(573, 581) == -1);
	aTabs.Scroll(aRight);
	CheckGroup(aTabs, 0, 4);
	aTabs.Scroll(aLeft);
	CheckGroup(aTabs, 11, 3);
	aTabs.Scroll(aLeft);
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
