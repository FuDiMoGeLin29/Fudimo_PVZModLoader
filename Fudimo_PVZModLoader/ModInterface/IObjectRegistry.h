#pragma once
#include "Internal/ExtraClassTargets.inl"
#include "Internal/ModInterface.h"
#include "Internal/ModType.h"
#include "Internal/SysFontSettings.h"
#include "Internal/IHookAsm.h"
#include "IProjectileSave.h"
#include "IReanimationSave.h"
#include "IPlantSave.h"
#include "IGridItemSave.h"
#include "ILawnMowerSave.h"
#include "ICoinSave.h"
#include "IZombieSave.h"
#include "IExtendedSave.h"
#include "IModInformation.h"
#include "IRegistryEvent.h"
#include "IModEventListener.h"
#include "IReloadableDataReader.h"
#include "IResourceReloadListener.h"
#include <Windows.h>

class IModEvent;
class ICustomEvent;
class IModDataReader;
class IBoardEvent;
class ISeedPacketEvent;
class IBoardSave;
class IPlayerSave;
class ILootModifier;
class ICapabilityProvider;
class IKeyBinding;
class IUIExtension;
class INewCursor;
enum RenderObjectType;
class INewRenderItem;
enum GameScenes;
class INewGameScene;
enum PoolEffectType;
class INewPoolEffect;
enum CutSceneType;
class INewCutScene;
class INewCrazyDaveDialog;
enum CrazyDaveDialogType : int;
enum PlantingReason;
class INewPlantingReason;
class INewTypingCheck;
enum GridItemState;
class INewZenTool;
class TodStringListFormat;
enum EmitterType;
class INewEmitter;
enum ParticleFieldType;
class INewParticleField;
enum TodCurves;
class INewCurve;
enum ChallengePage : int;
class INewChallengePage;
enum AlmanacPage;
class INewAlmanacPage;
enum AwardType;
class INewAwardScreen;
enum Dialogs;
class INewDialog;
enum PottedPlantNeed;
class INewPottedPlantNeed;
enum ScaryPotType;
class INewScaryPot;
enum FilterEffect;
class INewFilterEffect;
enum DrawVariation;
class INewDrawVariation;
enum EffectType;
class INewAttachEffect;
enum ProjectileMotion;
class INewProjectileMotion;
enum CoinMotion;
class INewCoinMotion;
enum HelmType;
class INewHelm;
enum ShieldType;
class INewShield;
enum MagnetItemType;
class INewMagnetItem;
enum MessageStyle;
class INewMessageStyle;
enum AdviceType;
class INewAdvice;
class INewZenGarden;
enum GardenType;
class INewGameObject;
class ModGameObject;
enum GameObjectType;
class INewStorePage;
class INewStoreItem;
enum StorePages;
enum StoreItem;
class INewGridSquare;
class INewPlantRow;
enum GridSquareType;
enum PlantRowType;
class INewParticle;
class INewTrail;
enum ParticleEffect;
enum TrailType;
class INewFont;
enum CursorType : int;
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
	class Font;
}

// 在 ModInit 中注册类型。创建实例时，用本次加载的起始类型加上本 Mod 内同类对象的注册序号（从 0 开始）。
// Mod 加载顺序改变后，起始类型可能变化，不能把运行时编号当作永久标识。
class IObjectRegistry : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 11;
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
	virtual void RegisterNewProjectile(INewProjectile* theNewProjectile) = 0;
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
	virtual void RegisterNewReanimation(INewReanimation* theNewReanimation) = 0;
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
	virtual void RegisterNewPlant(INewPlant* theNewPlant) = 0;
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
	virtual void RegisterNewSpecialSeedCard(INewSpecialSeedCard* theNewSpecialSeedCard) = 0;
	/// <summary>
	/// 注册新僵尸，起始类型通过 IModInformation::getNewZombieStartType 获取
	/// </summary>
	/// <remarks>调用 Board::AddZombieInRow 时可直接传入新增的 ZombieType。</remarks>
	virtual void RegisterNewZombie(INewZombie* theNewZombie) = 0;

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

private:
	// MSVC 会把同名虚函数排在一起。图片入口保留原槽位，公开重载转发到这里。
	virtual int RegisterNewBackgroundFromImage(Sexy::Image* theImage, int theOffsetX) = 0;

public:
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
	virtual void RegisterNewLawnMower(INewLawnMower* theNewLawnMower) = 0;
	//注册新掉落物
	// 用 IModInformation::getNewCoinStartType 获取起始类型。
	// 创建时将新增的 CoinType 直接传给 Board::AddCoin。
	virtual void RegisterNewCoin(INewCoin* theNewCoin) = 0;
	//注册新场地物品
	// 用 IModInformation::getNewGridItemStartType 获取起始类型。
	// 创建时从 Board::mGridItems 分配对象，再调用 GridItemInitialize。
	virtual void RegisterNewGridItem(INewGridItem* theNewGridItem) = 0;

	// 在 ModInit 中注册小游戏，返回独立的 GameMode，失败返回 -1。
	// 仅配置关卡时只需实现 GetMiniGameDefinition。对象须在游戏运行期间有效。
	virtual int RegisterNewMiniGame(INewMiniGame* theMiniGame) = 0;
	//非新增小游戏或场地不匹配时返回 -1。
	virtual int GetCurrentMiniGame(Board* theBoard) = 0;

	// 在 ModInit 中先注册背景再注册关卡。返回本次加载分配的 BackgroundType，失败返回 -1。
	// 对象须在游戏运行期间有效。可用 getNewBackgroundStartType 查询本 Mod 的起始类型。
	virtual int RegisterNewBackground(INewBackground* theNewBackground) = 0;

	// 已有图片可直接传入。ModInit 之后只创建临时背景，失败返回 -1。
	int RegisterNewBackground(Sexy::Image* theImage, int theOffsetX)
	{
		return RegisterNewBackgroundFromImage(theImage, theOffsetX);
	}

	// 以下接口在 ModInit 中使用，保留原有虚表槽位。
	// 可对同一界面注册多个工厂。工厂由 Mod 保管，生命周期覆盖整个游戏。
	virtual bool RegisterNewUI(UIScreen theScreen, IUIExtension* theExtension) = 0;

private:
	// 保持旧 DLL 的三个注册槽位。新代码统一走 v9 带可选标识的实现。
	virtual MusicTune RegisterNewMusicFile(const char* filename, bool loop, int offset)
	{ return RegisterNewMusicType(nullptr, filename, loop, offset); }
	virtual bool RegisterNewSoundFile(const char* filename, int& soundId)
	{ return RegisterNewSoundType(nullptr, filename, soundId); }
	virtual FoleyType RegisterNewFoleyParams(const FoleyParams& params)
	{ return RegisterNewFoleyType(nullptr, params); }

public:
	// 音频统一在 ModInit 注册。最后一个参数可选，传入本 Mod 的稳定标识后可按名查询。
	// 原版 Music 直接使用返回的 MusicTune。偏移 0 表示从头播放，注册失败返回 MUSIC_TUNE_NONE。
	MusicTune RegisterNewMusic(const char* theFilename, bool theLoop = true, int theOffset = 0, const char* theTypeId = nullptr)
	{
		if (GetVTableVersion() >= 9) return RegisterNewMusicType(theTypeId, theFilename, theLoop, theOffset);
		return theTypeId ? (MusicTune)-1 : RegisterNewMusicFile(theFilename, theLoop, theOffset);
	}

	// 音效源按需扩容。编号变量必须一直有效，加载完成后回填 PlaySample 编号，失败或释放后为 -1。
	bool RegisterNewSound(const char* theFilename, int& theSoundId, const char* theTypeId = nullptr)
	{
		if (GetVTableVersion() >= 9) return RegisterNewSoundType(theTypeId, theFilename, theSoundId);
		return !theTypeId && RegisterNewSoundFile(theFilename, theSoundId);
	}

	// 复制原版 FoleyParams，自动分配 mFoleyType。mSfxID 使用长期有效的音效编号地址。
	// 失败返回 FOLEY_NONE。播放、变调、停止和查询直接使用 LawnApp 和 TodFoley 的成员函数。
	FoleyType RegisterNewFoley(const FoleyParams& theParams, const char* theTypeId = nullptr)
	{
		if (GetVTableVersion() >= 9) return RegisterNewFoleyType(theTypeId, theParams);
		return theTypeId ? (FoleyType)-1 : RegisterNewFoleyParams(theParams);
	}

	// 战场光标从 NUM_CURSOR_TYPES 起分配。仅限 ModInit 注册，失败返回 CURSOR_TYPE_INVALID。
	virtual CursorType RegisterNewCursor(INewCursor* theCursor) = 0;
	// 在主线程拿起已注册的工具，传 CURSOR_TYPE_NORMAL 放下。会先归还当前拿着的卡片。
	virtual bool SetCursorType(Board* theBoard, CursorType theType) = 0;

	// 字体在 ModInit 中登记，游戏资源加载完成后回填，失败和释放后为 nullptr。
	// 接收指针和工厂必须长期有效。字体由资源管理器或框架持有，Mod 不要 delete。
	virtual bool RegisterNewFont(const char* theFontId, Sexy::Font*& theFont) = 0;
	// theFilename 为 1051 ImageFont 的描述文件，所引用的图片按描述文件的相对目录加载。
	virtual bool RegisterNewFontFromFilename(const char* theFilename, Sexy::Font*& theFont) = 0;
	virtual bool RegisterNewSysFont(const char* theFace, Sexy::Font*& theFont, const SysFontSettings& theSettings = {}) = 0;
	virtual bool RegisterNewCustomFont(INewFont* theFactory, Sexy::Font*& theFont) = 0;

	// ModInit 中登记。全局关卡事件同样适用于冒险、生存、解谜和原版小游戏。
	virtual bool RegisterModEvent(IModEvent* theEvent) = 0;
	virtual bool RegisterBoardEvent(IBoardEvent* theEvent, EventPriority thePriority = EventPriority::Normal) = 0;
	virtual bool RegisterLootModifier(ILootModifier* theModifier, EventPriority thePriority = EventPriority::Normal) = 0;
	// 对已经登记的七类对象事件设置顺序，不改变对象自身的回调。
	virtual bool SetEventPriority(ModInterface* theEvent, EventPriority thePriority) = 0;
	virtual bool RegisterBoardSave(const char* theName, int theVersion, IBoardSave* theSave) = 0;

	// 别名的两个参数只写本地名。标签和成员可写短名或 ModId:名称，成员支持 ?、#、?# 前缀。
	virtual bool RegisterTypeAlias(ModType theKind, const char* theOldId, const char* theNewId) = 0;
	virtual bool RegisterTag(ModType theKind, const char* theTag, const char* theEntry) = 0;
	virtual bool RegisterModInterface(const char* theName, ModInterface* theInterface) = 0;
	virtual bool RegisterCapability(CapabilityTarget theTarget, const char* theName, ICapabilityProvider* theProvider) = 0;
	// ModInit 和 AfterRegistration 期间发送，所有 Mod 完成 AfterRegistration 后按发送顺序投递。
	virtual bool SendModMessage(const char* theModId, const char* theKey, const void* theData, int theSize) = 0;
	// 省略目标 ModId 时投递给调用方自己，仍在 AfterRegistration 结束后统一分发。
	bool SendModMessage(const char* theKey, const void* theData, int theSize)
	{
		auto aInfo = getIModInformation();
		const char* aModId = aInfo ? aInfo->getModId() : nullptr;
		return aModId && SendModMessage(aModId, theKey, theData, theSize);
	}

	// 初值为默认值，变量及缓冲区须一直有效。配置位于当前 Mod 的 FudimoConfig.ini。
	// theDescription 可选，单行说明随默认值写入新配置，供启动器展示。已存在的文件不改写。
	virtual bool RegisterConfigBool(const char* theName, bool& theValue, const char* theDescription = nullptr) = 0;
	virtual bool RegisterConfigInt(const char* theName, int& theValue, int theMin, int theMax, const char* theDescription = nullptr) = 0;
	virtual bool RegisterConfigFloat(const char* theName, float& theValue, float theMin, float theMax, const char* theDescription = nullptr) = 0;
	virtual bool RegisterConfigString(const char* theName, char* theBuffer, int theCapacity, const char* theDescription = nullptr) = 0;
	virtual bool RegisterKeyBinding(const char* theName, int theDefaultKey, IKeyBinding* theBinding, EventPriority thePriority = EventPriority::Normal, const char* theDescription = nullptr) = 0;
	// 仅限游戏主线程。全部配置校验通过才一起应用，失败保留原值。
	virtual bool ReloadModConfig() = 0;

	// 使用玩家 ID 独立保存跨关卡进度。theName 在同一 Mod 内唯一，theVersion 从 1 开始。
	virtual bool RegisterPlayerSave(const char* theName, int theVersion, IPlayerSave* theSave) = 0;

	// 扩展注册表。theGroup 可写短名或 ModId:组名，theName 只写本地名，由框架补上本 Mod 的 ID。
	virtual bool RegisterModEntry(const char* theGroup, const char* theName, ModInterface* theEntry) = 0;
	// 自定义事件只在游戏主线程同步分发。事件可写短名或 ModId:名称，回调收到完整名称。
	virtual bool RegisterCustomEvent(const char* theName, ICustomEvent* theEvent, int theMinVersion = 1, EventPriority thePriority = EventPriority::Normal) = 0;
	virtual ModEventResult PostCustomEvent(const char* theName, ModInterface* theData) = 0;
	// 注册本 Mod 的 INI 段读取器。其他 Mod 可以在 data\Fudimo.ini 使用 [ModId:段名]。
	virtual bool RegisterDataSection(const char* theName, IModDataReader* theReader) = 0;
	// 主线程重读已加载的 data\Fudimo.ini。仅定义表数值和掉落支持重载，任一文件出错时全部保留原值。
	virtual bool ReloadModData() = 0;
	// 卡片事件同时支持原版、新增植物和特殊卡。
	virtual bool RegisterSeedPacketEvent(ISeedPacketEvent* theEvent, EventPriority thePriority = EventPriority::Normal) = 0;

	// pvz:ModAPI >= 2。在 ModInit 注册，失败返回对应的 NONE。
	virtual ParticleEffect RegisterNewParticle(INewParticle* theParticle) = 0;
	virtual TrailType RegisterNewTrail(INewTrail* theTrail) = 0;

	// 返回实际编号，可直接写入 MiniGameTile::mGround、mPlantRows 或 Board 对应的 [] 成员，失败返回 -1。
	virtual GridSquareType RegisterNewGridSquare(INewGridSquare* theSquare) = 0;
	virtual PlantRowType RegisterNewPlantRow(INewPlantRow* theRow) = 0;

	// 商店页和商品。可传新增页编号及 0~7 的位置。默认自动分页，注册失败返回 -1。
	virtual StorePages RegisterNewStorePage(INewStorePage* thePage) = 0;
	virtual StoreItem RegisterNewStoreItem(INewStoreItem* theItem, StorePages thePage = (StorePages)-1, int theSpot = -1) = 0;

	// 独立的场上对象。框架保存基本字段，附加数据使用 IObjectSave。失败返回 OBJECT_TYPE_NONE。
	virtual GameObjectType RegisterNewGameObject(INewGameObject* theObject, IObjectSave<ModGameObject>* theSave = nullptr, int theSaveVersion = 1) = 0;

	// 新增禅境花园。使用原版切换按钮。盆栽的 mWhichZenGarden 可直接使用注册编号。
	virtual GardenType RegisterNewZenGarden(INewZenGarden* theGarden) = 0;

	// 消息样式与关卡提示。失败分别返回 MESSAGE_STYLE_OFF、ADVICE_NONE。
	virtual MessageStyle RegisterNewMessageStyle(INewMessageStyle* theStyle) = 0;
	virtual AdviceType RegisterNewAdvice(INewAdvice* theAdvice) = 0;

	// 头盔、护盾与磁力菇吸附物。注册失败返回对应的 NONE。
	virtual HelmType RegisterNewHelm(INewHelm* theHelm) = 0;
	virtual ShieldType RegisterNewShield(INewShield* theShield) = 0;
	virtual MagnetItemType RegisterNewMagnetItem(INewMagnetItem* theItem) = 0;

	// 子弹弹道和掉落物运动。注册失败返回 -1。
	virtual ProjectileMotion RegisterNewProjectileMotion(INewProjectileMotion* theMotion) = 0;
	virtual CoinMotion RegisterNewCoinMotion(INewCoinMotion* theMotion) = 0;

	// 注册可放入原版附件槽的效果。失败返回 -1。
	virtual EffectType RegisterNewAttachEffect(INewAttachEffect* theEffect) = 0;

	// 图像滤镜和植物外观。失败分别返回 FILTER_EFFECT_NONE、-1。
	virtual FilterEffect RegisterNewFilterEffect(INewFilterEffect* theFilter) = 0;
	virtual DrawVariation RegisterNewDrawVariation(INewDrawVariation* theVariation) = 0;

	// 砸罐子的内容。注册失败返回 SCARYPOT_NONE。
	virtual ScaryPotType RegisterNewScaryPot(INewScaryPot* thePot) = 0;

	// 禅境花园的盆栽需求。注册失败返回 PLANTNEED_NONE。
	virtual PottedPlantNeed RegisterNewPottedPlantNeed(INewPottedPlantNeed* theNeed) = 0;

	// 图鉴页、奖励界面和对话框，均通过原版界面函数打开。失败返回 -1。
	virtual AlmanacPage RegisterNewAlmanacPage(INewAlmanacPage* thePage) = 0;
	virtual AwardType RegisterNewAwardScreen(INewAwardScreen* theScreen) = 0;
	virtual Dialogs RegisterNewDialog(INewDialog* theDialog) = 0;

	// 独立选关页。失败返回 -1。
	virtual ChallengePage RegisterNewChallengePage(INewChallengePage* thePage) = 0;

	// 粒子发射器、粒子场和插值曲线。注册失败返回对应枚举的 -1。
	virtual EmitterType RegisterNewEmitter(INewEmitter* theEmitter) = 0;
	virtual ParticleFieldType RegisterNewParticleField(INewParticleField* theField) = 0;
	virtual TodCurves RegisterNewCurve(INewCurve* theCurve) = 0;

	// 注册原版文本和富文本格式。返回可直接拼接的 [MODID:NAME] 或 {MODID:NAME}，注册失败返回 nullptr。
	// 名称只传本地部分，文本和格式名均复制。mNewFont 如非空，应指向长期有效的字体指针变量。
	// 同名 LawnStrings.txt 译文优先，格式只在支持原版格式标记的绘制函数中生效。
	virtual const char* RegisterNewLawnString(const char* theName, const char* theText) = 0;
	virtual const char* RegisterNewStringFormat(const TodStringListFormat& theFormat) = 0;

	// 新增花园工具。注册失败返回 -1，成功后可用 ZenGarden::UseZenTool 创建。
	virtual GridItemState RegisterNewZenTool(INewZenTool* theTool) = 0;

	// 在主菜单和关卡中检查连续按键。重复的口令会注册失败。
	virtual bool RegisterNewTypingCheck(INewTypingCheck* theCheck) = 0;

	// 自定义种植限制及拒绝时的提示。注册失败返回 -1。
	virtual PlantingReason RegisterNewPlantingReason(INewPlantingReason* theReason) = 0;

	// 水面效果和过场。注册失败返回 -1，调用 Board 的 SetPoolEffectType 或 SetCutSceneType 启用。
	virtual PoolEffectType RegisterNewPoolEffect(INewPoolEffect* thePool) = 0;
	virtual CutSceneType RegisterNewCutScene(INewCutScene* theScene) = 0;

	// 注册独立全屏界面，失败返回 -1。调用 LawnApp::ShowGameScene 打开。
	virtual GameScenes RegisterNewGameScene(INewGameScene* theScene) = 0;

	// 绘制队列中的额外图层。注册失败返回 -1。
	virtual RenderObjectType RegisterNewRenderItem(INewRenderItem* theItem) = 0;

private:
	virtual MusicTune RegisterNewMusicType(const char* typeId, const char* filename, bool loop, int offset) = 0;
	virtual FoleyType RegisterNewFoleyType(const char* typeId, const FoleyParams& params) = 0;
	virtual bool RegisterNewSoundType(const char* typeId, const char* filename, int& soundId) = 0;

	// v9. Keep the existing virtual slots, pass only checked, typed handlers below.
	virtual bool RegisterExtendedState(const ExtraClassKey& key, size_t size, ModInterface* handler,
		int version, const char* saveName) = 0;
	bool RegisterExtra(const ExtraClassKey& key, size_t size)
	{ return size && GetVTableVersion() >= 9 && RegisterExtendedState(key, size, nullptr, 0, nullptr); }
	bool RegisterSave(const ExtraClassKey& key, ModInterface* handler, int version, const char* name)
	{ return handler && version > 0 && GetVTableVersion() >= 9 && RegisterExtendedState(key, 0, handler, version, name); }
public:
	// Board and Player already have named RegisterBoardSave / RegisterPlayerSave.
	bool RegisterBoardExtraClass(size_t size)
	{ return RegisterExtra(ExtraClassKey::Object(ExtraClassTarget::Board), size); }
	bool RegisterPlayerExtraClass(size_t size)
	{ return RegisterExtra(ExtraClassKey::Object(ExtraClassTarget::Player, ExtraClassScope::Player), size); }
	bool RegisterTypeExtraClass(ModType kind, size_t size, ExtraClassScope scope = ExtraClassScope::Board)
	{ return RegisterExtra(ExtraClassKey::Type(kind, scope), size); }
	bool RegisterTypeSave(ModType kind, ITypeSave* handler, int version = 1, const char* saveName = nullptr,
		ExtraClassScope scope = ExtraClassScope::Board)
	{ return RegisterSave(ExtraClassKey::Type(kind, scope), handler, version, saveName); }

#define FUDIMO_INSTANCE_STATE(Name, T, Scope) \
	bool Register##Name##ExtraClass(size_t size) \
	{ return RegisterExtra(ExtraClassKey::Object(ExtraClassTarget::Name, ExtraClassScope::Scope), size); } \
	bool Register##Name##Save(I##Name##Save* handler, int version = 1, const char* saveName = nullptr) \
	{ return RegisterSave(ExtraClassKey::Object(ExtraClassTarget::Name, ExtraClassScope::Scope), handler, version, saveName); }
#define FUDIMO_TYPE_STATE(Name, Scope) \
	bool Register##Name##ExtraClass(size_t size) \
	{ return RegisterTypeExtraClass(ModType::Name, size, ExtraClassScope::Scope); } \
	bool Register##Name##Save(I##Name##Save* handler, int version = 1, const char* saveName = nullptr) \
	{ return RegisterTypeSave(ModType::Name, handler, version, saveName, ExtraClassScope::Scope); }
#define FUDIMO_NAMED_STATE(Name) \
	bool Register##Name##ExtraClass(const char* name, size_t size, ExtraClassScope scope = ExtraClassScope::Player) \
	{ return RegisterExtra(ExtraClassKey::Named(ExtraClassTarget::Name, name, scope), size); } \
	bool Register##Name##Save(const char* name, I##Name##Save* handler, int version = 1, const char* saveName = nullptr, \
		ExtraClassScope scope = ExtraClassScope::Player) \
	{ return RegisterSave(ExtraClassKey::Named(ExtraClassTarget::Name, name, scope), handler, version, saveName); }
	FUDIMO_INSTANCE_STATE(GridSquare, ModGridSquareState, Board)
	FUDIMO_INSTANCE_STATE(PlantRow, ModPlantRowState, Board)
	FUDIMO_FOR_EACH_INSTANCE_STATE(FUDIMO_INSTANCE_STATE)
	FUDIMO_FOR_EACH_TYPE_STATE(FUDIMO_TYPE_STATE)
	FUDIMO_FOR_EACH_NAMED_STATE(FUDIMO_NAMED_STATE)
#undef FUDIMO_NAMED_STATE
#undef FUDIMO_TYPE_STATE
#undef FUDIMO_INSTANCE_STATE

public:
	// v10。在 ModInit 注册，通过 Board::StartCrazyDaveDialog 触发。失败返回 -1。
	virtual CrazyDaveDialogType RegisterNewCrazyDaveDialog(INewCrazyDaveDialog* theDialog) = 0;

	// v11 / pvz:ModAPI >= 9。登记只在本 Mod 的注册阶段开放。
	virtual bool RegisterDeferred(IDeferredRegistration* theObjects) { return false; }
	virtual bool BindType(ModType theKind, const char* theName, ModTypeReference& theReference, bool theRequired = true) { return false; }
	virtual bool RegisterMissingMappingEvent(IMissingMappingEvent* theEvent) { return false; }

	template<class T>
	bool RegisterModRegistry(const ModRegistry<T>& theTable)
	{
		return GetVTableVersion() >= 11 && CreateRegistry(theTable.mName, theTable.mContract, theTable.mMinVersion);
	}

	template<class T>
	bool RegisterRegistryEntry(const ModRegistry<T>& theTable, const char* theId, typename ModRegistry<T>::EntryType* theEntry)
	{
		ModInterface* entry = theEntry;
		return GetVTableVersion() >= 11 && theTable.mContract && theTable.mMinVersion > 0 &&
			entry && entry->GetVTableVersion() >= theTable.mMinVersion &&
			AddRegistryEntry(theTable.mName, theTable.mContract, theId, entry);
	}

private:
	virtual bool CreateRegistry(const char*, const char*, int) { return false; }
	virtual bool AddRegistryEntry(const char*, const char*, const char*, ModInterface*) { return false; }

public:
	// 函数地址保留在 Mod，监听对象须存活到退订或 Shutdown。返回 0 表示订阅失败。
	virtual ModEventToken SubscribeEvent(const ModEventSubscription& theSettings, IModEventListener* theEvent) { return 0; }
	virtual bool UnsubscribeEvent(ModEventToken theToken) { return false; }
	virtual ModEventResult PostCustomEventEx(const char* theName, ModInterface* theData, ModEventDecision& theDecision)
	{ theDecision = ModEventDecision::Default; return ModEventResult::Invalid; }

	// 框架复制字段定义。未声明字段、重名字段、缺少必填项或超出值域会使本轮重载失败。
	virtual bool RegisterReloadableDataSection(const char* theName, IReloadableDataReader* theReader,
		const ModDataField* theFields, int theCount) { return false; }

	virtual bool RegisterResourceReloadListener(IResourceReloadListener* theListener) { return false; }
	virtual bool ReloadResourcePacks() { return false; }
};
