# 不编译 DLL 的关卡和对象示例

将需要的示例文件夹放到游戏的 `mods` 下。安装[测试版加载器与 Launcher](../README.md)后，按 F5 启用示例。前三个示例可独立运行，在小游戏的 Mod 页进入关卡。`ShotPractice` 需要同时启用新版 ModTemplete。

| 示例 | 建议先试 |
| --- | --- |
| [LawnPatrol](LawnPatrol/data/Fudimo.ini) | 「草坪巡逻」只用原版对象。第一波固定一只普通僵尸，第 5、10 波为两次旗帜波，未指定的波交给游戏选怪。 |
| [PeaWorkshop](PeaWorkshop/data/Fudimo.ini) | 「晶豆试炼」开局自带晶豆仙人掌、限时封印和可拾取阳光，第 3 行使用新推车。封印 900 帧后解除。使用第六张「阳光补给」可在指定格投放一份阳光。击败加固路障僵尸可得到额外阳光，点击并飞到槽位后增加 50。 |
| [SeedBankPages](SeedBankPages/data/Fudimo.ini) | 「十二选卡」手选 12 张，「全员上阵」设 64 槽测试可选卡不足，「三页防线」带 23 张固定卡，「长传送带」用 12 槽循环发 23 种卡。 |
| [ShotPractice](ShotPractice) | 启用配套模板，在任意常规关卡切换是否发射豌豆。改 `BlockFire` 后按 F9，改提示文字后按 F11。 |

## 从空文件夹开始

创建 `mods\MyLawn\FudimoPack.ini`，使用 UTF-8 编码。

~~~ini
ModId=MyLawn
ModName=我的草坪
ModVersion=1.0
ModAuthor=作者
ModDescription=一面旗的白天挑战
DependModCount=1
DependModId=pvz:ModAPI>=1
~~~

需要在模组列表中展示图片时，可在上面的清单中加上 `ModIcon=images/icon.png` 和 `ModCover=images/cover.jpg`，把图片放入 `mods\MyLawn\images`。两项都可省略。图片跟随数据包目录分发，详见[图片规格](../Fudimo_PVZModLoader_Launcher/ModMetadata.md#artwork)。

再建 `mods\MyLawn\data\Fudimo.ini`，同样使用 UTF-8。这个例子使用原版资源，可以直接运行。

~~~ini
[MiniGame.First]
Name=我的第一关
Background=pvz:BACKGROUND_1_DAY
StartingSun=200
Seeds=pvz:SEED_SUNFLOWER,pvz:SEED_PEASHOOTER,pvz:SEED_WALLNUT,pvz:SEED_CHERRYBOMB,pvz:SEED_SNOWPEA
Zombies=pvz:ZOMBIE_NORMAL,pvz:ZOMBIE_TRAFFIC_CONE,pvz:ZOMBIE_FLAG
WaveCount=5
WavesPerFlag=5
Wave.1=pvz:ZOMBIE_NORMAL
Wave.5=pvz:ZOMBIE_FLAG,pvz:ZOMBIE_TRAFFIC_CONE*2,pvz:ZOMBIE_NORMAL*5
~~~

- 每个文件夹放一个 Mod。清单中的 `ModId` 区分大小写，使用 1～128 个英文字母、数字、点、下划线或短横线，保留 `pvz`。对象和关卡段名中点号后的本地标识同样遵守这个规则。发布后保持这些标识不变，显示名称可另改。
- `pvz:ModAPI>=1` 指加载器的扩展能力。依赖其他 Mod 时另写一行 `DependModId=Other>=1.2` 并更新总数。可选联动写成 `?Other>=1.2`。具体格式见[清单说明](../Fudimo_PVZModLoader_Launcher/ModMetadata.md)。
- 目录中存在 `FudimoPack.ini` 时按纯数据包处理，即使清单损坏也不会执行该文件夹的同名 DLL。要把规则加到现有 DLL 模组，只添加 `data\Fudimo.ini`，继续使用原有的 `FudimoMod.ini`。
- 文件名和层级要正确。清单最多 64 KiB，规则文件最多 1 MiB、16384 个键值。段名、键名和引用区分大小写。布尔值可用 `true`、`false`、1、0。注释放在单独一行，用分号开头。中文需能由游戏所在系统的代码页表示。游戏原版格式的 [properties/LawnStrings.txt](PeaWorkshop/properties/LawnStrings.txt) 沿用 GBK。
- 规则文件是 Mod 目录中的松散文件。资源包显式映射只作用于指定的原版或模组命名空间。未命中时，优先查已挂载的 PAK，随后尝试当前 Mod 和游戏目录。为自制资源取唯一的相对路径。

## 数据和资源优先级

第 9 版支持在 `FudimoPack.ini` 中填写 `PackType=Data`、`Resources` 或 `Both`（默认）。分别用 `DataPriority`、`ResourcePriority` 控制覆盖顺序，默认 0，数值大的后读。`data\Fudimo.ini` 和 `resources\Fudimo.ini` 均可按条件读取段，例如 `[Plant.Cost ? mod("ExampleMod[114.514,115)")]`。见[资源包路径、条件和热重载](../Mod/Api9.md#数据包和资源包)。

## 名称、标签和改名

原版内容写 `pvz:枚举名`，可用名称见[原版类型表](../Fudimo_PVZModLoader/ModManager/NativeTypeNames.inl)。新增对象使用 `ModId:本地标识`，同一个包引用自己也要写全。加载器会分配本次运行的编号。不要在数据文件中写死新增对象的整数编号。

~~~ini
[Tag.Plant]
MyLawn:starter=pvz:SEED_SUNFLOWER,pvz:SEED_PEASHOOTER,pvz:SEED_WALLNUT
MyLawn:deck=#MyLawn:starter,pvz:SEED_SNOWPEA,?PeaWorkshop:Shell

[Tag.Zombie]
MyLawn:walkers=pvz:ZOMBIE_NORMAL,pvz:ZOMBIE_TRAFFIC_CONE
~~~

`Seeds=#MyLawn:deck` 展开为有序卡组。`#` 引用相同种类的标签，`?` 允许对应成员缺失，`?#` 允许缺少整个子标签。同名标签按注册顺序合并并去重。循环、嵌套过深或缺少必需成员会导致标签无效。可选引用不会自动安装或启用其他 Mod。

植物从 `OldNut` 改为 `Shell` 时，可在提供该植物的包内保留此段。两个名字都写本地标识。新名字必须真实存在。不能转发到别的 Mod、串联多级别名或覆盖已注册对象。

~~~ini
[Alias.Plant]
OldNut=Shell
~~~

可用的类型名称见 [gKinds](../Fudimo_PVZModLoader/ModManager/ModDataManager.cpp)。`Alias.` 在第 9 版也支持 `GameMode` 和 `Sound`，小游戏改名时请使用显式别名。普通音效需等设备分配槽位，建议用 `BindType` 获取实际编号。

## 注册新对象

同一段每个字段只写一次。下面列的是规则文件当前支持的行为范围。需要完整的特殊动作、交互、卡面或不同投射轨迹时使用 [C++ 接口](../Mod/API_NOTES.md)。

| 段 | 字段和行为 |
| --- | --- |
| `[NewPlant.ID]` | `Base=pvz:SEED_CACTUS` 使用单体射手外观，`Base=pvz:SEED_WALLNUT` 为防御植物。可设 `NameKey`、`Health`、`Cost`、`Recharge`、`ShowInSeedPacket`。射手还可设 `LaunchRate`、`Projectile`，支持普通豌豆、冰豌豆、尖刺及已注册新子弹。引用找不到时记录日志并用普通豌豆。 |
| `[NewProjectile.ID]` | `Image` 取 `pvz:PROJECTILE_PEA`、`pvz:PROJECTILE_SNOWPEA`、`pvz:PROJECTILE_SPIKE` 或自备的图片相对路径。可设 `Damage`、`Scale`。新子弹只复用对应外观，冰豌豆图片本身不赋予减速。 |
| `[NewZombie.ID]` | `Base` 取 `pvz:ZOMBIE_NORMAL`、`pvz:ZOMBIE_TRAFFIC_CONE` 或 `pvz:ZOMBIE_PAIL`。可设 `Name`、`Health`、`Weight`、`StartingLevel`、`FirstWave`、`Value`、`ShowInAlmanac`。路障和铁桶还可设 `HelmHealth`。默认权重 0，适合放在指定波次。 |
| `[NewSpecialSeedCard.ID]` | `Name` 和 `Coin`、`GridItem` 中的一种效果。可设费用、冷却、图标、提示及选卡可见性。 |
| `[NewCoin.ID]` | `Sun` 和 `Coins` 二选一，分别表示阳光和原版金币计数。到达对应槽位时结算。可设 `Width`、`Height`、`DisappearTime`。 |
| `[NewGridItem.ID]` | 需要 `Animation`。可设 `LifeTime`、`OffsetX`、`OffsetY`、`BlocksPlanting`。适合临时封印、地面装饰等。 |
| `[NewLawnMower.ID]` | 可设 `Speed`、`Altitude`、`AutoTrigger`、`AttackRect=x,y,宽,高` 和 `StartTrack`。 |
| `[NewBackground.ID]` | 通过 `Terrain` 选择白天、夜晚、泳池、浓雾、屋顶、博士关或 `Custom`，可加入图片、地图、光照和玩法默认值。 |

小推车、掉落物和场地物品共用 `Animation`、`Track`、`AnimRate`、`Scale`。`Animation` 使用完整动画名称，`Track` 填动画里已有的图层名。缩放范围 0.1～5，动画速率 0～240。不同外观的额外挂接由作者决定，参考[手动绑定豌豆射手头部和卡面](../Mod/PeashooterExample.inl)。

### 做一张补给卡

在 `data\Fudimo.ini` 中定义特殊卡，然后在固定卡组 `Seeds` 里加 `card:MyLawn:Supply`。这里的 `MyLawn` 对应清单中的 ModId。

~~~ini
[NewSpecialSeedCard.Supply]
Name=阳光补给
Tooltip=点击一个格子生成阳光
Cost=0
Recharge=2000
Image=pvz:PROJECTILE_SNOWPEA
OffsetX=9
OffsetY=13
Scale=1.2
ShowInSeedPacket=false
Coin=pvz:COIN_SUN
~~~

- `Coin` 生成一件可以收集的普通掉落物或 Mod 掉落物。点击后按它自己的规则飞行和结算。完整示例把它设为 `PeaWorkshop:Spark`。
- 另一种用法是把 `Coin` 那一行换成 `GridItem=PeaWorkshop:Seal`。这样会在指定格放置一个新增场地物品。同一格不能重复放置存活的同类物品。如果引用其他包，记得声明依赖。
- `Name` 必填，`Tooltip` 可选。卡片默认只供指定卡组使用，设 `ShowInSeedPacket=true` 后普通选卡界面也可用。图标和子弹图片都可以写自备的相对路径，例如 `Image=images\supply.png`。卡片支持 `Scale`、`OffsetX` 和 `OffsetY` 调整图标位置。
- 需要连续选择目标或修改其他对象的状态时，在 DLL 里实现 [INewSpecialSeedCard](../Mod/ModInterface/INewSpecialSeedCard.h) 的 `OnPlanting`。费用、冷却与传送带处理由框架完成。

## 关卡和开局布局

每个 `[MiniGame.ID]` 定义一个新关卡，使用独立的 `GameMode` 和存档标识。原版选择界面和胜负流程继续工作。

| 用途 | 关卡字段 |
| --- | --- |
| 展示 | 必填 `Name`。原版图标 `Icon` 为 0～21。可选 `Page`、`Row`、`Col` 从 0 开始，页内 4 行 5 列。 |
| 草坪和资源 | `Background`、`StartingSun`、`NoSun`、`NoMowers`、`ShowShovel`、`ShowBowlingLine`、`MusicTune`、`BoardRandSeed`。 |
| 选卡和传送带 | `ChooseSeeds`、`SeedSlots`、`Seeds`、`ConveyorBelt`、`ConveyorDelay`。特殊卡写 `card:ModId:ID`。固定卡组和传送带不能同时要求手动选卡。每页 10 槽。固定卡组按列表长度分页，传送带要用 `SeedSlots` 指定容量。 |
| 出怪 | `Zombies` 指定可选类型，`WaveCount` 最多 100 波。`WavesPerFlag` 控制旗间隔。`FirstWaveDelay`、`WaveInterval` 控制时间。`Wave.1`～`Wave.100` 指定对应波的完整列表，最多 50 只。支持逗号分隔、`*数量` 和僵尸标签。 |
| 环境 | `GraveStones`、`Fog`、`RiseFromGraveCounter`、`FogBlownCountDown`、`RainCounter`、`SunCountDown`、`MaxSunPlants`、`NumSunsFallen`、`TimeStopCounter`。 |
| 其他原版属性 | `ChallengeScore`、`ChallengeStateCounter`、`SurvivalStage`、`MustacheMode`、`SuperMowerMode`、`FutureMode`、`PinataMode`、`DanceMode`、`DaisyMode`、`SukhbirMode`。 |

波次编号从 **1** 起，格子按 **列、行** 写，均从 **0** 起。以下为「晶豆试炼」关卡段内的部分键。

~~~ini
Plant.1.2=PeaWorkshop:CrystalPea
GridItem.5.2=PeaWorkshop:Seal
Coin.2.1=PeaWorkshop:Spark
Mower.2=PeaWorkshop:Sprinter
~~~

`Mower` 统一替换，`Mower.行号` 优先。小推车和场地物品在此处只接受已注册的新类型。开局先放场地物品，再通过原版种植检查放植物，最后放掉落物。坐标越界会拒绝关卡。草坪规则不允许种植时跳过该株并记录日志。续关直接恢复存档中的状态，避免再摆一轮。

## 背景和地图

`Terrain` 可选 `pvz:BACKGROUND_1_DAY`、`pvz:BACKGROUND_2_NIGHT`、`pvz:BACKGROUND_3_POOL`、`pvz:BACKGROUND_4_FOG`、`pvz:BACKGROUND_5_ROOF`、`pvz:BACKGROUND_6_BOSS` 或 `Custom`。`Image` 使用相对资源路径，位置由 `OffsetX` 和 `OffsetY` 控制。默认横向偏移 -220，纵向偏移 0。

背景还可设置 `Night`、`Roof`、`GraveStones`、`Fog`、`SuperMowerMode`、`NoSun`、`NoMowers`、`StartingSun`、`SunCountDown`、`MusicTune`、`FogBlownCountDown` 和 `RiseFromGraveCounter`。关卡显式指定的普通数值优先，禁用阳光和禁用推车标志与背景合并。

背景和关卡都能设置 `Map.*`。关卡未指定时复制背景地图。关卡一旦写了该组字段，就建立自己的完整地图，未写项采用 [LawnMapDefinition](../Mod/ModInterface/Internal/LawnMapDefinition.h) 的默认值。

~~~ini
Map.Columns=9
Map.Rows=5
Map.ColumnWidths=80,80,80,80,80,80,80,80,80
Map.RowHeights=100,100,100,100,100
Map.PlantRows=Normal,Normal,Normal,Normal,Normal
Map.Elevation=0,0,0,0,0,0,0,0,0,0
Map.Tile.4.2=Grass,0,30,true,1
Map.Tile.5.2=HighGround,30,0,false,2
Map.Tile.6.2=Grass,30,-30,true,1
Map.Version=1
~~~

这三格依次为上坡、高台和下坡。高度单位为像素，正数向上。`Map.Elevation` 给整张地图设置列边界高度，共列数加一项。`Map.Tile.列.行` 按地面、左端高度、右端相对高度差、能否种植、自定义编号排列。地面可取 `Grass`、`Pool`、`Dirt`、`HighGround`，行类型的普通行写 `Normal`。地形不会修改图片像素，请准备匹配的底图。

视口由 `Map.ViewX`、`Map.ViewY`、`Map.ViewWidth`、`Map.ViewHeight` 决定，限制在 800×600 内。可设 `Map.CameraX`、`Map.CameraY` 和 `Map.ScrollStep`。改变不兼容的地图结构后递增 `Map.Version`。单张地图最多 65536 格，行高与列宽各 1～4096 像素。考虑 32 位进程可用内存，数据文件注册的地图数组累计按 128 MiB 检查，继承地图的关卡也占一份。详见[地图说明](../Fudimo_PVZModLoader/MiniGameMap.md)。

## 修改已有对象的数值与掉落

这些段影响所有使用该类型的关卡。数值按 Mod 注册顺序应用，后写入的值优先。掉落逐条处理。

~~~ini
[Plant.Cost]
pvz:SEED_PEASHOOTER=75

[Projectile.Damage]
pvz:PROJECTILE_PEA=25

[Loot]
#MyLawn:walkers=pvz:COIN_SILVER,2500,1
~~~

掉落例子要求已定义上面的 `MyLawn:walkers`。普通掉落符合条件时，有 25% 的概率追加一枚银币。格式为掉落物名、万分比、个数，后两项默认 10000、1。可使用原版银币至大阳光、巧克力和已注册的新掉落物。每次掉落最多追加 50 件。

| 数值段 | 允许范围 |
| --- | --- |
| `Plant.Cost` | 0～9990 |
| `Plant.Recharge` | 1～1000000 |
| `Plant.LaunchRate` | 15～1000000，向日葵、双子向日葵、阳光菇至少 600 |
| `Projectile.Damage` | 0～1000000 |
| `Zombie.Weight` | 0～10000 |
| `Zombie.Value` | 1～10000 |
| `Zombie.StartingLevel` | 0～50 |
| `Zombie.FirstWave` | 0～100 |

[模板](../Mod/ExampleEvents.inl) 的 F9 会重读已启用的 Mod 及数据包，支持上表、`Loot` 和 `RegisterReloadableDataSection` 注册的段。可首次创建只含动态规则的文件。撤销时删除相应的行并保留文件。调整类型、标签、别名、关卡或旧式自定义段仍要重启。重载校验失败会保留原有数据，已排好的波次和对象已复制的状态不会被追溯重建。检查游戏目录下的 `Fudimo_PVZModLoader_latest.log` 找到出错文件和行号。

需要自定义段时，由配套 DLL 用 [RegisterDataSection](../Mod/Extensions.md) 声明解析规则。例如注册 `Rewards` 后，其他包可写 `[该ModId:Rewards]` 并添加对方约定的键值。
