# 戴夫教程与分段事件

本页需要 `pvz:ModAPI>=8`。更新加载器、`ModInterface`、`PVZ` 和模板导入库，在 [ModMetadata.xml](ModMetadata.xml) 的 `<Mod>` 下声明 `<DependModId>pvz:ModAPI&gt;=8</DependModId>`，再编译 Win32 Mod。若只使用旧接口，原有的最低版本要求仍然适用。

打开 **小游戏 → Mod 页 → 戴夫的第一课**。按提示收阳光，在第三行第三列种豌豆射手。它会按原版流程起手、播放音效，然后只发射一颗寒冰豌豆。击倒僵尸后才能拿铲子，铲掉这株植物并听完最后一句即可通关。完整例子在 [DaveLesson.inl](DaveLesson.inl)，由 [ModInit](Mod.cpp) 注册。

## 在 Fire 的哪一步停下

给豌豆射手注册一个 `IPlantEvent`，在 `OnPlantStage` 中按 `event.mStage` 判断。返回 `false` 继续，返回 `true` 时停止本次操作的后续监听和原版剩余代码。已经发生的效果会保留。

| 希望保留的原版行为 | 在哪一步返回 `true` |
| --- | --- |
| 从入口接管整个发射过程 | `FireBegin` |
| 只让原版选好子弹类型 | `FireAfterType` |
| 播放发射音效后停下 | `FireAfterSound` |
| 算好发射坐标，尚未处理枪口特效 | `FireAfterOrigin` |
| 保留创建子弹前的全部处理，改发另一种子弹 | `FireBeforeProjectile` |
| 复用刚创建的 `mProjectile`，自己设伤害范围和弹道 | `FireAfterProjectile` |
| 保留原版伤害范围，自己设弹道 | `FireAfterDamageFlags` |

下面是独立示例，作用于所有关卡。只想影响某个小游戏时，再判断 `plant->mApp->mGameMode`，参见 `DaveLesson::IcePea`。

~~~cpp
class IceShot : public IPlantEvent
{
public:
    int getPlantType() override { return SEED_PEASHOOTER; }

    bool OnPlantStage(Plant* plant, IExtraClass*, const PlantEventContext& event) override
    {
        if (event.mStage != PlantEventStage::FireBeforeProjectile || !plant->mBoard)
            return false;

        auto shot = plant->mBoard->AddProjectile(event.mX, event.mY,
            plant->mRenderOrder - 1, event.mRow, PROJECTILE_SNOWPEA);
        if (shot)
        {
            shot->mDamageRangeFlags = plant->GetDamageRangeFlags(event.mWeapon);
            shot->mMotionType = MOTION_STRAIGHT;
        }
        return true;
    }
};

// 在 ModInit 中注册，监听对象保留到卸载。
void RegisterIceShot(IObjectRegistry* registry)
{
    static IceShot iceShot;
    registry->RegisterPlantEvent(&iceShot);
}
~~~

要完全重写发射，改为在 `FireBegin` 执行自己的逻辑并返回 `true`。入口阶段还没有原版计算出的坐标和子弹。只需要修改已创建的子弹时，不要再次调用 `AddProjectile`。

## 其他事件

完整枚举、上下文和各阶段可用参数见 [Internal/EventStages.h](ModInterface/Internal/EventStages.h)。同一个操作的不同分支只触发实际经过的阶段，例如不创建普通子弹的发射分支不会触发 `FireBeforeProjectile`。以下数量包括入口和中途阶段。

| 监听接口 | 回调 | 阶段数 | 典型用途 |
| --- | --- | ---: | --- |
| `IPlantEvent` | `OnPlantStage` | 39 | 发射、索敌、生产、特殊能力、判定矩形 |
| `IProjectileEvent` | `OnProjectileStage` | 26 | 运动、碰撞、溅射、命中、变火球 |
| `IZombieEvent` | `OnZombieStage` | 47 | 行走、啃食、盾牌、头盔、减速、掉落 |
| `ICoinEvent` | `OnCoinStage` | 19 | 拾取、飞向目标、入账 |
| `IGridItemEvent` | `OnGridItemStage` | 11 | 初始化、动画、粒子、绘制、消失 |
| `ILawnMowerEvent` | `OnLawnMowerStage` | 17 | 启动、碰撞、移动、替补 |
| `IReanimationEvent` | `OnReanimationStage` | 11 | 载入定义、创建轨道、附件和绘制 |
| `ISeedPacketEvent` | `OnSeedPacketStage` | 25 | 冷却、费用、拿卡、种下后的卡槽处理 |
| `IBoardEvent` | `OnBoardStage` | 58 | 开局、出怪、输入、种植、工具、卡槽翻页、绘制 |

- 新对象的 `INew…` 定义先收到自身事件，再按类型和现有顺序调用监听者。`INewMiniGame::OnBoardStage` 只作用于本关，先于通用的 `IBoardEvent`。要影响原版关卡，可注册通用监听者。
- `true` 只结束当前操作。例如跳过阴影仍可绘制本体。在 `PlantAfterPayment` 停下并不会自动退还阳光，在 `ImpactAfterDamage` 停下也不会撤销伤害。单独拦截初始化或死亡时，接管者要负责对象完整性和资源释放。取消动画创建且没有建立轨道时，框架保留可安全析构的空动画。
- 查询类操作通过上下文里的指针返回结果。设置 `*event.mValue = 0` 再返回 `true` 可让本次费用为零。查费用、冷却时卡片指针可能为空，应使用 `mSeedType` 和 `mImitaterType`。不要把上下文或其中的临时指针保存到下一帧。
- 同一回调中再次调用同一对象的同一操作，内层跳过这组分段回调，避免自身递归。其他对象或操作仍能触发事件。绘制回调前后会保存和恢复画笔状态。
- 旧的 `Initialize`、`Update`、`OnImpact` 等接口保留各自的时机和返回值约定。例如旧 `OnImpact` 返回 `false` 的穿透行为不变。`IModEvent`、读档通知、关卡结束通知和存档序列化没有可接管的原版后半段。自定义事件沿用 `ICustomEvent::OnEvent` 的消费规则。

## 自己写一个戴夫教程

`RegisterNewCrazyDaveDialog` 在 `ModInit` 中注册一个长期有效的 [INewCrazyDaveDialog](ModInterface/INewCrazyDaveDialog.h)。`GetTypeId` 提供稳定的本地名，步数和存档版本都要大于零。注册成功得到正数 `CrazyDaveDialogType`，失败为 `-1`。`CRAZY_DAVE_DIALOG_NONE` 为 `0`，表示空闲。原版的单句文本编号仍然独立使用。

~~~cpp
class FirstPlant : public INewCrazyDaveDialog
{
public:
    const char* GetTypeId() override { return "FirstPlant"; }
    int GetStepCount() override { return 3; }
    CrazyDaveStep GetStep(Board*, int step) override
    {
        using Action = CrazyDaveAction;
        if (step == 0) return { Action::Say, "邻居，在这里种一株豌豆射手！" };
        if (step == 1) return { Action::Plant, "把豌豆射手种在这里。", SEED_PEASHOOTER, 2, 2 };
        return { Action::Say, "干得漂亮！" };
    }
};

static CrazyDaveDialogType firstPlant = CRAZY_DAVE_DIALOG_NONE;

bool RegisterGuide(IObjectRegistry* registry)
{
    static FirstPlant guide;
    firstPlant = registry->RegisterNewCrazyDaveDialog(&guide);
    return firstPlant > CRAZY_DAVE_DIALOG_NONE;
}
~~~

在 `ModInit` 中调用 `RegisterGuide(registry)`。保证卡组里有豌豆射手、阳光足够且目标格可种，在 `StartLevel(Board* b)` 中调用 `b->StartCrazyDaveDialog(firstPlant)`，检查返回值。一个场地同时只运行一段对话。开场期间可以先请求播放，进入对战后才推进。起始步骤可用第二个参数指定，从 `0` 开始。

| [CrazyDaveStep](ModInterface/Internal/CrazyDaveDialog.h) 的 `mAction` | 完成条件 |
| --- | --- |
| `Say` | 原版戴夫入场、说话并显示气泡。左键、空格、回车继续，`mTicks > 0` 时也会自动继续 |
| `SelectSeed` | 拿起指定卡片。`mSeedIndex` 是从 0 开始的全局卡槽下标，跨页时自动定位 |
| `Plant` | 在目标格实际种下匹配的新植物。预先摆放的不算 |
| `PickShovel`、`Shovel` | 拿起铲子、实际铲除匹配植物 |
| `CollectSun` | 本步累计入账的阳光达到 `mSun`，默认 25，花费不倒扣 |
| `Wait` | 经过 `mTicks` 个教程更新帧 |
| `Custom` | `UpdateStep` 返回 `true` 或主动推进。可用于等指定僵尸死亡 |

- `mSeedType` 默认不限，`mGridX`、`mGridY` 从 0 开始，分别设为 `-1` 可放开该方向。`mText` 支持字面文本或 `[字符串键]`。`Say` 需要非空文本，其余操作提示建议控制在原版消息栏的 127 字节内。
- `mArrow` 默认为 `Auto`，种植、铲除会根据手中物品在卡槽、铲子和目标格之间切换。也可指定 `None`、`SeedPacket`、`Grid`、`Shovel`、`Screen`。`Screen` 的 `mArrowX/Y` 是场地界面坐标，其余模式下是偏移量。
- `mPause` 默认只在说话时暂停战斗。`Pause` 保留教程计时和输入，等待僵尸、子弹或阳光移动时请用 `Continue`。菜单暂停期间教程也会停下。操作步骤默认限制错误操作，设置 `mRestrictInput = false` 放宽限制，设置 `mSkippable = true` 允许空格或回车跳过。
- `GetCrazyDaveDialogType()` 和 `GetCrazyDaveDialogStep()` 可查当前状态，空闲时分别返回 `0` 和 `-1`。`AdvanceCrazyDaveDialog()` 完成本步，`StopCrazyDaveDialog()` 中断整段。正常结束收到 `OnEnd(board, true)`，中断收到 `OnEnd(board, false)`。不要仅用空闲状态判断通关。

### 续关和换 Mod 顺序

框架按 `ModId:TypeId` 保存对话和步骤进度，包括计时、累计阳光和操作是否已完成。查询示例为 `info->getNewCrazyDaveDialogType("FirstPlant")` 或 `info->getNewCrazyDaveDialogType("OtherMod:FirstPlant")`。不要将运行时编号写死到存档中。

恢复时框架会再次读取 `GetStep`，在已开始的步骤调用 `OnStepBegin(board, step, true)`。把创建物品、出怪和一次性奖励放在 `OnStepBegin` 中，并在 `restored` 为真时跳过。若脚本步骤的含义或顺序不兼容，请提高 `GetSaveVersion()`。脚本缺失或版本不匹配会进入已有的存档清理确认流程。Mod 自定义变量仍需通过 `IMiniGameSave` 或场地存档接口保存，示例关卡单独保存了最后一句是否正常结束。
