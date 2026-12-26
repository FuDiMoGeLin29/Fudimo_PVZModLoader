// 本文件由 ModDataManager.cpp 包含。只在第一次 StartLevel 放置，继续游戏时采用存档中的对象。
namespace ModDataManager
{
	struct Layout
	{
		using Cell = std::pair<int, int>;
		std::map<Cell, SeedType> mPlants;
		std::map<Cell, GridItemType> mItems;
		std::map<Cell, CoinType> mCoins;
		std::map<int, LawnMowerType> mMowers;

		bool Empty() const { return mPlants.empty() && mItems.empty() && mCoins.empty() && mMowers.empty(); }

		bool Read(const Entry& e)
		{
			auto& k = e.mKey;
			if (k == "Mower" || k.starts_with("Mower."))
			{
				int y = -1;
				if (k != "Mower" && !Number(k.substr(6), y, 0, 65535)) return false;
				int t = ModTypeManager::Find(ModType::LawnMower, e.mValue.c_str());
				return t >= NUM_MOWER_TYPES && mMowers.emplace(y, (LawnMowerType)t).second;
			}

			auto start = k.find('.');
			auto dot = k.find('.', start + 1);
			int x, y;
			if (start == std::string::npos || dot == std::string::npos ||
				!Number(k.substr(start + 1, dot - start - 1), x, 0, 65535) ||
				!Number(k.substr(dot + 1), y, 0, 65535)) return false;
			Cell pos(x, y);
			if (k.starts_with("Plant."))
			{
				int t = ModTypeManager::Find(ModType::Plant, e.mValue.c_str());
				return (t < NUM_SEED_TYPES || t > SEED_ZOMBIE_IMP) && ModResourceManager::IsValidMiniGameSeed(t) &&
					mPlants.emplace(pos, (SeedType)t).second;
			}
			if (k.starts_with("GridItem."))
			{
				// 原版罐子、墓碑等各有自己的初始化流程，不能只写一个类型编号。
				int t = ModTypeManager::Find(ModType::GridItem, e.mValue.c_str());
				return t > GRIDITEM_IZOMBIE_BRAIN && mItems.emplace(pos, (GridItemType)t).second;
			}
			if (k.starts_with("Coin."))
			{
				int t = ModTypeManager::Find(ModType::Coin, e.mValue.c_str());
				return CanDrop(t) && mCoins.emplace(pos, (CoinType)t).second;
			}
			return false;
		}

		bool Valid(const MiniGameDefinition& theLevel, const DataMap& theMap) const
		{
			if (Empty()) return true;
			int w, h;
			theMap.Size(theLevel.mBackground, w, h);
			auto valid = [=](const auto& aList) {
				for (auto& [p, t] : aList)
					if (p.first >= w || p.second >= h) return false;
				return true;
			};
			int flags = theLevel.mFlags | ModResourceManager::GetBackgroundSettings(theLevel.mBackground).mFlags;
			return (mMowers.empty() || (!(flags & MINIGAME_NO_MOWERS) && mMowers.rbegin()->first < h)) &&
				valid(mPlants) && valid(mItems) && valid(mCoins);
		}

		void Place(Board* b) const
		{
			for (auto& [p, type] : mItems)
				PlaceItem(b, p.first, p.second, type);
			for (auto& [p, type] : mPlants)
			{
				if (b->mPlants.CanAlloc() && b->CanPlantAt(p.first, p.second, type) == PLANTING_OK)
					b->AddPlant(p.first, p.second, type);
				else
					ModLoaderLogger::GetInstance().Log(LogLevel::WARNING, "Cannot place plant %d at (%d,%d)", type, p.first, p.second);
			}
			for (auto& [p, type] : mCoins)
				DropAt(b, p.first, p.second, type);
		}
	};

	class BoardRules : public IBoardEvent
	{
	public:
		std::map<int, Layout> mLevels;
		std::set<GridItemType> mBlocked;

		void ChooseLawnMower(Board* b, int row, LawnMowerType& type) override
		{
			auto it = mLevels.find(b->mApp->mGameMode);
			if (it == mLevels.end()) return;
			auto& mowers = it->second.mMowers;
			auto m = mowers.find(row);
			if (m == mowers.end()) m = mowers.find(-1);
			if (m != mowers.end()) type = m->second;
		}

		void StartLevel(Board* b) override
		{
			auto it = mLevels.find(b->mApp->mGameMode);
			if (it != mLevels.end()) it->second.Place(b);
		}

		bool CanPlantAt(Board* b, int x, int y, SeedType) override
		{
			if (mBlocked.empty()) return true;
			GridItem* item = nullptr;
			while (b->mGridItems.IterateNext(item))
				if (!item->mDead && item->mGridX == x && item->mGridY == y && mBlocked.count(item->mGridItemType)) return false;
			return true;
		}
	};
}
