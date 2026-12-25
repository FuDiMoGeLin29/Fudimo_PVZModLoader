#pragma once
#include "LawnDialog.h"
#include "../../ModInterface/Internal/ModLoaderAPI.h"

class Plant;
class Zombie;
class LawnApp;
class GameButton;
class Reanimation;
namespace Sexy { class Graphics; }
enum SeedType;
enum ZombieType;

enum AlmanacPage
{
	ALMANAC_PAGE_INDEX,
	ALMANAC_PAGE_PLANTS,
	ALMANAC_PAGE_ZOMBIES
};

class AlmanacDialog : public LawnDialog
{
private:
	enum
	{
		ALMANAC_BUTTON_CLOSE = 0,
		ALMANAC_BUTTON_PLANT = 1,
		ALMANAC_BUTTON_ZOMBIE = 2,
		ALMANAC_BUTTON_INDEX = 3
	};

public:
	LawnApp* mApp;						//+0x16C
	GameButton* mCloseButton;				//+0x170
	GameButton* mIndexButton;				//+0x174
	GameButton* mPlantButton;				//+0x178
	GameButton* mZombieButton;				//+0x17C
	AlmanacPage					mOpenPage;					//+0x180
	Reanimation* mReanim[4];					//+0x184
	SeedType					mSelectedSeed;				//+0x194
	ZombieType					mSelectedZombie;			//+0x198
	Plant* mPlant;						//+0x19C
	Zombie* mZombie;					//+0x1A0
	Zombie* mZombiePerfTest[400];		//+0x1A4

public:
	AlmanacDialog(LawnApp* theApp);
	~AlmanacDialog() override;
	using Sexy::Widget::MouseDown;
	using Sexy::Widget::MouseUp;
	void RemovedFromManager(Sexy::WidgetManager* theWidgetManager) override;
	void Update() override;
	void Draw(Sexy::Graphics* g) override;
	void MouseUp(int x, int y, int theClickCount) override;
	void MouseDown(int x, int y, int theClickCount) override;
	void ClearPlantsAndZombies();
	void					SetupPlant();
	void					SetupZombie();
	void					SetPage(AlmanacPage thePage);
	MODLOADOR_API void ShowPlant(SeedType theSeedType);
	MODLOADOR_API void ShowZombie(ZombieType theZombieType);
	void GetSeedPosition(SeedType theSeedType, int& x, int& y);
	MODLOADOR_API void GetZombiePosition(ZombieType theZombieType, int& x, int& y);
	// The entries following the vanilla types use the registered almanac order.
	static MODLOADOR_API ZombieType GetZombieType(int theIndex);
	bool ZombieHasSilhouette(ZombieType theZombieType);
	void					DrawIndex(Sexy::Graphics* g);
	void					DrawPlants(Sexy::Graphics* g);
	void					DrawZombies(Sexy::Graphics* g);
	SeedType				SeedHitTest(int x, int y);
	bool					ZombieIsShown(ZombieType theZombieType);
	bool					ZombieHasDescription(ZombieType theZombieType);
	ZombieType				ZombieHitTest(int x, int y);
};