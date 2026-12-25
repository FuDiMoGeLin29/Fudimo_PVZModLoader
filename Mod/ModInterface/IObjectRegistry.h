#pragma once
#include "Internal/ModInterface.h"
#include "Internal/IHookAsm.h"
#include "IProjectileSave.h"
#include "IReanimationSave.h"
#include "IPlantSave.h"
#include "IGridItemSave.h"
#include "ILawnMowerSave.h"
#include "ICoinSave.h"
#include "IZombieSave.h"
#include <Windows.h>

class IModInformation;
class IUIExtension;
enum class UIScreen : int;
class FoleyParams;
enum FoleyType : int;
enum MusicTune : int;
class INewProjectile;
class IProjectileEvent;
class IExtraClass;
class INewReanimation;
class IReanimationEvent;
class INewPlant;
class IPlantEvent;
class INewSpecialSeedCard;
class Board;
class IZombieEvent;
class INewZombie;
class INewMiniGame;
class INewLawnMower;
class INewCoin;
class INewGridItem;
class INewBackground;
class IGridItemEvent;
class ILawnMowerEvent;
class ICoinEvent;
namespace Sexy
{
	class Image;
}

// 在 ModInit 中注册类型。创建实例时，用本次加载的起始类型加上本 Mod 内同类对象的注册序号（从 0 开始）。
// Mod 加载顺序改变后，起始类型可能变化，不能把运行时编号当作永久标识。
class IObjectRegistry : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 7;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 开始Hook(Hook Asm版本)
	/// </summary>
	/// <param name="hookAddress">要Hook的地址</param>
	/// <param name="callBack">Hook回调函数</param>
	/// <param name="originalCodeLocation">被Hook的原代码位置</param>
	/// <param name="jmpBackAddress">Hook回跳地址</param>
	/// <returns>Hook结果</returns>
	virtual IHookError RegistryHookBegin(LPVOID hookAddress, IHookCallBack callBack, IOriginalCodeLocation originalCodeLocation = IOriginalCodeLocation::OriginalCodeLocation_Behind, LPCVOID jmpBackAddress = (LPCVOID)-1) = 0;
	/// <summary>
	/// 停止Hook(Asm版本)
	/// </summary>
	/// <param name="hookAddress">被Hook的地址</param>
	/// <returns>是否成功</returns>
	virtual bool RegistryHookStop(LPVOID hookAddress) = 0;
	/// <summary>
	/// 开始Hook(Hook函数版本)
	/// </summary>
	/// <param name="newFunc">新函数</param>
	/// <param name="oldFunc">[in,out]存储要Hook的旧函数，并返回调用后不会产生递归的函数指针</param>
	/// <returns>Hook结果</returns>
	virtual IHookError RegistryHookFunctionBegin(LPVOID newFunc, LPVOID* oldFunc) = 0;
	/// <summary>
	/// 停止Hook(Hook函数版本)
	/// </summary>
	/// <param name="oldFunc">[in,out]存储调用后不会产生递归的被Hook的函数指针，并返回原函数指针</param>
	/// <returns>是否成功</returns>
	virtual bool RegistryHookFunctionStop(LPVOID* oldFunc) = 0;
	//获取用于获取Mod信息的接口类
	virtual IModInformation* getIModInformation() = 0;
	/// <summary>
	/// 注册新子弹
	/// </summary>
	/// <param name="theNewProjectile">新子弹的接口类</param>
	virtual void RegisterProjectile(INewProjectile* theNewProjectile) = 0;
	/// <summary>
	/// 注册子弹事件
	/// </summary>
	/// <param name="theProjectileEvent">子弹事件的虚函数表</param>
	virtual void RegisterProjectileEvent(IProjectileEvent* theProjectileEvent) = 0;
	/// <summary>
	/// 注册子弹的额外类
	/// </summary>
	/// <param name="theExtraClassSize">额外类大小</param>
	virtual void RegisterProjectileExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 注册子弹存档
	/// </summary>
	/// <param name="theProjectileSave">子弹存档虚表</param>
	virtual void RegisterProjectileSave(IProjectileSave* theProjectileSave) = 0;
	/// <summary>
	/// 注册新图片
	/// </summary>
	/// <param name="theImageId">resources.xml中的Image id</param>
	/// <param name="theReturnNewImage">返回的Image指针(游戏正式加载时才会返回)</param>
	virtual void RegisterNewImage(const char* theImageId, Sexy::Image*& theReturnNewImage) = 0;
	/// <summary>
	/// 注册新图片(文件名方式)
	/// </summary>
	/// <param name="theImageFilename">图片文件名</param>
	/// <param name="theReturnNewImage">返回的Image指针(游戏正式加载时才会返回)</param>
	virtual void RegisterNewImageFromFilename(const char* theImageFilename, Sexy::Image*& theReturnNewImage) = 0;
	/// <summary>
	/// 注册新动画
	/// </summary>
	/// <param name="theNewReanimation">新动画虚函数表</param>
	virtual void RegisterReanimation(INewReanimation* theNewReanimation) = 0;
	/// <summary>
	/// 注册动画事件
	/// </summary>
	/// <param name="theReanimationEvent">动画事件虚函数表</param>
	virtual void RegisterReanimationEvent(IReanimationEvent* theReanimationEvent) = 0;
	/// <summary>
	/// 注册动画的额外类
	/// </summary>
	/// <param name="theExtraClassSize">额外类大小</param>
	virtual void RegisterReanimationExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 注册动画存档
	/// </summary>
	/// <param name="theReanimationSave">动画存档虚表</param>
	virtual void RegisterReanimationSave(IReanimationSave* theReanimationSave) = 0;
	/// <summary>
	/// 注册新植物
	/// </summary>
	/// <param name="theNewPlant">新植物虚函数表</param>
	virtual void RegisterPlant(INewPlant* theNewPlant) = 0;
	/// <summary>
	/// 注册植物事件
	/// </summary>
	/// <param name="thePlantEvent">植物事件虚函数表</param>
	virtual void RegisterPlantEvent(IPlantEvent* thePlantEvent) = 0;
	/// <summary>
	/// 注册植物的额外类
	/// </summary>
	/// <param name="theExtraClassSize">额外类大小</param>
	virtual void RegisterPlantExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 注册植物存档
	/// </summary>
	/// <param name="thePlantSave">植物存档虚表</param>
	virtual void RegisterPlantSave(IPlantSave* thePlantSave) = 0;
	/// <summary>
	/// 注册新特殊卡牌
	/// </summary>
	/// <param name="theNewSpecialSeedCard">新特殊卡牌虚函数表</param>
	virtual void RegisterSpecialSeedCard(INewSpecialSeedCard* theNewSpecialSeedCard) = 0;
	/// <summary>
	/// 注册新僵尸，起始类型通过 IModInformation::getNewZombieStartType 获取
	/// </summary>
	/// <remarks>调用 Board::AddZombieInRow 时可直接传入新增的 ZombieType。</remarks>
	virtual void RegisterZombie(INewZombie* theNewZombie) = 0;

	/// <summary>
	/// 注册场地物品事件
	/// </summary>
	virtual void RegisterGridItemEvent(IGridItemEvent* theGridItemEvent) = 0;
	/// <summary>
	/// 注册场地物品额外类大小
	/// </summary>
	virtual void RegisterGridItemExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 注册场地物品存档接口
	/// </summary>
	virtual void RegisterGridItemSave(IGridItemSave* theGridItemSave) = 0;

	/// <summary>
	/// 注册小推车事件
	/// </summary>
	virtual void RegisterLawnMowerEvent(ILawnMowerEvent* theLawnMowerEvent) = 0;
	/// <summary>
	/// 注册小推车额外类大小
	/// </summary>
	virtual void RegisterLawnMowerExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 注册小推车存档接口
	/// </summary>
	virtual void RegisterLawnMowerSave(ILawnMowerSave* theLawnMowerSave) = 0;

	/// <summary>
	/// 注册掉落物事件
	/// </summary>
	virtual void RegisterCoinEvent(ICoinEvent* theCoinEvent) = 0;
	/// <summary>
	/// 注册掉落物额外类大小
	/// </summary>
	virtual void RegisterCoinExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 注册掉落物存档接口
	/// </summary>
	virtual void RegisterCoinSave(ICoinSave* theCoinSave) = 0;

	/// <summary>
	/// 注册已有图片，返回类型或 -1。ModInit 之后仅作临时背景。延迟加载请使用 RegisterBackground。
	/// </summary>
	virtual int RegisterNewBackground(Sexy::Image* theImage, int theOffsetX) = 0;
	/// <summary>
	/// 注册僵尸事件
	/// </summary>
	virtual void RegisterZombieEvent(IZombieEvent* theZombieEvent) = 0;
	/// <summary>
	/// 注册每只僵尸为本 Mod 预留的额外数据大小，单位为字节
	/// </summary>
	virtual void RegisterZombieExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 注册僵尸自定义存读档接口
	/// </summary>
	virtual void RegisterZombieSave(IZombieSave* theZombieSave) = 0;
	//注册新小推车
	// 用 IModInformation::getNewLawnMowerStartType 获取起始类型。
	// 创建时从 Board::mLawnMowers 分配对象，再调用带类型参数的 LawnMowerInitialize。
	virtual void RegisterLawnMower(INewLawnMower* theNewLawnMower) = 0;
	//注册新掉落物
	// 用 IModInformation::getNewCoinStartType 获取起始类型。
	// 创建时将新增的 CoinType 直接传给 Board::AddCoin。
	virtual void RegisterCoin(INewCoin* theNewCoin) = 0;
	//注册新场地物品
	// 用 IModInformation::getNewGridItemStartType 获取起始类型。
	// 创建时从 Board::mGridItems 分配对象，再调用 GridItemInitialize。
	virtual void RegisterGridItem(INewGridItem* theNewGridItem) = 0;

	// 在 ModInit 中注册小游戏，返回独立的 GameMode，失败返回 -1。
	// 仅配置关卡时只需实现 GetMiniGameDefinition。对象须在游戏运行期间有效。
	virtual int RegisterNewMiniGame(INewMiniGame* theMiniGame) = 0;
	//非新增小游戏或场地不匹配时返回 -1。
	virtual int GetCurrentMiniGame(Board* theBoard) = 0;

	// 在 ModInit 中先注册背景再注册关卡。返回本次加载分配的 BackgroundType，失败返回 -1。
	// 对象须在游戏运行期间有效。可用 getNewBackgroundStartType 查询本 Mod 的起始类型。
	virtual int RegisterBackground(INewBackground* theNewBackground) = 0;

	// 以下接口在 ModInit 中使用，保留原有虚表槽位。
	// 可对同一界面注册多个工厂。工厂由 Mod 保管，生命周期覆盖整个游戏。
	virtual bool RegisterUI(UIScreen theScreen, IUIExtension* theExtension) = 0;

	// 返回可传给 Music::MakeSureMusicIsPlaying 或 mMusicTune 的运行时曲目，失败返回 MUSIC_TUNE_NONE。
	// 文件在游戏音频系统就绪后加载。theOffset 沿用 1051 的播放偏移，0 表示从头开始。
	virtual MusicTune RegisterNewMusic(const char* theFilename, bool theLoop = true, int theOffset = 0) = 0;

	// 注册普通音效。theSoundId 必须一直有效，加载完成后回填 PlaySample 编号，失败或释放后为 -1。
	// 音效源按需扩容，编号可超过 255。请用 int 保存，通过 SoundManager 的方法访问。
	virtual bool RegisterNewSound(const char* theFilename, int& theSoundId) = 0;

	// 复制原版 FoleyParams，自动分配 mFoleyType。mSfxID 使用长期有效的音效编号地址。
	// 失败返回 FOLEY_NONE。播放、变调、停止和查询直接使用 LawnApp 和 TodFoley 的成员函数。
	virtual FoleyType RegisterNewFoley(const FoleyParams& theParams) = 0;
};
