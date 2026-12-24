#pragma once
#include "../PVZ/SeedChooserScreen.h"
#include "../PVZ/Rect.h"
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
