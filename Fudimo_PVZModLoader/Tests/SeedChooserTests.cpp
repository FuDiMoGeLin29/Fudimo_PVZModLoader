// Win32 离线测试，使用实际选卡分页逻辑，不创建游戏窗口。
#include "ModManager/SeedChooserPages.h"
#include "ModManager/ModUiStrings.h"
#include <cassert>
#include <cstdio>
#include <cstring>

class TestPlant : public INewPlant
{
public:
	bool mVisible = true;
	PlantDefinition GetPlantDef() override { return {}; }
	bool IsShowInSeedPacket() override { return mVisible; }
};

class TestCard : public INewSpecialSeedCard
{
public:
	bool mVisible = true;
	NewSpecialSeedCardDefinition GetCardDef() override { return {}; }
	bool IsShowInSeedPacket() override { return mVisible; }
};

static void TestPageButtons()
{
	const Sexy::Rect cards(22, 123, 421, 420);
	const Sexy::Rect start(154, 545, 156, 42);
	for (bool survival : { false, true })
		for (bool debug : { false, true })
		{
			auto prev = SeedChooserPages::GetPageButtonRect(false, survival);
			auto next = SeedChooserPages::GetPageButtonRect(true, debug);
			if (!survival) assert(prev.Contains(70, 566));
			if (!debug) assert(next.Contains(394, 566));
			assert(prev.mX + prev.mWidth <= start.mX && next.mX >= start.mX + start.mWidth);
			for (auto rect : { prev, next })
			{
				assert(!rect.Intersects(cards) && !rect.Intersects(start));
				assert(rect.mX >= 0 && rect.mX + rect.mWidth <= 465 && rect.mY + rect.mHeight <= 600);
				assert(!rect.Contains(495, 420) && !rect.Contains(495, 480));
			}
			if (survival) assert(prev.mX - 4 >= 111);
			if (debug) assert(next.mX + next.mWidth + 4 + 100 <= 465);
		}
}

static void TestChooserLayout()
{
	TestPlant aPlant;
	TestCard aCard;
	SeedChooserPages aPages;
	aPages.Refresh({ &aPlant }, { &aCard });
	assert(aPages.GetPage() == 1 && aPages.GetPageCount() == 2);
	for (int i = 0; i < 48; i++)
	{
		assert(aPages.GetSlot(i) == i);
		assert(aPages.IsOnPage(i));
	}
	assert(aPages.GetSlot(SEED_IMITATER) == -1);
	for (int i = NUM_SEED_TYPES; i <= SEED_ZOMBIE_IMP; i++)
		assert(aPages.GetSlot(i) == -1);

	int aMower = SeedChooserPages::FIRST_MOD_SEED + 1;
	assert(!aPages.IsVisible(aMower, SEED_IN_CHOOSER));
	assert(aPages.IsVisible(aMower, SEED_IN_BANK));
	assert(aPages.IsVisible(SEED_IMITATER, SEED_IN_BANK));
	aPages.TurnPage(-1);
	assert(aPages.GetPage() == 2);
	char aLabel[64];
	ModUiStrings::FormatPageOf(aLabel, sizeof(aLabel), aPages.GetPage(), aPages.GetPageCount());
	assert(std::strcmp(aLabel, "第 2 / 2 页") == 0);
	assert(!aPages.IsOnPage(SEED_POTATOMINE));
	assert(aPages.IsVisible(SEED_POTATOMINE, SEED_IN_BANK));
	assert(!aPages.IsVisible(SEED_POTATOMINE, SEED_IN_CHOOSER));

	int aSlot = 48;
	for (int i : { (int)SEED_EXPLODE_O_NUT, (int)SEED_GIANT_WALLNUT, (int)SEED_SPROUT,
		(int)SEED_LEFTPEATER, SeedChooserPages::FIRST_MOD_SEED, aMower })
	{
		assert(aPages.IsOnPage(i));
		assert(aPages.GetSlot(i) == aSlot++);
	}
	assert(!aPages.Refresh({ &aPlant }, { &aCard }));
	aPlant.mVisible = false;
	assert(aPages.Refresh({ &aPlant }, { &aCard }));
	assert(!aPages.IsOnPage(SeedChooserPages::FIRST_MOD_SEED));
	assert(aPages.GetSlot(aMower) == 52);
	aPages.TurnPage(1);
	assert(aPages.GetPage() == 1);
}

static void TestPageBoundaries()
{
	SeedChooserPages aPages;
	TestPlant aPlant;
	TestCard aCard;
	std::vector<INewPlant*> aPlants(44, &aPlant);
	aCard.mVisible = false;
	aPages.Refresh(aPlants, { &aCard });
	assert(aPages.GetPageCount() == 2);
	assert(aPages.GetSlot(SeedChooserPages::FIRST_MOD_SEED + 43) == 95);
	aCard.mVisible = true;
	aPages.Refresh(aPlants, { &aCard });
	assert(aPages.GetPageCount() == 3);
	aPages.TurnPage(-1);
	assert(aPages.GetPage() == 3 && aPages.IsOnPage(SeedChooserPages::FIRST_MOD_SEED + 44));
	aPages.TurnPage(-1);
	assert(aPages.GetPage() == 2);
	aPages.TurnPage(1);
	assert(aPages.GetPage() == 3);
	aCard.mVisible = false;
	aPages.Refresh(aPlants, { &aCard });
	assert(aPages.GetPage() == 2 && aPages.GetPageCount() == 2);
	aPages.TurnPage(1);
	assert(aPages.GetPage() == 1);
}

static void TestPageNumbers()
{
	TestPlant aPlant;
	std::vector<INewPlant*> aPlants;
	for (int n = 0; n <= 1024; n++)
	{
		SeedChooserPages aPages;
		aPages.Refresh(aPlants, {});
		assert(aPages.GetPageCount() == 1 + (51 + n) / 48);
		for (int i = 0; i < n; i++)
			assert(aPages.GetPageSlot(SeedChooserPages::FIRST_MOD_SEED + i) == (4 + i) % 48);
		aPages.TurnPage(-1);
		assert(aPages.GetPage() == aPages.GetPageCount());
		aPlants.push_back(&aPlant);
	}
}

static void TestImitaterPages()
{
	ImitaterPages pages;
	SeedChooserPages chooser;
	chooser.TurnPage(1);
	constexpr int first = SeedChooserPages::FIRST_MOD_SEED;
	assert(pages.GetPageCount() == 2 && pages.GetDirection(500, 60, 500) == -1);
	pages.TurnPage(1);
	for (auto type : { SEED_EXPLODE_O_NUT, SEED_GIANT_WALLNUT, SEED_SPROUT, SEED_LEFTPEATER })
	{
		int slot = chooser.GetPageSlot(type);
		auto rect = pages.GetSeedRect(500, slot);
		assert(chooser.IsOnPage(type) && pages.GetPageSlot(type) == slot);
		assert(pages.HitTest(500, rect.mX + 25, rect.mY + 35) == type);
	}
	assert(pages.GetType(4) == SEED_NONE);
	assert(pages.GetPageSlot(SEED_IMITATER) == -1 && pages.GetPageSlot(SEED_COBCANNON) == -1);
	pages.TurnPage(-1);
	assert(pages.GetPageSlot(SEED_IMITATER) == -1 && pages.GetPageSlot(SEED_GATLINGPEA) == -1);
	assert(pages.HitTest(500, 40, 114) == SEED_PEASHOOTER);
	assert(pages.HitTest(500, 446, 467) == SEED_MELONPULT);
	assert(pages.HitTest(500, 447, 467) == SEED_NONE);
	assert(pages.HitTest(500, 446, 468) == SEED_NONE);

	TestPlant plant, hidden;
	hidden.mVisible = false;
	std::vector<INewPlant*> plants(76, &plant);
	plants.insert(plants.begin() + 1, &hidden);
	pages.Refresh(plants);
	assert(pages.GetPageCount() == 3);
	for (int width : { 500, 516, 548 })
	{
		auto prev = pages.GetButtonRect(width, false);
		auto next = pages.GetButtonRect(width, true);
		assert(pages.GetDirection(width, prev.mX, prev.mY) == -1);
		assert(pages.GetDirection(width, next.mX + 47, next.mY + 47) == 1);
		assert(pages.GetDirection(width, width / 2, 504) == 0);
		assert(pages.HitTest(width, prev.mX, prev.mY) == SEED_NONE);
		for (int i = 0; i < 40; ++i)
		{
			auto r = pages.GetSeedRect(width, i);
			assert(!prev.Intersects(r) && !next.Intersects(r));
			assert(pages.HitTest(width, r.mX + 49, r.mY + 69) == i);
			assert(pages.HitTest(width, r.mX + 50, r.mY) == SEED_NONE);
			assert(pages.HitTest(width, r.mX, r.mY + 70) == SEED_NONE);
		}
	}
	pages.TurnPage(-1);
	assert(pages.GetPage() == 3 && pages.HitTest(500, 40, 114) == first + 37);
	assert(pages.HitTest(500, 446, 467) == first + 76);
	pages.TurnPage(1);
	assert(pages.GetPage() == 1);
	pages.TurnPage(1);
	assert(pages.GetPageSlot(first + 1) == -1 && pages.GetPageSlot(first + 2) == 5);
	for (int slot = 4; slot < 40; ++slot)
	{
		auto r = pages.GetSeedRect(500, slot);
		int type = first + (slot - 4) + (slot > 4);
		assert(pages.HitTest(500, r.mX, r.mY) == type && pages.GetPageSlot(type) == slot);
	}
	hidden.mVisible = true;
	pages.Refresh(plants);
	assert(pages.GetPageCount() == 4 && pages.GetPageSlot(first + 1) == 5);
	pages.TurnPage(1);
	pages.TurnPage(1);
	assert(pages.GetPage() == 4 && pages.GetType(0) == first + 76 && pages.GetType(1) == SEED_NONE);
	assert(pages.HitTest(500, 91, 114) == SEED_NONE);
	pages.Refresh({ &plant });
	assert(pages.GetPage() == 2 && pages.GetPageCount() == 2 && pages.GetType(4) == first);
	pages.Refresh({});
	assert(pages.GetPage() == 2 && pages.GetPageCount() == 2);
	assert(pages.GetType(0) == SEED_EXPLODE_O_NUT && pages.GetType(4) == SEED_NONE);
	pages.TurnPage(1);
	assert(pages.GetPage() == 1);
	assert(chooser.GetPage() == 2);
}

int main()
{
	TestImitaterPages();
	TestPageButtons();
	TestChooserLayout();
	TestPageBoundaries();
	TestPageNumbers();
	puts("SeedChooserTests passed");
}
