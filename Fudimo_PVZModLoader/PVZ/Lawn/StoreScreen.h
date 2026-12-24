#pragma once
#include "../TodLib/DataArray.h"
#include "../SexyAppFramework/Dialog.h"
#include "../PVZForward.h"
#include "PlayerInfo.h"
#include "../SexyAppFramework/Widget.h"
#include "../std_string_PVZ.h"

enum StoreItem
{
	STORE_ITEM_PLANT_GATLINGPEA,
	STORE_ITEM_PLANT_TWINSUNFLOWER,
	STORE_ITEM_PLANT_GLOOMSHROOM,
	STORE_ITEM_PLANT_CATTAIL,
	STORE_ITEM_PLANT_WINTERMELON,
	STORE_ITEM_PLANT_GOLD_MAGNET,
	STORE_ITEM_PLANT_SPIKEROCK,
	STORE_ITEM_PLANT_COBCANNON,
	STORE_ITEM_PLANT_IMITATER,
	STORE_ITEM_BONUS_LAWN_MOWER,
	STORE_ITEM_POTTED_MARIGOLD_1,
	STORE_ITEM_POTTED_MARIGOLD_2,
	STORE_ITEM_POTTED_MARIGOLD_3,
	STORE_ITEM_GOLD_WATERINGCAN,
	STORE_ITEM_FERTILIZER,
	STORE_ITEM_BUG_SPRAY,
	STORE_ITEM_PHONOGRAPH,
	STORE_ITEM_GARDENING_GLOVE,
	STORE_ITEM_MUSHROOM_GARDEN,
	STORE_ITEM_WHEEL_BARROW,
	STORE_ITEM_STINKY_THE_SNAIL,
	STORE_ITEM_PACKET_UPGRADE,
	STORE_ITEM_POOL_CLEANER,
	STORE_ITEM_ROOF_CLEANER,
	STORE_ITEM_RAKE,
	STORE_ITEM_AQUARIUM_GARDEN,
	STORE_ITEM_CHOCOLATE,
	STORE_ITEM_TREE_OF_WISDOM,
	STORE_ITEM_TREE_FOOD,
	STORE_ITEM_FIRSTAID,
	STORE_ITEM_PVZ,
	STORE_ITEM_INVALID = -1,
};

enum StorePages
{
	STORE_PAGE_SLOT_UPGRADES,
	STORE_PAGE_PLANT_UPGRADES,
	STORE_PAGE_ZEN1,
	STORE_PAGE_ZEN2,
	NUM_STORE_PAGES,
};
using StorePage = StorePages;

class StoreScreen : public Sexy::Dialog
{
public:
	LawnApp* mApp;	// +0x150
	NewLawnButton* mBackButton;	// +0x154
	NewLawnButton* mPrevButton;	// +0x158
	NewLawnButton* mNextButton;	// +0x15C
	Sexy::Widget* mOverlayWidget;	// +0x160
	int mStoreTime;	// +0x164
	std_string_PVZ mBubbleText;	// +0x168
	int mBubbleCountDown;	// +0x184
	bool mBubbleClickToContinue;	// +0x188
	int mAmbientSpeechCountDown;	// +0x18C
	int mPreviousAmbientSpeechIndex;	// +0x190
	StorePages mPage;	// +0x194
	StoreItem mMouseOverItem;	// +0x198
	int mHatchTimer;	// +0x19C
	bool mHatchOpen;	// +0x1A0
	int mShakeX;	// +0x1A4
	int mShakeY;	// +0x1A8
	int mStartDialog;	// +0x1AC
	bool mEasyBuyingCheat;	// +0x1B0
	bool mWaitForDialog;	// +0x1B1
	unsigned char mReserved1B2[0x6];
	PottedPlant mPottedPlantSpecs;	// +0x1B8
	DataArray<Coin> mCoins;	// +0x210
	bool mDrawnOnce;	// +0x22C
	bool mGoToTreeNow;	// +0x22D

	StoreScreen(LawnApp* theApp);  // 0x489DA0
	virtual ~StoreScreen();  // 0x48A630
	virtual void AddedToManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x48C350
	virtual void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;  // 0x48C3B0
	virtual void Update() override;  // 0x48BF60
	virtual void Draw(Sexy::Graphics* g) override;  // 0x48B4C0
	virtual void DrawOverlay(Sexy::Graphics* g) override;  // 0x48BA30
	virtual void KeyChar(char theChar) override;  // 0x48C5F0
	virtual void MouseDown(int x, int y, int theClickCount) override;  // 0x48D130
	virtual void ButtonPress(int theId) override;  // 0x48C410
	virtual void ButtonDepress(int theId) override;  // 0x48C4D0
	StoreItem GetStoreItemType(int theSpotIndex);  // 0x48A760
	bool IsFullVersionOnly(StoreItem theStoreItem);  // 0x48A8D0
	bool IsComingSoon(StoreItem theStoreItem);  // 0x48A940
	bool IsItemSoldOut(StoreItem theStoreItem);  // 0x48A9D0
	bool IsItemUnavailable(StoreItem theStoreItem);  // 0x48AAD0
	void DrawItemIcon(Sexy::Graphics* g, int theSpotIndex, StoreItem theStoreItem, bool theIsForHighlight);  // 0x48AC50
	void DrawItem(Sexy::Graphics* g, int theSpotIndex, StoreItem theStoreItem);  // 0x48B170
	void SetBubbleText(int theCrazyDaveMessage, int theTime, bool theClickToContinue);  // 0x48BAA0
	void UpdateMouse();  // 0x48BAD0
	void StorePreload();  // 0x48BE30
	bool IsPageShown(StorePages thePage);  // 0x48C440
	static int GetItemCost(StoreItem theStoreItem);  // 0x48C620
	void PurchaseItem(StoreItem theStoreItem);  // 0x48C740
	void AdvanceCrazyDaveDialog();  // 0x48CF50
	void EnableButtons(bool theEnable);  // 0x48D2E0
	void SetupForIntro(int theDialogIndex);  // 0x48D3A0
};

class StoreScreenOverlay : public Sexy::Widget
{
public:
	StoreScreen* mParent;	// +0x88

	virtual void Draw(Sexy::Graphics* g) override;  // 0x448C80
};
