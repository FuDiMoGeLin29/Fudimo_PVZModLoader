#include "../PVZ/PVZ.h"
#include "NewStoreManager.h"
#include "PlayerTypeCounts.h"
#include "HookInstaller.h"
#include <array>

namespace NewStoreManager
{
	static constexpr int SPOTS = 8;
	static NewTypeTable<INewStorePage, ModType::StorePage, NUM_STORE_PAGES> gPages;
	static NewTypeTable<INewStoreItem, ModType::StoreItem, MAX_PURCHASES> gItems;
	static PlayerTypeCounts<ModType::StoreItem> gPurchases;

	struct Page
	{
		std::array<StoreItem, SPOTS> mItems;
		Page() { mItems.fill(STORE_ITEM_INVALID); }
		int FreeSpot() const
		{
			for (int i = 0; i < SPOTS; ++i)
				if (mItems[i] == STORE_ITEM_INVALID) return i;
			return -1;
		}
	};
	static std::vector<Page> gNamedPages;
	static std::vector<Page> gAutoPages;

	StorePages Register(INewStorePage* page, ModInformation* mod)
	{
		int type = gPages.Register(mod, page);
		if (type >= 0) gNamedPages.emplace_back();
		return (StorePages)type;
	}

	StoreItem Register(INewStoreItem* item, ModInformation* mod, StorePages page, int spot)
	{
		if (spot < -1 || spot >= SPOTS) return STORE_ITEM_INVALID;
		if ((int)page == -1)
		{
			if (spot != -1) return STORE_ITEM_INVALID;
		}
		else
		{
			if (!gPages.Find(page)) return STORE_ITEM_INVALID;
			auto& p = gNamedPages[page - NUM_STORE_PAGES];
			if (spot == -1) spot = p.FreeSpot();
			if (spot < 0 || p.mItems[spot] != STORE_ITEM_INVALID) return STORE_ITEM_INVALID;
		}
		auto type = (StoreItem)gItems.Register(mod, item);
		if (type == STORE_ITEM_INVALID) return type;

		if ((int)page != -1) gNamedPages[page - NUM_STORE_PAGES].mItems[spot] = type;
		else
		{
			if (gAutoPages.empty() || gAutoPages.back().FreeSpot() == -1) gAutoPages.emplace_back();
			auto& p = gAutoPages.back();
			p.mItems[p.FreeSpot()] = type;
		}
		return type;
	}

	static int PageCount() { return gPages.Size() + (int)gAutoPages.size(); }

	static StoreItem ItemAt(int page, int slot)
	{
		if (page < NUM_STORE_PAGES || page >= PageCount() || (unsigned)slot >= SPOTS) return STORE_ITEM_INVALID;
		if (page < gPages.Size()) return gNamedPages[page - NUM_STORE_PAGES].mItems[slot];
		return gAutoPages[page - gPages.Size()].mItems[slot];
	}

	int* PurchaseCount(PlayerInfo* player, int type)
	{
		if (type < 0 || type >= gItems.Size() || !player) return nullptr;
		if (type < MAX_PURCHASES) return &player->mPurchases[type];
		return gPurchases.Get(player, type);
	}

	static int Cost(int type)
	{
		auto e = gItems.Find(type);
		if (!e) return INT_MAX;
		ModResourceFiles::Scope scope(*e->mMod);
		int price = e->mObject->GetItemCost();
		return price < 0 || price > 99999 ? INT_MAX : price;
	}

	static bool SoldOut(StoreScreen* store, int type)
	{
		auto e = gItems.Find(type);
		auto count = PurchaseCount(store->mApp->mPlayerInfo, type);
		if (!e || !count || *count < 0 || *count == INT_MAX) return true;
		ModResourceFiles::Scope scope(*e->mMod);
		return e->mObject->IsItemSoldOut(store, *count);
	}

	static bool Unavailable(StoreScreen* store, int type, bool comingSoon)
	{
		auto e = gItems.Find(type);
		if (!e || Cost(type) == INT_MAX) return true;
		ModResourceFiles::Scope scope(*e->mMod);
		return comingSoon ? e->mObject->IsComingSoon(store) : e->mObject->IsItemUnavailable(store);
	}

	static bool CompletePurchase(StoreScreen* store, int type)
	{
		auto e = gItems.Find(type);
		if (!e || SoldOut(store, type) || Unavailable(store, type, true) || Unavailable(store, type, false)) return false;
		auto player = store->mApp->mPlayerInfo;
		int price = Cost(type);
		auto count = PurchaseCount(player, type);
		if (price == INT_MAX || !count || player->mCoins < price) return false;
		player->mCoins -= price;
		ModResourceFiles::Scope scope(*e->mMod);
		e->mObject->OnPurchased(store, ++*count);
		return true;
	}

	static bool IsShown(StoreScreen* store, int page)
	{
		if (page < NUM_STORE_PAGES) return page >= 0 && store->IsPageShown((StorePages)page);
		if (page >= PageCount()) return false;
		if (auto e = gPages.Find(page))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			for (auto item : gNamedPages[page - NUM_STORE_PAGES].mItems)
				if (item != STORE_ITEM_INVALID) return e->mObject->IsPageShown(store);
			return false;
		}
		return true;
	}

	static bool HasExtraPage(StoreScreen* store)
	{
		for (int i = NUM_STORE_PAGES; i < PageCount(); ++i)
			if (IsShown(store, i)) return true;
		return false;
	}

	static void TurnPage(StoreScreen* store, int delta)
	{
		int count = PageCount(), page = store->mPage;
		for (int i = 0; i < count; ++i)
		{
			page += delta;
			if (page < 0) page = count - 1;
			if (page >= count) page = 0;
			if (IsShown(store, page))
			{
				store->mPage = (StorePages)page;
				store->mMouseOverItem = STORE_ITEM_INVALID;
				return;
			}
		}
	}

	static void __stdcall Hover(HookAsm::Register& r)
	{
		int type = r.edi;
		if (type < MAX_PURCHASES) return;
		auto store = (StoreScreen*)r.ebx;
		if (auto e = gItems.Find(type))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			auto text = e->mObject->GetDescription(store);
			auto app = store->mApp;
			if (text && *text && strcmp(text, app->mCrazyDaveMessageText.c_str()) != 0)
			{
				app->CrazyDaveTalkMessage(std_string_PVZ(text));
				app->mCrazyDaveMessageIndex = -1;
			}
			store->mBubbleClickToContinue = false;
		}
		r.eip = 0x48BD0B;
	}

	static void __stdcall Icon(HookAsm::Register& r)
	{
		// 此处已完成原版偏移、居中与高亮设置。回到同一函数的图形状态恢复位置。
		if ((int)r.ebx < MAX_PURCHASES) return;
		if (auto e = gItems.Find(r.ebx))
		{
			ModResourceFiles::Scope scope(*e->mMod);
			e->mObject->DrawItemIcon(*(StoreScreen**)(r.esp + 0x78), (Sexy::Graphics*)r.edi,
				r.esi, r.ebp, *(bool*)(r.esp + 0x7C));
		}
		r.eip = 0x48B14C;
	}

	bool Init()
	{
		if (gItems.Empty()) return true;
		if (!gPurchases.Init("StorePurchases")) return false;
		DataArrayHooks::Installer hooks;
		hooks.Add(0x48A760, [](HookAsm::Register& r) {
			auto store = (StoreScreen*)r.edx;
			if (store->mPage < NUM_STORE_PAGES) return;
			r.eax = ItemAt(store->mPage, r.eax);
			r.eip = Asm_Ret(0);
		});
		hooks.Add(0x48C440, [](HookAsm::Register& r) {
			int page = *(int*)(r.esp + 4);
			if (page < NUM_STORE_PAGES) return;
			r.eax = IsShown((StoreScreen*)r.ebx, page);
			r.eip = Asm_Ret(4);
		});
		// 原版在未解锁第二页时禁用按钮。只在有可见新增页时开放翻页。
		hooks.Add(0x48A554, [](HookAsm::Register& r) {
			if (HasExtraPage((StoreScreen*)r.edi)) r.eip = 0x48A59C;
		});
		hooks.Add(0x48D32D, [](HookAsm::Register& r) {
			if (HasExtraPage((StoreScreen*)r.edi)) r.eip = 0x48D337;
		});
		hooks.Add(0x48C535, [](HookAsm::Register& r) {
			TurnPage((StoreScreen*)r.edi, -1);
			r.eip = 0x48C55A;
		});
		hooks.Add(0x48C5B0, [](HookAsm::Register& r) {
			TurnPage((StoreScreen*)r.edi, 1);
			r.eip = 0x48C5DC;
		});
		hooks.Add(0x48B85C, [](HookAsm::Register& r) {
			auto store = (StoreScreen*)r.esi;
			int total = 0, index = 0;
			for (int i = 0; i < PageCount(); ++i)
			{
				if (IsShown(store, i)) ++total;
				if (i == store->mPage) index = total;
			}
			*(int*)(r.esp + 0x10) = total;
			r.edx = index - 1;
		}, OriginalCodeLocation_Front);
		hooks.Add(0x48A8D0, [](HookAsm::Register& r) {
			if (*(int*)(r.esp + 4) < MAX_PURCHASES) return;
			r.eax = 0;
			r.eip = Asm_Ret(4);
		});
		hooks.Add(0x48A940, [](HookAsm::Register& r) {
			if ((int)r.esi < MAX_PURCHASES) return;
			r.eax = Unavailable((StoreScreen*)r.eax, r.esi, true);
			r.eip = Asm_Ret(0);
		});
		hooks.Add(0x48A9D0, [](HookAsm::Register& r) {
			int type = r.edi;
			if (type < MAX_PURCHASES && type != -1) { r.eip = 0x48A9D8; return; }
			r.eax = type != -1 && SoldOut((StoreScreen*)r.ebx, type);
			r.eip = Asm_Ret(0);
		}, OriginalCodeLocation_Without);
		hooks.Add(0x48AAD0, [](HookAsm::Register& r) {
			if ((int)r.eax < MAX_PURCHASES) return;
			r.eax = Unavailable((StoreScreen*)r.ecx, r.eax, false);
			r.eip = Asm_Ret(0);
		});
		hooks.Add(0x48C620, [](HookAsm::Register& r) {
			if ((int)r.ecx < MAX_PURCHASES) return;
			r.eax = Cost(r.ecx);
			r.eip = Asm_Ret(0);
		});
		hooks.Add(0x48ACC9, Icon);
		hooks.Add(0x48BCF0, Hover);
		// 原版负责确认和余额不足对话框。跳过原版按编号写定长数组的分支，保留原版保存收尾。
		hooks.Add(0x48CA8B, [](HookAsm::Register& r) {
			int type = *(int*)(r.esp + 0xAC);
			if (type < MAX_PURCHASES) return;
			r.eip = CompletePurchase((StoreScreen*)r.edi, type) ? 0x48CEFD : 0x48CF29;
		});
		return hooks.Finish();
	}
}
