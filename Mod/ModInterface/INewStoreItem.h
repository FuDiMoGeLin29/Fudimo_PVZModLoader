#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/StoreScreen.h"

/// <summary>
/// 定义包含 8 个商品位置的商店页。
/// </summary>
/// <remarks>位置先上排后下排。没有指定页面的商品在所有指定页之后自动分页。</remarks>
class INewStorePage : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此商店页类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 判断本次进入商店时是否显示此页。
	/// </summary>
	/// <param name="theStore">当前商店窗口。</param>
	/// <returns>返回 true 显示该页，返回 false 隐藏。</returns>
	virtual bool IsPageShown(StoreScreen* theStore) { return true; }
};

/// <summary>
/// 定义商店商品的价格、购买限制和购买效果。
/// </summary>
class INewStoreItem : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此商品类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 指定购买一次所需的金币数。
	/// </summary>
	/// <returns>按 PlayerInfo::mCoins 计量的价格，1 个单位对应界面上的 $10。</returns>
	virtual int GetItemCost() = 0;
	/// <summary>
	/// 指定单个玩家可购买的总次数。
	/// </summary>
	/// <returns>正数表示购买上限，0 表示允许重复购买。</returns>
	virtual int GetPurchaseLimit() { return 1; }
	/// <summary>
	/// 检查是否临时禁止购买此商品。
	/// </summary>
	/// <param name="theStore">当前商店窗口。</param>
	/// <returns>返回 true 表示当前不可购买。</returns>
	virtual bool IsItemUnavailable(StoreScreen* theStore) { return false; }
	/// <summary>
	/// 检查是否显示尚未开放的商品状态。
	/// </summary>
	/// <param name="theStore">当前商店窗口。</param>
	/// <returns>返回 true 表示商品尚未开放。</returns>
	virtual bool IsComingSoon(StoreScreen* theStore) { return false; }
	/// <summary>
	/// 根据购买记录判断此商品是否售罄。
	/// </summary>
	/// <param name="theStore">当前商店窗口。</param>
	/// <param name="thePurchased">当前玩家此前购买的次数。</param>
	/// <returns>返回 true 显示售罄，默认比较已购买次数与正数上限。</returns>
	virtual bool IsItemSoldOut(StoreScreen* theStore, int thePurchased)
	{
		int aLimit = GetPurchaseLimit();
		return aLimit > 0 && thePurchased >= aLimit;
	}
	/// <summary>
	/// 取得商品详情区的说明。
	/// </summary>
	/// <param name="theStore">当前商店窗口。</param>
	/// <returns>商品说明文本，没有说明时可返回 nullptr。</returns>
	virtual const char* GetDescription(StoreScreen* theStore) { return nullptr; }
	/// <summary>
	/// 在原版商店绘制商品图标。
	/// </summary>
	/// <param name="theStore">当前商店窗口。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <param name="x">图标左上角横坐标。</param>
	/// <param name="y">图标左上角纵坐标。</param>
	/// <param name="theHighlight">当前是否为悬停高亮状态。</param>
	/// <remarks>原版已设置混合模式和悬停高亮，并负责绘制价格、售罄标记和确认框。</remarks>
	virtual void DrawItemIcon(StoreScreen* theStore, Sexy::Graphics* g, int x, int y, bool theHighlight) = 0;
	/// <summary>
	/// 在扣费和更新购买次数后发放商品。
	/// </summary>
	/// <param name="theStore">当前商店窗口。</param>
	/// <param name="thePurchased">包含本次购买在内的累计次数。</param>
	/// <remarks>回调结束后框架保存玩家资料，请勿再次扣费。</remarks>
	virtual void OnPurchased(StoreScreen* theStore, int thePurchased) {}
};
