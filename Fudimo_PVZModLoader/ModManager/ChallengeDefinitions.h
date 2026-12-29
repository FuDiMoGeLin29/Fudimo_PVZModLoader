#pragma once
#include "../PVZ/Lawn/ChallengeScreen.h"
#include "ModResourceManager.h"
#include <algorithm>
#include <map>
#include <vector>

// 原版定义下标为 GameMode - 1。扩展定义和关卡按钮共用一份位置数据。
class ChallengeDefinitions
{
private:
	std::vector<ChallengeDefinition> mDefs;
	std::map<int, int> mEntries;
	int mRegisteredPages = 0;

public:
	static constexpr int COLUMNS = 5;
	static constexpr int SLOTS = COLUMNS * 4;

	void Build(const ChallengeDefinition* theOriginal, const std::vector<ModMiniGameInfo>& theGames, int theRegisteredPages = 0)
	{
		static_assert(NUM_CHALLENGE_MODES == NUM_GAME_MODES - 1);
		mDefs.resize(NUM_CHALLENGE_MODES + theGames.size());
		std::copy_n(theOriginal, NUM_CHALLENGE_MODES, mDefs.begin());
		mEntries.clear();
		mRegisteredPages = theRegisteredPages;
		// 注册页固定占用各自的 20 个位置。旧版数字页和自动排版都从它们之后开始。
		auto Page = [&](const ModMiniGameInfo& game) {
			if (game.mRegisteredPage) return game.mPage - MAX_CHALLANGE_PAGES;
			if (game.mPage < 0 || game.mPage >= INT_MAX / SLOTS - mRegisteredPages) return -1;
			return mRegisteredPages + game.mPage;
		};
		std::vector<bool> aPlaced(theGames.size());
		auto Place = [&](int theIndex, int theCell) {
			if (!mEntries.emplace(theCell, theIndex).second)
				return false;
			const auto& aGame = theGames[theIndex];
			ChallengeDefinition& aDef = mDefs[aGame.mGameMode - 1];
			aDef.mChallengeMode = (GameMode)aGame.mGameMode;
			aDef.mChallengeIconIndex = aGame.mIconIndex;
			aDef.mPage = (ChallengePage)(MAX_CHALLANGE_PAGES + theCell / SLOTS);
			aDef.mRow = theCell % SLOTS / COLUMNS;
			aDef.mCol = theCell % COLUMNS;
			aDef.mChallengeName = aGame.mName.c_str();
			aPlaced[theIndex] = true;
			return true;
		};

		// 先保留指定格，再处理只指定页或位置冲突的关卡，最后按注册顺序补空位。
		for (int i = 0; i < (int)theGames.size(); i++)
		{
			const auto& aGame = theGames[i];
			if (Page(aGame) >= 0 && aGame.mRow >= 0 && aGame.mCol >= 0)
				Place(i, Page(aGame) * SLOTS + aGame.mRow * COLUMNS + aGame.mCol);
		}
		for (int i = 0; i < (int)theGames.size(); i++)
		{
			if (aPlaced[i] || Page(theGames[i]) < 0)
				continue;
			for (int j = 0; j < SLOTS; j++)
				if (Place(i, Page(theGames[i]) * SLOTS + j))
					break;
		}
		int aCell = mRegisteredPages * SLOTS;
		for (int i = 0; i < (int)theGames.size(); i++)
		{
			if (aPlaced[i])
				continue;
			while (mEntries.count(aCell))
				aCell++;
			Place(i, aCell++);
		}
	}

	ChallengeDefinition* GetDefinitions() { return mDefs.data(); }

	int GetModPageCount() const
	{
		return (std::max)(mRegisteredPages, mEntries.empty() ? 0 : 1 + mEntries.rbegin()->first / SLOTS);
	}

	int GetEntryIndex(int thePage, int theSlot) const
	{
		if (thePage < 0 || thePage >= GetModPageCount() || theSlot < 0 || theSlot >= SLOTS)
			return -1;
		auto aEntry = mEntries.find(thePage * SLOTS + theSlot);
		return aEntry == mEntries.end() ? -1 : aEntry->second;
	}
};
