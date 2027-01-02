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

/// <summary>
/// 在 ModInit 中登记本 Mod 的对象类型、资源和事件。
/// </summary>
/// <remarks>
/// 除特别说明外，在主线程的注册阶段调用。传入的接口对象由 Mod 持有，应在回调期间始终有效。
/// 同类对象按注册顺序分配编号。加载顺序改变时编号可能变化，跨存档应使用稳定标识。
/// 使用 RegisterXxxExtraClass 预留附加数据，RegisterXxxSave 登记持久化回调。实例按对象独立保存，类型数据由同编号实例共享。
/// 按名称登记的资源可指定关卡或玩家范围。每项累计最多 1 MiB，存档格式版本从 1 开始。
/// </remarks>
class IObjectRegistry : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 11;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 11。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 在游戏主线程注册指定位置的回调。
	/// </summary>
	/// <param name="hookAddress">需要监听的位置。</param>
	/// <param name="callBack">接收寄存器上下文的回调。</param>
	/// <param name="originalCodeLocation">原有代码相对回调的执行顺序。</param>
	/// <param name="jmpBackAddress">回调结束后的返回位置，默认由框架确定。</param>
	/// <returns>成功返回 ErrorOk，失败返回对应的 IHookError。</returns>
	virtual IHookError RegistryHookBegin(LPVOID hookAddress, IHookCallBack callBack, IOriginalCodeLocation originalCodeLocation = IOriginalCodeLocation::OriginalCodeLocation_Behind, LPCVOID jmpBackAddress = (LPCVOID)-1) = 0;
	/// <summary>
	/// 在游戏主线程移除已登记的位置回调。
	/// </summary>
	/// <param name="hookAddress">注册时传入的位置。</param>
	/// <returns>成功移除时返回 true。</returns>
	virtual bool RegistryHookStop(LPVOID hookAddress) = 0;
	/// <summary>
	/// 在游戏主线程登记函数替换。
	/// </summary>
	/// <param name="newFunc">替换函数。</param>
	/// <param name="oldFunc">传入原函数指针的地址，成功后写回可调用的原函数入口。</param>
	/// <returns>成功返回 ErrorOk，失败返回对应的 IHookError。</returns>
	virtual IHookError RegistryHookFunctionBegin(LPVOID newFunc, LPVOID* oldFunc) = 0;
	/// <summary>
	/// 在游戏主线程撤销函数替换。
	/// </summary>
	/// <param name="oldFunc">登记时由框架更新的函数指针变量地址，成功后恢复原值。</param>
	/// <returns>成功恢复时返回 true。</returns>
	virtual bool RegistryHookFunctionStop(LPVOID* oldFunc) = 0;
	/// <summary>
	/// 获取 Mod 信息和类型查询接口。
	/// </summary>
	/// <returns>由加载器持有的 IModInformation 实例。</returns>
	virtual IModInformation* getIModInformation() = 0;
	/// <summary>
	/// 注册一种新子弹。
	/// </summary>
	/// <param name="theNewProjectile">提供子弹定义和行为的接口实例。</param>
	/// <remarks>
	/// 使用 IModInformation::getNewProjectileStartType 查询本 Mod 的起始编号。可将新增类型传给 Board::AddProjectile。
	/// </remarks>
	virtual void RegisterNewProjectile(INewProjectile* theNewProjectile) = 0;
	/// <summary>
	/// 注册子弹事件监听器。
	/// </summary>
	/// <param name="theProjectileEvent">接收子弹回调的监听器，由 Mod 保持有效。</param>
	virtual void RegisterProjectileEvent(IProjectileEvent* theProjectileEvent) = 0;
	/// <summary>
	/// 为每个子弹实例登记本 Mod 的附加数据大小。
	/// </summary>
	/// <param name="theExtraClassSize">为每个实例预留的字节数。</param>
	/// <remarks>通过 IExtraClass 访问对应实例的数据。</remarks>
	virtual void RegisterProjectileExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 登记子弹实例的存读档回调。
	/// </summary>
	/// <param name="theProjectileSave">负责写出、释放和恢复子弹附加数据的接口。</param>
	virtual void RegisterProjectileSave(IProjectileSave* theProjectileSave) = 0;
	/// <summary>
	/// 按资源清单中的 ID 登记图片。
	/// </summary>
	/// <param name="theImageId">resources.xml 中的图片标识。</param>
	/// <param name="theReturnNewImage">接收图片的指针变量，须保持有效至资源释放。</param>
	/// <remarks>登记时尚未加载图片。请在 LoadingCompleted 之后使用回填的指针。</remarks>
	virtual void RegisterNewImage(const char* theImageId, Sexy::Image*& theReturnNewImage) = 0;
	/// <summary>
	/// 按资源相对路径登记图片。
	/// </summary>
	/// <param name="theImageFilename">图片文件的相对路径。</param>
	/// <param name="theReturnNewImage">接收图片的指针变量，须保持有效至资源释放。</param>
	/// <remarks>登记时尚未加载图片。请在 LoadingCompleted 之后使用回填的指针。</remarks>
	virtual void RegisterNewImageFromFilename(const char* theImageFilename, Sexy::Image*& theReturnNewImage) = 0;
	/// <summary>
	/// 注册一种新动画。
	/// </summary>
	/// <param name="theNewReanimation">提供动画定义和行为的接口实例。</param>
	/// <remarks>使用 IModInformation::getNewReanimationStartType 查询本 Mod 的起始编号。注册时提供动画定义，在资源加载阶段解析动画文件。</remarks>
	virtual void RegisterNewReanimation(INewReanimation* theNewReanimation) = 0;
	/// <summary>
	/// 注册动画事件监听器。
	/// </summary>
	/// <param name="theReanimationEvent">接收动画回调的监听器，由 Mod 保持有效。</param>
	virtual void RegisterReanimationEvent(IReanimationEvent* theReanimationEvent) = 0;
	/// <summary>
	/// 为每个动画实例登记本 Mod 的附加数据大小。
	/// </summary>
	/// <param name="theExtraClassSize">为每个实例预留的字节数。</param>
	/// <remarks>通过 IExtraClass 访问对应实例的数据。</remarks>
	virtual void RegisterReanimationExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 登记动画实例的存读档回调。
	/// </summary>
	/// <param name="theReanimationSave">负责写出、释放和恢复动画附加数据的接口。</param>
	virtual void RegisterReanimationSave(IReanimationSave* theReanimationSave) = 0;
	/// <summary>
	/// 注册一种新植物。
	/// </summary>
	/// <param name="theNewPlant">提供植物定义和行为的接口实例。</param>
	/// <remarks>使用 IModInformation::getNewPlantStartType 查询本 Mod 的起始编号。可将新增类型传给 Board::AddPlant。</remarks>
	virtual void RegisterNewPlant(INewPlant* theNewPlant) = 0;
	/// <summary>
	/// 注册植物事件监听器。
	/// </summary>
	/// <param name="thePlantEvent">接收植物回调的监听器，由 Mod 保持有效。</param>
	virtual void RegisterPlantEvent(IPlantEvent* thePlantEvent) = 0;
	/// <summary>
	/// 为每个植物实例登记本 Mod 的附加数据大小。
	/// </summary>
	/// <param name="theExtraClassSize">为每个实例预留的字节数。</param>
	/// <remarks>通过 IExtraClass 访问对应实例的数据。</remarks>
	virtual void RegisterPlantExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 登记植物实例的存读档回调。
	/// </summary>
	/// <param name="thePlantSave">负责写出、释放和恢复植物附加数据的接口。</param>
	virtual void RegisterPlantSave(IPlantSave* thePlantSave) = 0;
	/// <summary>
	/// 注册一种新特殊卡牌。
	/// </summary>
	/// <param name="theNewSpecialSeedCard">提供特殊卡牌定义和行为的接口实例。</param>
	/// <remarks>使用 IModInformation::getNewSpecialSeedCardStartType 查询本 Mod 的起始编号。植物全部注册后才确定特殊卡牌的起始编号。</remarks>
	virtual void RegisterNewSpecialSeedCard(INewSpecialSeedCard* theNewSpecialSeedCard) = 0;
	/// <summary>
	/// 注册一种新僵尸。
	/// </summary>
	/// <param name="theNewZombie">提供僵尸定义和行为的接口实例。</param>
	/// <remarks>
	/// 使用 IModInformation::getNewZombieStartType 查询本 Mod 的起始编号。可将新增类型直接传给 Board::AddZombieInRow。
	/// </remarks>
	virtual void RegisterNewZombie(INewZombie* theNewZombie) = 0;

	/// <summary>
	/// 注册场地物品事件监听器。
	/// </summary>
	/// <param name="theGridItemEvent">接收场地物品回调的监听器，由 Mod 保持有效。</param>
	virtual void RegisterGridItemEvent(IGridItemEvent* theGridItemEvent) = 0;
	/// <summary>
	/// 为每个场地物品实例登记本 Mod 的附加数据大小。
	/// </summary>
	/// <param name="theExtraClassSize">为每个实例预留的字节数。</param>
	/// <remarks>通过 IExtraClass 访问对应实例的数据。</remarks>
	virtual void RegisterGridItemExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 登记场地物品实例的存读档回调。
	/// </summary>
	/// <param name="theGridItemSave">负责写出、释放和恢复场地物品附加数据的接口。</param>
	virtual void RegisterGridItemSave(IGridItemSave* theGridItemSave) = 0;

	/// <summary>
	/// 注册小推车事件监听器。
	/// </summary>
	/// <param name="theLawnMowerEvent">接收小推车回调的监听器，由 Mod 保持有效。</param>
	virtual void RegisterLawnMowerEvent(ILawnMowerEvent* theLawnMowerEvent) = 0;
	/// <summary>
	/// 为每个小推车实例登记本 Mod 的附加数据大小。
	/// </summary>
	/// <param name="theExtraClassSize">为每个实例预留的字节数。</param>
	/// <remarks>通过 IExtraClass 访问对应实例的数据。</remarks>
	virtual void RegisterLawnMowerExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 登记小推车实例的存读档回调。
	/// </summary>
	/// <param name="theLawnMowerSave">负责写出、释放和恢复小推车附加数据的接口。</param>
	virtual void RegisterLawnMowerSave(ILawnMowerSave* theLawnMowerSave) = 0;

	/// <summary>
	/// 注册掉落物事件监听器。
	/// </summary>
	/// <param name="theCoinEvent">接收掉落物回调的监听器，由 Mod 保持有效。</param>
	virtual void RegisterCoinEvent(ICoinEvent* theCoinEvent) = 0;
	/// <summary>
	/// 为每个掉落物实例登记本 Mod 的附加数据大小。
	/// </summary>
	/// <param name="theExtraClassSize">为每个实例预留的字节数。</param>
	/// <remarks>通过 IExtraClass 访问对应实例的数据。</remarks>
	virtual void RegisterCoinExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 登记掉落物实例的存读档回调。
	/// </summary>
	/// <param name="theCoinSave">负责写出、释放和恢复掉落物附加数据的接口。</param>
	virtual void RegisterCoinSave(ICoinSave* theCoinSave) = 0;

private:
	/// <summary>
	/// 转发旧版图片背景注册调用。
	/// </summary>
	/// <param name="theImage">背景图片，使用期间须保持有效。</param>
	/// <param name="theOffsetX">图片左边缘相对场地原点的水平偏移，单位为像素。</param>
	/// <returns>分配的背景类型编号，失败返回 -1。</returns>
	/// <remarks>独立保留原虚表槽位，避免 MSVC 对同名虚函数重新排序。</remarks>
	virtual int RegisterNewBackgroundFromImage(Sexy::Image* theImage, int theOffsetX) = 0;

public:
	/// <summary>
	/// 注册僵尸事件监听器。
	/// </summary>
	/// <param name="theZombieEvent">接收僵尸回调的监听器，由 Mod 保持有效。</param>
	virtual void RegisterZombieEvent(IZombieEvent* theZombieEvent) = 0;
	/// <summary>
	/// 为每个僵尸实例登记本 Mod 的附加数据大小。
	/// </summary>
	/// <param name="theExtraClassSize">为每个实例预留的字节数。</param>
	/// <remarks>通过 IExtraClass 访问对应实例的数据。</remarks>
	virtual void RegisterZombieExtraClass(size_t theExtraClassSize) = 0;
	/// <summary>
	/// 登记僵尸实例的存读档回调。
	/// </summary>
	/// <param name="theZombieSave">负责写出、释放和恢复僵尸附加数据的接口。</param>
	virtual void RegisterZombieSave(IZombieSave* theZombieSave) = 0;
	/// <summary>
	/// 注册一种新小推车。
	/// </summary>
	/// <param name="theNewLawnMower">提供小推车定义和行为的接口实例。</param>
	/// <remarks>
	/// 使用 IModInformation::getNewLawnMowerStartType 查询本 Mod 的起始编号。从 Board::mLawnMowers 分配实例后调用带类型参数的 LawnMowerInitialize。
	/// </remarks>
	virtual void RegisterNewLawnMower(INewLawnMower* theNewLawnMower) = 0;
	/// <summary>
	/// 注册一种新掉落物。
	/// </summary>
	/// <param name="theNewCoin">提供掉落物定义和行为的接口实例。</param>
	/// <remarks>使用 IModInformation::getNewCoinStartType 查询本 Mod 的起始编号。可将新增类型直接传给 Board::AddCoin。</remarks>
	virtual void RegisterNewCoin(INewCoin* theNewCoin) = 0;
	/// <summary>
	/// 注册一种新场地物品。
	/// </summary>
	/// <param name="theNewGridItem">提供场地物品定义和行为的接口实例。</param>
	/// <remarks>
	/// 使用 IModInformation::getNewGridItemStartType 查询本 Mod 的起始编号。从 Board::mGridItems 分配实例后调用 GridItemInitialize。
	/// </remarks>
	virtual void RegisterNewGridItem(INewGridItem* theNewGridItem) = 0;

	/// <summary>
	/// 注册独立的小游戏关卡。
	/// </summary>
	/// <param name="theMiniGame">提供关卡定义和玩法回调的对象。</param>
	/// <returns>本次运行分配的 GameMode，注册失败返回 -1。</returns>
	/// <remarks>仅配置参数时只需实现 GetMiniGameDefinition。关卡使用的自定义背景应先注册。</remarks>
	virtual int RegisterNewMiniGame(INewMiniGame* theMiniGame) = 0;
	/// <summary>
	/// 查询指定场地当前运行的新增小游戏。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <returns>当前关卡的 GameMode。场地不匹配或当前为原版关卡时返回 -1。</returns>
	virtual int GetCurrentMiniGame(Board* theBoard) = 0;

	/// <summary>
	/// 注册可延迟加载图片并配置地形的背景。
	/// </summary>
	/// <param name="theNewBackground">提供背景、地图及绘制回调的对象。</param>
	/// <returns>本次运行分配的 BackgroundType，失败返回 -1。</returns>
	/// <remarks>请先注册背景再注册关卡。通过 IModInformation::getNewBackgroundStartType 查询本 Mod 的起始编号。</remarks>
	virtual int RegisterNewBackground(INewBackground* theNewBackground) = 0;

	/// <summary>
	/// 用已加载的图片注册背景。
	/// </summary>
	/// <param name="theImage">背景图片，使用期间须保持有效。</param>
	/// <param name="theOffsetX">图片左边缘相对场地原点的水平偏移，单位为像素。</param>
	/// <returns>分配的背景类型编号，失败返回 -1。</returns>
	/// <remarks>注册阶段结束后创建的是临时背景。续关时恢复关卡定义中的背景。</remarks>
	int RegisterNewBackground(Sexy::Image* theImage, int theOffsetX)
	{
		return RegisterNewBackgroundFromImage(theImage, theOffsetX);
	}

	/// <summary>
	/// 向指定界面注册控件工厂。
	/// </summary>
	/// <param name="theScreen">控件所在的界面或前景层。</param>
	/// <param name="theExtension">创建控件的工厂，由 Mod 持有至游戏退出。</param>
	/// <returns>成功登记工厂时返回 true。</returns>
	/// <remarks>同一界面可登记多个工厂。每次打开界面时分别请求创建控件。</remarks>
	virtual bool RegisterNewUI(UIScreen theScreen, IUIExtension* theExtension) = 0;

private:
	/// <summary>
	/// 通过旧版虚表入口登记无标识的音乐。
	/// </summary>
	/// <param name="filename">相对于资源目录的音频文件路径。</param>
	/// <param name="loop">是否循环播放。</param>
	/// <param name="offset">音乐的起始偏移，0 表示从头播放。</param>
	/// <returns>可供原版 Music 使用的 MusicTune，失败返回 MUSIC_TUNE_NONE。</returns>
	/// <remarks>在 ModInit 中登记。游戏加载音频资源后可播放该曲目。</remarks>
	virtual MusicTune RegisterNewMusicFile(const char* filename, bool loop, int offset)
	{ return RegisterNewMusicType(nullptr, filename, loop, offset); }
	/// <summary>
	/// 通过旧版虚表入口登记无标识的普通音效。
	/// </summary>
	/// <param name="filename">相对于资源目录的音频文件路径。</param>
	/// <param name="soundId">接收 PlaySample 编号的变量，必须保留到资源释放。</param>
	/// <returns>登记请求成功返回 true，实际音效编号稍后回填。</returns>
	/// <remarks>在 ModInit 中登记。音效源按需扩容，加载失败或释放后编号为 -1。</remarks>
	virtual bool RegisterNewSoundFile(const char* filename, int& soundId)
	{ return RegisterNewSoundType(nullptr, filename, soundId); }
	/// <summary>
	/// 通过旧版虚表入口登记无标识的组合音效。
	/// </summary>
	/// <param name="params">要复制的 FoleyParams。mSfxID 所指向的音效编号变量须长期有效。</param>
	/// <returns>自动分配的 FoleyType，失败返回 FOLEY_NONE。</returns>
	/// <remarks>在 ModInit 中登记。通过 LawnApp 或 TodFoley 的成员函数播放、变调、停止和查询。</remarks>
	virtual FoleyType RegisterNewFoleyParams(const FoleyParams& params)
	{ return RegisterNewFoleyType(nullptr, params); }

public:
	/// <summary>
	/// 登记音乐。
	/// </summary>
	/// <param name="theFilename">相对于资源目录的音频文件路径。</param>
	/// <param name="theLoop">是否循环播放。</param>
	/// <param name="theOffset">音乐的起始偏移，0 表示从头播放。</param>
	/// <param name="theTypeId">可选的本地类型标识，在本 Mod 的同类对象中保持唯一。</param>
	/// <returns>可供原版 Music 使用的 MusicTune，失败返回 MUSIC_TUNE_NONE。</returns>
	/// <remarks>在 ModInit 中登记。游戏加载音频资源后可播放该曲目。</remarks>
	MusicTune RegisterNewMusic(const char* theFilename, bool theLoop = true, int theOffset = 0, const char* theTypeId = nullptr)
	{
		if (GetVTableVersion() >= 9) return RegisterNewMusicType(theTypeId, theFilename, theLoop, theOffset);
		return theTypeId ? (MusicTune)-1 : RegisterNewMusicFile(theFilename, theLoop, theOffset);
	}

	/// <summary>
	/// 登记普通音效。
	/// </summary>
	/// <param name="theFilename">相对于资源目录的音频文件路径。</param>
	/// <param name="theSoundId">接收 PlaySample 编号的变量，必须保留到资源释放。</param>
	/// <param name="theTypeId">可选的本地类型标识，在本 Mod 的同类对象中保持唯一。</param>
	/// <returns>登记请求成功返回 true，实际音效编号稍后回填。</returns>
	/// <remarks>在 ModInit 中登记。音效源按需扩容，加载失败或释放后编号为 -1。</remarks>
	bool RegisterNewSound(const char* theFilename, int& theSoundId, const char* theTypeId = nullptr)
	{
		if (GetVTableVersion() >= 9) return RegisterNewSoundType(theTypeId, theFilename, theSoundId);
		return !theTypeId && RegisterNewSoundFile(theFilename, theSoundId);
	}

	/// <summary>
	/// 登记组合音效。
	/// </summary>
	/// <param name="theParams">要复制的 FoleyParams。mSfxID 所指向的音效编号变量须长期有效。</param>
	/// <param name="theTypeId">可选的本地类型标识，在本 Mod 的同类对象中保持唯一。</param>
	/// <returns>自动分配的 FoleyType，失败返回 FOLEY_NONE。</returns>
	/// <remarks>在 ModInit 中登记。通过 LawnApp 或 TodFoley 的成员函数播放、变调、停止和查询。</remarks>
	FoleyType RegisterNewFoley(const FoleyParams& theParams, const char* theTypeId = nullptr)
	{
		if (GetVTableVersion() >= 9) return RegisterNewFoleyType(theTypeId, theParams);
		return theTypeId ? (FoleyType)-1 : RegisterNewFoleyParams(theParams);
	}

	/// <summary>
	/// 注册可在关卡中拿起的光标工具。
	/// </summary>
	/// <param name="theCursor">定义工具外观、操作和取消行为的接口。</param>
	/// <returns>从 NUM_CURSOR_TYPES 起分配的类型，失败返回 CURSOR_TYPE_INVALID。</returns>
	virtual CursorType RegisterNewCursor(INewCursor* theCursor) = 0;
	/// <summary>
	/// 在主线程切换当前场地的光标工具。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theType">已注册的光标类型，传 CURSOR_TYPE_NORMAL 放下工具。</param>
	/// <returns>成功切换或放下工具时返回 true。</returns>
	/// <remarks>切换前会先归还当前拿起的卡片。</remarks>
	virtual bool SetCursorType(Board* theBoard, CursorType theType) = 0;

	/// <summary>
	/// 按资源 ID 登记字体。
	/// </summary>
	/// <param name="theFontId">资源清单中的字体标识。</param>
	/// <param name="theFont">持久保存接收结果的指针变量。加载失败或释放后为 nullptr。</param>
	/// <returns>登记成功返回 true，字体创建结果在资源加载时回填。</returns>
	/// <remarks>在 ModInit 中登记。字体由框架或游戏资源管理器管理，Mod 不应释放它。</remarks>
	virtual bool RegisterNewFont(const char* theFontId, Sexy::Font*& theFont) = 0;
	/// <summary>
	/// 按描述文件登记 ImageFont 字体。
	/// </summary>
	/// <param name="theFilename">1051 字体描述文件路径，引用图片相对于该文件所在目录加载。</param>
	/// <param name="theFont">持久保存接收结果的指针变量。加载失败或释放后为 nullptr。</param>
	/// <returns>登记成功返回 true，字体创建结果在资源加载时回填。</returns>
	/// <remarks>在 ModInit 中登记。字体由框架或游戏资源管理器管理，Mod 不应释放它。</remarks>
	virtual bool RegisterNewFontFromFilename(const char* theFilename, Sexy::Font*& theFont) = 0;
	/// <summary>
	/// 登记系统字体。
	/// </summary>
	/// <param name="theFace">系统字体名称。</param>
	/// <param name="theFont">持久保存接收结果的指针变量。加载失败或释放后为 nullptr。</param>
	/// <param name="theSettings">字号及字形设置。</param>
	/// <returns>登记成功返回 true，字体创建结果在资源加载时回填。</returns>
	/// <remarks>在 ModInit 中登记。字体由框架或游戏资源管理器管理，Mod 不应释放它。</remarks>
	virtual bool RegisterNewSysFont(const char* theFace, Sexy::Font*& theFont, const SysFontSettings& theSettings = {}) = 0;
	/// <summary>
	/// 通过工厂登记自定义字体。
	/// </summary>
	/// <param name="theFactory">创建字体的工厂，须在加载资源时仍然有效。</param>
	/// <param name="theFont">持久保存接收结果的指针变量。加载失败或释放后为 nullptr。</param>
	/// <returns>登记成功返回 true，字体创建结果在资源加载时回填。</returns>
	/// <remarks>在 ModInit 中登记。字体由框架或游戏资源管理器管理，Mod 不应释放它。</remarks>
	virtual bool RegisterNewCustomFont(INewFont* theFactory, Sexy::Font*& theFont) = 0;

	/// <summary>
	/// 监听 Mod 的加载、资源就绪、配置变更和退出。
	/// </summary>
	/// <param name="theEvent">生命周期回调对象。</param>
	/// <returns>成功登记返回 true。</returns>
	virtual bool RegisterModEvent(IModEvent* theEvent) = 0;
	/// <summary>
	/// 监听所有关卡的场地事件。
	/// </summary>
	/// <param name="theEvent">全局场地监听器。</param>
	/// <param name="thePriority">回调的执行优先级。</param>
	/// <returns>成功登记返回 true。</returns>
	/// <remarks>同样适用于冒险、生存、解谜和原版小游戏。</remarks>
	virtual bool RegisterBoardEvent(IBoardEvent* theEvent, EventPriority thePriority = EventPriority::Normal) = 0;
	/// <summary>
	/// 在生成掉落物之前调整僵尸掉落列表。
	/// </summary>
	/// <param name="theModifier">检查或改写掉落结果的接口。</param>
	/// <param name="thePriority">回调的执行优先级。</param>
	/// <returns>成功登记返回 true。</returns>
	virtual bool RegisterLootModifier(ILootModifier* theModifier, EventPriority thePriority = EventPriority::Normal) = 0;
	/// <summary>
	/// 调整已登记的对象事件监听器的执行顺序。
	/// </summary>
	/// <param name="theEvent">本 Mod 已登记的植物、子弹、僵尸、动画、小推车、掉落物或场地物品监听器。</param>
	/// <param name="thePriority">回调的执行优先级。</param>
	/// <returns>成功设置返回 true。</returns>
	/// <remarks>不会调整对象自身回调的执行顺序。</remarks>
	virtual bool SetEventPriority(ModInterface* theEvent, EventPriority thePriority) = 0;
	/// <summary>
	/// 为原版和新增关卡登记独立的场地存档项。
	/// </summary>
	/// <param name="theName">本 Mod 内唯一且跨版本保持稳定的存档项名称。</param>
	/// <param name="theVersion">此存档项的格式版本号，从 1 开始。</param>
	/// <param name="theSave">写入及恢复场地数据的回调。</param>
	/// <returns>成功登记返回 true。</returns>
	virtual bool RegisterBoardSave(const char* theName, int theVersion, IBoardSave* theSave) = 0;

	/// <summary>
	/// 为改名的对象保留旧标识的映射。
	/// </summary>
	/// <param name="theKind">要查询的对象类别。</param>
	/// <param name="theOldId">原本地标识，不含 ModId。</param>
	/// <param name="theNewId">新的本地标识，不含 ModId。</param>
	/// <returns>成功登记别名返回 true。</returns>
	virtual bool RegisterTypeAlias(ModType theKind, const char* theOldId, const char* theNewId) = 0;
	/// <summary>
	/// 向指定类别的标签加入类型或另一个标签。
	/// </summary>
	/// <param name="theKind">要查询的对象类别。</param>
	/// <param name="theTag">标签短名或 ModId:名称。</param>
	/// <param name="theEntry">成员短名或全名，前缀 ? 表示可选，# 表示标签，?# 表示可选标签。</param>
	/// <returns>成功登记成员返回 true。</returns>
	virtual bool RegisterTag(ModType theKind, const char* theTag, const char* theEntry) = 0;
	/// <summary>
	/// 向其他 Mod 公开一个版本化接口。
	/// </summary>
	/// <param name="theName">当前 Mod 的接口名，可使用短名。</param>
	/// <param name="theInterface">由当前 Mod 持有的接口实现。</param>
	/// <returns>成功发布返回 true。</returns>
	virtual bool RegisterModInterface(const char* theName, ModInterface* theInterface) = 0;
	/// <summary>
	/// 登记按对象查询附加功能的提供者。
	/// </summary>
	/// <param name="theTarget">支持查询此功能的对象类别。</param>
	/// <param name="theName">附加功能的短名或完整名称。</param>
	/// <param name="theProvider">按目标对象提供对应接口的实现。</param>
	/// <returns>成功登记返回 true。</returns>
	virtual bool RegisterCapability(CapabilityTarget theTarget, const char* theName, ICapabilityProvider* theProvider) = 0;
	/// <summary>
	/// 向指定 Mod 发送一条启动消息。
	/// </summary>
	/// <param name="theModId">接收消息的已加载 Mod 的标识。</param>
	/// <param name="theKey">接收方识别消息的本地名称。</param>
	/// <param name="theData">要复制的消息内容，长度为 0 时可为空。</param>
	/// <param name="theSize">消息字节数，单条最多 65536 字节。</param>
	/// <returns>成功加入投递队列返回 true。</returns>
	/// <remarks>在 ModInit 或 AfterRegistration 期间发送。所有 Mod 完成 AfterRegistration 后按发送顺序投递。</remarks>
	virtual bool SendModMessage(const char* theModId, const char* theKey, const void* theData, int theSize) = 0;
	/// <summary>
	/// 向当前 Mod 发送一条启动消息。
	/// </summary>
	/// <param name="theKey">接收方识别消息的本地名称。</param>
	/// <param name="theData">要复制的消息内容，长度为 0 时可为空。</param>
	/// <param name="theSize">消息字节数，单条最多 65536 字节。</param>
	/// <returns>成功加入投递队列返回 true。</returns>
	/// <remarks>在 ModInit 或 AfterRegistration 期间发送。所有 Mod 完成 AfterRegistration 后按发送顺序投递。</remarks>
	bool SendModMessage(const char* theKey, const void* theData, int theSize)
	{
		auto aInfo = getIModInformation();
		const char* aModId = aInfo ? aInfo->getModId() : nullptr;
		return aModId && SendModMessage(aModId, theKey, theData, theSize);
	}

	/// <summary>
	/// 在本 Mod 的 FudimoConfig.ini 中登记布尔值配置项。
	/// </summary>
	/// <param name="theName">本 Mod 的配置键名。</param>
	/// <param name="theValue">长期有效的接收变量，初始值作为默认值。</param>
	/// <param name="theDescription">可选的单行说明，生成默认配置时写入文件，供启动器显示。</param>
	/// <returns>配置项登记成功返回 true。</returns>
	/// <remarks>框架保存接收变量的地址，重载成功时写入新值。已有配置文件不会因登记而重写。</remarks>
	virtual bool RegisterConfigBool(const char* theName, bool& theValue, const char* theDescription = nullptr) = 0;
	/// <summary>
	/// 在本 Mod 的 FudimoConfig.ini 中登记整数配置项。
	/// </summary>
	/// <param name="theName">本 Mod 的配置键名。</param>
	/// <param name="theValue">长期有效的接收变量，初始值作为默认值，必须在给定范围内。</param>
	/// <param name="theMin">允许的最小值，包含此值。</param>
	/// <param name="theMax">允许的最大值，包含此值。</param>
	/// <param name="theDescription">可选的单行说明，生成默认配置时写入文件，供启动器显示。</param>
	/// <returns>配置项登记成功返回 true。</returns>
	/// <remarks>框架保存接收变量的地址，重载成功时写入新值。已有配置文件不会因登记而重写。</remarks>
	virtual bool RegisterConfigInt(const char* theName, int& theValue, int theMin, int theMax, const char* theDescription = nullptr) = 0;
	/// <summary>
	/// 在本 Mod 的 FudimoConfig.ini 中登记浮点数配置项。
	/// </summary>
	/// <param name="theName">本 Mod 的配置键名。</param>
	/// <param name="theValue">长期有效的接收变量，初始值作为默认值，必须在给定范围内。</param>
	/// <param name="theMin">允许的最小值，包含此值。</param>
	/// <param name="theMax">允许的最大值，包含此值。</param>
	/// <param name="theDescription">可选的单行说明，生成默认配置时写入文件，供启动器显示。</param>
	/// <returns>配置项登记成功返回 true。</returns>
	/// <remarks>框架保存接收变量的地址，重载成功时写入新值。已有配置文件不会因登记而重写。</remarks>
	virtual bool RegisterConfigFloat(const char* theName, float& theValue, float theMin, float theMax, const char* theDescription = nullptr) = 0;
	/// <summary>
	/// 在本 Mod 的 FudimoConfig.ini 中登记字符串配置项。
	/// </summary>
	/// <param name="theName">本 Mod 的配置键名。</param>
	/// <param name="theBuffer">以空字符结尾的可写缓冲区，初始内容为默认值。</param>
	/// <param name="theCapacity">缓冲区总容量，单位为字节，包含结尾的空字符。</param>
	/// <param name="theDescription">可选的单行说明，生成默认配置时写入文件，供启动器显示。</param>
	/// <returns>配置项登记成功返回 true。</returns>
	/// <remarks>框架保存接收变量的地址，重载成功时写入新值。已有配置文件不会因登记而重写。</remarks>
	virtual bool RegisterConfigString(const char* theName, char* theBuffer, int theCapacity, const char* theDescription = nullptr) = 0;
	/// <summary>
	/// 登记可在关卡中使用的按键和配置项。
	/// </summary>
	/// <param name="theName">本 Mod 的按键名称。</param>
	/// <param name="theDefaultKey">默认虚拟键码，取值 0 至 255。</param>
	/// <param name="theBinding">实际处理按键的回调。</param>
	/// <param name="thePriority">回调的执行优先级。</param>
	/// <param name="theDescription">可选的单行说明，生成默认配置时写入文件，供启动器显示。</param>
	/// <returns>按键及配置项同时登记成功返回 true。</returns>
	virtual bool RegisterKeyBinding(const char* theName, int theDefaultKey, IKeyBinding* theBinding, EventPriority thePriority = EventPriority::Normal, const char* theDescription = nullptr) = 0;
	/// <summary>
	/// 在游戏主线程重新读取已加载 Mod 的配置。
	/// </summary>
	/// <returns>所有配置通过校验并应用后返回 true，失败时保留原值。</returns>
	virtual bool ReloadModConfig() = 0;

	/// <summary>
	/// 登记按玩家保存的跨关卡数据。
	/// </summary>
	/// <param name="theName">本 Mod 内唯一且跨版本保持稳定的存档项名称。</param>
	/// <param name="theVersion">此存档项的格式版本号，从 1 开始。</param>
	/// <param name="theSave">写入及恢复玩家进度的回调。</param>
	/// <returns>成功登记返回 true。</returns>
	virtual bool RegisterPlayerSave(const char* theName, int theVersion, IPlayerSave* theSave) = 0;

	/// <summary>
	/// 向共享注册表添加一项具名接口。
	/// </summary>
	/// <param name="theGroup">组的短名或 ModId:组名。</param>
	/// <param name="theName">条目的本地名称，框架补上提供方的 ModId。</param>
	/// <param name="theEntry">由提供方持有的条目实例。</param>
	/// <returns>成功添加返回 true。</returns>
	virtual bool RegisterModEntry(const char* theGroup, const char* theName, ModInterface* theEntry) = 0;
	/// <summary>
	/// 按名称订阅可取消的自定义事件。
	/// </summary>
	/// <param name="theName">事件短名或 ModId:名称。</param>
	/// <param name="theEvent">同步接收事件的监听器。</param>
	/// <param name="theMinVersion">监听器要求的事件数据最低版本。</param>
	/// <param name="thePriority">回调的执行优先级。</param>
	/// <returns>成功订阅返回 true。</returns>
	virtual bool RegisterCustomEvent(const char* theName, ICustomEvent* theEvent, int theMinVersion = 1, EventPriority thePriority = EventPriority::Normal) = 0;
	/// <summary>
	/// 在游戏主线程同步分发一次自定义事件。
	/// </summary>
	/// <param name="theName">事件短名或 ModId:名称。</param>
	/// <param name="theData">由发布方持有的事件数据，仅在本次分发期间使用。</param>
	/// <returns>Continue 表示继续，Cancelled 表示请求取消，无效参数、非主线程或同名递归发布返回 Invalid。</returns>
	virtual ModEventResult PostCustomEvent(const char* theName, ModInterface* theData) = 0;
	/// <summary>
	/// 登记一次性读取数据包自定义段的回调。
	/// </summary>
	/// <param name="theName">本地段名，数据包以 [ModId:段名] 引用。</param>
	/// <param name="theReader">解析该段的对象。</param>
	/// <returns>成功登记返回 true。</returns>
	/// <remarks>若需要在游戏中重新读取此段，请使用 RegisterReloadableDataSection。</remarks>
	virtual bool RegisterDataSection(const char* theName, IModDataReader* theReader) = 0;
	/// <summary>
	/// 在主线程重读已加载的 data\Fudimo.ini。
	/// </summary>
	/// <returns>所有可重载数据校验并提交后返回 true，失败时保留原值。</returns>
	/// <remarks>重载定义表数值、掉落规则和已注册的可重载段，不重新分配类型编号。</remarks>
	virtual bool ReloadModData() = 0;
	/// <summary>
	/// 监听原版植物、新增植物和特殊卡牌的卡片事件。
	/// </summary>
	/// <param name="theEvent">接收卡片事件的监听器。</param>
	/// <param name="thePriority">回调的执行优先级。</param>
	/// <returns>成功登记返回 true。</returns>
	virtual bool RegisterSeedPacketEvent(ISeedPacketEvent* theEvent, EventPriority thePriority = EventPriority::Normal) = 0;

	/// <summary>
	/// 注册粒子效果。
	/// </summary>
	/// <param name="theParticle">定义粒子效果的接口实例。</param>
	/// <returns>分配的 ParticleEffect 编号，失败返回 PARTICLE_NONE。</returns>
	/// <remarks>使用粒子文件或以原版效果为基础创建定义。</remarks>
	virtual ParticleEffect RegisterNewParticle(INewParticle* theParticle) = 0;
	/// <summary>
	/// 注册拖尾效果。
	/// </summary>
	/// <param name="theTrail">定义拖尾效果的接口实例。</param>
	/// <returns>分配的 TrailType 编号，失败返回 TRAIL_NONE。</returns>
	/// <remarks>使用拖尾文件或复用原版拖尾定义。</remarks>
	virtual TrailType RegisterNewTrail(INewTrail* theTrail) = 0;

	/// <summary>
	/// 注册地块类型。
	/// </summary>
	/// <param name="theSquare">定义地块类型的接口实例。</param>
	/// <returns>分配的 GridSquareType 编号，失败返回 -1。</returns>
	/// <remarks>可写入 MiniGameTile::mGround 或 Board::mGridSquareType。</remarks>
	virtual GridSquareType RegisterNewGridSquare(INewGridSquare* theSquare) = 0;
	/// <summary>
	/// 注册种植行类型。
	/// </summary>
	/// <param name="theRow">定义种植行类型的接口实例。</param>
	/// <returns>分配的 PlantRowType 编号，失败返回 -1。</returns>
	/// <remarks>可用于地图的 mPlantRows 或场地中的行类型。</remarks>
	virtual PlantRowType RegisterNewPlantRow(INewPlantRow* theRow) = 0;

	/// <summary>
	/// 注册商店页。
	/// </summary>
	/// <param name="thePage">定义商店页的接口实例。</param>
	/// <returns>分配的 StorePages 编号，失败返回 -1。</returns>
	/// <remarks>注册商品时可以指定返回的页号。</remarks>
	virtual StorePages RegisterNewStorePage(INewStorePage* thePage) = 0;
	/// <summary>
	/// 在商店中注册商品。
	/// </summary>
	/// <param name="theItem">定义商品价格、购买条件和购买行为的接口。</param>
	/// <param name="thePage">目标商店页，默认自动分页。</param>
	/// <param name="theSpot">页内位置，指定时取 0 至 7，默认自动分配。</param>
	/// <returns>分配的 StoreItem 编号，失败返回 -1。</returns>
	virtual StoreItem RegisterNewStoreItem(INewStoreItem* theItem, StorePages thePage = (StorePages)-1, int theSpot = -1) = 0;

	/// <summary>
	/// 注册有独立更新和绘制逻辑的场上对象。
	/// </summary>
	/// <param name="theObject">对象类型的行为接口。</param>
	/// <param name="theSave">可选的附加数据存读档接口。</param>
	/// <param name="theSaveVersion">附加数据格式版本，默认值为 1。</param>
	/// <returns>分配的对象类型，失败返回 OBJECT_TYPE_NONE。</returns>
	/// <remarks>框架自动保存 ModGameObject 的基本字段。</remarks>
	virtual GameObjectType RegisterNewGameObject(INewGameObject* theObject, IObjectSave<ModGameObject>* theSave = nullptr, int theSaveVersion = 1) = 0;

	/// <summary>
	/// 注册禅境花园。
	/// </summary>
	/// <param name="theGarden">定义禅境花园的接口实例。</param>
	/// <returns>分配的 GardenType 编号，失败返回 -1。</returns>
	/// <remarks>使用原版花园切换按钮，盆栽的 mWhichZenGarden 可使用此编号。</remarks>
	virtual GardenType RegisterNewZenGarden(INewZenGarden* theGarden) = 0;

	/// <summary>
	/// 注册消息样式。
	/// </summary>
	/// <param name="theStyle">定义消息样式的接口实例。</param>
	/// <returns>分配的 MessageStyle 编号，失败返回 MESSAGE_STYLE_OFF。</returns>
	/// <remarks>可供关卡提示及消息绘制使用。</remarks>
	virtual MessageStyle RegisterNewMessageStyle(INewMessageStyle* theStyle) = 0;
	/// <summary>
	/// 注册关卡提示。
	/// </summary>
	/// <param name="theAdvice">定义关卡提示的接口实例。</param>
	/// <returns>分配的 AdviceType 编号，失败返回 ADVICE_NONE。</returns>
	/// <remarks>可按提示类型控制文本、样式与显示条件。</remarks>
	virtual AdviceType RegisterNewAdvice(INewAdvice* theAdvice) = 0;

	/// <summary>
	/// 注册僵尸头盔。
	/// </summary>
	/// <param name="theHelm">定义僵尸头盔的接口实例。</param>
	/// <returns>分配的 HelmType 编号，失败返回 HELMTYPE_NONE。</returns>
	/// <remarks>使用僵尸的头盔耐久字段。</remarks>
	virtual HelmType RegisterNewHelm(INewHelm* theHelm) = 0;
	/// <summary>
	/// 注册僵尸护盾。
	/// </summary>
	/// <param name="theShield">定义僵尸护盾的接口实例。</param>
	/// <returns>分配的 ShieldType 编号，失败返回 SHIELDTYPE_NONE。</returns>
	/// <remarks>使用僵尸的护盾耐久字段。</remarks>
	virtual ShieldType RegisterNewShield(INewShield* theShield) = 0;
	/// <summary>
	/// 注册磁力菇吸附物。
	/// </summary>
	/// <param name="theItem">定义磁力菇吸附物的接口实例。</param>
	/// <returns>分配的 MagnetItemType 编号，失败返回 MAGNET_ITEM_NONE。</returns>
	/// <remarks>装备被吸走时可指定此类型。</remarks>
	virtual MagnetItemType RegisterNewMagnetItem(INewMagnetItem* theItem) = 0;

	/// <summary>
	/// 注册子弹弹道。
	/// </summary>
	/// <param name="theMotion">定义子弹弹道的接口实例。</param>
	/// <returns>分配的 ProjectileMotion 编号，失败返回 -1。</returns>
	/// <remarks>用于子弹的运动更新。</remarks>
	virtual ProjectileMotion RegisterNewProjectileMotion(INewProjectileMotion* theMotion) = 0;
	/// <summary>
	/// 注册掉落物运动方式。
	/// </summary>
	/// <param name="theMotion">定义掉落物运动方式的接口实例。</param>
	/// <returns>分配的 CoinMotion 编号，失败返回 -1。</returns>
	/// <remarks>创建掉落物时可将此值作为 CoinMotion 传入。</remarks>
	virtual CoinMotion RegisterNewCoinMotion(INewCoinMotion* theMotion) = 0;

	/// <summary>
	/// 注册可附着的效果。
	/// </summary>
	/// <param name="theEffect">定义可附着的效果的接口实例。</param>
	/// <returns>分配的 EffectType 编号，失败返回 -1。</returns>
	/// <remarks>可放入原版附件的效果槽。</remarks>
	virtual EffectType RegisterNewAttachEffect(INewAttachEffect* theEffect) = 0;

	/// <summary>
	/// 注册图像滤镜。
	/// </summary>
	/// <param name="theFilter">定义图像滤镜的接口实例。</param>
	/// <returns>分配的 FilterEffect 编号，失败返回 FILTER_EFFECT_NONE。</returns>
	/// <remarks>用于图像的滤镜处理。</remarks>
	virtual FilterEffect RegisterNewFilterEffect(INewFilterEffect* theFilter) = 0;
	/// <summary>
	/// 注册植物外观。
	/// </summary>
	/// <param name="theVariation">定义植物外观的接口实例。</param>
	/// <returns>分配的 DrawVariation 编号，失败返回 -1。</returns>
	/// <remarks>用于植物绘制和缓存帧选择。</remarks>
	virtual DrawVariation RegisterNewDrawVariation(INewDrawVariation* theVariation) = 0;

	/// <summary>
	/// 注册罐子内容。
	/// </summary>
	/// <param name="thePot">定义罐子内容的接口实例。</param>
	/// <returns>分配的 ScaryPotType 编号，失败返回 SCARYPOT_NONE。</returns>
	/// <remarks>用于砸罐子关卡。</remarks>
	virtual ScaryPotType RegisterNewScaryPot(INewScaryPot* thePot) = 0;

	/// <summary>
	/// 注册盆栽需求。
	/// </summary>
	/// <param name="theNeed">定义盆栽需求的接口实例。</param>
	/// <returns>分配的 PottedPlantNeed 编号，失败返回 PLANTNEED_NONE。</returns>
	/// <remarks>用于禅境花园中的盆栽。</remarks>
	virtual PottedPlantNeed RegisterNewPottedPlantNeed(INewPottedPlantNeed* theNeed) = 0;

	/// <summary>
	/// 注册图鉴页。
	/// </summary>
	/// <param name="thePage">定义图鉴页的接口实例。</param>
	/// <returns>分配的 AlmanacPage 编号，失败返回 -1。</returns>
	/// <remarks>通过原版图鉴界面切换到此页。</remarks>
	virtual AlmanacPage RegisterNewAlmanacPage(INewAlmanacPage* thePage) = 0;
	/// <summary>
	/// 注册奖励界面。
	/// </summary>
	/// <param name="theScreen">定义奖励界面的接口实例。</param>
	/// <returns>分配的 AwardType 编号，失败返回 -1。</returns>
	/// <remarks>通过原版奖励界面入口打开。</remarks>
	virtual AwardType RegisterNewAwardScreen(INewAwardScreen* theScreen) = 0;
	/// <summary>
	/// 注册对话框。
	/// </summary>
	/// <param name="theDialog">定义对话框的接口实例。</param>
	/// <returns>分配的 Dialogs 编号，失败返回 -1。</returns>
	/// <remarks>通过原版对话框入口打开。</remarks>
	virtual Dialogs RegisterNewDialog(INewDialog* theDialog) = 0;

	/// <summary>
	/// 注册独立选关页。
	/// </summary>
	/// <param name="thePage">定义独立选关页的接口实例。</param>
	/// <returns>分配的 ChallengePage 编号，失败返回 -1。</returns>
	/// <remarks>小游戏定义可以指定此页。</remarks>
	virtual ChallengePage RegisterNewChallengePage(INewChallengePage* thePage) = 0;

	/// <summary>
	/// 注册粒子发射器类型。
	/// </summary>
	/// <param name="theEmitter">定义粒子发射器类型的接口实例。</param>
	/// <returns>分配的 EmitterType 编号，失败返回 -1。</returns>
	/// <remarks>用于决定粒子的发射位置。</remarks>
	virtual EmitterType RegisterNewEmitter(INewEmitter* theEmitter) = 0;
	/// <summary>
	/// 注册粒子场类型。
	/// </summary>
	/// <param name="theField">定义粒子场类型的接口实例。</param>
	/// <returns>分配的 ParticleFieldType 编号，失败返回 -1。</returns>
	/// <remarks>用于粒子场更新。</remarks>
	virtual ParticleFieldType RegisterNewParticleField(INewParticleField* theField) = 0;
	/// <summary>
	/// 注册插值曲线。
	/// </summary>
	/// <param name="theCurve">定义插值曲线的接口实例。</param>
	/// <returns>分配的 TodCurves 编号，失败返回 -1。</returns>
	/// <remarks>用于计算曲线上的插值。</remarks>
	virtual TodCurves RegisterNewCurve(INewCurve* theCurve) = 0;

	/// <summary>
	/// 注册可供游戏文本系统查询的本地化字符串。
	/// </summary>
	/// <param name="theName">本 Mod 内的文本名，省略 ModId。</param>
	/// <param name="theText">缺少译文时使用的默认文本，登记时复制。</param>
	/// <returns>可直接使用的 [MODID:NAME] 标记，失败返回 nullptr。</returns>
	/// <remarks>LawnStrings.txt 中的同名译文优先。</remarks>
	virtual const char* RegisterNewLawnString(const char* theName, const char* theText) = 0;
	/// <summary>
	/// 登记游戏富文本使用的格式标记。
	/// </summary>
	/// <param name="theFormat">带本地格式名的样式定义。mNewFont 非空时须指向长期有效的字体指针变量。</param>
	/// <returns>可嵌入文本的 {MODID:NAME} 标记，失败返回 nullptr。</returns>
	/// <remarks>框架复制格式名。只有支持格式标记的绘制函数会解析此标记。</remarks>
	virtual const char* RegisterNewStringFormat(const TodStringListFormat& theFormat) = 0;

	/// <summary>
	/// 注册花园工具。
	/// </summary>
	/// <param name="theTool">定义花园工具的接口实例。</param>
	/// <returns>分配的 GridItemState 编号，失败返回 -1。</returns>
	/// <remarks>可用 ZenGarden::UseZenTool 创建。</remarks>
	virtual GridItemState RegisterNewZenTool(INewZenTool* theTool) = 0;

	/// <summary>
	/// 在主菜单和关卡中登记连续按键口令。
	/// </summary>
	/// <param name="theCheck">定义按键序列及命中行为的接口。</param>
	/// <returns>登记成功返回 true，口令重复时返回 false。</returns>
	virtual bool RegisterNewTypingCheck(INewTypingCheck* theCheck) = 0;

	/// <summary>
	/// 注册种植限制及拒绝提示。
	/// </summary>
	/// <param name="theReason">定义种植限制及拒绝提示的接口实例。</param>
	/// <returns>分配的 PlantingReason 编号，失败返回 -1。</returns>
	/// <remarks>供种植判定返回具体拒绝原因。</remarks>
	virtual PlantingReason RegisterNewPlantingReason(INewPlantingReason* theReason) = 0;

	/// <summary>
	/// 注册水面效果。
	/// </summary>
	/// <param name="thePool">定义水面效果的接口实例。</param>
	/// <returns>分配的 PoolEffectType 编号，失败返回 -1。</returns>
	/// <remarks>调用 Board::SetPoolEffectType 启用。</remarks>
	virtual PoolEffectType RegisterNewPoolEffect(INewPoolEffect* thePool) = 0;
	/// <summary>
	/// 注册过场动画。
	/// </summary>
	/// <param name="theScene">定义过场动画的接口实例。</param>
	/// <returns>分配的 CutSceneType 编号，失败返回 -1。</returns>
	/// <remarks>调用 Board::SetCutSceneType 启用。</remarks>
	virtual CutSceneType RegisterNewCutScene(INewCutScene* theScene) = 0;

	/// <summary>
	/// 注册独立全屏界面。
	/// </summary>
	/// <param name="theScene">定义独立全屏界面的接口实例。</param>
	/// <returns>分配的 GameScenes 编号，失败返回 -1。</returns>
	/// <remarks>调用 LawnApp::ShowGameScene 打开。</remarks>
	virtual GameScenes RegisterNewGameScene(INewGameScene* theScene) = 0;

	/// <summary>
	/// 注册场地绘制项。
	/// </summary>
	/// <param name="theItem">定义场地绘制项的接口实例。</param>
	/// <returns>分配的 RenderObjectType 编号，失败返回 -1。</returns>
	/// <remarks>用于将自定义内容加入场地绘制队列。</remarks>
	virtual RenderObjectType RegisterNewRenderItem(INewRenderItem* theItem) = 0;

private:
	/// <summary>
	/// 登记可按标识查询的音乐。
	/// </summary>
	/// <param name="typeId">可选的本地类型标识，在本 Mod 的同类对象中保持唯一。</param>
	/// <param name="filename">相对于资源目录的音频文件路径。</param>
	/// <param name="loop">是否循环播放。</param>
	/// <param name="offset">音乐的起始偏移，0 表示从头播放。</param>
	/// <returns>可供原版 Music 使用的 MusicTune，失败返回 MUSIC_TUNE_NONE。</returns>
	/// <remarks>在 ModInit 中登记。游戏加载音频资源后可播放该曲目。</remarks>
	virtual MusicTune RegisterNewMusicType(const char* typeId, const char* filename, bool loop, int offset) = 0;
	/// <summary>
	/// 登记可按标识查询的组合音效。
	/// </summary>
	/// <param name="typeId">可选的本地类型标识，在本 Mod 的同类对象中保持唯一。</param>
	/// <param name="params">要复制的 FoleyParams。mSfxID 所指向的音效编号变量须长期有效。</param>
	/// <returns>自动分配的 FoleyType，失败返回 FOLEY_NONE。</returns>
	/// <remarks>在 ModInit 中登记。通过 LawnApp 或 TodFoley 的成员函数播放、变调、停止和查询。</remarks>
	virtual FoleyType RegisterNewFoleyType(const char* typeId, const FoleyParams& params) = 0;
	/// <summary>
	/// 登记可按标识查询的普通音效。
	/// </summary>
	/// <param name="typeId">可选的本地类型标识，在本 Mod 的同类对象中保持唯一。</param>
	/// <param name="filename">相对于资源目录的音频文件路径。</param>
	/// <param name="soundId">接收 PlaySample 编号的变量，必须保留到资源释放。</param>
	/// <returns>登记请求成功返回 true，实际音效编号稍后回填。</returns>
	/// <remarks>在 ModInit 中登记。音效源按需扩容，加载失败或释放后编号为 -1。</remarks>
	virtual bool RegisterNewSoundType(const char* typeId, const char* filename, int& soundId) = 0;

	/// <summary>
	/// 为指定对象、类型或具名数据登记附加状态。
	/// </summary>
	/// <param name="key">定位数据的类别、名称和作用域。</param>
	/// <param name="size">为附加数据预留的字节数，只登记存档回调时为 0。</param>
	/// <param name="handler">存读档接口，只分配空间时传 nullptr。</param>
	/// <param name="version">存档格式版本，未登记回调时为 0。</param>
	/// <param name="saveName">可选的存档项名称。</param>
	/// <returns>成功登记返回 true。</returns>
	/// <remarks>保留第 9 版接口的虚表槽位。公开入口负责检查回调类型。</remarks>
	virtual bool RegisterExtendedState(const ExtraClassKey& key, size_t size, ModInterface* handler,
		int version, const char* saveName) = 0;
	/// <summary>
	/// 校验大小并为指定数据项登记存储空间。
	/// </summary>
	/// <param name="key">要分配空间的数据项。</param>
	/// <param name="size">为每项预留的字节数。</param>
	/// <returns>成功登记返回 true，大小为 0 或接口版本过低时返回 false。</returns>
	bool RegisterExtra(const ExtraClassKey& key, size_t size)
	{ return size && GetVTableVersion() >= 9 && RegisterExtendedState(key, size, nullptr, 0, nullptr); }
	/// <summary>
	/// 校验版本并登记指定数据项的存档回调。
	/// </summary>
	/// <param name="key">待保存的数据项。</param>
	/// <param name="handler">匹配该项类别的存读档接口。</param>
	/// <param name="version">从 1 开始的格式版本。</param>
	/// <param name="name">可选的存档项名称。</param>
	/// <returns>成功登记返回 true。</returns>
	bool RegisterSave(const ExtraClassKey& key, ModInterface* handler, int version, const char* name)
	{ return handler && version > 0 && GetVTableVersion() >= 9 && RegisterExtendedState(key, 0, handler, version, name); }
public:
	/// <summary>
	/// 为每个场地预留本 Mod 的附加数据。
	/// </summary>
	/// <param name="size">为每个场地预留的字节数。</param>
	/// <returns>成功登记返回 true。</returns>
	/// <remarks>需要单独存档时使用 RegisterBoardSave。</remarks>
	bool RegisterBoardExtraClass(size_t size)
	{ return RegisterExtra(ExtraClassKey::Object(ExtraClassTarget::Board), size); }
	/// <summary>
	/// 为每个玩家预留本 Mod 的附加数据。
	/// </summary>
	/// <param name="size">为每个玩家预留的字节数。</param>
	/// <returns>成功登记返回 true。</returns>
	/// <remarks>需要单独存档时使用 RegisterPlayerSave。</remarks>
	bool RegisterPlayerExtraClass(size_t size)
	{ return RegisterExtra(ExtraClassKey::Object(ExtraClassTarget::Player, ExtraClassScope::Player), size); }
	/// <summary>
	/// 按类型编号为本 Mod 预留附加数据。
	/// </summary>
	/// <param name="kind">要扩展的类型表。</param>
	/// <param name="size">每个类型编号对应的字节数。</param>
	/// <param name="scope">数据归属范围，按关卡或玩家区分。</param>
	/// <returns>成功登记返回 true。</returns>
	/// <remarks>同一作用域内的同类型实例共享这份数据。</remarks>
	bool RegisterTypeExtraClass(ModType kind, size_t size, ExtraClassScope scope = ExtraClassScope::Board)
	{ return RegisterExtra(ExtraClassKey::Type(kind, scope), size); }
	/// <summary>
	/// 按类型编号登记附加数据的存读档回调。
	/// </summary>
	/// <param name="kind">需要存档的类型表。</param>
	/// <param name="handler">按 ModTypeState 读写数据的接口。</param>
	/// <param name="version">格式版本号，从 1 开始。</param>
	/// <param name="saveName">可选的稳定存档项名称。</param>
	/// <param name="scope">数据归属范围，按关卡或玩家区分。</param>
	/// <returns>成功登记返回 true。</returns>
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
	/// <summary>
	/// 为每个场地格子预留附加数据。
	/// </summary>
	/// <param name="size">每项预留的字节数，必须大于 0，每项累计最多 1 MiB。</param>
	/// <returns>登记成功返回 true，参数无效或容量不足时返回 false。</returns>
	/// <remarks>对应的 RegisterGridSquareSave 在存读档时提供格子坐标及其场地。</remarks>
	FUDIMO_INSTANCE_STATE(GridSquare, ModGridSquareState, Board)
	/// <summary>
	/// 为每行预留附加数据。
	/// </summary>
	/// <param name="size">每项预留的字节数，必须大于 0，每项累计最多 1 MiB。</param>
	/// <returns>登记成功返回 true，参数无效或容量不足时返回 false。</returns>
	/// <remarks>对应的 RegisterPlantRowSave 在存读档时提供行号及其场地。</remarks>
	FUDIMO_INSTANCE_STATE(PlantRow, ModPlantRowState, Board)
	/// <summary>
	/// 为每个对象实例预留独立的附加数据。
	/// </summary>
	/// <param name="size">每项预留的字节数，必须大于 0，每项累计最多 1 MiB。</param>
	/// <returns>登记成功返回 true，参数无效或容量不足时返回 false。</returns>
	/// <remarks>各类 RegisterXxxExtraClass 按实例分配。对应的 RegisterXxxSave 接收 IXxxSave、格式版本和可选的存档项名称。</remarks>
	FUDIMO_FOR_EACH_INSTANCE_STATE(FUDIMO_INSTANCE_STATE)
	/// <summary>
	/// 为每个类型编号预留共享的附加数据。
	/// </summary>
	/// <param name="size">每项预留的字节数，必须大于 0，每项累计最多 1 MiB。</param>
	/// <returns>登记成功返回 true，参数无效或容量不足时返回 false。</returns>
	/// <remarks>同一范围中的同类型实例共享数据。对应的 RegisterXxxSave 读写 ModTypeState，存储范围由类型决定。</remarks>
	FUDIMO_FOR_EACH_TYPE_STATE(FUDIMO_TYPE_STATE)
	/// <summary>
	/// 为指定名称的资源预留附加数据。
	/// </summary>
	/// <param name="name">资源在本 Mod 中的本地名称。</param>
	/// <param name="size">每项预留的字节数，必须大于 0，每项累计最多 1 MiB。</param>
	/// <param name="scope">保存范围，默认跟随玩家档案。</param>
	/// <returns>登记成功返回 true，参数无效或容量不足时返回 false。</returns>
	/// <remarks>对应的 RegisterXxxSave 还需指定同一资源名称和存储范围，默认跟随玩家档案保存。</remarks>
	FUDIMO_FOR_EACH_NAMED_STATE(FUDIMO_NAMED_STATE)
#undef FUDIMO_NAMED_STATE
#undef FUDIMO_TYPE_STATE
#undef FUDIMO_INSTANCE_STATE

public:
	/// <summary>
	/// 注册戴夫对话脚本。
	/// </summary>
	/// <param name="theDialog">定义戴夫对话脚本的接口实例。</param>
	/// <returns>分配的 CrazyDaveDialogType 编号，失败返回 -1。</returns>
	/// <remarks>通过 Board::StartCrazyDaveDialog 启动。</remarks>
	virtual CrazyDaveDialogType RegisterNewCrazyDaveDialog(INewCrazyDaveDialog* theDialog) = 0;

	/// <summary>
	/// 安排一批对象在本 Mod 的 ModInit 返回后注册。
	/// </summary>
	/// <param name="theObjects">执行批量注册的对象，须保留到回调结束。</param>
	/// <returns>成功加入队列返回 true，重复登记或在批次内嵌套登记返回 false。</returns>
	/// <remarks>各批次按加入顺序执行，完成后再确定本 Mod 的类型区间。</remarks>
	virtual bool RegisterDeferred(IDeferredRegistration* theObjects) { return false; }
	/// <summary>
	/// 在注册期间按名称预约类型查询。
	/// </summary>
	/// <param name="theKind">要查询的对象类别。</param>
	/// <param name="theName">本地短名或完整的 ModId:TypeId。</param>
	/// <param name="theReference">接收结果的引用，至少保留到 AfterRegistration，同一引用只能绑定一次。</param>
	/// <param name="theRequired">为 true 时找不到类型将使本轮绑定校验失败。</param>
	/// <returns>成功登记查询返回 true。最终解析结果用 ModTypeReference::IsAvailable 检查。</returns>
	/// <remarks>普通音效编号随设备状态变化，使用前调用 Get 取得当前值。</remarks>
	virtual bool BindType(ModType theKind, const char* theName, ModTypeReference& theReference, bool theRequired = true) { return false; }
	/// <summary>
	/// 为本 Mod 已失效的存档类型名提供迁移回调。
	/// </summary>
	/// <param name="theEvent">将失效名称映射到现有类型的处理器。</param>
	/// <returns>成功登记返回 true。</returns>
	virtual bool RegisterMissingMappingEvent(IMissingMappingEvent* theEvent) { return false; }

	/// <summary>
	/// 声明由本 Mod 提供的类型化注册表。
	/// </summary>
	/// <typeparam name="T">注册表条目实现的接口类型。</typeparam>
	/// <param name="theTable">提供表名、接口标识和最低版本的共享声明。</param>
	/// <returns>成功创建或确认注册表返回 true，版本不支持或声明冲突时返回 false。</returns>
	/// <remarks>请在提供方的注册阶段调用。</remarks>
	template<class T>
	bool RegisterModRegistry(const ModRegistry<T>& theTable)
	{
		return GetVTableVersion() >= 11 && CreateRegistry(theTable.mName, theTable.mContract, theTable.mMinVersion);
	}

	/// <summary>
	/// 向类型化注册表登记一个条目。
	/// </summary>
	/// <typeparam name="T">注册表约定的条目接口类型。</typeparam>
	/// <param name="theTable">和注册表提供方共用的表声明。</param>
	/// <param name="theId">本 Mod 内的条目标识，不含 ModId。</param>
	/// <param name="theEntry">满足表声明的接口实例，须在注册表使用期间保持有效。</param>
	/// <returns>登记成功返回 true，接口标识、版本或条目校验失败时返回 false。</returns>
	template<class T>
	bool RegisterRegistryEntry(const ModRegistry<T>& theTable, const char* theId, typename ModRegistry<T>::EntryType* theEntry)
	{
		ModInterface* entry = theEntry;
		return GetVTableVersion() >= 11 && theTable.mContract && theTable.mMinVersion > 0 &&
			entry && entry->GetVTableVersion() >= theTable.mMinVersion &&
			AddRegistryEntry(theTable.mName, theTable.mContract, theId, entry);
	}

private:
	/// <summary>
	/// 创建由本 Mod 拥有的注册表。
	/// </summary>
	/// <returns>表名、接口标识和版本校验通过并成功登记时返回 true。</returns>
	/// <remarks>参数依次为表名、接口标识和最低接口版本。通过 RegisterModRegistry 调用。</remarks>
	virtual bool CreateRegistry(const char*, const char*, int) { return false; }
	/// <summary>
	/// 校验条目并写入指定注册表。
	/// </summary>
	/// <returns>成功添加条目时返回 true。</returns>
	/// <remarks>参数依次为表名、接口标识、条目本地名称和条目实例。通过 RegisterRegistryEntry 调用。</remarks>
	virtual bool AddRegistryEntry(const char*, const char*, const char*, ModInterface*) { return false; }

public:
	/// <summary>
	/// 按事件类型、阶段和优先级订阅回调。
	/// </summary>
	/// <param name="theSettings">筛选条件、监听模式和可选的耗时统计设置。</param>
	/// <param name="theEvent">监听对象，须在退订或 Shutdown 前保持有效。</param>
	/// <returns>用于退订和查询统计的令牌，失败返回 0。</returns>
	/// <remarks>监听器的代码由所属 Mod 提供。</remarks>
	virtual ModEventToken SubscribeEvent(const ModEventSubscription& theSettings, IModEventListener* theEvent) { return 0; }
	/// <summary>
	/// 移除本 Mod 持有的一项订阅。
	/// </summary>
	/// <param name="theToken">SubscribeEvent 返回的令牌。</param>
	/// <returns>成功移除返回 true，令牌无效或属于其他 Mod 时返回 false。</returns>
	virtual bool UnsubscribeEvent(ModEventToken theToken) { return false; }
	/// <summary>
	/// 同步发布自定义事件并取得监听器的最终决定。
	/// </summary>
	/// <param name="theName">事件短名或 ModId:名称。</param>
	/// <param name="theData">发布方持有的事件数据，只在分发期间有效。</param>
	/// <param name="theDecision">接收本轮事件分发的最终决定。</param>
	/// <returns>Continue 表示继续，Cancelled 表示取消，无法分发时返回 Invalid。</returns>
	/// <remarks>在游戏主线程调用，不能递归发布同名事件。</remarks>
	virtual ModEventResult PostCustomEventEx(const char* theName, ModInterface* theData, ModEventDecision& theDecision)
	{ theDecision = ModEventDecision::Default; return ModEventResult::Invalid; }

	/// <summary>
	/// 登记支持校验、提交和回滚的自定义数据段。
	/// </summary>
	/// <param name="theName">本 Mod 的本地段名。</param>
	/// <param name="theReader">管理临时数据并提交或回滚的读取器。</param>
	/// <param name="theFields">字段声明数组，框架在登记时复制。</param>
	/// <param name="theCount">字段声明数量。</param>
	/// <returns>段名和字段声明通过校验并成功登记时返回 true。</returns>
	/// <remarks>读取时遇到未声明字段、重复字段、缺少必填项或超出值域，会使本轮重载失败。</remarks>
	virtual bool RegisterReloadableDataSection(const char* theName, IReloadableDataReader* theReader,
		const ModDataField* theFields, int theCount) { return false; }

	/// <summary>
	/// 登记自定义资源和缓存的重载回调。
	/// </summary>
	/// <param name="theListener">负责准备、切换和撤销资源的监听器。</param>
	/// <returns>成功登记返回 true。</returns>
	virtual bool RegisterResourceReloadListener(IResourceReloadListener* theListener) { return false; }
	/// <summary>
	/// 在游戏主线程重新读取资源包并更新资源覆盖关系。
	/// </summary>
	/// <returns>成功提交返回 true，准备失败时撤销本轮更改。</returns>
	virtual bool ReloadResourcePacks() { return false; }
};
