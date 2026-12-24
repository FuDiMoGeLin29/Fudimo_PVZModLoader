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

int main()
{
	TestPageButtons();
	TestChooserLayout();
	TestPageBoundaries();
	TestPageNumbers();
	puts("SeedChooserTests passed");
}
