#pragma once
#include "../ModInterface/IObjectRegistry.h"

class FudimoObjectRegistry : public IObjectRegistry
{
public:
	/// <summary>
	/// 开始Hook(Hook Asm版本)
	/// </summary>
	/// <param name="hookAddress">要Hook的地址</param>
	/// <param name="callBack">Hook回调函数</param>
	/// <param name="originalCodeLocation">被Hook的原代码位置</param>
	/// <param name="jmpBackAddress">Hook回跳地址</param>
	/// <returns>Hook结果</returns>
	virtual IHookError RegistryHookBegin(LPVOID hookAddress, IHookCallBack callBack, IOriginalCodeLocation originalCodeLocation = IOriginalCodeLocation::OriginalCodeLocation_Behind, LPCVOID jmpBackAddress = (LPCVOID)-1) override;
	/// <summary>
	/// 停止Hook(Asm版本)
	/// </summary>
	/// <param name="hookAddress">被Hook的地址</param>
	/// <returns>是否成功</returns>
	virtual bool RegistryHookStop(LPVOID hookAddress) override;
	/// <summary>
	/// 开始Hook(Hook函数版本)
	/// </summary>
	/// <param name="newFunc">新函数</param>
	/// <param name="oldFunc">[in,out]存储要Hook的旧函数，并返回调用后不会产生递归的函数指针</param>
	/// <returns>Hook结果</returns>
	virtual IHookError RegistryHookFunctionBegin(LPVOID newFunc, LPVOID* oldFunc) override;
	/// <summary>
	/// 停止Hook(Hook函数版本)
	/// </summary>
	/// <param name="oldFunc">[in,out]存储调用后不会产生递归的被Hook的函数指针，并返回原函数指针</param>
	/// <returns>是否成功</returns>
	virtual bool RegistryHookFunctionStop(LPVOID* oldFunc) override;
	//获取用于获取Mod信息的接口类
	virtual IModInformation* getIModInformation() override;
	/// <summary>
	/// 注册新子弹
	/// </summary>
	/// <param name="theNewProjectile">新子弹的接口类</param>
	virtual void RegisterProjectile(INewProjectile* theNewProjectile) override;
	/// <summary>
	/// 注册子弹事件
	/// </summary>
	/// <param name="theProjectileEvent">子弹事件的虚函数表</param>
	virtual void RegisterProjectileEvent(IProjectileEvent* theProjectileEvent) override;
	/// <summary>
	/// 注册子弹的额外类
	/// </summary>
	/// <param name="theExtraClassSize">额外类大小</param>
	virtual void RegisterProjectileExtraClass(size_t theExtraClassSize) override;
	/// <summary>
	/// 注册子弹存档
	/// </summary>
	/// <param name="theProjectileSave">子弹存档虚表</param>
	virtual void RegisterProjectileSave(IProjectileSave* theProjectileSave) override;
	/// <summary>
	/// 注册新图片
	/// </summary>
	/// <param name="theImageId">resources.xml中的Image id</param>
	/// <param name="theReturnNewImage">返回的Image指针(游戏正式加载时才会返回)</param>
	virtual void RegisterNewImage(const char* theImageId, Sexy::Image*& theReturnNewImage) override;
	/// <summary>
	/// 注册新图片(文件名方式)
	/// </summary>
	/// <param name="theImageFilename">图片文件名</param>
	/// <param name="theReturnNewImage">返回的Image指针(游戏正式加载时才会返回)</param>
	virtual void RegisterNewImageFromFilename(const char* theImageFilename, Sexy::Image*& theReturnNewImage) override;
	/// <summary>
	/// 注册新动画
	/// </summary>
	/// <param name="theNewReanimation">新动画虚函数表</param>
	virtual void RegisterReanimation(INewReanimation* theNewReanimation) override;
	/// <summary>
	/// 注册动画事件
	/// </summary>
	/// <param name="theReanimationEvent">动画事件虚函数表</param>
	virtual void RegisterReanimationEvent(IReanimationEvent* theReanimationEvent) override;
	/// <summary>
	/// 注册动画的额外类
	/// </summary>
	/// <param name="theExtraClassSize">额外类大小</param>
	virtual void RegisterReanimationExtraClass(size_t theExtraClassSize) override;
	/// <summary>
	/// 注册动画存档
	/// </summary>
	/// <param name="theReanimationSave">动画存档虚表</param>
	virtual void RegisterReanimationSave(IReanimationSave* theReanimationSave) override;
	/// <summary>
	/// 注册新植物
	/// </summary>
	/// <param name="theNewPlant">新植物虚函数表</param>
	virtual void RegisterPlant(INewPlant* theNewPlant) override;
	/// <summary>
	/// 注册植物事件
	/// </summary>
	/// <param name="thePlantEvent">植物事件虚函数表</param>
	virtual void RegisterPlantEvent(IPlantEvent* thePlantEvent) override;
	/// <summary>
	/// 注册植物的额外类
	/// </summary>
	/// <param name="theExtraClassSize">额外类大小</param>
	virtual void RegisterPlantExtraClass(size_t theExtraClassSize) override;
	/// <summary>
	/// 注册植物存档
	/// </summary>
	/// <param name="thePlantSave">植物存档虚表</param>
	virtual void RegisterPlantSave(IPlantSave* thePlantSave) override;
	/// <summary>
	/// 注册新特殊卡牌
	/// </summary>
	/// <param name="theNewSpecialSeedCard">新特殊卡牌虚函数表</param>
	virtual void RegisterSpecialSeedCard(INewSpecialSeedCard* theNewSpecialSeedCard) override;
	/// <summary>
	/// 注册新僵尸，起始类型通过 IModInformation::getNewZombieStartType 获取
	/// </summary>
	virtual void RegisterZombie(INewZombie* theNewZombie) override;

	/// <summary>
	/// 注册场地物品事件
	/// </summary>
	virtual void RegisterGridItemEvent(IGridItemEvent* theGridItemEvent) override;
	/// <summary>
	/// 注册场地物品额外类大小
	/// </summary>
	virtual void RegisterGridItemExtraClass(size_t theExtraClassSize) override;
	/// <summary>
	/// 注册场地物品存档接口
	/// </summary>
	virtual void RegisterGridItemSave(IGridItemSave* theGridItemSave) override;

	/// <summary>
	/// 注册小推车事件
	/// </summary>
	virtual void RegisterLawnMowerEvent(ILawnMowerEvent* theLawnMowerEvent) override;
	/// <summary>
	/// 注册小推车额外类大小
	/// </summary>
	virtual void RegisterLawnMowerExtraClass(size_t theExtraClassSize) override;
	/// <summary>
	/// 注册小推车存档接口
	/// </summary>
	virtual void RegisterLawnMowerSave(ILawnMowerSave* theLawnMowerSave) override;

	/// <summary>
	/// 注册掉落物事件
	/// </summary>
	virtual void RegisterCoinEvent(ICoinEvent* theCoinEvent) override;
	/// <summary>
	/// 注册掉落物额外类大小
	/// </summary>
	virtual void RegisterCoinExtraClass(size_t theExtraClassSize) override;
	/// <summary>
	/// 注册掉落物存档接口
	/// </summary>
	virtual void RegisterCoinSave(ICoinSave* theCoinSave) override;

	/// <summary>
	/// 图片加载后注册场景背景，返回背景编号，失败返回 -1
	/// </summary>
	virtual int RegisterNewBackground(Sexy::Image* theImage, int theOffsetX) override;
	/// <summary>
	/// 注册小游戏，返回加载器分配的编号，失败返回 -1
	/// </summary>
	virtual int RegisterMiniGame(const char* theName, int theIconIndex) override;
	virtual int RegisterMiniGame(const MiniGameDefinition& theDefinition) override;
	virtual void RegisterZombieEvent(IZombieEvent* theZombieEvent) override;
	virtual void RegisterZombieExtraClass(size_t theExtraClassSize) override;
	virtual void RegisterZombieSave(IZombieSave* theZombieSave) override;
	virtual void RegisterLawnMower(INewLawnMower* theNewLawnMower) override;
	virtual void RegisterCoin(INewCoin* theNewCoin) override;
	virtual void RegisterGridItem(INewGridItem* theNewGridItem) override;
	virtual LawnMower* AddLawnMower(Board* theBoard, int theRow, LawnMowerType theType) override;
	virtual Coin* AddCoin(Board* theBoard, int theX, int theY, CoinType theType, CoinMotion theMotion) override;
	virtual GridItem* AddGridItem(Board* theBoard, int theGridX, int theGridY, GridItemType theType) override;
	virtual Zombie* AddZombieInRow(Board* theBoard, ZombieType theType, int theRow, int theFromWave) override;

	int RegisterNewMiniGame(INewMiniGame* theMiniGame) override;
	int GetCurrentMiniGame(Board* theBoard) override;
};
