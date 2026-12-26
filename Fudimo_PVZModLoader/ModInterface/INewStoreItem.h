#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/StoreScreen.h"

// 每页 8 个位置，先上排后下排。未指定页的商品在所有指定页之后自动分页。
class INewStorePage : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual bool IsPageShown(StoreScreen* theStore) { return true; }
};

class INewStoreItem : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	// 与 PlayerInfo::mCoins 相同，1 表示屏幕上的 $10。数量上限为 0 表示可重复购买。
	virtual int GetItemCost() = 0;
	virtual int GetPurchaseLimit() { return 1; }
	virtual bool IsItemUnavailable(StoreScreen* theStore) { return false; }
	virtual bool IsComingSoon(StoreScreen* theStore) { return false; }
	virtual bool IsItemSoldOut(StoreScreen* theStore, int thePurchased)
	{
		int aLimit = GetPurchaseLimit();
		return aLimit > 0 && thePurchased >= aLimit;
	}
	virtual const char* GetDescription(StoreScreen* theStore) { return nullptr; }
	// 图标左上角是 (x, y)，原版已设置悬停高亮和混合模式。价格、售罄标记和确认框均由游戏绘制。
	virtual void DrawItemIcon(StoreScreen* theStore, Sexy::Graphics* g, int x, int y, bool theHighlight) = 0;
	// 确认后先扣费，增加 mPurchases[商品编号]，再回调并保存玩家资料。不要重复扣费。
	virtual void OnPurchased(StoreScreen* theStore, int thePurchased) {}
};
