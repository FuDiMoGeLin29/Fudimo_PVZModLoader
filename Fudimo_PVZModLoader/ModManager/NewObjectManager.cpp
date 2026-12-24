#include "NewObjectManager.h"
#include "ModManager.h"
#include "../ModInterface/INewLawnMower.h"
#include "../ModInterface/INewCoin.h"
#include "../ModInterface/INewGridItem.h"
#include <vector>

namespace
{
	constexpr int FIRST_COIN = COIN_PRESENT_SURVIVAL_MODE + 1;
	constexpr int FIRST_GRID_ITEM = GRIDITEM_IZOMBIE_BRAIN + 1;

	// 1051 的这三类参数分散在各自的初始化和更新函数中。
	// 表的前段提供原版基础参数，地形、道具和关卡分支继续由游戏处理。
	std::vector<LawnMowerDefinition> gLawnMowerDefs(NUM_MOWER_TYPES);
	std::vector<CoinDefinition> gCoinDefs(FIRST_COIN);
	std::vector<GridItemDefinition> gGridItemDefs(FIRST_GRID_ITEM);

	template<class T>
	const T& Lookup(const std::vector<T>& theDefs, int theType)
	{
		static const T aMissing;
		return (size_t)theType < theDefs.size() ? theDefs[theType] : aMissing;
	}
}

const LawnMowerDefinition& GetLawnMowerDefinition(LawnMowerType theType)
{
	return Lookup(gLawnMowerDefs, theType);
}

const CoinDefinition& GetCoinDefinition(CoinType theType)
{
	return Lookup(gCoinDefs, theType);
}

const GridItemDefinition& GetGridItemDefinition(GridItemType theType)
{
	return Lookup(gGridItemDefs, theType);
}

void NewObjectManager::InitDefinitions()
{
	const auto& aMowers = gModManager->getINewLawnMowers();
	const auto& aCoins = gModManager->getINewCoins();
	const auto& aItems = gModManager->getINewGridItems();
	gLawnMowerDefs.assign(NUM_MOWER_TYPES + aMowers.size(), {});
	gCoinDefs.assign(FIRST_COIN + aCoins.size(), {});
	gGridItemDefs.assign(FIRST_GRID_ITEM + aItems.size(), {});

	for (int i = 0; i < NUM_MOWER_TYPES; i++)
		gLawnMowerDefs[i].mMowerType = (LawnMowerType)i;
	auto& aLawn = gLawnMowerDefs[LAWNMOWER_LAWN];
	aLawn.mReanimationType = REANIM_LAWNMOWER;
	aLawn.mIdleTrack = "anim_normal";
	auto& aPool = gLawnMowerDefs[LAWNMOWER_POOL];
	aPool.mReanimationType = REANIM_POOL_CLEANER;
	aPool.mIdleTrack = "anim_land";
	aPool.mScale = 0.8f;
	aPool.mSpeed = 2.5f;
	aPool.mAnimRate = 35;
	gLawnMowerDefs[LAWNMOWER_ROOF].mReanimationType = REANIM_ROOF_CLEANER;
	gLawnMowerDefs[LAWNMOWER_SUPER_MOWER].mReanimationType = REANIM_LAWNMOWER;
	gLawnMowerDefs[LAWNMOWER_SUPER_MOWER].mIdleTrack = "anim_tricked";

	for (int i = 0; i < FIRST_COIN; i++)
	{
		auto& aDef = gCoinDefs[i];
		aDef.mCoinType = (CoinType)i;
		aDef.mDisappearTime = 750;
	}
	for (auto aType : { COIN_SUN, COIN_SMALLSUN, COIN_LARGESUN })
	{
		gCoinDefs[aType].mReanimationType = REANIM_SUN;
		gCoinDefs[aType].mAnimRate = 6;
	}
	gCoinDefs[COIN_SMALLSUN].mScale = 0.5f;
	gCoinDefs[COIN_LARGESUN].mScale = 2;
	gCoinDefs[COIN_SILVER].mReanimationType = REANIM_COIN_SILVER;
	gCoinDefs[COIN_GOLD].mReanimationType = REANIM_COIN_GOLD;
	gCoinDefs[COIN_DIAMOND].mReanimationType = REANIM_DIAMOND;
	for (auto aType : { COIN_DIAMOND, COIN_PRESENT_PLANT, COIN_CHOCOLATE, COIN_USABLE_SEED_PACKET })
		gCoinDefs[aType].mDisappearTime = 1500;

	for (int i = 0; i < FIRST_GRID_ITEM; i++)
		gGridItemDefs[i].mGridItemType = (GridItemType)i;
	gGridItemDefs[GRIDITEM_PORTAL_CIRCLE].mReanimationType = REANIM_PORTAL_CIRCLE;
	gGridItemDefs[GRIDITEM_PORTAL_SQUARE].mReanimationType = REANIM_PORTAL_SQUARE;
	gGridItemDefs[GRIDITEM_STINKY].mReanimationType = REANIM_STINKY;
	gGridItemDefs[GRIDITEM_RAKE].mReanimationType = REANIM_RAKE;

	// 所有原版条目准备好后再调用 Mod，允许从其他表复制基础参数。
	for (size_t i = 0; i < aMowers.size(); i++)
	{
		auto& aDef = gLawnMowerDefs[NUM_MOWER_TYPES + i];
		if (aMowers[i]->GetVTableVersion() >= 3) aDef = aMowers[i]->GetLawnMowerDefinition();
		aDef.mMowerType = (LawnMowerType)(NUM_MOWER_TYPES + i);
	}
	for (size_t i = 0; i < aCoins.size(); i++)
	{
		auto& aDef = gCoinDefs[FIRST_COIN + i];
		if (aCoins[i]->GetVTableVersion() >= 3) aDef = aCoins[i]->GetCoinDefinition();
		aDef.mCoinType = (CoinType)(FIRST_COIN + i);
		if (!(aDef.mScale > 0)) aDef.mScale = 1;
	}
	for (size_t i = 0; i < aItems.size(); i++)
	{
		auto& aDef = gGridItemDefs[FIRST_GRID_ITEM + i];
		if (aItems[i]->GetVTableVersion() >= 3) aDef = aItems[i]->GetGridItemDefinition();
		aDef.mGridItemType = (GridItemType)(FIRST_GRID_ITEM + i);
	}
}
