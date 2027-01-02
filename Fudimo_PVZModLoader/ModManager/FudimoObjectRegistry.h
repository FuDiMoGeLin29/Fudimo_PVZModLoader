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
	virtual void RegisterNewProjectile(INewProjectile* theNewProjectile) override;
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
	virtual void RegisterNewReanimation(INewReanimation* theNewReanimation) override;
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
	virtual void RegisterNewPlant(INewPlant* theNewPlant) override;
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
	virtual void RegisterNewSpecialSeedCard(INewSpecialSeedCard* theNewSpecialSeedCard) override;
	/// <summary>
	/// 注册新僵尸，起始类型通过 IModInformation::getNewZombieStartType 获取
	/// </summary>
	virtual void RegisterNewZombie(INewZombie* theNewZombie) override;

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

private:
	int RegisterNewBackgroundFromImage(Sexy::Image* theImage, int theOffsetX) override;

public:
	virtual void RegisterZombieEvent(IZombieEvent* theZombieEvent) override;
	virtual void RegisterZombieExtraClass(size_t theExtraClassSize) override;
	virtual void RegisterZombieSave(IZombieSave* theZombieSave) override;
	virtual void RegisterNewLawnMower(INewLawnMower* theNewLawnMower) override;
	virtual void RegisterNewCoin(INewCoin* theNewCoin) override;
	virtual void RegisterNewGridItem(INewGridItem* theNewGridItem) override;
	int RegisterNewMiniGame(INewMiniGame* theMiniGame) override;
	int GetCurrentMiniGame(Board* theBoard) override;
	using IObjectRegistry::RegisterNewBackground;
	int RegisterNewBackground(INewBackground* theNewBackground) override;

	bool RegisterNewUI(UIScreen theScreen, IUIExtension* theExtension) override;
	CursorType RegisterNewCursor(INewCursor* theCursor) override;
	bool SetCursorType(Board* theBoard, CursorType theType) override;
	bool RegisterNewFont(const char* theFontId, Sexy::Font*& theFont) override;
	bool RegisterNewFontFromFilename(const char* theFilename, Sexy::Font*& theFont) override;
	bool RegisterNewSysFont(const char* theFace, Sexy::Font*& theFont, const SysFontSettings& theSettings) override;
	bool RegisterNewCustomFont(INewFont* theFactory, Sexy::Font*& theFont) override;

	// ModInit 中登记。全局关卡事件同样适用于冒险、生存、解谜和原版小游戏。
	virtual bool RegisterModEvent(IModEvent* theEvent) override;
	virtual bool RegisterBoardEvent(IBoardEvent* theEvent, EventPriority thePriority) override;
	virtual bool RegisterLootModifier(ILootModifier* theModifier, EventPriority thePriority) override;
	// 对已经登记的七类对象事件设置顺序，不改变对象自身的回调。
	virtual bool SetEventPriority(ModInterface* theEvent, EventPriority thePriority) override;
	virtual bool RegisterBoardSave(const char* theName, int theVersion, IBoardSave* theSave) override;

	// theOldId 和 theNewId 都是当前 Mod 内的标识。标签和成员使用完整的 ModId:名称。
	virtual bool RegisterTypeAlias(ModType theKind, const char* theOldId, const char* theNewId) override;
	virtual bool RegisterTag(ModType theKind, const char* theTag, const char* theEntry) override;
	virtual bool RegisterModInterface(const char* theName, ModInterface* theInterface) override;
	virtual bool RegisterCapability(CapabilityTarget theTarget, const char* theName, ICapabilityProvider* theProvider) override;
	// ModInit 和 AfterRegistration 期间发送，所有 Mod 完成 AfterRegistration 后按发送顺序投递。
	using IObjectRegistry::SendModMessage;
	virtual bool SendModMessage(const char* theModId, const char* theKey, const void* theData, int theSize) override;

	// 初值为默认值，变量及缓冲区须一直有效。配置位于当前 Mod 的 FudimoConfig.ini。
	// theDescription 可选，单行说明随默认值写入新配置，供启动器展示。已存在的文件不改写。
	virtual bool RegisterConfigBool(const char* theName, bool& theValue, const char* theDescription) override;
	virtual bool RegisterConfigInt(const char* theName, int& theValue, int theMin, int theMax, const char* theDescription) override;
	virtual bool RegisterConfigFloat(const char* theName, float& theValue, float theMin, float theMax, const char* theDescription) override;
	virtual bool RegisterConfigString(const char* theName, char* theBuffer, int theCapacity, const char* theDescription) override;
	virtual bool RegisterKeyBinding(const char* theName, int theDefaultKey, IKeyBinding* theBinding, EventPriority thePriority, const char* theDescription) override;
	// 仅限游戏主线程。全部配置校验通过才一起应用，失败保留原值。
	virtual bool ReloadModConfig() override;

	virtual bool RegisterPlayerSave(const char* theName, int theVersion, IPlayerSave* theSave) override;

	// 扩展注册表。theGroup 使用完整名称，theName 只写本地名，注册后由框架补上本 Mod 的 ID。
	virtual bool RegisterModEntry(const char* theGroup, const char* theName, ModInterface* theEntry) override;
	// 自定义事件只在游戏主线程同步分发。事件名写成 ModId:名称。
	virtual bool RegisterCustomEvent(const char* theName, ICustomEvent* theEvent, int theMinVersion, EventPriority thePriority) override;
	virtual ModEventResult PostCustomEvent(const char* theName, ModInterface* theData) override;
	// 注册本 Mod 的 INI 段读取器。其他 Mod 可以在 data\Fudimo.ini 使用 [ModId:段名]。
	virtual bool RegisterDataSection(const char* theName, IModDataReader* theReader) override;
	// 主线程重读已加载的 data\Fudimo.ini。仅定义表数值和掉落支持重载，任一文件出错时全部保留原值。
	virtual bool ReloadModData() override;
	virtual bool RegisterSeedPacketEvent(ISeedPacketEvent* theEvent, EventPriority thePriority) override;
	virtual ParticleEffect RegisterNewParticle(INewParticle* theParticle) override;
	virtual TrailType RegisterNewTrail(INewTrail* theTrail) override;
	virtual GridSquareType RegisterNewGridSquare(INewGridSquare* theSquare) override;
	virtual PlantRowType RegisterNewPlantRow(INewPlantRow* theRow) override;
	virtual StorePages RegisterNewStorePage(INewStorePage* thePage) override;
	virtual StoreItem RegisterNewStoreItem(INewStoreItem* theItem, StorePages thePage, int theSpot) override;
	virtual GameObjectType RegisterNewGameObject(INewGameObject* theObject, IObjectSave<ModGameObject>* theSave, int theSaveVersion) override;
	virtual GardenType RegisterNewZenGarden(INewZenGarden* theGarden) override;
	virtual MessageStyle RegisterNewMessageStyle(INewMessageStyle* theStyle) override;
	virtual AdviceType RegisterNewAdvice(INewAdvice* theAdvice) override;
	virtual HelmType RegisterNewHelm(INewHelm* theHelm) override;
	virtual ShieldType RegisterNewShield(INewShield* theShield) override;
	virtual MagnetItemType RegisterNewMagnetItem(INewMagnetItem* theItem) override;
	virtual ProjectileMotion RegisterNewProjectileMotion(INewProjectileMotion* theMotion) override;
	virtual CoinMotion RegisterNewCoinMotion(INewCoinMotion* theMotion) override;
	virtual EffectType RegisterNewAttachEffect(INewAttachEffect* theEffect) override;
	virtual FilterEffect RegisterNewFilterEffect(INewFilterEffect* theFilter) override;
	virtual DrawVariation RegisterNewDrawVariation(INewDrawVariation* theVariation) override;
	virtual ScaryPotType RegisterNewScaryPot(INewScaryPot* thePot) override;
	virtual PottedPlantNeed RegisterNewPottedPlantNeed(INewPottedPlantNeed* theNeed) override;
	virtual AlmanacPage RegisterNewAlmanacPage(INewAlmanacPage* thePage) override;
	virtual AwardType RegisterNewAwardScreen(INewAwardScreen* theScreen) override;
	virtual Dialogs RegisterNewDialog(INewDialog* theDialog) override;
	virtual ChallengePage RegisterNewChallengePage(INewChallengePage* thePage) override;
	virtual EmitterType RegisterNewEmitter(INewEmitter* theEmitter) override;
	virtual ParticleFieldType RegisterNewParticleField(INewParticleField* theField) override;
	virtual TodCurves RegisterNewCurve(INewCurve* theCurve) override;
	virtual const char* RegisterNewLawnString(const char* theName, const char* theText) override;
	virtual const char* RegisterNewStringFormat(const TodStringListFormat& theFormat) override;
	virtual GridItemState RegisterNewZenTool(INewZenTool* theTool) override;
	virtual bool RegisterNewTypingCheck(INewTypingCheck* theCheck) override;
	virtual PlantingReason RegisterNewPlantingReason(INewPlantingReason* theReason) override;
	virtual PoolEffectType RegisterNewPoolEffect(INewPoolEffect* thePool) override;
	virtual CutSceneType RegisterNewCutScene(INewCutScene* theScene) override;
	virtual GameScenes RegisterNewGameScene(INewGameScene* theScene) override;
	virtual RenderObjectType RegisterNewRenderItem(INewRenderItem* theItem) override;

private:
	MusicTune RegisterNewMusicType(const char* typeId, const char* filename, bool loop, int offset) override;
	FoleyType RegisterNewFoleyType(const char* typeId, const FoleyParams& params) override;
	bool RegisterNewSoundType(const char* typeId, const char* filename, int& soundId) override;
	bool RegisterExtendedState(const ExtraClassKey& key, size_t size, ModInterface* handler,
		int version, const char* saveName) override;
	CrazyDaveDialogType RegisterNewCrazyDaveDialog(INewCrazyDaveDialog* theDialog) override;

	bool RegisterDeferred(IDeferredRegistration* theObjects) override;
	bool BindType(ModType theKind, const char* theName, ModTypeReference& theReference, bool theRequired) override;
	bool RegisterMissingMappingEvent(IMissingMappingEvent* theEvent) override;
	bool CreateRegistry(const char* theTable, const char* theContract, int theMinVersion) override;
	bool AddRegistryEntry(const char* theTable, const char* theContract, const char* theId, ModInterface* theEntry) override;

	ModEventToken SubscribeEvent(const ModEventSubscription& theSettings, IModEventListener* theEvent) override;
	bool UnsubscribeEvent(ModEventToken theToken) override;
	ModEventResult PostCustomEventEx(const char* theName, ModInterface* theData, ModEventDecision& theDecision) override;

	bool RegisterReloadableDataSection(const char* theName, IReloadableDataReader* theReader,
		const ModDataField* theFields, int theCount) override;

	bool RegisterResourceReloadListener(IResourceReloadListener* theListener) override;
	bool ReloadResourcePacks() override;
};
