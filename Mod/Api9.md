# 第 9 版扩展接口

在 `ModMetadata.xml` 的 `<Mod>` 内声明 `<DependModId>pvz:ModAPI&gt;=9</DependModId>`。使用新版加载器、SDK 和生成的 `FudimoMod.ini`。`IObjectRegistry` 第 11 版、`IModInformation` 第 8 版均在旧虚表末尾追加函数。模板只需包含 `ModInterface/ModInterfaceIncludes.h`。

## 先在游戏里试试

1. 启用新版 `ModTemplete`（ID 为 `ExampleMod`）。单独启用时，射击练习不改变任何植物的行为。
2. 将 [ShotPractice](../Examples/ShotPractice) 整个文件夹放入 `mods`，一起启用。进入允许种植普通豌豆射手的关卡，等僵尸进入射程。豌豆射手保留射击动作和声音，在创建子弹之前停止。
3. 把 `mods\ShotPractice\data\Fudimo.ini` 的 `BlockFire` 改为 `false`，按 F9，下一次射击就能产生子弹。填入不存在的植物再按 F9，检查旧规则仍然生效。
4. 修改 `mods\ShotPractice\resources\Fudimo.ini` 的 `PacksReloaded`，按 F11，观察新提示。按键由模板注册，可以在启动器改绑。其他 Mod 也可直接调用 `ReloadModData()` 和 `ReloadResourcePacks()`。

完整 C++ 示例见 [ShotRules.inl](ShotRules.inl)。[两个独立 DLL 的测试](../Fudimo_PVZModLoader/Tests/ModProbe.cpp)还演示了先注册条目、后声明表，以及跨 Mod 恢复一个被取消的事件。

## 注册表

### 注册顺序和前向引用

加载器先解算依赖、挂载资源包，再依次执行每个 Mod 的 `ModInit`、它排队的 `IDeferredRegistration::RegisterObjects`、它的数据文件对象注册。这样，同一 Mod 的同类对象仍然可以占用连续的编号。延迟批次按提交顺序执行，批次内不能再次排队。返回 `false` 会使该 Mod 初始化失败。

在 `ModInit` 或延迟批次里可先绑定稍后注册的类型。所有 Mod 的对象、标签、数据关卡和别名完成后，加载器检查注册表并解析引用，然后调用 `AfterRegistration`。

~~~cpp
static ModTypeReference gNut;
static ModTypeReference gOptional;

// 在 ModInit 里。必需对象还应声明对应的 Mod 依赖。
if (!registry->BindType(ModType::Plant, "Customer:Nut", gNut) ||
    !registry->BindType(ModType::Zombie, "Other:Scout", gOptional, false))
    return false;
~~~

在 `AfterRegistration` 中用 `gNut.Get()` 取得本次编号。可选目标缺失时 `IsAvailable()` 为假，`Get()` 返回 -1。必需目标不存在时停止初始化，日志给出引用方及目标。普通音效绑定到实际音效 ID 的存储位置，等音频设备完成加载后再取值。引用、监听器、条目和读取器由 Mod 持有，至少保持到最后一次回调。存档中保存稳定名称，避免固化本次编号。

### 让其他 Mod 在你的表里注册条目

把接口和表定义放在双方共用的头文件里。表名属于声明方，条目名属于实际提供方。`mContract` 是双方约定的完整接口名，第三个参数为最低虚表版本。

~~~cpp
class IRule : public ModInterface
{
public:
    int GetVTableVersion() override { return 1; }
    virtual bool Allows(int theSeedType) = 0;
};

const ModRegistry<IRule> kRules{ "Core:Rules", "Core:IRule", 1 };
~~~

- `Core` 在 `ModInit` 中调用 `registry->RegisterModRegistry(kRules)`。
- `Addon` 在 `ModInit` 或延迟批次中调用 `registry->RegisterRegistryEntry(kRules, "Day", &gDay)`。`gDay` 实现 `IRule`。
- 任意 Mod 在 `AfterRegistration` 中调用 `info->getRegistryEntry(kRules, "Addon:Day")`。找不到或契约、版本不符时返回 `nullptr`。已有的 `getModEntryCount` 和 `getModEntryName` 仍可用于枚举。
- 同一表内重复的完整条目名会被拒绝。表主未声明、最低版本不满足等问题会在冻结前检查。`IsRegistryFrozen()` 返回真后不能再添加条目。跨 DLL 共用相同的接口定义和调用约定，契约名无法核对 C++ 对象的真实布局。

### 存档改名

固定改名优先使用 `RegisterTypeAlias(ModType::Plant, "OldPlant", "NewPlant")`。第 9 版也支持 `GameMode` 和 `Sound`。新目标须为本 Mod 的正式名称，不能串联别名。普通查询仍返回当前编号，保存时使用现名。

有多个历史名称需要判断时，注册 `IMissingMappingEvent`。只有存档中的旧名及其别名都无法解析时才回调所属 Mod。`Remap` 用 `mKind` 和 `mOldName`（完整名称）判断，返回本 Mod 已注册的本地名或完整名，无法迁移则返回 `nullptr`。不要返回指向局部字符串的指针。小游戏旧关卡文件的查找依靠显式别名，当前名称优先，存在多个旧候选时不自动选择。

## 事件系统

在原有[分段事件](EventStages.md)上，可订阅植物、子弹、僵尸、动画、小推车、掉落物、场地物品、战场、卡牌和自定义事件。生命周期、界面等其他回调仍走各自的接口。

~~~cpp
class StopPea : public IModEventListener
{
public:
    ModEventDecision OnEvent(const ModEventContext& e) override
    {
        // 此时可以取得发射点。已经播放的音效会保留。
        auto fire = e.GetPlantContext();
        return fire ? ModEventDecision::Deny : ModEventDecision::Default;
    }
};

static StopPea gStop;
static ModEventToken gToken;

// 在 ModInit 或游戏主线程中订阅。
ModEventSubscription s;
s.mKind = ModEventKind::Plant;
s.mStage = (int)PlantEventStage::FireBeforeProjectile;
s.mType = SEED_PEASHOOTER;
s.mPriority = EventPriority::High;
s.mProfile = true;
gToken = registry->SubscribeEvent(s, &gStop);
if (!gToken) return false;
~~~

`mStage` 和 `mType` 默认 -1，表示匹配全部阶段和类型。`Board` 无类型编号。`Custom` 用 `mName` 指定事件名，保持这两项为 -1，用 `mMinVersion` 过滤数据接口。`mObject` 可能为空，请用相应的 `GetPlantContext()` 等取得阶段参数。`info->getCurrentEvent()` 用于同步查询，嵌套分发结束后恢复外层事件。上下文、字符串和参数指针限本次回调使用。

| 需要的效果 | 方式 |
| --- | --- |
| 只观察或修改自己的数据 | 返回 `Default` 保持此前决定 |
| 跳过当前阶段后剩余的原版操作 | 返回 `Deny`。已发生的伤害、音效或对象创建不会回滚 |
| 即使已取消也要收到 | 设置 `mReceiveCancelled = true`，用 `e.IsCancelled()` 判断，再按需返回 `Allow` 恢复执行 |
| 只读最终结果 | 设置 `mObserveResult = true`，只回调 `OnResult`。此时监听器已完成决策，后续原版逻辑尚未运行 |
| 查看调用开销 | 开启 `mProfile`，用 `ModEventStatistics stats; info->getEventStatistics(gToken, stats, true);` 读取次数、回调结束时已取消次数、总耗时和最大耗时（微秒）。最后一个参数为真时读后清零 |
| 动态移除 | 本 Mod 调用 `registry->UnsubscribeEvent(gToken)`。退订立即生效，本轮中新订阅的回调从后续分发开始生效 |

优先级从 `Highest` 到 `Lowest`。同一优先级先执行新订阅，再执行对应的旧监听器，各自保持注册顺序。旧回调返回 `true` 等价于取消。自定义事件用 `registry->PostCustomEventEx("Hit", &data, decision)` 在游戏主线程同步发送，`data` 实现 `ModInterface`，`decision` 为 `ModEventDecision` 变量。返回值区分 `Continue`、`Cancelled`、`Invalid`。同名递归或嵌套超过 16 层会被拒绝。

## 数据包和资源包

### 清单与加载顺序

纯包的 `FudimoPack.ini`、`data\Fudimo.ini` 和 `resources\Fudimo.ini` 均用 UTF-8。`PackType` 适用于 `FudimoPack.ini`，可写 `Data`、`Resources` 或 `Both`，省略时为 `Both`。含有该清单的目录不会执行同名 DLL。DLL 模组可直接附带两个目录，在 `ModMetadata.xml` 中写 `DataPriority`、`ResourcePriority` 生成相应的 `FudimoMod.ini`。

~~~ini
ModId=MySkin
ModName=草坪换装
ModVersion=1.0
PackType=Resources
ResourcePriority=20
DependModCount=1
DependModId=pvz:ModAPI>=9
~~~

两个优先级分别是有符号 32 位整数，默认 0。小的先读，大的后读，相同时保持依赖解算顺序。数值和资源映射以后读的为准，掉落规则按顺序追加，自定义段由读取器决定如何合并。注册对象和关卡仍按 Mod 初始化顺序分配编号。重启后才会重读根清单和已启用的 Mod 列表。

### 按条件读段

在任一 `Fudimo.ini` 的段名后写 ` ? `，问号两侧各留空格。支持 `true`、`false`、`!`、`&&`、`||`、括号、`mod(...)` 和 `pack(...)`。`mod` 检查已加载的 Mod 或包及其版本，`pack` 还要求它是无 DLL 的包。带范围的表达式建议加双引号。即使条件为假也会检查表达式语法。下面的段只在存在指定版本的模板且未启用 `OtherRules` 纯包时生效。

~~~ini
[ExampleMod:ShotPractice ? mod("ExampleMod[114.514,115)") && !pack(OtherRules)]
Plant=pvz:SEED_PEASHOOTER
BlockFire=true
~~~

### 自定义数据规则

声明 `IReloadableDataReader` 实现并在注册期传入字段表。如需复用模板中的读取器，可参考 `ShotRules.inl`。

~~~cpp
const ModDataField fields[] = {
    { "Plant", ModDataType::Type, true, 0, INT_MAX, ModType::Plant },
    { "BlockFire", ModDataType::Boolean }
};
if (!registry->RegisterReloadableDataSection("ShotPractice", &reader, fields, 2))
    return false;
~~~

`Integer`、`Real` 支持数值范围，`Text` 的范围按游戏字符串的字节数计算，`Boolean` 解析布尔值，`Type` 将完整名称解析为本次编号。字段默认必填，设 `mRequired = false` 时先检查 `record.Get("字段")` 是否为空。`record.mModId` 表示提供当前记录的包，值内的 `mLine` 可用于定位错误。若要在其他位置使用同一校验规则，调用 `info->DecodeDataValue` 和 `info->EncodeDataValue`，后者写入调用方提供的缓冲区。

1. `Begin` 初始化临时状态。每个来源的同名段合为一条记录，由 `ReadData` 依次处理。未知键、重复键、缺少必填项或值不合法时会拒绝。需要长久保存的文本请立即复制。
2. `Validate` 检查全部来源合并后的值。即使所有来源都删掉了这个段，仍会执行开始、校验和提交流程，可以在 `Begin` 中恢复默认值。
3. 局内 `ReloadModData()` 验证全部成功后替换数值与掉落，再调用 `Commit` 和 `OnDataReloaded`。准备失败时已开始的读取器逆序执行 `Rollback`。`Commit` 和 `Rollback` 只负责交换或清理已经准备好的数据，不能抛异常。

已启用的 Mod 在启动后可新建首份只含动态规则的文件。已读过的文件消失时取消重载，若要撤销规则，请删除对应行并保留文件。原来的 `RegisterDataSection`、类型、关卡、标签、别名和其他固定段仍需重启。首次启动会记录无效数据行，排查请看 `Fudimo_PVZModLoader_latest.log`。

### 定向替换资源

`resources\Fudimo.ini` 左边写游戏实际请求的相对路径，右边相对当前包的 `resources` 目录。下面展示几种互相独立的映射，使用时只保留实际提供了文件的行。

~~~ini
[pvz]
reanim/PeaShooter_Head.png=images/pea.png
compiled/reanim/PeaShooterSingle.reanim.compiled=animations/pea.reanim.compiled

[ExampleMod ? mod(ExampleMod)]
sounds/fudimo_zap.wav=sounds/zap.wav

[Strings.ExampleMod ? mod(ExampleMod)]
PacksReloaded=资源已经更新
~~~

- `[pvz]` 定向替换原版资源，`[ModId]` 只影响指定 Mod 的同名请求。`[Strings.pvz]` 与 `[Strings.ModId]` 按原版或模组文字键替换，键名不带方括号。文字值可用 `\n` 换行。
- 只对命中的文件先读显式映射。其他请求保持原有的 PAK、当前 Mod 目录、游戏目录查找顺序。文件路径按 Windows 规则匹配。两侧扩展名须相同，不接受上级路径、绝对路径、重解析点、空文件或可执行文件。同一包内重复映射、目标不存在或资源缺失时会记录文件和行号。
- 用 `info->getResourceProvider("pvz:reanim/PeaShooter_Head.png")` 查看当前文件覆盖方。短名默认查询调用方，无覆盖时返回 `nullptr`。`getResourceRevision()` 查询资源版本。需要缓存的 Mod 可用 `RegisterResourceReloadListener` 接收变更清单，`mProvider == nullptr` 表示移除了覆盖。

在游戏主线程调用 `ReloadResourcePacks()`。准备阶段 `Prepare` 能看到新映射，提交后 `Commit` 更新自有缓存。若准备失败，`Rollback` 时重新看到旧映射。两种热重载都不能在重载回调里嵌套执行。文件变动依据映射、提供方、大小和最后写入时间判断。

| 资源 | 运行中更新的范围 |
| --- | --- |
| 文字 | 之后的翻译、查找和存在性查询。已复制的字符串需重新取值 |
| 贴图 | 已跟踪的同尺寸图片，含相关动画图集。保留原图对象，图片被锁定或尺寸不匹配时拒绝本次更新 |
| 动画 | 轨道顺序、名称、帧数和帧文本不变时可替换帧变换及定义帧率。使用 1051 的编译资源时映射实际的 `.reanim.compiled` 路径 |
| 普通音效 | 原版 DirectSound 音效管理器下替换音源，保留 ID。已播放的实例继续使用旧缓冲区，下次播放用新音源 |

音乐播放流、第三方音频后端、Mod 自己持有的缓存和未列入映射的散装文件需要由作者在回调中处理，或重启游戏。重载失败时不会发布新索引，磁盘文件仍由作者管理。

## Mod 依赖与整合包

每条规则单独写一个 `DependModId`。在 XML 中对 `<` 写 `&lt;`。手写 INI 时若填写 `DependModCount`，它必须与该文件中依赖行数一致。ID 区分大小写，优先按完整已启用 ID 匹配。加载器合并 DLL 导出的依赖和旁边清单补充的依赖，相同行去重。启动器扫描只对 DLL 做静态解析，无法静态解出的动态返回值以游戏启动时为准。

| 规则 | 含义 |
| --- | --- |
| `Core[1.2,2)` | 要求至少 1.2 且低于 2，先加载 Core。`[`、`]` 包含端点，`(`、`)` 排除端点。可留空一端，如 `Core(,2]` |
| `?Skin[1,3)` | 可选联动。满足时尽量先加载 Skin，不满足就忽略 |
| `AFTER:Core` | 有 Core 时排在它后面，缺少 Core 仍可运行 |
| `BEFORE:Visual[2,3)` | 仅在 Visual 版本匹配时排在它前面。明确的前后顺序构成循环会报错 |
| `!OldSkin[1,2)` | 与该范围内的 OldSkin 互斥。两者同时启用时需先禁用其中一个 |

启动器里的「整合包」可导出 `.fudimopack`，记录已启用的 ID、版本、种类和两个优先级。导入时在本机匹配并检查依赖，确认前显示启用与禁用的变化，写入前复核目录和禁用清单。文件最多 1 MiB，只切换已安装的模组，不包含 DLL、存档或配置内容。

作者可在 `ModMetadata.xml` 写 `<UpdateUrl>https://example.org/my-mod.json</UpdateUrl>`，纯包用 `UpdateUrl=https://example.org/my-mod.json`。右键相应模组，选择「检查模组更新」并确认后才访问该地址。使用 HTTPS 域名和默认端口，不允许凭据、片段或自动跳转。返回 UTF-8 JSON，最大 64 KiB，`ModId` 必须匹配，`ChangeLog` 可省略。启动器只显示结果，不下载安装文件。

~~~json
{
  "ModId": "MySkin",
  "ModVersion": "1.1",
  "ChangeLog": "修正贴图边缘和提示文字。"
}
~~~
