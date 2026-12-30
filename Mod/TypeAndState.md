# 用稳定标识查类型和保存扩展数据

[示例 Mod](Mod.cpp) 用 `getNewZombieType("WaveZombie")` 查到出怪用的僵尸。调换注册顺序或在前面插入其他僵尸后，代码仍会指向它。

在 `ModMetadata.xml` 的 `<Mod>` 内声明 `<DependModId>pvz:ModAPI&gt;=3</DependModId>`。用新版 SDK 编译 Win32 Mod，同时更新加载器、Mod DLL 和生成的 `FudimoMod.ini`。`IObjectRegistry` 第 9 版、`IModInformation` 第 4 版和 `IExtraClass` 第 2 版起提供基础查询。新增的[戴夫对话](EventStages.md)需要 `pvz:ModAPI>=8` 和第 10 版注册器。需要兼容旧版加载器时，先调用 `info->hasStateExtensions()` 判断支持情况。

## 查询实际编号

~~~cpp
auto info = registry->getIModInformation();
int first = info->getNewCursorStartType();                   // 本 Mod 光标起点
int ruler = info->getNewCursorType("GridRuler");             // 本 Mod 光标
int other = info->getNewCursorType("OtherMod", "GridRuler");
int plant = info->getNewPlantType("TestPlant");
int otherPlant = info->getNewPlantType("OtherMod:TestPlant");
int zombie = info->getNewZombieType("WaveZombie");
int firstZombie = info->getNewZombieStartType("OtherMod");
int level = info->getNewGameModeType("TerraceHeights");
int nativePea = info->getNewPlantType("pvz:SEED_PEASHOOTER");
int nativeMusic = info->getNewMusicType("pvz:MUSIC_TUNE_DAY_GRASSWALK");
int guide = info->getNewCrazyDaveDialogType("FirstLesson"); // 第 8 版，注册戴夫教程后查询
int nativeFoley = info->getNewFoleyType("pvz", "FOLEY_SUN");
~~~

每类 `X` 都有 `getNewXStartType()`、`getNewXStartType(modId)`、`getNewXType(typeId)` 和 `getNewXType(modId, typeId)`。单参数查询也接受 `ModId:TypeId`。用双参数时把本地 ID 单独传入第二个参数。类型表不同的对象可以使用相同的 ID。光标保留 `CursorType` 返回类型，可以直接赋给 `int`。

## 省略本 Mod 的标识

`info->getModId()`、`getModName()`、`getModDescription()`、`getModAuthor()`、`getModVersion()`、`getModuleHandle()`、`getModDllName()`、`getModDllDirectory()`、`isModLoaded()` 和 `isDataPack()` 省略参数时查询当前调用的 Mod DLL。显式传入其他 Mod 的 ID 仍有效。`registry->SendModMessage(key, data, size)` 将消息发给自己，跨 Mod 使用原有的四参数重载。

`getType(ModType::Plant, "TestPlant")` 使用本 Mod 的类型。查其他 Mod 仍写 `getType(ModType::Plant, "ExampleMod:TestPlant")`，原版写 `"pvz:SEED_PEASHOOTER"`。接口、标签和条目的[短名规则](Extensions.md#本-mod-的短名)需要新版加载器。跨 DLL 调用时，以实际调用接口的模块为准，无法确定归属时应显式填写 ModId。

指定扩展数据范围时可直接传 `ExtraClassScope`，例如 `extra->getTypeExtraClassPointer(ModType::Plant, type, ExtraClassScope::Player)`。跨 Mod 读取仍在范围参数前写入提供者的 ModId。

- 类型查询失败返回 `-1`，光标返回 `CURSOR_TYPE_INVALID`。先判断结果，再转成相应枚举。标识按大小写精确匹配，正式注册结束后可使用已解析的旧名。
- `ModInit` 开始时即可按 `pvz:枚举名` 查询已收录的原版编号。原版音乐和 Foley 也可直接查询，动态分配的音效槽要等资源加载。
- 在 `ModInit` 内先注册再查询。依赖另一 Mod 时应在清单声明依赖，或在 `IModEvent::AfterRegistration` 中统一解析。此时 DLL 和数据包均已注册。旧接口已预分配的起点只能表示插入位置，无法证明有对象。其余类型在分配后才有起点。音效等类型可能不连续。
- 特殊卡排在所有 Mod 的植物后面。`getNewSpecialSeedCardType("Seal")` 和直接返回整数的起点查询在注册期间返回 `-1`。需要回填时用旧的 `getNewSpecialSeedCardStartType(int& value)` 或 `getNewSpecialSeedCardStartType(modId, value)`，接收变量须保持有效到注册结束。
- 使用稳定的 `GetTypeId()`、`GetReanimationId()` 或关卡 ID。旧接口没有提供 ID 时，兼容编号形如 `@0`，顺序改变时可能指向其他对象。自己写存档时可用 `getTypeName(kind, type)` 取全名，读档时用 `getType(kind, fullName)` 重新解析。
- 需要按类别遍历时，可以直接用 `getNewStartType(kind[, modId])`、`getNewType(kind, typeId)` 或 `getNewType(kind, modId, typeId)`。下表中的名称均可替换函数名里的 `X`。

| 用途 | X |
| --- | --- |
| 植物、僵尸和战场 | Plant、SpecialSeedCard、Projectile、Zombie、Reanimation、LawnMower、Coin、GridItem、Background、Cursor、GameMode |
| 效果和场地 | Particle、Trail、GridSquare、PlantRow、GameObject、Emitter、ParticleField、Curve、PoolEffect、CutScene、GameScene、RenderItem |
| 商店、花园和界面 | StorePage、StoreItem、Garden、MessageStyle、Advice、AlmanacPage、Award、Dialog、ChallengePage、PottedPlantNeed、ZenTool、CrazyDaveDialog |
| 装备、动作和外观 | Helm、Shield、MagnetItem、ProjectileMotion、CoinMotion、AttachEffect、FilterEffect、DrawVariation、ScaryPot、PlantingReason |
| 音频 | Music、Foley、Sound |

类型查询和起点查询统一使用 [ModTypeQueries.inl](ModInterface/Internal/ModTypeQueries.inl) 中的名称。旧代码里的 `MiniGame`、`ZenGarden`、`AwardScreen`、`ParticleSystem`、`ParticleEmitter` 查询后缀依次改为 `GameMode`、`Garden`、`Award`、`Particle`、`Emitter`。例如，用 `getNewEmitterType("Spark")` 查发射器类型。实例数据仍按具体对象访问。

### 命名音频

三个注册函数都接受可选的最后一个参数 `theTypeId`。要按稳定名称查找时传本 Mod 的本地名。

~~~cpp
// ModInit 中注册，sample 要一直有效。
static int sample = -1;
if (!registry->RegisterNewSound("sounds/click.wav", sample, "ClickSample"))
    return false;
FoleyParams params = {};
params.mSfxID[0] = &sample;
auto click = registry->RegisterNewFoley(params, "Click");
auto song = registry->RegisterNewMusic("music/intro.ogg", true, 0, "Intro");
~~~

`getNewMusicType("Intro")` 返回曲目 `MusicTune`，`getNewFoleyType("Click")` 返回 `FoleyType`。`getNewSoundType("ClickSample")` 返回当前的音效槽号，建议在 `LoadingCompleted` 后查询。尚未加载、加载失败或已释放时返回 `-1`。同一音效的别名共用一份状态。音效换槽后保留自己的数据。音频设备尚未分配槽位时，存档回调可读取 `mName`，此时 `mType` 为 -1。

## 跨帧跟踪场上对象

想在几帧后寻找同一颗子弹，可以在创建或首次访问时用 `board->ProjectileGetID(projectile)` 取得 `ProjectileID`，在同一局的后续回调里重新查询。这里传入已保存的完整编号。

```cpp
Projectile* FindShot(Board* board, ProjectileID id)
{
    auto shot = board ? board->ProjectileTryToGet(id) : nullptr;
    return shot && !shot->mDead ? shot : nullptr;
}
```

下列方法随新版 SDK 提供。`GetID` 接受对象指针，指针为空、来自其他池、未对齐或槽位已释放时返回 0。`TryToGet` 接受对应类型的完整 ID，槽位释放或已被别的编号占用时返回 `nullptr`。

| 持有者 | ID 类型 | 取编号 | 按编号找对象 |
| --- | --- | --- | --- |
| `Board` | `ProjectileID` | `ProjectileGetID` | `ProjectileTryToGet` |
| `Board` | `CoinID` | `CoinGetID` | `CoinTryToGet` |
| `Board` | `LawnMowerID` | `LawnMowerGetID` | `LawnMowerTryToGet` |
| `Board` | `GridItemID` | `GridItemGetID` | `GridItemTryToGet` |
| `LawnApp` | `AttachmentID` | `AttachmentGetID` | `AttachmentTryToGet` |
| `LawnApp` | `ParticleEmitterID` | `ParticleEmitterGetID` | `ParticleEmitterTryToGet` |
| `LawnApp` | `ParticleID` | `TodParticleGetID` | `TodParticleTryToGet` |

- `LawnApp::ParticleGetID` 和 `ParticleTryToGet` 仍指整个粒子系统。发射器和单个粒子用表中各自的方法。效果系统未就绪或已销毁时，新方法返回空值。
- 对象标记死亡后可能尚未从池中释放，需要时检查 `mDead`。同一地址可能被新对象复用，不能先保存指针，过几帧才取 ID。请在换场、重开、退出图鉴演示时丢弃此前的编号。
- 原版 ID 的高 16 位是循环分配的键，低 16 位是槽号。长时间运行可能绕回，同一数值也可能出现在其他对象池。跨局数据请按类型名称和自己的持久标识管理。Mod 自有 `DataArray<T>` 可以用 `DataArrayFreeByID(id)` 释放，游戏对象应走各自的死亡和清理流程。
- 第 6 版加载器在有空闲槽的原版存档对象池中，用首个空闲槽的闲置字节记录下一次分配键（`DAK1`）。这不会改变原版块长或存活对象的 ID。旧档没有该记录时按存活键和尾部空槽估算，无法追溯所有历史复用次数。读档时会检查槽号、计数和空闲链，异常时走存档处理提示。

## 新增音乐与续关

使用 `registry->RegisterNewMusic("music\\stage.ogg", true, 0, "StageTheme")` 注册关卡音乐，更新版本时保持 Mod ID 和曲目标识不变。返回的 `MusicTune` 可以赋给关卡的 `mMusicTune`。只在当前进程使用该数值，避免把它写成自定义存档中的永久编号。

- 第 6 版加载器在保存新增曲目时写入 `MUS1`。续关按名称解析本次运行的曲目和文件编号，恢复循环与暂停状态。未命名的 `RegisterNewMusic` 曲目按 Mod ID、相对路径、默认循环和起始偏移匹配。重命名资源时优先使用命名注册。
- 原版曲目按曲目重建主音轨和伴奏编号。旧档的新增曲目若只有数字编号，续关时由关卡重新选曲。带 `MUS1` 的存档需要新版加载器读取。
- 若带标识的曲目已经卸载，选择“否”会保留存档并退出读取，选择“是”会清理失效引用并重新选曲。存档其余部分也损坏时，仍按异常存档提示处理。

## 注册 ExtraClass 和 Save

在 `ModInit` 中注册一次。下面给每条拖尾加一个计数器，给光标类型加一份关内状态，再为玩家保留一个名为 `Panel` 的界面状态。

~~~cpp
bool RegisterCounters(IObjectRegistry* r)
{
    return r->RegisterTrailExtraClass(sizeof(int)) &&
           r->RegisterCursorExtraClass(sizeof(int)) &&
           r->RegisterUIExtraClass("Panel", sizeof(int));
}

void CountTrail(Trail* trail, IExtraClass* extra)
{
    auto count = static_cast<int*>(extra->getTrailExtraClassPointer(trail));
    if (count) ++*count;
}
~~~

`RegisterXExtraClass(bytes)` 为当前 Mod 追加一段清零的字节空间。对相同目标重复注册时大小累加。`getModXExtraClassSize()` 返回总长度，`setXExtraClassData(object, data, bytes)` 从头写入，越界或对象无效时返回 `false`。读取其他 Mod 的数据时，将所属 Mod ID 传给对应的长度、读取或写入接口。独立对象在自己的 `Dispose` 回调中仍可访问数据。关卡计数可以在 `EndLevel` 中读取。对象销毁、数组移动、切换玩家及读档后需要重新取指针。

以下新目标会自动保存 ExtraClass 的原始字节。只存可直接复制的值。指针、容器和运行时编号需要自行转换。每份 ExtraClass 的累计大小最多 1 MiB，保存时还受关内块或玩家记录总大小限制。

| 绑定对象 | X 和取值方式 |
| --- | --- |
| 实例 | SeedPacket、ParticleSystem、ParticleEmitter、Particle、Trail、Attachment、AttachEffect、GameObject、MagnetItem、PottedPlant。可传对象指针，GameObject 的数字参数用完整对象 ID |
| 所属对象的部件 | Helm、Shield 传 `Zombie*`。ProjectileMotion、CoinMotion 分别传 `Projectile*` 和 `Coin*`。ScaryPot、ZenTool 传相应的 `GridItem*` |
| 场地和玩家 | `getBoardExtraClassPointer(board)`、`getPlayerExtraClassPointer(player)`、`getGridSquareExtraClassPointer(board, x, y)`、`getPlantRowExtraClassPointer(board, row)` |
| 按类型，随本关 | SpecialSeedCard、Background、Cursor、GameMode、MessageStyle、ParticleField、Curve、PlantingReason、PoolEffect、CutScene、RenderItem、CrazyDaveDialog。传实际类型整数 |
| 按类型，随玩家 | StorePage、StoreItem、Garden、Advice、FilterEffect、DrawVariation、PottedPlantNeed、AlmanacPage、Award、Dialog、ChallengePage、GameScene、Music、Foley、Sound。传实际类型整数 |
| 自定义名称，默认随玩家 | Named、Font、Image、TypingCheck、UI。注册和访问都要传相同的本地名称，如 `getUIExtraClassPointer("Panel")`。这些资源可以按名保存状态 |

`PottedPlant` 和 `Player` 随玩家保存，其他实例随本关保存。`SeedPacket` 绑定卡槽。`ParticleSystem`、`ParticleEmitter` 和 `Particle` 的实例分别是粒子系统、发射器和单颗粒子。原有植物、僵尸、子弹、动画、小推车、掉落物和场地物品保留旧存档结构和各自的注册接口。

若需要让相同类型的所有实例共享数据，所有 48 类都能用 `RegisterTypeExtraClass` 和 `RegisterTypeSave`。下面给每种植物保存一份玩家统计。注册与访问使用同一作用域。

~~~cpp
// ModInit
registry->RegisterTypeExtraClass(ModType::Plant, sizeof(int), ExtraClassScope::Player);
// 玩家已载入
auto extra = info->getIExtraClass();
auto count = static_cast<int*>(extra->getTypeExtraClassPointer(
    ModType::Plant, plant, ExtraClassScope::Player));
~~~

### 自定义序列化

需要单独保存可变长度内容或版本信息时，实现 `IXSave`，再调用 `registry->RegisterXSave(&handler, 1, "StableName")`。同一目标下每个回调使用不同的名字。处理程序要在 Mod 的整个使用期内有效，写入的缓冲区由 `SavingDataFree` 释放。可只注册 Save，或与原始字节一起使用。写空数据时把指针设为 `nullptr`、长度设为 0。

- `ITrailSave` 等实例回调收到相应的对象指针。格子与行的回调收到 `ModGridSquareState*`、`ModPlantRowState*`。
- 按类型和按名称的回调收到 `ModTypeState*`，提供 `mKind`、`mType`、`mName` 和当前场地或玩家。命名资源的 `mType` 为 `-1`。回调参数只在本次调用内有效。
- `RegisterGameModeSave` 使用 `IGameModeSave`，已有的关卡专用 `IMiniGameSave` 仍随关卡注册。`Board` 和 `Player` 的自定义保存继续用已有的 `RegisterBoardSave`、`RegisterPlayerSave`。
- 使用 `RegisterFontSave("Title", &handler, 1, "Format")` 等命名接口时，第一个参数与对应 ExtraClass 使用同一个本地名称。完整目标见 [ExtraClassTargets.inl](ModInterface/Internal/ExtraClassTargets.inl)。

植物、僵尸和小推车的自定义图片见 [GetCachedImage](API_NOTES.md#自定义缓存图)。缓存图跟随游戏的图像缓存重建，请把需要长期保留的外观选择保存为稳定标识。
