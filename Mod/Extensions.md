# 让不同 Mod 一起工作

沿用原来的 C++ 写法。在 `ModInit` 中用 [IObjectRegistry](ModInterface/IObjectRegistry.h) 注册长期有效的对象，在回调中用 [IModInformation](ModInterface/IModInformation.h) 查询。完整代码见 [ExampleEvents.inl](ExampleEvents.inl)，两份独立 DLL 的协作例子见 [ModProbe.cpp](../Fudimo_PVZModLoader/Tests/ModProbe.cpp)。只改数值、关卡或出怪，可以直接用[数据包](../Examples/README.md)。

这里借鉴了 Forge 的[注册表](https://docs.minecraftforge.net/en/latest/concepts/registries/)、[事件](https://docs.minecraftforge.net/en/latest/concepts/events/)、[标签](https://docs.minecraftforge.net/en/latest/resources/server/tags/)和[对象能力](https://docs.minecraftforge.net/en/latest/datastorage/capabilities/)。接口仍使用 1051 的 `Board*`、`SeedType` 等类型，所有功能都由本项目的 C++ 加载器提供。

## 先跑一个例子

1. 用同一套源码编译 Win32 加载器和模板，安装到测试游戏副本。模板声明 `pvz:ModAPI>=9`，通过 `hasAlmanacDemos()` 查询[图鉴特性演示](AlmanacDemo.md)，通过 `hasStateExtensions()` 确认支持[类型查询与扩展存档](TypeAndState.md)。`IObjectRegistry` 第 11 版、`IModInformation` 第 8 版和 `IExtraClass` 第 2 版把新增虚函数追加在旧表末尾。使用[影子偏移、缩放与横向拉伸](API_NOTES.md#shadows)时声明 `pvz:ModAPI>=4`。只用早期功能时可保留相应的最低依赖。
2. 任选一关，种一株豌豆射手，按 F7，观察射击次数和累计阳光。按 F7 启用过面板后中途退出再读档，可检查本局统计。可一同启用 [PeaWorkshop](../Examples/PeaWorkshop)，它的晶豆仙人掌也加入了 `shared:peas`。
3. 在 Launcher 的「模组配置与键位」将 `BonusEvery` 改为 3，保存后在局内按 F8。之后每三次符合条件的普通掉落追加一个加号。点击后飞到阳光槽，到达才结算。设为 0 关闭。开启 `TrackPlayerShots` 会按玩家累计，不影响其他玩家。
4. 在已启用的 [LawnPatrol](../Examples/LawnPatrol/data/Fudimo.ini) 中解除末尾数值示例的注释，按 F9。再注释掉并按 F9，检查恢复原值。关卡、类型、标签和地图结构需要重启。按键全都来自模板，其他 Mod 可以另行注册。
5. 一起启用 [ShotPractice](../Examples/ShotPractice)，按 F9 切换射击规则，按 F11 刷新提示。详见[第 9 版示例](Api9.md#先在游戏里试试)。

## 生命周期

| 阶段 | 适合做的事 |
| --- | --- |
| `ModInit` | 注册类型、回调、存档、配置、按键、共享接口和数据段。必需依赖会先注册。可用 `isModLoaded("Other>=1.2")` 和 `isDataPack("Other")` 判断可选联动。 |
| `IDeferredRegistration::RegisterObjects` | 本 Mod 的 `ModInit` 返回后、加载该 Mod 的数据对象前继续注册。 |
| `IModDataReader::ReadData` | 解析本 Mod 定义的自有段。内置类型、关卡和标签已经生成。 |
| `IModEvent::AfterRegistration` | 查询所有 Mod 的类型、标签和配置，查找对方接口，发送启动消息。 |
| `OnMessage` | 所有 `AfterRegistration` 完成后，按发送顺序投递至接收方。 |
| `AfterDefinitions` | 访问本次运行的植物、子弹、僵尸定义表。此时数据包的数值已经应用。 |
| `LoadingCompleted` | 使用注册的图片、音频和字体，建立自己的缓存。 |
| `OnConfigReloaded`、`OnDataReloaded` | 各自重载全部成功后才通知。此时按新值刷新派生状态。 |
| `Shutdown` | 在资源释放前按注册逆序通知。解除引用并释放自己拥有的对象。 |

注册器不接管事件对象、配置变量、字符串缓存、共享接口的所有权。用全局对象或函数内的 `static`，不要把 `ModInit` 栈上的对象地址传入。类型和注册表条目在 `ModInit` 或 `RegisterDeferred` 的批次中注册。`SubscribeEvent` 和 `UnsubscribeEvent` 也能在游戏主线程中调用。对跨 DLL 接口应共用同一份头文件，避免跨模块释放内存或传递 STL 容器。

## 用名称查询，用标签分组

~~~cpp
class MyEvents : public IModEvent
{
public:
    int mCoin = -1;
    void AfterRegistration(IModInformation* info) override
    {
        mCoin = info->getType(ModType::Coin, "PeaWorkshop:Spark");
    }
};

bool RegisterFeatures(IObjectRegistry* registry)
{
    if (!registry || registry->GetVTableVersion() < 8) return false;
    auto info = registry->getIModInformation();
    if (!info || info->GetVTableVersion() < 3 || !info->hasModExtensions()) return false;
    static MyEvents events;
    return registry->RegisterModEvent(&events) &&
        registry->RegisterTag(ModType::Plant, "shared:peas", "pvz:SEED_PEASHOOTER") &&
        registry->RegisterTag(ModType::Plant, "shared:peas", "?PeaWorkshop:CrystalPea");
}
~~~

- 加载器内置的 `pvz:ModAPI` 表示扩展能力等级，不是可安装的 Mod。它不占用 Mod 下标。第一版扩展与第二版对象扩展分别使用 `hasModExtensions()` 和 `hasObjectExtensions()` 查询。两个方法都只访问已有槽位。
- 在 `ModInit` 里调用 `RegisterFeatures`。查询失败返回 -1 或空指针，使用前要检查。`getTypeName` 反查名称，`getTypeCount` 和 `getTypeAt` 按索引取本次分配的真实编号，枚举结果不含别名。[原版名称表](../Fudimo_PVZModLoader/ModManager/NativeTypeNames.inl) 采用 `pvz:枚举名称`。
- [ModType](ModInterface/Internal/ModType.h) 区分植物、特殊卡牌、子弹、僵尸、动画、小推车、掉落物、场地物品、背景、光标和关卡。新内容用 `ModId:稳定标识`，在 `GetTypeId`、`GetReanimationId` 或 `GetLevelId` 中提供。旧对象的 `@序号` 只适用于注册顺序不变的情况。
- 同类型同名标签合并，顺序去重。传入 `#MyMod:other` 可引用其他标签，用 `?` 标注可选成员或 `?#` 标注可选子标签。缺少必需成员、循环引用或嵌套超过 64 层的标签会被拒绝。用 `isInTag` 判断成员，或以 `getTagCount`、`getTagType` 遍历。
- 重命名本 Mod 的植物时调用 `RegisterTypeAlias(ModType::Plant, "OldPea", "NewPea")`。旧名和新名都写本地名，新名必须真实存在。不能串联别名、覆盖现有类型或修改其他 Mod 的名称。小游戏应保持原来的 `GetLevelId`。确需改名时可用第 9 版的 `GameMode` 别名，参见[存档改名](Api9.md#存档改名)。
- `getPlantDefinition`、`getProjectileDefinition`、`getZombieDefinition` 只能在定义表就绪后使用。不要修改类型编号、替换表、释放指针或将运行时编号作为永久标识。

### 本 Mod 的短名

新版加载器允许类型、标签、共享接口、能力、按键、条目组、条目和自定义事件使用本 Mod 的短名。完整名称保持有效。在另一个 Mod 初始化期间，如果它调用你的 DLL 导出的函数，你的函数再直接用短名查询，按你所在的 Mod 解析。需要查询对方的资源时传完整名称。假设当前 Mod 的 ID 是 `ExampleMod`，下面两次查询指向同一接口。

```cpp
auto local = info->getModInterface("Stats");
auto named = info->getModInterface("ExampleMod:Stats");
```

- `RegisterTag(ModType::Plant, "Shooters", "TestPlant")` 声明本地标签和本地成员。`"#Peas"`、`"?RarePlant"`、`"?#RarePeas"` 也在本 Mod 下解析。其他 Mod 的子标签写 `"#OtherMod:Peas"`。
- `RegisterModEntry("Core:Rewards", "Bonus", &bonus)` 将本地条目加到 Core 的组。查询时组和条目分别解析，`getModEntry("Core:Rewards", "Bonus")` 找的是 `ExampleMod:Bonus`。枚举得到的名称保留完整 ModId。
- `RegisterCustomEvent` 和 `PostCustomEvent` 使用相同的名称规则。跨 Mod 订阅和发布要指定事件所属 Mod。
- 依赖声明、外部数据包与存档中的稳定名称继续填写完整标识。旧加载器不一定能识别短名，需要兼容时传完整名称。

## 关卡、优先级与掉落

要在原版操作的中途接管剩余逻辑，可使用第 8 版的[分段事件与戴夫教程](EventStages.md)。[示例关卡](DaveLesson.inl)用 `INewMiniGame::OnBoardStage` 拦截提前铲除，并在 `IPlantEvent::OnPlantStage` 中只替换发射的子弹。

~~~cpp
class MyBoardEvent : public IBoardEvent
{
public:
    bool CanPlantAt(Board*, int x, int y, SeedType type) override
    {
        return !(x == 0 && y == 2 && type == SEED_POTATOMINE);
    }

    void AddSunMoney(Board*, int& amount) override
    {
        if (amount == 25) amount = 30;
    }
};

// 写在 ModInit 中
// static MyBoardEvent event;
// if (!registry->RegisterBoardEvent(&event, EventPriority::High)) return false;
~~~

这是全局示例，会影响原版关卡及新增小游戏。只改一关时优先使用 `INewMiniGame`，或先比较当前关卡标识。

- [IBoardEvent](ModInterface/IBoardEvent.h) 包含初始化、排波、开始、读档、波次开始、更新、绘制、结束、种植、阳光、小推车和键鼠事件。C++ 波次和格子坐标从 0 开始，数据文件的 `Wave.1` 对应第一波。开局布阵放在 `StartLevel`，续关由 `OnLoaded` 恢复，避免重复生成。
- `CanPlantAt` 返回 false 额外禁止种植，true 继续原来的检查。`ChooseLawnMower` 可替换原版挑选的初始车和备用车，传入注册过的新类型。直接创建的小推车保留指定类型。`AddSunMoney` 修改本次阳光收入，调到 0 可取消。
- 顺序为 `Highest`、`High`、`Normal`、`Low`、`Lowest`。同级按注册顺序。已有的植物、子弹、僵尸、动画、小推车、掉落物、场地物品事件注册后可用 `SetEventPriority` 调整。同一对象自身的回调保持原有语义。
- 局内可操作时，按键绑定先于全局 `KeyDown`。按键、鼠标按下或松开返回 true 表示已处理。绘制前后自动保存和恢复图形状态，资源仍由各自的所有者管理。
- [ILootModifier](ModInterface/ILootModifier.h) 在原版确认普通掉落资格后接收 `ZombieLoot&`。`Add(type, count)` 可累计追加至多 50 个。检查返回值，超额时此次追加会失败。`Clear()` 清除已追加的内容，`mSkipOriginal` 跳过后续随机掉落，关卡奖励和击败记录仍由原流程处理。

## 多页卡槽

在 `INewMiniGame::GetLevelSettings` 中指定总槽数。以下示例给自由选卡关卡开放 12 个卡槽。

```cpp
void GetLevelSettings(MiniGameSettings& theSettings) override
{
    theSettings.mChooseSeeds = 1;
    theSettings.mSeedSlots = 12;
}
```

- 上方卡槽每页 10 张。超过 10 槽时菜单下方显示左右箭头和页码，在选卡和对战中都能循环翻页。选入新卡时自动显示目标页，下方植物列表保留原页。选满或选完全部可用卡后可以开始。
- 固定卡组用 `MiniGameDefinition::mSeedTypes` 和 `mSeedCount`，按列表长度分页。传送带的列表决定发卡顺序，默认保留 10 槽，使用 `mSeedSlots` 增加容量。示例见 [SeedBankPages](../Examples/SeedBankPages/data/Fudimo.ini)。
- 额外卡片按需分配，受 32 位进程可用内存和整数寻址范围限制。翻页不移动卡片，未显示的卡仍更新冷却。中途存档会记录页码和扩展槽的状态。

用新版头文件重新编译 Mod，保留 `[]` 写法。第 11 槽的下标是 10，`mIndex` 在所有页使用同一套下标。先检查总槽数，空槽的 `mPacketType` 为 `SEED_NONE`。

```cpp
SeedBank* bank = theBoard->mSeedBank;
if (bank && bank->mNumPackets > 10 && bank->mSeedPackets.Contains(10))
{
    SeedPacket& packet = bank->mSeedPackets[10];
    if (packet.mPacketType != SEED_NONE)
        packet.mRefreshCounter = 0;
}
```

前 10 槽仍在原版对象内。不要用 `&bank->mSeedPackets[0] + i`、`sizeof` 或整块复制访问后续页。旧版 Mod 二进制中的原生数组寻址需要重新编译才能识别扩展槽。

### 读写当前页和监听翻页

`pvz:ModAPI>=6` 提供本节功能。兼容旧加载器时先检查 `info->hasBoardExtensions()`。以下例子适用于选卡和对战，`info` 为 `IModInformation*`。

```cpp
bool ShowNextPage(IModInformation* info, Board* board)
{
    if (!info || !board || !info->hasBoardExtensions()) return false;
    auto bank = board->mSeedBank;
    SeedBankPage page;
    if (!info->getSeedBankPage(bank, page) || page.mPageCount < 2) return false;
    return info->setSeedBankPage(bank, (page.mPage + 1) % page.mPageCount);
}
```

- `SeedBankPage` 是查询时的快照。页码和槽号从 0 开始。12 槽的第二页返回 `mPage = 1`、`mPageCount = 2`、`mFirstSlot = 10`、`mSlotCount = 2`、`mTotalSlots = 12`。`page.Contains(11)` 为真。无卡槽时查询返回 false，`mPage` 重置为 -1。
- `info->getSeedPacket(bank, 11)` 读取整组的第 12 槽，无需先翻页。下标越界或接口不可用时返回 `nullptr`。槽内可能还没有卡，需另查 `mPacketType`。卡槽重建后重新取指针。
- `setSeedBankPage` 拒绝越界页码。重复设置当前页成功且不发送通知。只在成功切换后向 `IBoardEvent` 第 2 版发送 `SeedBankPageChanged(Board*, SeedBank*, int oldPage, int newPage)`。恢复存档页码时不触发，回调中再次翻页会失败。
- `IBoardEvent::MouseWheel(Board*, int x, int y, int delta)` 在对战中先于小游戏的 `MapMouseWheel` 收到滚轮输入。返回 true 会消费这次输入。仅观察时返回 false，让关卡继续处理缩放。坐标相对 Board 控件，转换方法见[地图坐标](../Fudimo_PVZModLoader/MiniGameMap.md#坐标与存档)。

### 场地接口测试关

[BoardApiTest.inl](BoardApiTest.inl) 复用 `MyHillsGame` 的地形、方向键和滚轮缩放，入口在 [Mod.cpp](Mod.cpp) 的 `ModInit`。只有 `hasBoardExtensions()` 成功时才注册本关和它的监听器。

- `Events` 是全局监听器。先对照注册返回的 `GameMode`，只在本关上方卡槽里消费滚轮。键盘和滚轮都调用 `Turn`，游戏自带箭头同样会触发 `SeedBankPageChanged`。回调只记录页码，不在回调中二次翻页。
- `Game::DrawBank` 每帧重新查询快照，用全局下标读取末槽，对比 `getSeedPacket` 和 `mSeedPackets[i]` 返回的地址。第 3 页只有 3 槽，`Contains` 判断的是槽位是否属于当前页。
- `Game::DrawCursor` 先通过 `getBoardMap` 取得本局地图。用 `ScreenToWorld` 查格子，用 `ScreenToBoard` 得到原版对象坐标，再用 `BoardToScreen` 把圆环画回鼠标处。离开视口或落在缩放留白中就停止高亮。图形只修改 `GraphicsEx` 副本的裁剪范围。
- `Sample` 记录冰豌豆、阳光、推车和梯子，再沿冰豌豆的附件找到粒子系统、发射器和第一颗粒子。粒子系统用 `ParticleTryToGet`，单颗粒子用 `TodParticleTryToGet`。按 ID 查询失败时不再解引用，续关时重新取样。
- `TestDataArray` 只操作 Mod 自建的对象池。释放第一项后复用原槽，检查旧 ID 不能查询或释放新对象。游戏对象仍由各自的原版生命周期管理。

## 卡槽、费用和冷却

用 [ISeedPacketEvent](ModInterface/ISeedPacketEvent.h) 处理原版和新增卡片。这个例子让向日葵及其模仿者的冷却减半。

~~~cpp
class FastSunflower : public ISeedPacketEvent
{
public:
    void GetRefreshTime(SeedType type, SeedType target, int& time) override
    {
        if ((type == SEED_IMITATER ? target : type) == SEED_SUNFLOWER)
            time /= 2;
    }
};

// 放在 ModInit 内
// static FastSunflower event;
// if (!registry->RegisterSeedPacketEvent(&event)) return false;
~~~

- `GetPlantCost` 接收当前关卡的基础费用。原版仍会计算生存无尽的升级植物附加费用。直接读 `Plant::GetCost` 得到原始价格，局内显示和付款使用 `Board::GetCurrentPlantCost`。
- `GetRefreshTime` 会在查询、种下后及生存模式重新选卡时生效。僵尸卡沿用原版零冷却。这两个数值回调可能被频繁查询，请勿在其中付款或消耗次数。嵌套查询同一类型会跳过该数值的事件，建议直接修改传入的值以保留前面 Mod 的调整。
- `CanPickUp` 返回 false 时，查询和直接点击都会被拦截。`MouseDown`、`Draw` 和 `FlashIfReady` 返回 true 表示已接管本次操作。`Update` 在原更新前运行。`WasPlanted` 在成功使用后、原版计算冷却或移除传送带卡片前运行。
- 在 `Draw` 里调用 `thePacket->Draw(g)` 可以先画原卡面，再画自己的角标。此时返回 true，避免再次绘制。同一卡槽的同一种事件不会递归分发，其他卡槽和其他事件仍可触发。`Update`、`WasPlanted` 是通知，请勿在其中再次调用对应的原版函数。
- 特殊卡在 [INewSpecialSeedCard](ModInterface/INewSpecialSeedCard.h) 中定义。名称和说明可直接用 `Plant::GetNameString` 和 `Plant::GetToolTip` 查询。卡槽中的特殊卡先检查场景、关卡与全局种植限制。付款后调用 `OnPlanting`，返回 false 会退回本次扣款，Mod 自己生成的对象仍需自己处理。传送带不扣费。
- 卡槽会被复用。用 `CapabilityTarget::SeedPacket` 附加接口时，同时核对当前卡片类型，不能把卡槽指针当成永久的卡片编号。

[模板](ExampleEvents.inl) 里把 `PeaDiscount` 从 0 改成 25、`PeaRefreshPercent` 从 100 改成 50，再按 F8。费用 100、冷却 750 的豌豆射手变为 75 和 375。其他 Mod 加入 `shared:peas` 的植物和它们的模仿者也生效。已开始的冷却不会中途跳变。

## Mod 之间交换信息

| 需求 | 怎么写 |
| --- | --- |
| 让其他 Mod 查询服务 | 提供方调用 `RegisterModInterface("Stats", &stats)`。使用方调用 `info->getModInterface("ExampleMod:Stats", 1)`，成功后才按双方约定的 `IStats*` 使用。 |
| 给现有对象附加一个接口 | `RegisterCapability(CapabilityTarget::Board, "Stats", &provider)` 配合 `getCapability(CapabilityTarget::Board, board, "ExampleMod:Stats")`。提供方先检查对象，无对应能力时返回空指针。 |
| 多个 Mod 增加同类条目 | `RegisterModEntry("Core:Rewards", "Bonus", &bonus)`。条目名自动加上提供者的 ModId。查询方依次用 `getModEntryCount`、`getModEntryName` 和 `getModEntry`。 |
| 启动阶段发一次消息 | `unsigned char show = 1;` 后调用 `registry->SendModMessage("ExampleMod", "ShowStats", &show, sizeof(show))`。发送期仅限 `ModInit`、`AfterRegistration`。消息会复制，单条最多 64 KiB，队列最多 4096 条、4 MiB。 |
| 局内同步事件 | `RegisterCustomEvent("Core:Hit", &listener, 1, EventPriority::High)` 订阅，发布方在游戏主线程调用 `PostCustomEvent("Core:Hit", &hit)`。最低版本针对双方约定的数据接口。 |
| 让其他数据包添加内容 | 在 Core 注册 `RegisterDataSection("Rewards", &reader)`。任意数据文件的 `[Core:Rewards]` 会交给它处理。每个文件的同名段合并，保留行号、键值和来源 ModId。 |

服务、条目和对象能力都有最低版本检查。对象能力支持 `Board`、`Plant`、`Zombie`、`Projectile`、`Reanimation`、`LawnMower`、`Coin`、`GridItem` 和 `Player`。不要跨对象销毁、关卡切换或读档保留其指针。

自定义事件中，`OnEvent` 返回 true 时结束分发，发布者收到 `ModEventResult::Cancelled` 后应自行取消操作。没有监听者或无人取消时为 `Continue`。无效调用、在处理期间再次发布同名事件或嵌套超过 16 层时为 `Invalid`。消息、事件数据和 INI 段视图只在回调期间有效，需长期使用的内容请自行复制。

## 配置和重载

~~~cpp
static int bonusEvery = 0;
static float opacity = 0.8f;
static bool visible = false;
static char title[32] = "Pea shots";
// 在 ModInit 中逐项检查返回值
// registry->RegisterConfigInt("BonusEvery", bonusEvery, 0, 10000, "奖励间隔");
// registry->RegisterConfigFloat("PanelOpacity", opacity, 0.1f, 1.0f);
// registry->RegisterConfigBool("ShowStats", visible);
// registry->RegisterConfigString("PanelTitle", title, sizeof(title));
~~~

初值即默认值。变量和缓冲区必须长期有效。配置名使用 1～128 个英文字母、数字、点、短横线或下划线。说明可省略，最长 512 字节且不能换行。注册按键时使用 `RegisterKeyBinding` 和 [IKeyBinding](ModInterface/IKeyBinding.h)。`getKeyBinding("ExampleMod:ToggleStats")` 返回实际键值，0 代表解除绑定，-1 代表查不到。

首次创建的 `FudimoConfig.ini` 使用 UTF-8，最大 64 KiB。已有文件不会被启动过程重写。缺项用初值，已注册的项重复或越界会记录日志。局内主线程调用 `ReloadModConfig()` 会先校验所有配置，再一起应用。失败时保留全部原值。`ReloadModData()` 可更新[数据包数值和掉落](../Examples/README.md)及可重载的自定义段。`ReloadResourcePacks()` 处理显式资源映射。参见[第 9 版扩展接口](Api9.md)。

## 选择数据的保存位置

| 保存的内容 | 注册接口和时机 |
| --- | --- |
| 一个游戏对象自己的状态 | 沿用对应的 `IObjectSave<T>` 派生接口，跟随对象读写。 |
| 一个自定义小游戏特有的状态 | 沿用 [INewMiniGame](ModInterface/INewMiniGame.h) 的关卡存档接口。 |
| 适用于所有关卡的本局状态 | `RegisterBoardSave("Stats", 1, &save)`，继承 [IBoardSave](ModInterface/IBoardSave.h)。续关成功并恢复地图后再执行 `ReadingData`，随后通知 `OnLoaded`。 |
| 同一玩家跨关卡的进度 | `RegisterPlayerSave("Shots", 1, &save)`，继承 [IPlayerSave](ModInterface/IPlayerSave.h)。按 `PlayerInfo::mId` 区分玩家，改名不换档。 |

本局和玩家存档都使用 ModId、项名及正整数版本。每项最多 4 MiB，每种存档各有 16 MiB 总限制。只写自己的字节数据，不写指针、对象地址和临时类型编号。`SavingDataFree` 与分配方式配对，读取时检查长度和值域。没有本局数据时可用 `ShouldSave` 跳过。读取旧关卡没有对应项时，沿用初始化值。

玩家文件位于 `%LOCALAPPDATA%\Fudimo_PVZModLoader\Player<编号>.dat`。不同游戏副本使用同一个 Windows 用户目录，测试时请备份。原版玩家写入成功后才保存扩展项。`ShouldSave` 返回 false 会保留上次该项内容。实现 `ResetData` 重置对应玩家，版本升级可在 `ReadOldVersion` 中导入旧数据。暂时停用的 Mod 的数据保留。

遇到不兼容的本局数据时，选择「否」保留原档并返回。玩家数据不兼容时选择「否」保护旧项，不参与覆盖。新建玩家碰到同编号旧文件时，选择「否」会尝试将旧文件保留为独立备份，失败则阻止本次进程误读或覆盖。选择「是」才清理冲突数据。

<a id="memory64"></a>
## 64 位共享存储

从 `IModInformation::getIMemory64Api()` 取得 [IMemory64Api](ModInterface/IMemory64Api.h)，再调用 `GetMemory64()` 取得当前 Mod 的 [IMemory64](ModInterface/IMemory64.h)。同一个入口可缓存，所属 Mod 由发起 `GetMemory64()` 调用的 DLL 决定。不要向其他 Mod 传递已取得的块接口或块 ID。

第 7 版之前的加载器会在第一步返回空指针。未启用扩展、辅助进程不可用或调用方未登记时，第二步返回空指针。若依赖此接口，在 `ModMetadata.xml` 里声明 `<DependModId>pvz:ModAPI&gt;=7</DependModId>`，并处理玩家关闭扩展的情况。可选功能可以退回小缓存或从磁盘分段读取。

```cpp
bool TestSharedData(IModInformation* info)
{
    auto api = info->getIMemory64Api();
    auto memory = api ? api->GetMemory64() : nullptr;
    if (!memory) return false;

    // 64 位长度和偏移。此处仅触碰 4 GiB 边界附近的页面。
    constexpr uint64_t end = 1ULL << 32;
    uint64_t value = 12345, result = 0;
    auto id = memory->Allocate(end + 4096);
    if (!id) return false;
    bool ok = memory->Write(id, end - 4, &value, sizeof(value)) &&
              memory->Read(id, end - 4, &result, sizeof(result)) && result == value;
    return memory->Release(id) && ok;
}
```

| 调用 | 约定 |
| --- | --- |
| `Allocate(bytes)` | 返回当前 Mod 的非零块 ID。大块先预留，按访问范围提交。预留成功后仍需检查每次读写结果。 |
| `OpenResource(name)` | 等游戏资源加载完成后，在游戏线程传入相对路径。先查原版 PAK 表（含已注册的 Mod 包），再按当前 Mod、游戏目录的顺序查找。空文件、缺失或无效路径返回 0。成功时返回只读块。 |
| `GetSize(id)` | 返回块的字节数，未知 ID 返回 0。 |
| `Read`、`Write` | 接收 ID、64 位字节偏移、本地缓冲区指针和 32 位字节数。缓冲区须覆盖请求长度。大请求按窗口传输，失败时之前的窗口可能已经完成。写入同一区域时由调用者同步。 |
| `Release(id)` | 用完后释放。重复释放会返回 false。ID 只在本次运行的所属 Mod 内有效，请勿保存到存档。 |
| `GetStats(stats)` | 填写 [Memory64Stats](ModInterface/Internal/Memory64Stats.h)，返回服务是否在线。进程 ID、块数和分类字节数统计整个游戏实例。逻辑容量与物理占用不同。 |

适合存储大地图的非活动数据、原始资源、自定义缓存和中间计算结果。请先序列化包含指针的 C++ 对象。辅助进程退出时已有块由游戏句柄继续持有，保留原先的接口指针以读取或释放，新的分配会失败。

加载器在包注册完成后释放游戏里的整包视图，原版仍负责读取索引、查找和解码。打开的包内文件保留该文件的视图直至关闭。**单个包仍要能完成 1051 的初次映射和解析**。超过 64 KiB 的地图初始格子按窗口读取，修改或通过 `[]` 暴露的格子在本局独立保存。由加载器独占、具有普通像素缓冲的新增植物、僵尸和小推车预览帧闲置 300 次更新后可换出。原版缓存、活动游戏对象和渲染器纹理仍由游戏管理。

### 闲置贴图

启用「64 位内存扩展」后，无需手动调用 `Allocate`。加载器会跟踪 `RegisterNewImage`、`RegisterNewImageFromFilename`、Mod 通过原版 `GetImage` 加载的图片，以及新增动画引用的新增贴图和生成的图集。预加载和首次播放时加载的动画都能登记。同一张图供多个轨道使用时，只存一份像素。

- 加载期间就开始管理像素。所有 Mod 的可换出 CPU 像素共用本地软预算。4 GiB 地址空间下为 2048 MiB，2 GiB 地址空间下为 1024 MiB。超出时优先换出最近最少使用的图，刚加载返回的图片保留在本地。加载完成后，预算内连续 300 次游戏更新未使用的图仍逐张换出。
- 按播放顺序连续调用 `theApp->GetImage(...)`，保留每张图的 `Image*`，播放时只把当前帧传给 `DrawImage`。连续绘制同一 Mod 相邻的两张图后，下一次游戏更新会尝试预取后一张。单张超过 16 MiB、没有可用预算或播放顺序改变时可按需恢复，首次播放和循环回到开头也能正常绘制。
- 换出成功后，加载器在主线程通过原版 `Remove3DData` 释放不再使用的纹理，每次更新最多 8 张。图片提前恢复或销毁会取消等待中的回收。下次需要时由渲染器重新创建纹理。
- 估算一组 ARGB 帧的解码量可用 `宽 × 高 × 4 × 帧数`。例如 1,400 张 1400 × 600 图片约为 4.38 GiB。PNG 文件大小不能直接换算为解码量。游戏仍要容纳单张图的解码工作区、在用图片、已固定的像素和渲染器缓存，辅助进程也需要足够的系统提交额度。
- 保存 ARGB、调色板及索引，或原版保留的原生透明度数据。原有 `Image*` 和动画定义地址保持不变。`Memory64Stats::mFrameBytes` 合计当前已换出的预览帧和贴图像素字节数。
- 只接管 1051 原生的 `MemoryImage` 和 `DDImage`。原版资源表内的图片、易变图、锁定中或外部绑定的 DirectDraw 表面不会参与换出。加载阶段各线程只回收自己管理的图片。加载完成后仍跨线程使用的图片会保留在本地。
- 仅需绘制时，直接传 `Image*` 给绘图函数。Mod 通过 `GetBits()` 或新版 MSVC SDK 的 `mBits`、`mColorTable` 等字段取用像素后，加载器会停止自动换出该图。仍须遵守原版对象生命周期，修改像素后调用 `BitsChanged()`。
- 旧 DLL 直接读取字段或使用硬编码偏移时，加载器无法拦截读取。请改用 `GetBits()` 或使用新版头文件重新编译。MSVC 下需要检查布局时可用 `offsetof(Sexy::MemoryImage, mBitsStorage)`。直接读写这个底层字段会绕过恢复和地址保护。

[BoardApiTest.inl](BoardApiTest.inl) 的 `TestMemory64` 同时演示跨界读写和 `images\\fudimo_terraces.png` 的只读访问。进「场地接口测试」按 `M` 即可运行。

## 自己绑定豌豆射手的头部和卡面

[PeashooterExample.inl](PeashooterExample.inl) 默认 `Enable = false`。需要时启用并重新编译 Mod。它只给 `BoundPea` 注册绑定流程。

1. 在 `INewPlant::Initialize` 中取回原版已创建的身体，确认没有现存头部，再检查身体绑定轨和 `anim_head_idle`。
2. 以身体动画的类型创建头部，设置循环、速率及图层，保留 `mHeadReanimID`，调用 `AttachToAnotherReanimation` 挂接。缺少所需轨道时直接返回。
3. 在 `AfterRegistration` 查询本植物的真实类型，在 `LoadingCompleted` 用 `MakeCachedPlantFrame` 生成独立卡面。不要让两个缓存槽共用同一个待释放的图片指针。

框架不根据动画外观替 Mod 决定头部、卡面或攻击行为。需要不同的动作、弹道或图案时，在自己的植物实现中处理。
