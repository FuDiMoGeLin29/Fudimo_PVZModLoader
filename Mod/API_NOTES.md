# Fudimo_PVZModLoader Mod 接口补充说明

本文件记录最近新增、尚未写进模板示例的接口。示例代码里的 `registry` 是 `ModInit(IObjectRegistry* registry)` 传入的注册器。

## 1. 新增动画（Reanimation）

`INewReanimation` 和 `IReanimationEvent` 提供以下两个绘制回调。

```cpp
class MyReanimation : public INewReanimation
{
public:
    ReanimationParams GetReanimationParams() override
    {
        return { (ReanimationType)gNewReanimationStartType, "reanim\\my.reanim", 0 };
    }
    // 绘制前回调：直接改 theColorOverride 的字段即可
    void OverrideColor(Reanimation* theReanim, IExtraClass* theExtraClass, ColorOverrider& theColor) override
    {
        theColor.mColorOverride = Sexy::Color(255, 200, 200);
        theColor.mFilterEffect = FILTER_EFFECT_WASHED_OUT;
    }
    // 绘制前回调：theMatrix 是叠加矩阵，可做缩放/位移
    void OverrideMatrix(Reanimation* theReanim, IExtraClass* theExtraClass, Sexy::SexyTransform2D& theMatrix) override
    {
        // theMatrix.Scale(...) / theMatrix.Translate(...)
    }
};
```

> 新增背景需要 IObjectRegistry 第 6 版和 IModInformation 第 2 版。更新加载器后，请使用同一版头文件重新编译 Mod。旧版资源和额外类的独立导出已移除，原 RegisterNewZombie 改为 RegisterZombie。

## 2. 额外资源接口（BGM / 音效 / 场景背景 / 小游戏）

通过注册器添加图片、背景和小游戏。音效和背景音乐通过 Mod 信息接口获取。

```cpp
#include "ModInterface/ModInterfaceIncludes.h"

static IModResource* gRes = nullptr;

MOD_API bool ModInit(IObjectRegistry* registry)
{
    gRes = registry->getIModInformation()->getIModResource();
    return true;
}
```

### 2.1 音效

```cpp
int sfx = gRes->LoadNewSound("sounds\\laser.ogg");  // 失败返回 -1
if (sfx >= 0) gRes->PlayNewSound(sfx);
```

- 路径相对**当前 Mod 目录**解析；建议 44.1kHz、16bit、ogg/wav。
- 必须在游戏加载完成后调用（即关卡进行中、`Update`/事件回调里），加载器尚未就绪时返回 -1。
- 原版音效槽共 256 个，已占 167 个左右。

### 2.2 BGM

```cpp
int bgm = gRes->LoadNewMusic("sounds\\boss.ogg");   // 同一文件重复加载返回同一个 id
gRes->PlayNewMusic(bgm, true);                       // true = 循环
gRes->StopNewMusic(bgm);
```

- 走独立 channel，不会覆盖游戏自己的 `mCurMusicTune`，也不会被原版切歌逻辑误伤。
- 不要用 `Music::PlayMusic` 传自定义 tune（它会走 `default` 分支且重置原版曲目状态）。

### 2.3 场景背景

在 `ModInit` 中注册背景，随后用返回的类型注册关卡。示例中的图片路径相对于 Mod DLL 所在目录。

```cpp
class MeadowBackground : public INewBackground
{
public:
    Sexy::Image* mImage = nullptr;
    const char* GetTypeId() override { return "Meadow"; }
    Sexy::Image* GetImage() override { return mImage; }
};

bool RegisterMeadow(IObjectRegistry* registry)
{
    if (registry->GetVTableVersion() < 6) return false;
    auto info = registry->getIModInformation();
    if (info->GetVTableVersion() < 2) return false;

    static MeadowBackground meadow;
    registry->RegisterNewImageFromFilename("images\\meadow.jpg", meadow.mImage);
    int type = registry->RegisterBackground(&meadow);
    if (type < 0) return false;

    MiniGameDefinition d;
    d.mName = "草地测试";
    d.mBackground = type;
    return registry->RegisterMiniGame(d) >= 0;
}
```

- `BackgroundType` 从原版最后一个背景之后连续分配。调用 `info->getNewBackgroundStartType()` 获取本 Mod 的起始编号，或用 `info->getNewBackgroundStartType("OtherMod")` 查询已加载的其他 Mod。运行中可将注册结果转为 `BackgroundType` 赋给 `Board::mBackground`。
- 背景对象和接收图片的变量须保持有效。绘制时才调用 `GetImage()`，返回空指针时尝试绘制原版白天草地。默认偏移为 (-220, 0)，可重写 `GetOffsetX()` 和 `GetOffsetY()`。新增背景默认按白天草地处理，夜景图片本身不会改变关卡规则。
- `GetTypeId()` 在本 Mod 的背景中保持唯一且固定，最多 509 字节。存档用 Mod ID 和这个标识重新定位背景。没有指定时使用本 Mod 内的注册顺序。仅使用新增背景时写入 TID2 类型表，旧档仍可读取。
- 传入现成图片的 `RegisterNewBackground(image, x)` 仍可用。在 `ModInit` 中调用时占用一个正式编号，初始化结束后调用只产生本次运行的临时背景，续关时回到关卡定义的背景。

### 2.5 GridItem / LawnMower / Coin 额外类

在 ModInit 内注册额外数据。事件和存档回调直接接收 IExtraClass，也可以通过 Mod 信息接口获取。

```cpp
#include "ModInterface/ModInterfaceIncludes.h"

static IExtraClass* gObjects = nullptr;

MOD_API bool ModInit(IObjectRegistry* registry)
{
    gObjects = registry->getIModInformation()->getIExtraClass();
    registry->RegisterGridItemExtraClass(sizeof(MyGridItemData)); // 每个场地物品一份
    registry->RegisterLawnMowerExtraClass(sizeof(MyMowerData));    // 每台小推车一份
    return true;
}
```

使用（在能拿到对象的回调/钩子里）：

```cpp
MyGridItemData* data = (MyGridItemData*)gObjects->getGridItemExtraClassPointer(theGridItem);
MyMowerData* mower = (MyMowerData*)gObjects->getLawnMowerExtraClassPointer(theLawnMower);
```

- 存储按 Board 分配：Board 创建时按 `mGridItems`/`mLawnMowers` 的槽位数量分配，Board 销毁时释放；**不要跨关卡缓存指针**。
- 对象索引来自 `DataArrayGetID(obj) & 0xFFFF`，与植物/子弹额外类的布局一致（stride = 所有 Mod 注册大小之和）。

事件（可选，每种对象每个 Mod 注册一个）：

```cpp
class MyGridItemEvent : public IGridItemEvent
{
public:
    int getGridItemType() override { return GRIDITEM_RAKE; } // -1 = 全部类型
    void Update(GridItem* theItem, IExtraClass* theExtraClass) override {}
    void Draw(GridItem* theItem, IExtraClass* theExtraClass, Sexy::Graphics* g) override {}
    void Die(GridItem* theItem, IExtraClass* theExtraClass) override {}
};
registry->RegisterGridItemEvent(new MyGridItemEvent());
registry->RegisterLawnMowerEvent(new MyLawnMowerEvent());
```

- 新小推车在原版初始化后收到 `Initialize`，随后可处理 Update、Draw、StartMower 和 Die。小推车的原版绘制仍会执行。
- GridItem 的 Draw 回调画在原版贴图**下面**；需要画在上层时请在回调里用独立图形状态并在原版之后自行重复绘制。

Coin 同样支持额外类 / 事件 / 存档：

```cpp
registry->RegisterCoinExtraClass(sizeof(MyCoinData));
registry->RegisterCoinEvent(new MyCoinEvent()); // getCoinType() 返回 CoinType，-1 = 全部
registry->RegisterCoinSave(new MyCoinSave());
```

- 掉落物支持 Initialize、Update、Draw、Collect 和 Die。自定义掉落物由 Draw 绘制，在 Collect 中发放奖励，返回后加载器会移除掉落物。
- Coin 存档点在 `SyncDataArray<Coin>` 之后（0x481A2D），与 GridItem/LawnMower 相同的 `'OBJ1'` 块格式。

存档（可选，每 Mod 每种对象一个）：

```cpp
class MyGridItemSave : public IGridItemSave
{
public:
    void SavingData(uint8_t*& data, int& size, GridItem* item, IExtraClass* extra) override;
    void SavingDataFree(uint8_t* data) override;
    void ReadingData(uint8_t* data, int size, GridItem* item, IExtraClass* extra) override;
};
registry->RegisterGridItemSave(new MyGridItemSave());
registry->RegisterLawnMowerSave(new MyLawnMowerSave());
```

- 四类对象在各自的原版数组后按需写入类型表（TYP1）和额外数据（OBJ1）。缺少可选块时保持下一项的读取位置。类型按 Mod ID 和注册偏移换算，读档时也会更新僵尸波次与允许列表。缺失仍在使用的类型会导致读档失败。
- 读档时按当前注册的大小校验：大小不匹配的条目会被跳过（仍会消费字节），未知 Mod 的条目被丢弃。

### 2.6 新增小游戏关卡

在 ModInit 中先注册需要的植物和僵尸。只需要静态参数时用 `RegisterMiniGame(const MiniGameDefinition&)`，需要编排波次和玩法时用 `RegisterNewMiniGame(INewMiniGame*)`。调用新增接口前确认 `registry->GetVTableVersion() >= 5`。注册失败返回 -1。

```cpp
class MyLevel : public INewMiniGame
{
public:
	const char* GetLevelId() override { return "ThreeColumns"; }
	MiniGameDefinition GetMiniGameDefinition() override
	{
		static const int aPool[] = { ZOMBIE_NORMAL, ZOMBIE_TRAFFIC_CONE };
		MiniGameDefinition aDef;
		aDef.mName = "三列防守";
		aDef.mZombieTypes = aPool;
		aDef.mZombieTypeCount = 2;
		aDef.mStartingSun = 300;
		aDef.mWaveCount = 10;
		return aDef;
	}
	void GetLevelSettings(MiniGameSettings& s) override
	{
		s.mFirstWaveDelay = 800;
		s.mWavesPerFlag = 5;
	}
	void PickZombieWave(Board*, int theWave, MiniGameWave& aWave) override
	{
		if (theWave == 9)
		{
			aWave.Clear();
			aWave.Add(ZOMBIE_FLAG);
			aWave.Add(ZOMBIE_TRAFFIC_CONE, 6);
		}
	}
	bool CanPlantAt(Board*, int x, int, SeedType) override { return x < 3; }
};

// 在 ModInit 中注册，实例在关卡运行期间必须有效。
// static MyLevel aLevel;
// int aMode = registry->RegisterNewMiniGame(&aLevel);
```

#### 关卡定义与设置

| 设置 | 用法 |
|---|---|
| 名称和封面 | `mName` 必填，`mIconIndex` 选用原版缩略图，也可以传入长期有效的 `mCoverImage`。 |
| 位置 | `mUseCustomPlacement = 1` 后用 `mPage/mRow/mCol`，均从 0 开始，每页 4 行 5 列。空缺和冲突的位置自动分配。 |
| 模式和地形 | 新关卡直接使用注册返回的 `GameMode`。`mTemplateMode` 仅保留 MG01 存档兼容性，旧 Mod 应显式配置所需玩法。未指定背景和自定义图片默认使用白天草地地形。 |
| 卡槽 | `mConveyorBelt` 取 -1、0、1，分别为继承、普通卡槽、传送带。`mSeedTypes/mSeedCount` 最多 10 项，用于预设卡槽或循环发卡。主动选卡不能同时指定固定卡组或开启传送带。 |
| 出怪 | `mZombieTypes/mZombieTypeCount` 指定候选池，`mWaveCount` 取 0 沿用通用波数或 1 到 100。每波上限 50。新僵尸使用注册后的类型编号，原版生成但不在池中的类型会替换为池中的类型。 |
| 阳光和规则 | `mStartingSun` 为 -1 或 0 到 9990。`mFlags` 可组合 `MINIGAME_NO_SUN`、`MINIGAME_NO_MOWERS`、`MINIGAME_MANUAL_SPAWN`。手动出怪必须实现关卡回调，自行生成僵尸和判定胜负。 |

`GetLevelSettings` 在注册时调用，字段默认 -1 表示继承，开关用 0 或 1。计时单位是游戏更新次数。

- 用 `mSeedSlots/mChooseSeeds` 设置选卡，用 `mConveyorBeltCounter/mConveyorDelay/mLastConveyorSeedType` 设置初始发卡倒计时、间隔和前一张卡。
- 用 `mFirstWaveDelay/mWaveInterval/mWavesPerFlag` 设置首波、后续波次和旗帜间隔。间隔须为正数。旗帜提示等原版流程仍可能增加等待时间。
- 用 `mSunCountDown/mNumSunsFallen/mMaxSunPlants` 设置阳光进度。用 `mShowShovel/mShowBowlingLine/mGraveStones/mFog` 设置场地。`mMusicTune` 支持原版曲目 1 到 13。
- 用 `mChallengeState/mChallengeStateCounter/mChallengeScore/mSurvivalStage` 设置挑战状态。老虎机、砸罐子、雨天等专属字段仅适用于对应玩法。计时、随机种子、彩蛋模式等见 `INewMiniGame.h`。专属对象需要由玩法自行初始化。

#### 运行顺序

1. `Initialize` 在选好背景后、生成波次前执行。每波先让原版选怪，再调用 `PickZombieWave`。波次从 0 开始，调用 `Clear` 和 `Add` 可重排，越界添加返回 false。
2. `InitLevel` 在原版 Challenge 初始化后执行，可以设置预置植物、格子和挑战专用数据。原版启动时会重新写入部分字段，所以框架在 `StartLevel` 回调前再次应用显式设置。每次重开都应重置 Mod 自身计时。
3. `OnWave` 在实际出波时调用。`PickConveyorSeed` 可修改下一张卡和间隔，返回 `SEED_NONE` 跳过本次。`Update` 返回 `MINIGAME_PLAYING/WIN/LOSE`。暂停和选卡不推进计时。`Draw` 用于叠加绘制。
4. `CanPlantAt` 返回 false 追加禁种条件，返回 true 仍需通过原版判断。`MouseDown/MouseUp/KeyDown` 返回 true 消费输入，`MouseMove` 仅通知。`EndLevel` 在清理场地前执行，退出、重开也会调用。

通过 `GetCurrentMiniGame(board)` 查询注册编号，原版关卡返回 -1。新增编号从 `NUM_GAME_MODES` 开始，局内 `board->mApp->mGameMode` 等于该编号。用 `GetChallengeDefinition(mode - 1)` 获取关卡名称、图标和位置。原版 `mChallengeButtons`、`mChallengeRecords` 的长度不变，禁止用新增编号索引这两个数组。通关标记保存在 `%LOCALAPPDATA%\\Fudimo_PVZModLoader\\MiniGames.ini`，按玩家、Mod 和 `GetLevelId()` 区分，未提供时用关卡名称。同一 Mod 的标识不可重复。请保持标识稳定。

#### 2.6.1 中途存档和继续

普通关卡无需注册存档回调。游戏中途返回主菜单后，重新选择同一关卡会进入原版的继续游戏流程。中途存档位于游戏数据目录的 `userdata\fudimo_<玩家编号>_<关卡键>.dat`。关卡键由 Mod 标识和 `GetLevelId()` 生成。通关标记单独保存。

- 保持 Mod 标识和 `GetLevelId()` 稳定。关卡未指定标识时会使用名称，改名后将找不到先前的存档。
- 有自定义进度时，实现 `IMiniGameSave`，即 `IObjectSave<Board>`，并在 `GetMiniGameSave()` 返回该接口。加载器在注册时获取接口，关卡和回调实例必须一直有效。
- `SavingData` 返回字节指针和大小，每关上限 4 MiB。指针非空时，框架在复制后调用 `SavingDataFree`，超限拒绝保存时也会释放。不要把进程指针、临时类型编号或包含这类字段的整个对象写入档案。
- `ReadingData` 在原版修复场地指针后调用。前两个参数为框架拥有的临时缓冲区及字节数，零长度时指针为空。需要长期使用的内容应在回调内复制。之后调用 `OnLoaded`，可以重新绑定场地对象。继续游戏不重复执行 `Initialize`、`InitLevel` 和 `StartLevel`。重新开始仍走新局初始化。
- `GetSaveVersion()` 默认返回 1。数据结构发生不兼容变化时提高版本号。关卡标识、旧版存档兼容字段、玩法版本或存档接口有无不匹配时拒绝读取，返回选关页并保留原文件。若要舍弃不兼容的进度，可先将该关的 dat 文件移出 userdata 备份。

模板 `MySurvivalGame` 同时实现两个接口，只保存 `mTicks`。通过注册重新获取僵尸类型。进入「坚守六十秒」玩到进度条约一半后返回主菜单，重新进关点继续，进度条和出怪计时应接着走。选择重新开始应恢复满进度条。

#### 2.6.2 新增动画的稳定标识

`INewReanimation` 第 2 版增加 `GetReanimationId()`。同一 Mod 内保持唯一，在变更注册顺序或替换文件路径时保持此值不变。模板 `MyReanimation` 使用 `TestPlant`。未指定标识时按文件路径和同路径出现次序匹配，同一路径多次注册且顺序可能改变时请显式提供标识。

新档记录场上实际使用的新增动画。读档时同时换算动画对象和动画定义的编号，缺少定义、标识冲突、轨道数不匹配会拒绝恢复。原有存档仍按 Mod 标识和 Mod 内相对序号读取，旧档无法推断同一 Mod 内此前未记录的顺序变化。含新存档块的文件应使用新版加载器读取。

### 2.7 新增僵尸（定义表 / 出怪）

```cpp
#include "ModInterface/INewZombie.h"

class MyZombie : public INewZombie
{
public:
    ZombieDefinition GetZombieDefinition() override
    {
        ZombieDefinition d = {}; // 直接使用 PVZ/Zombie.h 的原始类型
        d.mZombieType = ZOMBIE_NORMAL; // 行为模板（原版僵尸类型）
        d.mReanimationType = myReanimType; // 新动画类型（INewReanimation 注册，或原版类型）
        d.mZombieValue = 1;
        d.mStartingLevel = 1;
        d.mFirstAllowedWave = 1;
        d.mPickWeight = 1000;
        d.mZombieName = const_cast<SexyChar*>("我的僵尸");
        return d;
    }
};

// 在 ModInit 里通过 IObjectRegistry 注册（与 RegisterPlant 完全相同的方式）
registry->RegisterZombie(new MyZombie());

// 需要知道自己这段连续类型从几开始时（和 getNewPlantStartType 一样）：
int firstType = registry->getIModInformation()->getNewZombieStartType(); // 当前 Mod
int otherType = registry->getIModInformation()->getNewZombieStartType("OtherMod");
```

- **注册方式**：必须走 `IObjectRegistry::RegisterZombie`（和 `RegisterPlant` 相同的路径），**不要**再新开 `INewZombieManager`/`FudimoGetNewZombie` 之类的独立类或导出。类型号通过 `IModInformation::getNewZombieStartType()` 查询（当前 Mod / 指定 ModId 两个重载），与 `getNewPlantStartType()` 一致。
- 新僵尸类型从 33 开始。所有启用的 Mod 完成 ModInit 后，加载器用原版 33 种加上各 Mod 的注册数量，统一分配定义表、击败表、关卡表和出怪数组。图鉴隐藏的类型也计入总数。
- 冒险模式沿用模板的关卡表。原版按 mStartingLevel、mFirstAllowedWave、mZombieValue 和 mPickWeight 选取。原版首次介绍、旗帜波补齐等特殊规则仍生效。选怪、波次计数和街道预览按实际类型总数分配栈空间，每波最多 50 只。小游戏和生存模式各自决定允许哪些类型。
- Board::mZombieAllowed 仍只有 100 项，Mod 请勿用 100 及以上的类型号直接访问。加载器按场地管理超出部分，随僵尸类型区间存读档。类型总数超过 100 的存档需要支持动态扩容的加载器。极大数量仍受游戏线程可用栈空间限制。
- mZombieType 指定初始化模板，实际对象保留分配的类型号。其他原版逻辑中写死的特殊僵尸判断不会自动继承。可用 Initialize、Update、Draw、Die 补充行为，或注册 IZombieEvent、僵尸额外类和 IZombieSave。
- 僵尸图鉴第 1 页保留原版布局，第 2 页起按注册顺序显示可见的新僵尸，每页 5×5。IsShownInAlmanac() 返回 false 的类型不占格子。头像使用模板的原版缓存，右侧预览使用实际新增类型。缺少翻译时直接显示 mZombieName，缺失的介绍留空。
- **类型定义规则**：必须直接使用 `PVZ/Zombie.h` 的 `ZombieDefinition`，不要另建同布局结构（加载器内部也一样，见 ARCHITECTURE §8.4）。

### 2.8 注册和创建新小推车、掉落物、场地物品

在 ModInit 中为每种类型注册一个接口实例，实例应在 Mod 工作期间保持有效。每类对象的第一个类型由 IModInformation 返回，后续按本 Mod 的注册顺序加一。

```cpp
// MyMower、MyCoin、MyGridItem 分别继承 INewLawnMower、INewCoin、INewGridItem。
static MyMower aMower;
static MyCoin aCoin;
static MyGridItem aGridItem;
registry->RegisterLawnMower(&aMower);
registry->RegisterCoin(&aCoin);
registry->RegisterGridItem(&aGridItem);
auto info = registry->getIModInformation();
auto mowerType = (LawnMowerType)info->getNewLawnMowerStartType();
auto coinType = (CoinType)info->getNewCoinStartType();
auto gridType = (GridItemType)info->getNewGridItemStartType();
```

注册器版本 5 已移除四个创建接口，后续虚函数的位置有变化，请同步更新头文件、导入库和加载器，并重新编译 Mod。保存注册时分配的类型号，在当前场地的主线程回调中使用。行列从 0 开始，掉落物使用像素坐标。

```cpp
if (board->mLawnMowers.CanAlloc())
{
    LawnMower* mower = board->mLawnMowers.DataArrayAlloc();
    mower->LawnMowerInitialize(2, mowerType);
}
if (board->mGridItems.CanAlloc())
{
    GridItem* item = board->mGridItems.DataArrayAlloc();
    item->GridItemInitialize(3, 2, gridType);
}
if (board->mCoins.CanAlloc())
    board->AddCoin(300, 200, coinType, COIN_MOTION_COIN);
if (board->mZombies.CanAlloc())
    board->AddZombieInRow((ZombieType)firstType, 2, -1);
```

- 注册本身不会在关卡中额外放置小推车、掉落物或场地物品。自定义场地物品在 Initialize 中可以修改位置和绘制顺序。
- 读档时不能依赖原始对象里的旧指针。调整 Mod 顺序后，加载器按类型区间换算。请保持同一 Mod 内的注册顺序稳定。
- IPlantEvent 的 GetFireProjectileType 默认返回 -1，保留已有子弹类型。需要覆盖时返回有效的 ProjectileType。读取新增定义请用 GetPlantDefinition、GetZombieDefinition 或 Projectile::GetProjectileDef。
- 子弹的 OnImpact 返回 false 时保留本次命中伤害与特效，跳过原版末尾的销毁。对象和事件有任一方返回 false 即生效。

### 2.9 植物、子弹和僵尸事件

植物、子弹和僵尸的事件表为第 2 版，对应新增对象接口为第 3 版。新增方法追加在原表之后。加载器只对第 2 版及以上对象分发以下事件。

- 植物新增 Update、Draw、Die、Squish、DoSpecial、SetSleeping、UpdateProductionPlant、UpdateShooting。
- 子弹新增 Die、CheckForCollision、DoSplashDamage、ConvertToFireball、ConvertToPea。
- 僵尸新增 TakeDamage、EatPlant、StartEating、StopEating、UpdateActions、ApplyChill、HitIceTrap、ApplyButter、RemoveColdEffects、DropLoot、DieWithLoot。

TakeDamage 的伤害和标记按引用传递。新增的 bool 回调返回 true 会跳过对应原版处理。注册示例见 Mod.cpp 的 MyZombieEvent。

### 2.10 新增类型的稳定标识

使用第 4 版 IObjectRegistry 和配套头文件。INewPlant、INewProjectile、INewZombie 第 3 版，以及 INewLawnMower、INewCoin、INewGridItem、INewSpecialSeedCard 第 2 版，都在末尾增加了一个可选方法。

~~~cpp
const char* GetTypeId() override { return "IcePea"; }
~~~

同一 Mod 的同一类对象内，给每种类型指定唯一、固定的标识。界面文字、注册顺序、当前 Type 和加载顺序都可能改变，避免用这些值生成标识。植物和特殊卡可以使用相同的标识。未提供标识时按 Mod 内的相对序号兼容旧接口，此时仍需保持该类对象的注册顺序。

- 运行时使用本次注册获得的 Type。保存自己的二进制数据时应保存稳定标识，在读档回调中用本次的注册结果恢复引用。加载器无法识别任意自定义字节里的数字。
- 场地存档记录实际引用到的新增类型。读档时先核对标识，再恢复对象、出怪表、模仿目标、罐子内容、掉落卡片、鼠标持卡和传送带。仅在许可表中出现的僵尸被移除后，清除这项许可。场上或波次仍需要的类型缺失时停止恢复。
- 特殊卡位于所有植物之后。`getNewSpecialSeedCardStartType` 在所有 Mod 注册完毕后回填最终编号，接收变量必须在此之前一直有效。已复制到小游戏的有效特殊卡编号也会随植物数量一起调整。
- 花园盆栽使用 1051 原有的 8 字节预留字段保存稳定标记。写档时把副本的种类设为金盏花，暂缺 Mod 时仍可显示。恢复 Mod 后，未被出售、移除或替换且保有标记的盆栽可以恢复。已被其他 Mod 占用的预留字段保持不变。
- 旧档没有稳定标识，只能按旧档实际保存的信息换算。先在原来的 Mod 版本和注册顺序下用新版加载器重新存档，再调整顺序。不要用旧加载器读取新版存档。

## 3. 已知限制

- 僵尸图鉴暂时使用模板僵尸的肖像。
- 自定义关卡可在游戏中途保存。模板自身的特殊玩法和资源依赖仍有效。
- 自定义背景、自定义 BGM 不会自动跟随原版的暂停/静音逻辑，需要在 Mod 逻辑里自行处理。
- 选卡翻页依赖扩展 `SeedChooserScreen` 的 `mChosenSeeds`（对象尾部追加，`this+0xD40`）；mod 新植物数量不要超过 ~50（`cmp imm8` 上限 127）。

## 5. ModTemplete 里的验证示例（直接写在 `Mod.cpp` 内）

示例由 Mod.cpp 中的 ModInit 注册。小游戏、动画和资源示例在 ExampleHooks 中。

示例内容与验证方法：

| # | 验证点 | 示例行为 | 怎么看 |
|---|---|---|---|
| 1 | 小游戏分页 | 18 个分页示例和 4 个玩法示例 | 检查两页共 22 张卡。进入守住左三列验证禁种和第 5、10 波，进入夜间传送带验证发卡，进入坚守六十秒验证重开和 6000 次更新后的胜利。 |
| 2 | 动画显示回调 | `ExampleReanimationEvent` 对 `REANIM_PEASHOOTER` 设置 `FILTER_EFFECT_WASHED_OUT` | 场上豌豆射手动画变淡色（验证 `IReanimationEvent::OverrideColor` 与版本 guard） |
| 3 | 自定义场景背景 | 在 ModInit 中注册 Meadow 和 Dusk 两个背景 | 分别打开 Mod MiniGame 1 和 2，检查白天、夜间两张底图，再中途退出并续关。种下豌豆射手时不切换背景。 |
| 4 | 音效接口（可选） | 种下豌豆射手时尝试加载 `sounds\example.ogg` 并播放一次 | 把任意 ogg 放到 `game\mods\ModTemplete\sounds\example.ogg` 即可听到；没有文件时静默返回 -1 |
| 5 | 僵尸图鉴 | 默认注册 100 种，隐藏 002 | 仅启用本模板时，共 5 页。第 2 至 5 页首项依次是 001、027、052、077。第 5 页最后一格为空，前一格选中 Test Zombie 100。检查左右回绕、返回目录再进入、空格不改变选中项 |
| 6 | 自然出怪 | 最后一种权重为 1000，其他测试种类权重为 0 | 普通冒险关按原版规则选怪，出现时有青色血条，初始本体生命值为 500。每波不保证出现 |
| 7 | 新小推车 | 在选卡界面带上免费的小推车卡，放到草地空格 | 小推车从该格启动，上方有青色标记 |
| 8 | 新掉落物 | 小推车启动时掉落蓝底黄色加号 | 点击后增加 50 阳光，上限 9990，掉落物消失 |
| 9 | 新场地物品 | 放卡的位置显示绿色倒计时条 | 经过 600 次更新后消失。可中途存档再读档，检查剩余时间是否延续 |

在 Config.h 里修改 TEST_ZOMBIE_COUNT 后重新编译 Release Win32。设为 1 可只测试自然出怪，设为 26 可检查 25 个可见条目刚好占满一页的情况，设为 27 可检查下一页只有一个条目。更换注册数量后请新开一局测试。

## 6. 编译与链接

- 模板通过注册器访问资源和额外类接口。
- 工程平台必须是 **Win32/x86**（游戏是 32 位进程）；解决方案已把 `Any CPU` 映射到 Win32。
- 工具集使用 `v145`。
