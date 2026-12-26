#pragma once
#include <vector>

template<typename T> class DataArray;
class Board;
class Plant;
class Zombie;
class Projectile;
class LawnMower;
class Coin;
class GridItem;
class SaveGameContext;
class PottedPlant;

struct ObjectTypeRange
{
	int mOldStart;
	int mNewStart;
	int mCount;
};

inline int GetNewObjectType(const std::vector<ObjectTypeRange>& theRanges, int theType)
{
	//旧档不一定按依赖顺序保存，查找不超过旧类型的最大起始值。
	const ObjectTypeRange* aOwner = nullptr;
	for (const auto& aRange : theRanges)
	{
		if (theType >= aRange.mOldStart && (!aOwner || aRange.mOldStart > aOwner->mOldStart ||
			(aRange.mOldStart == aOwner->mOldStart && aRange.mCount > 0)))
		{
			aOwner = &aRange;
		}
	}
	if (!aOwner || theType - aOwner->mOldStart >= aOwner->mCount)
	{
		return -1;
	}
	return aOwner->mNewStart + (theType - aOwner->mOldStart);
}

namespace BoardTypeSave
{
	enum Group
	{
		Seeds, Projectiles, Zombies, Mowers, Coins, GridItems, Backgrounds, Cursors, NumGroups
	};

	bool SyncTypes(SaveGameContext* theSave, Board* theBoard);
	void SetLegacySeeds(const std::vector<ObjectTypeRange>& theRanges);
	void ResolveRanges(Group theGroup, std::vector<ObjectTypeRange>& theRanges);
	int Resolve(Group theGroup, int theType);
	const PottedPlant* PreparePottedPlant(const PottedPlant* thePlant);
	void RestorePottedPlant(PottedPlant* thePlant);
	bool IsMissing(Group theGroup, int theType);
	void RemoveMissingObjects(DataArray<Plant>& theObjects);
	void RemoveMissingObjects(DataArray<Projectile>& theObjects);
	void RemoveMissingObjects(DataArray<Zombie>& theObjects);
	void RemoveMissingObjects(DataArray<Coin>& theObjects);
	void RemoveMissingObjects(DataArray<LawnMower>& theObjects);
	void RemoveMissingObjects(DataArray<GridItem>& theObjects);
	bool DiscardAnimation(unsigned int theId);
	void RemoveAttachment(unsigned int theId);
	void RemoveAnimation(unsigned int theId);
	void RestoreBackground(SaveGameContext* theSave, Board* theBoard);
	void RestoreCards(SaveGameContext* theSave, Board* theBoard);
}
