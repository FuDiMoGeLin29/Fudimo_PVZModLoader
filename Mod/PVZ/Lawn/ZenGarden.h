#pragma once
#include "../PVZForward.h"
#include "../../ModInterface/Internal/ModLoaderAPI.h"

enum GardenType
{
	GARDEN_MAIN,
	GARDEN_MUSHROOM,
	GARDEN_WHEELBARROW,
	GARDEN_AQUARIUM,
};

class SpecialGridPlacement
{
public:
	int mPixelX;	// +0x0
	int mPixelY;	// +0x4
	int mGridX;	// +0x8
	int mGridY;	// +0xC

};

class ZenGarden
{
public:
	LawnApp* mApp;	// +0x0
	Board* mBoard;	// +0x4
	GardenType mGardenType;	// +0x8

	void DrawPottedPlantIcon(Sexy::Graphics* g, float x, float y, PottedPlant* thePottedPlant);  // 0x51D0E0
	void DrawPottedPlant(Sexy::Graphics* g, float x, float y, PottedPlant* thePottedPlant, float theScale, bool theDrawPot);  // 0x51D110
	Plant* PlacePottedPlant(int thePottedPlantIndex);  // 0x51D3A0
	void RemovePottedPlant(Plant* thePlant);  // 0x51D5C0
	void ZenGardenInitLevel();  // 0x51D630
	bool PlantCanHaveChocolate(Plant* thePlant);  // 0x51D6B0
	bool CanDropChocolate();  // 0x51D710
	bool IsZenGardenFull(bool theIncludeDroppedPresents);  // 0x51D740
	void FindOpenZenGardenSpot(int& theSpotX, int& theSpotY);  // 0x51D7B0
	void AddPottedPlant(PottedPlant* thePottedPlant);  // 0x51D8C0
	int GetPlantSellPrice(Plant* thePlant);  // 0x51D970
	void MouseDownWithMoneySign(Plant* thePlant);  // 0x51DA00
	void PlantFertilized(Plant* thePlant);  // 0x51DF40
	void PlantFulfillNeed(Plant* thePlant);  // 0x51E110
	bool PlantsNeedWater();  // 0x51E290
	bool PlantCanBeWatered(Plant* thePlant);  // 0x51E2F0
	int CountPlantsNeedingFertilizer();  // 0x51E320
	bool AllPlantsHaveBeenFertilized();  // 0x51E390
	void PlantWatered(Plant* thePlant);  // 0x51E3D0
	void UpdatePlantEffectState(Plant* thePlant);  // 0x51E560
	void AddHappyEffect(Plant* thePlant);  // 0x51E730
	void RemoveHappyEffect(Plant* thePlant);  // 0x51E7E0
	static bool WasPlantNeedFulfilledToday(PottedPlant* thePottedPlant);  // 0x51E890
	static bool PlantShouldRefreshNeed(PottedPlant* thePottedPlant);  // 0x51E910
	void UpdatePlantNeeds();  // 0x51E990
	static PottedPlantNeed GetPottedPlantNeed(PottedPlant* thePottedPlant);  // 0x51EA30
	void MouseDownWithFeedingTool(int x, int y, CursorType theCursorType);  // 0x51EB70
	void FeedChocolateToPlant(Plant* thePlant);  // 0x51F220
	void DoFeedingTool(int x, int y, GridItemState theToolType);  // 0x51F2A0
	// 对当前花园内的盆栽使用新增工具。目标无效、已有工具或不满足使用条件时返回 nullptr。
	MODLOADOR_API GridItem* UseZenTool(Plant* thePlant, GridItemState theToolType);
	void MouseDownWithTool(int x, int y, CursorType theCursorType);  // 0x51F580
	void MovePlant(Plant* thePlant, int theGridX, int theGridY);  // 0x51F700
	static float PlantPottedDrawHeightOffset(SeedType theSeedType, float theScale);  // 0x51F950
	void AddStinky();  // 0x51FB40
	void StinkyPickGoal(GridItem* theStinky);  // 0x51FCD0
	void StinkyWakeUp(GridItem* theStinky);  // 0x520120
	void StinkyStartFallingAsleep(GridItem* theStinky);  // 0x5201D0
	void StinkyFinishFallingAsleep(GridItem* theStinky, int theBlendTime);  // 0x520240
	void StinkyWakeUp(GridItem* theStinky, bool theStinkyHighOnChocolate);  // 0x5203E0
	void StinkyAnimRateUpdate(GridItem* theStinky);  // 0x520470
	void StinkyUpdate(GridItem* theStinky);  // 0x520500
	void ZenToolUpdate(GridItem* theZenTool);  // 0x520AC0
	void ZenGardenUpdate();  // 0x520B30
	GridItem* GetStinky();  // 0x520CF0
	void GoToNextGarden();  // 0x520D30
	void MouseDownWithFullWheelBarrow(int x, int y);  // 0x5210F0
	void MouseDownWithEmptyWheelBarrow(Plant* thePlant);  // 0x521280
	PottedPlant* GetPottedPlantInWheelBarrow();  // 0x521310
	int PixelToGridX(int theX, int theY);  // 0x521350
	int PixelToGridY(int theX, int theY);  // 0x5213D0
	int GridToPixelX(int theGridX, int theGridY);  // 0x521450
	int GridToPixelY(int theGridX, int theGridY);  // 0x5214C0
	void DrawBackdrop(Sexy::Graphics* g);  // 0x521530
	void ShowTutorialArrowOnWateringCan();  // 0x521660
	void AdvanceCrazyDaveDialog();  // 0x5217A0
	bool MouseDownZenGarden(int x, int y, int theClickCount, HitResult* theHitResult);  // 0x521880
	void SetPlantAnimSpeed(Plant* thePlant);  // 0x521AC0
	int PlantGetMinutesSinceHappy(Plant* thePlant);  // 0x521CC0
	void PlantUpdateProduction(Plant* thePlant);  // 0x521D40
	void PottedPlantUpdate(Plant* thePlant);  // 0x521E70
	void PottedPlantUpdate(Sexy::Graphics* g, Plant* thePlant);  // 0x521F30
	void WakeStinky();  // 0x521FE0
	bool IsStinkyHighOnChocolate();  // 0x522090
	bool ShouldStinkyBeAwake();  // 0x5220C0
	void OpenStore();  // 0x522110
	void SetupForZenTutorial();  // 0x5222D0
	static SeedType PickRandomSeedType();  // 0x5223B0
	void LeaveGarden();  // 0x5223F0
};
