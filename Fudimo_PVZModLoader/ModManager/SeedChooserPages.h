#pragma once
#include "../PVZ/Lawn/SeedChooserScreen.h"
#include "../PVZ/SexyAppFramework/Rect.h"
#include "../ModInterface/INewPlant.h"
#include "../ModInterface/INewSpecialSeedCard.h"
#include <vector>

class SeedChooserPages
{
private:
	std::vector<int> mSlots;
	int mPage = 0;
	int mPageCount = CountPages(NUM_SEED_TYPES - 1);

	static int CountPages(int theNumCards)
	{
		return (theNumCards + SEEDS_PER_PAGE - 1) / SEEDS_PER_PAGE;
	}

public:
	static constexpr int SEEDS_PER_PAGE = NUM_SEEDS_IN_CHOOSER - 1;
	static constexpr int FIRST_MOD_SEED = SEED_ZOMBIE_IMP + 1;

	// 选卡框底栏。第六排卡片最下端为 543，开始按钮占用 x = [154, 310)。
	static Sexy::Rect GetPageButtonRect(bool theNext, bool theCompact)
	{
		if (theCompact)
			return Sexy::Rect(theNext ? 314 : 122, 552, 28, 28);
		return Sexy::Rect(theNext ? 370 : 46, 543, 48, 48);
	}

	// 模仿者有独立按钮。普通卡、特殊植物和 Mod 卡按显示顺序连续排位。
	SeedChooserPages() : mSlots(FIRST_MOD_SEED, -1)
	{
		int aSlot = 0;
		for (int i = 0; i < NUM_SEED_TYPES; i++)
		{
			if (i != SEED_IMITATER)
				mSlots[i] = aSlot++;
		}
	}

	bool Refresh(const std::vector<INewPlant*>& thePlants, const std::vector<INewSpecialSeedCard*>& theCards)
	{
		size_t aCount = FIRST_MOD_SEED + thePlants.size() + theCards.size();
		bool aChanged = mSlots.size() != aCount;
		mSlots.resize(aCount, -1);
		int aSlot = NUM_SEED_TYPES - 1;
		int aType = FIRST_MOD_SEED;
		auto AddCard = [&](bool theVisible) {
			int aNewSlot = theVisible ? aSlot++ : -1;
			if (mSlots[aType] != aNewSlot)
			{
				mSlots[aType] = aNewSlot;
				aChanged = true;
			}
			aType++;
		};
		for (INewPlant* aPlant : thePlants)
			AddCard(aPlant->IsShowInSeedPacket());
		for (INewSpecialSeedCard* aCard : theCards)
			AddCard(aCard->IsShowInSeedPacket());

		mPageCount = CountPages(aSlot);
		if (mPage >= mPageCount)
			mPage = mPageCount - 1;
		return aChanged;
	}

	int GetSlot(int theType) const
	{
		return theType >= 0 && theType < (int)mSlots.size() ? mSlots[theType] : -1;
	}

	int GetPageSlot(int theType) const
	{
		int aSlot = GetSlot(theType);
		return aSlot < 0 ? 0 : aSlot % SEEDS_PER_PAGE;
	}

	bool IsOnPage(int theType) const
	{
		int aSlot = GetSlot(theType);
		return aSlot >= 0 && aSlot / SEEDS_PER_PAGE == mPage;
	}

	// 只过滤选卡区，顶部卡槽在每一页都可以显示和退卡。
	bool IsVisible(int theType, ChosenSeedState theState) const
	{
		return theState == SEED_IN_BANK || IsOnPage(theType);
	}

	void TurnPage(int theDirection)
	{
		mPage = (mPage + theDirection + mPageCount) % mPageCount;
	}

	int GetPage() const { return mPage + 1; }
	int GetPageCount() const { return mPageCount; }
};

// 模仿者弹窗沿用 1051 的 8 列 5 行。第一页交给原版，第二页先排原版隐藏植物，再排可见 Mod 植物。
// 功能卡没有 PlantDefinition，不能作为模仿者的变身目标。
class ImitaterPages
{
	static constexpr int HIDDEN_PLANTS = NUM_SEED_TYPES - SEED_EXPLODE_O_NUT;
	std::vector<SeedType> mPlants;
	int mPage = 0;

public:
	static constexpr int COLUMNS = 8;
	static constexpr int PAGE_SIZE = SEED_GATLINGPEA;
	static_assert(PAGE_SIZE == COLUMNS * 5);

	void Refresh(const std::vector<INewPlant*>& thePlants)
	{
		mPlants.clear();
		int aType = SeedChooserPages::FIRST_MOD_SEED;
		for (auto aPlant : thePlants)
		{
			if (aPlant->IsShowInSeedPacket())
				mPlants.push_back((SeedType)aType);
			++aType;
		}
		if (mPage >= GetPageCount()) mPage = GetPageCount() - 1;
	}

	int GetPage() const { return mPage + 1; }
	int GetPageCount() const { return 1 + (HIDDEN_PLANTS + (int)mPlants.size() + PAGE_SIZE - 1) / PAGE_SIZE; }

	void TurnPage(int theDirection)
	{
		mPage = (mPage + theDirection + GetPageCount()) % GetPageCount();
	}

	SeedType GetType(int theSlot) const
	{
		if (theSlot < 0 || theSlot >= PAGE_SIZE) return SEED_NONE;
		if (!mPage) return (SeedType)theSlot;
		int index = (mPage - 1) * PAGE_SIZE + theSlot;
		if (index < HIDDEN_PLANTS) return (SeedType)(SEED_EXPLODE_O_NUT + index);
		index -= HIDDEN_PLANTS;
		return index < (int)mPlants.size() ? mPlants[index] : SEED_NONE;
	}

	int GetPageSlot(int theType) const
	{
		if (theType < 0) return -1;
		for (int i = 0; i < PAGE_SIZE; ++i)
			if (GetType(i) == theType) return i;
		return -1;
	}

	static Sexy::Rect GetSeedRect(int theWidth, int theSlot)
	{
		return Sexy::Rect(theWidth / 2 - 210 + theSlot % COLUMNS * (SEED_PACKET_WIDTH + 1),
			114 + theSlot / COLUMNS * (SEED_PACKET_HEIGHT + 1), SEED_PACKET_WIDTH, SEED_PACKET_HEIGHT);
	}

	SeedType HitTest(int theWidth, int x, int y) const
	{
		for (int i = 0; i < PAGE_SIZE; ++i)
			if (GetSeedRect(theWidth, i).Contains(x, y)) return GetType(i);
		return SEED_NONE;
	}

	static Sexy::Rect GetButtonRect(int theWidth, bool theNext)
	{
		// 最后一排卡片结束于 y = 468。两箭头与卡片区左右边缘对齐。
		auto card = GetSeedRect(theWidth, theNext ? COLUMNS - 1 : 0);
		return Sexy::Rect(card.mX + 1, 480, 48, 48);
	}

	int GetDirection(int theWidth, int x, int y) const
	{
		if (GetPageCount() <= 1) return 0;
		if (GetButtonRect(theWidth, false).Contains(x, y)) return -1;
		if (GetButtonRect(theWidth, true).Contains(x, y)) return 1;
		return 0;
	}
};
