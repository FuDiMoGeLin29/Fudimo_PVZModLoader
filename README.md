# Fudimo_PVZModLoader

面向 Windows 版《植物大战僵尸》**1.0.0.1051（32 位）** 的 C++ Mod 加载框架。玩家可以用 Launcher 管理模组，开发者可以从 [ModTemplete 示例工程](Mod/Mod.vcxproj) 开始制作自己的 Mod。

> [!WARNING]
> **本项目目前仅为测试版，尚未正式发布。**
>
> 测试期间，Mod 接口和存档格式都可能调整。更新框架、替换或移除 Mod 前，请先备份存档。建议使用独立的游戏副本和测试存档。
> 框架依赖 1051 版的程序布局，其他版本可能无法启动或在游戏中崩溃。

## 主要功能

- **管理 Mod**　搜索、启用或禁用模组，检查依赖范围、顺序、互斥和重复 ID，导入导出整合包清单，按需检查更新，编辑配置和按键。
- **只写配置也能做关卡**　复制[数据包示例](Examples/README.md)，用文本定义新对象、地形、关卡、开局布局、出怪和掉落，使用原版资源时无需编译 DLL。
- **让多个 Mod 协作**　通过[扩展接口](Mod/Extensions.md)按稳定名称查询对象，组合标签，按优先级订阅事件，交换消息和接口，分别保存本局与玩家进度。
- **分开调整数值和外观**　通过[第 9 版扩展接口](Mod/Api9.md)为原版或指定 Mod 定向替换贴图、动画、音效和文字，分别设置数据与资源优先级。
- **扩展游戏对象**　新增植物、僵尸、子弹、动画、特殊卡牌、小推车、掉落物和场地物品，也可以监听原版对象的事件。可用[独立场上对象](#object-types)制作有点击区域、绘制顺序和存档的交互物品。
- **制作小游戏**　设置卡组、出怪波次、旗帜和胜负条件，保存并恢复自定义玩法进度。
- **闪电接力**　用[电豌豆示例](Mod/LightningPea.inl)学会注册小游戏、替换弹种和处理命中。第一发就能看到连锁效果。修改 `MaxJumps` 可以改变跳数。
- **戴夫教程与分段事件**　用[戴夫的第一课](Mod/DaveLesson.inl)引导玩家收阳光、选卡、种植和铲除。可以接管整次发射，也可以保留原版起手和音效，只替换实际发出的子弹。详见[分段事件与教程示例](Mod/EventStages.md)。
- **图鉴特性演示**　在已解锁的植物或僵尸条目中点击「相关指南」。用列表和按钮切换状态，按空格暂停，按 R 重播。[配置地图、多目标、相对位置和状态回调](Mod/AlmanacDemo.md)
- **设计地图**　注册背景，自定义行列数、格子尺寸、高地和斜坡，在大地图上移动和缩放镜头。
- **自定义工具与字体**　注册战场光标，从资源清单、位图字体描述文件、系统字体或自定义工厂获取 `Sexy::Font`。
- **扩展界面与音频**　在原版界面添加控件，可分别向[主菜单底层和前景层](Mod/API_NOTES.md#给原版界面添加控件)添加按钮，为关卡[注册音乐](#level-music)，使用按需扩容的普通音效和支持随机变调的 Foley。示例见 [UIAudio.inl](Mod/UIAudio.inl)。

### 切换和新建玩家

在主菜单点击用户名下方的木牌。名单一屏显示 8 行，超过时可以滚动鼠标滚轮、拖动右侧滑块、点击上下箭头或点击滑块上下的空白区域翻页。滚到最后一行即可建立新用户。滚动不改变选中项，双击名字可以直接切换玩家。

加载器取消了原版的 8 人创建限制和超过 200 人时自动清理旧玩家的规则。现有的 `userdata/users.dat`、用户 ID 和各玩家进度可继续使用。人数受 32 位游戏的可用内存限制。超过 200 人后，请通过加载器管理名单，避免在未加载框架的原版游戏里新建用户时触发旧的清理逻辑。

## 安装和启动

请自行准备一份能正常运行的 1051 版游戏。如果只有源码，请先按[构建说明](#build)生成所需文件。

1. 将 `Fudimo_PVZModLoader.dll` 和 `RunGameAndInjectDll.dll` 放到 `PlantsVsZombies.exe` 同一目录，并创建 `mods` 文件夹。**Launcher 单文件包只包含启动器**，这两个 DLL 需要另行放置。
2. 将每个 Mod 解压到 `mods` 下的独立子目录。DLL 模组的目录名须与 DLL 主文件名一致。无 DLL 的数据包或资源包目录内应直接包含 `FudimoPack.ini`。避免多套一层目录。保留随 Mod 提供的清单和资源目录。
3. 打开 `Fudimo_PVZModLoader_Launcher.exe`，确认游戏目录，按 `F5` 刷新。检查要启用的 Mod 及其依赖，点击「启动游戏」。

安装测试模组 `ModTemplete` 后，相关文件应按以下方式摆放。

```text
游戏目录/
├── PlantsVsZombies.exe
├── Fudimo_PVZModLoader_Launcher.exe
├── Fudimo_PVZModLoader.dll
├── RunGameAndInjectDll.dll
├── Fudimo_Memory64.exe       （可选，供 64 位内存扩展使用）
└── mods/
    └── ModTemplete/
        ├── ModTemplete.dll
        ├── FudimoMod.ini
        ├── main.pak
        ├── images/
        │   ├── fudimo_mod_icon.png
        │   └── fudimo_mod_cover.png
        ├── music/
        │   └── fudimo_marimba.ogg
        ├── sounds/
        │   └── fudimo_zap.wav
        └── properties/
            ├── resources.xml
            └── LawnStrings.txt
```

如果目录中有 `FudimoPack.ini`，Launcher 和游戏都把它当作无 DLL 的包。即使清单出错也不会执行该目录的同名 DLL。DLL 模组要附带数据规则时，直接加 `data\Fudimo.ini` 即可。资源覆盖清单放在 `resources\Fudimo.ini`。

对 DLL 模组，Launcher 扫描时优先读取 `FudimoMod.ini`，同时补入能从 DLL 静态读出的依赖。无清单时会尝试静态解析 DLL 中的常量。扫描过程不会执行 Mod 代码。**启动游戏后，加载器会执行已启用的 Mod，请只启用来源可信的模组。**

手动编辑 `Fudimo_PVZModLoader_DisableMods.txt` 时，每行写一个 Mod 文件夹名，保存后按 `F5` 刷新。名字首尾带空格时用英文双引号保留原名，例如 `" Twin"`。旧清单中未加引号的缩进行会同时匹配原名和去掉首尾空白的名字。可用系统编码，或带 BOM 的 UTF-8、UTF-16、UTF-32。没有清单时默认全部启用。若已有清单被独占、编码损坏或超过 16 MiB，加载器会在加载 Mod 前停止，请先解除占用或修复文件。

<a id="memory-options"></a>
### 切换整合包

在启动器点击「整合包」可以导出当前启用列表或从 `.fudimopack` 切换。导入前先安装相应版本，确认哪些模组会被启用或禁用。遇到版本、类型或优先级不符时，原选择会保留。清单只记录选择，不附带模组文件、设置或存档。

作者提供了 `UpdateUrl` 时，右键模组可以选择「检查模组更新」。确认后启动器才会读取版本和更新说明。见[清单写法](Fudimo_PVZModLoader_Launcher/ModMetadata.md)。

### 两个内存选项

在 64 位 Windows 上，启动按钮左侧有两个独立开关，默认都关闭。更改后在下次启动时生效。

| 选项 | 用途 | 需要的文件 |
| --- | --- | --- |
| 启用大内存 | 将 32 位游戏的用户地址空间上限从通常的 2 GiB 提高到 4 GiB。适合大量图片、动画和对象同时在用的关卡。 | 新版启动器和 `RunGameAndInjectDll.dll`，游戏目录需可写。 |
| 64 位内存扩展 | 加载器按需映射 Mod 的 PAK、较大地图的初始地形、闲置的新增预览帧和贴图像素。Mod 还可以主动存放自己的大块数据。 | 将同一版本的 `Fudimo_Memory64.exe` 和加载器 DLL 放在原版游戏旁。 |
| 合并进程显示 | 开启内存扩展时，尝试让 Windows 任务管理器在同一组显示 PVZ 和 64 位助手。默认勾选。 | 需要新版启动器、加载器及可写的游戏目录。外部工具需要按名称唯一定位 PVZ 时，请取消勾选。 |

- 大内存模式在游戏目录创建唯一的 `PlantsVsZombies.Fudimo4G-<标识>.exe`，只设置副本的 `LARGEADDRESSAWARE` 标志。游戏退出后启动器清理本次副本。原版 EXE、工作目录和存档路径保持原样。使用有符号整数保存指针的旧 Mod 可能不兼容高地址。
- 启用 64 位扩展后，每个游戏实例有自己的辅助进程，随游戏退出。没有辅助程序或版本不匹配时，启动器会提示。游戏内启动扩展失败时会提示并退回本地存储。可在加载器日志中搜索 `Memory64` 检查状态。
- **贴图与序列帧**也由「64 位内存扩展」管理。连续用 `GetImage` 加载时，所有 Mod 的可换出 CPU 像素共用本地软预算。开启「启用大内存」时为 2048 MiB，未开启时为 1024 MiB。超出时优先换出最近最少使用的图片，不必等到加载结束。顺序播放时，加载器会尝试提前恢复下一张。预算内的图片闲置 300 次更新后仍会逐张换出。
- **仅绘制序列帧时**，保存 `Image*` 并直接调用 `DrawImage`。调用 `GetBits()` 或通过新版 SDK 访问 `mBits` 等像素字段会让该图常驻，直到销毁。直接读写这些字段的旧 Mod 需要用新版 SDK 重新编译。单张图片的解码临时内存、固定地址的像素和渲染器纹理都可能额外占用内存。
- **4 GiB 是地址空间上限。** EXE、DLL、对象池和映射也占用地址空间。可直接使用的普通内存更少。扩展允许共享数据总量超过 4 GiB，游戏、Mod 和活动对象指针仍然是 32 位。不会自动迁移任意 `new`、`malloc`、正在播放的动画或正在使用的贴图。实际容量还受系统可用内存和提交限制影响。

可在「场地接口测试」按 `M` 验证。开发者见 [共享存储接口与示例](Mod/Extensions.md#memory64)。

### 试试示例关卡

想先看一个最小示例，可以把 [LawnPatrol](Examples/LawnPatrol) 或 [PeaWorkshop](Examples/PeaWorkshop) 整个目录复制到 `mods`，刷新后单独启用。选择「草坪巡逻」检查两旗出怪，选择「晶豆试炼」体验新植物、子弹、僵尸、补给卡、封印、小推车和会飞向阳光槽的掉落物。

[多页卡槽示例](Examples/SeedBankPages)提供四个可独立测试的关卡。自选关卡用 `ChooseSeeds=true` 和 `SeedSlots=12` 开启第二页。选卡和对战都能用菜单下方的箭头翻页。选满或选完所有可用卡后即可开始。

「长传送带」有 12 个槽，第 11、12 张卡在第二页。拿卡后可以切页再种植，用掉前面的卡后，后面的卡会自动往前补位。

在 Launcher 中启用「测试模组」（`ModTemplete`）。主菜单的「试听」按钮用于测试音效，按下播放普通音效，松开播放随机变调的 Foley。要试听背景音乐，请进入 **小游戏 → Mod 页 → 音乐测试**。

| 关卡 | 可以验证的效果 |
| --- | --- |
| [萤火草坪](#object-types) | 主菜单输入 **FUDIMO**，按「选关」进入「扩展示例」页。点每只萤火可得 50 阳光，原格恢复种植。守住 10 波即可过关。 |
| [场地接口测试](#board-api-test) | 23 张卡分 3 页，滚轮翻页与缩放，观察 7 类对象的 ID。 |
| [音乐测试](#music-test) | 不选卡、不出怪，单独测试循环播放、单次播放、暂停和续关。 |
| 守住左三列 | 在正常战斗中播放同一首音乐，暂停后恢复可检查播放位置。 |
| 高地防线 | 第 2 行的豌豆会被台阶挡住，僵尸走下高地后才能被击中。 |
| 层峦草坪 | 按住方向键移动镜头，用鼠标滚轮缩放，观察多层高地和斜坡。 |
| 坚守六十秒 | 中途保存后再续关，观察底部的计时条是否延续上次进度。 |

<a id="board-api-test"></a>

### 验证场地接口和图鉴附件

在 **小游戏 → Mod 页 → 场地接口测试** 打开 [BoardApiTest.inl](Mod/BoardApiTest.inl) 对应的关卡。该关需要第 6 版或更新的加载器，`M` 键测试需要第 7 版和已启用的 64 位内存扩展。

| 操作 | 预期效果 |
| --- | --- |
| 在卡槽上滚动，或按 `PgUp` / `PgDn` | 23 张固定卡分成 10、10、3 张，首尾循环。面板显示最近一次翻页，前两页也能读取第 23 张卡。 |
| 在草坪上滚动，按住方向键 | 滚轮缩放，方向键移动镜头。鼠标指向的格子沿坡面高亮，面板显示世界坐标和场地坐标。 |
| 等冰豌豆消失，按 `R` | 重新发射并生成阳光。同一格的梯子会复用。绿色表示能按 ID 找到对象，金色表示对象已释放，灰色表示尚未取样。 |
| 在第 3 页保存退出，再续关 | 保留卡槽页、镜头和场地对象。面板清空上局的取样记录，按 `R` 重新取样。 |
| 按 `M` | 在 4 GiB 边界两侧写入并读回同一个值，读取背景文件头，再释放测试块。未启用 64 位扩展时显示提示。 |
| 按 `H` 或 `Enter` | `H` 隐藏或显示面板和高亮，`Enter` 完成关卡。 |

进入 **植物图鉴 → 测试植物 → 相关指南 → 萤火虫与小推车**，第 120 帧出现金币标记，第 180 帧标记随车移动。第 5 版加载器保留原有推车演示。见 [MowerDemo 的实现说明](Mod/AlmanacDemo.md#example-mower)。

<a id="music-test"></a>

### 试听新增音乐

进入「音乐测试」后，游戏会循环播放模板自带的 `fudimo_marimba.ogg`，每轮约 16 秒。画面中央显示播放状态、曲目编号 `MusicTune` 和文件编号 `MusicFile`。主键盘和数字小键盘均可操作。

| 按键 | 预期效果 |
| --- | --- |
| `1` | 从头循环播放，听完一轮后自动重播。 |
| `2` | 从头播放一次。约 16 秒后显示「播放结束」，暂停再恢复也不会重播。 |
| `3` | 立即停止。按 `1` 或 `2` 可重新播放。 |
| `Enter` | 完成关卡。即使曲目加载失败也可以结束测试。 |

**暂停**后恢复会从原位置继续。**保存退出再续关**时，第 6 版及以上加载器会恢复已保存的曲目、播放模式和暂停位置。第 5 版或无法恢复位置的旧存档按记录的模式从头播放。已停止或播完的曲目保持静音。

<a id="build"></a>

## 从源码构建

安装 Visual Studio 的「使用 C++ 的桌面开发」工作负载、MSVC `v145` 工具集、Windows SDK 和 .NET 10 SDK。加载器、`ModTemplete` 和 `RunGameAndInjectDll` 统一使用 C++20 和 C17。在 [解决方案](Fudimo_PVZModLoader.sln) 中选择 **Release | x86**，对应 C++ 工程的 `Win32` 平台。请安装 MSVC 的 x86 和 x64 编译工具。构建加载器时会自动编译 [x64 辅助程序](Fudimo_PVZModLoader/Memory64/Fudimo_Memory64.vcxproj)，输出到同一目录。

在 Visual Studio 开发者命令提示符中进入仓库根目录，执行以下命令。

```bat
msbuild Fudimo_PVZModLoader.sln /restore /m:3 /p:Configuration=Release /p:Platform=x86 /noautoresponse
dotnet publish .\Fudimo_PVZModLoader_Launcher\Fudimo_PVZModLoader_Launcher.csproj -c Release -r win-x86 -o .\Release\Launcher
```

| 输出位置 | 用途 |
| --- | --- |
| `Release\Fudimo_PVZModLoader.dll`、`Release\RunGameAndInjectDll.dll` | 复制到游戏根目录 |
| `Release\Fudimo_Memory64.exe` | 开启 64 位内存扩展时放在游戏根目录 |
| `Release\Launcher\Fudimo_PVZModLoader_Launcher.exe` | 取出 NativeAOT 单文件启动器，运行时无需另装 .NET |
| `Release\ModTemplete.dll`、`Release\FudimoMod.ini`、`Release\main.pak`、`Release\images\`、`Release\music\`、`Release\properties\` | 复制到 `mods\ModTemplete\`，保留子目录结构 |

**模板资源提示**　构建会把 `Mod\main.pak` 和 `Mod\properties\LawnStrings.txt` 一起复制到输出目录。安装或更新模板时，请保留资源的目录结构。制作自己的 Mod 时，若移除了 `main.pak`，请为 `images\xiaohui` 和 `reanim\test.reanim` 提供相应资源，或移除对应的示例注册和清单项。

## 开发自己的 Mod

1. 复制 `ModTemplete` 工程，编辑 [ModMetadata.xml](Mod/ModMetadata.xml) 中的名称、作者、版本和唯一的 `ModId`。每个依赖写一条 `DependModId`，填写区分大小写的完整 ID。可附加版本要求，如 `Core>=1.2`，用 `?Core>=1.2` 表示可选联动。编译时会自动生成导出数据和 `FudimoMod.ini`。
2. 在 [Mod.cpp](Mod/Mod.cpp) 的 `ModInit(IObjectRegistry* registry)` 中注册对象和事件。例如，用 `RegisterNewPlant` 注册植物，用 `RegisterNewMiniGame` 注册关卡。可用接口见 [IObjectRegistry.h](Mod/ModInterface/IObjectRegistry.h)。
3. 为需要存档的对象、动画和关卡分别提供稳定的 `GetTypeId()`、`GetReanimationId()` 和 `GetLevelId()`。Mod 加载顺序变化时，运行时分配的类型编号也可能变化，请勿将这些编号写死在存档中。
4. 使用框架的资源接口时保留相对路径。未命中[资源包](Mod/Api9.md#定向替换资源)显式覆盖时，读取 `images\example.png` 会先查已挂载的 PAK，再依次查当前 Mod 目录和游戏根目录。建议为资源的文件名和 ID 加上模组专属前缀，避免重名。

修改 C++ 源文件时请保留原有编码。`ModMetadata.xml` 使用 UTF-8，其中要导出给游戏的文字须能用 GBK（代码页 936）表示。

游戏的模组列表与启动器共用 `ModIcon` 和 `ModCover`。模板在 `ModMetadata.xml` 中填写，数据包在 `FudimoPack.ini` 中填写。也可在 DLL 旁用 `FudimoMod.ini` 分别覆盖图标和封面。详见[图片规格、优先级及 DLL 内嵌资源示例](Fudimo_PVZModLoader_Launcher/ModMetadata.md#artwork)。

本版加载器提供 `pvz:ModAPI` 第 9 版。当前模板使用[注册表、可取消的事件、数据包和资源包、依赖管理](Mod/Api9.md)，清单声明 `<DependModId>pvz:ModAPI&gt;=9</DependModId>`。第 8 版的[戴夫教程和分段事件](Mod/EventStages.md)继续可用。更新模板时一起更新加载器、头文件、导入库和生成的 `FudimoMod.ini`。

在 **小游戏 → Mod 页 → 戴夫的第一课** 体验教程。在 [DaveLesson.inl](Mod/DaveLesson.inl) 中，`Guide` 负责九个步骤，`IcePea` 在 `FireBeforeProjectile` 接管发射，`Game` 限制防守期间的铲子输入并保存通关状态。这个事件只在教程关生效。

在 **小游戏 → Mod 页 → 闪电接力** 查看另一种写法。这里用 `GetFireProjectileType` 替换弹种，再用 `OnImpact` 找附近的目标。打开[示例说明](Mod/API_NOTES.md#lightning-relay)查看怎样调整跳数、距离和伤害。

第 7 版把 [64 位内存入口](Mod/Extensions.md#memory64) 移到 `IModInformation`。需要此入口时声明 `<DependModId>pvz:ModAPI&gt;=7</DependModId>`。旧加载器、关闭扩展或助手不可用时，请处理空指针。

```cpp
auto info = registry->getIModInformation();
auto api = info->getIMemory64Api();
auto memory = api ? api->GetMemory64() : nullptr;
```

**[迁移旧 Mod](Mod/API_NOTES.md#api7)**　请更新 SDK 并重新编译使用过旧版资源接口的 Mod。`IModResource` 仅保留 `LoadNewSound` 用来补载普通音效，播放用 `app->PlaySample(id)`。音乐统一用 [RegisterNewMusic 和原版 Music](#给小游戏添加背景音乐)。音频注册的稳定标识放在最后一个参数。类型查询和扩展存档的统一命名见[类型与状态](Mod/TypeAndState.md)。

如果 Mod 必须使用第 6 版的功能，在 `ModMetadata.xml` 中写 `<DependModId>pvz:ModAPI&gt;=6</DependModId>`。详见[卡槽翻页与滚轮事件](Mod/Extensions.md#读写当前页和监听翻页)、[自定义地图坐标换算](Fudimo_PVZModLoader/MiniGameMap.md#坐标与存档)、[图鉴演示对象和回调](Mod/AlmanacDemo.md#按名称修改和扩展演示)及[场上对象编号和音乐续关](Mod/TypeAndState.md#跨帧跟踪场上对象)。

[事件示例](Mod/ExampleEvents.inl) 默认用 F7 切换统计面板，F8 重载配置，F9 重载数据规则，F11 重载资源包。使用可选的 [ShotPractice](Examples/ShotPractice) 时，修改 `BlockFire` 后按 F9，可以让豌豆射手保留发射动作和声音，切换是否真正生成子弹。首次运行后可在 Launcher 中选择「模组配置与键位」。[豌豆射手头部和卡面示例](Mod/PeashooterExample.inl) 默认关闭，设置 `Enable = true` 并重新编译后才会注册。

新版可用 `info->getModId()` 查询自身，用 `info->getType(ModType::Plant, "TestPlant")` 查本 Mod 的类型。跨 Mod 仍可写 `"ExampleMod:TestPlant"`。参见[短名和完整名称](Mod/Extensions.md#本-mod-的短名)及[扩展数据作用域](Mod/TypeAndState.md)。图鉴支持 107 项内置演示，模板还展示了如何在同一场景加入场地物品、萤火虫和小推车。使用这些演示对象前请检查 `IAlmanacDemo` 的接口版本至少为 2。

自建 Win32 工程时，请保留模板对 `PVZ` 目录下 C++ 文件单独关闭全程序优化的设置。部分原版调用通过内联汇编传递参数，跨文件内联会使 Release 构建错误地沿用调用前的寄存器值。其他业务代码仍可开启 `/GL`。

[格子标尺示例](Mod/CursorExample.inl) 演示原版光标和字体的扩展。在「起伏的草坪」「层峦草坪」或「月下山坡」中按 F6 拿起标尺，左键切换格子详情，右键或 Esc 放下。更新已有 Mod 时，请同步 SDK 头文件、PVZ 实现和导入库并重新编译，才能通过原成员下标访问扩展数据。

更多资料见 [接口与资源示例](Mod/API_NOTES.md)、[自定义地图](Fudimo_PVZModLoader/MiniGameMap.md)、[Mod 元信息格式](Fudimo_PVZModLoader_Launcher/ModMetadata.md)、[Launcher 使用说明](Fudimo_PVZModLoader_Launcher/README.md) 和 [离线测试](Fudimo_PVZModLoader/Tests/README.md)。

<a id="object-types"></a>

### 新增对象与界面

完整示例见 [ObjectExamples.inl](Mod/ObjectExamples.inl)。在「萤火草坪」点掉一只萤火后退出并续关，另外两只和它们所在的格子会一起恢复。主菜单输入 `FUDIMO` 可以打开说明页，按 Enter 选关，Esc 返回。也可以直接进入「扩展示例」页。

在 `ModInit` 中用 [IObjectRegistry](Mod/ModInterface/IObjectRegistry.h) 注册。新增游戏对象统一使用 `RegisterNew…`。升级旧源码时只需修改这类调用的函数名，参数和返回值保持不变。事件、存档和附加数据沿用 `RegisterPlantEvent`、`RegisterPlantSave`、`RegisterPlantExtraClass` 等名称。带 `GetTypeId()` 的对象按 `ModId:TypeId` 查找，同一名称可在不同类别分别使用。文本和格式返回标记，口令按输入字符匹配。

| 用途 | 注册函数 |
| --- | --- |
| 植物、子弹、僵尸、动画 | `RegisterNewPlant`、`RegisterNewProjectile`、`RegisterNewZombie`、`RegisterNewReanimation` |
| 特殊卡牌、小推车、掉落物、场地物品 | `RegisterNewSpecialSeedCard`、`RegisterNewLawnMower`、`RegisterNewCoin`、`RegisterNewGridItem` |
| 关卡、背景、界面扩展 | `RegisterNewMiniGame`、`RegisterNewBackground`、`RegisterNewUI` |
| 光标、贴图 | `RegisterNewCursor`、`RegisterNewImage`、`RegisterNewImageFromFilename` |
| 字体 | `RegisterNewFont`、`RegisterNewFontFromFilename`、`RegisterNewSysFont`、`RegisterNewCustomFont` |
| 音乐、普通音效、组合音效 | `RegisterNewMusic`、`RegisterNewSound`、`RegisterNewFoley` |
| 场上交互对象、额外绘制层 | `RegisterNewGameObject`、`RegisterNewRenderItem` |
| 格子、行、禁止种植的原因 | `RegisterNewGridSquare`、`RegisterNewPlantRow`、`RegisterNewPlantingReason` |
| 水面、开场和僵尸进家过场 | `RegisterNewPoolEffect`、`RegisterNewCutScene` |
| [戴夫对话和关卡教程](Mod/EventStages.md) | `RegisterNewCrazyDaveDialog` |
| 子弹弹道、掉落物运动 | `RegisterNewProjectileMotion`、`RegisterNewCoinMotion` |
| 头盔、护盾、磁力菇吸附物、罐子内容 | `RegisterNewHelm`、`RegisterNewShield`、`RegisterNewMagnetItem`、`RegisterNewScaryPot` |
| 粒子、发射器、粒子场、插值曲线 | `RegisterNewParticle`、`RegisterNewEmitter`、`RegisterNewParticleField`、`RegisterNewCurve` |
| 拖尾、附件效果、滤镜、植物外观 | `RegisterNewTrail`、`RegisterNewAttachEffect`、`RegisterNewFilterEffect`、`RegisterNewDrawVariation` |
| 花园、盆栽需求、工具 | `RegisterNewZenGarden`、`RegisterNewPottedPlantNeed`、`RegisterNewZenTool` |
| 商店页、商品 | `RegisterNewStorePage`、`RegisterNewStoreItem` |
| [植物和僵尸特性演示](Mod/AlmanacDemo.md) | `ConfigureAlmanacDemo`、`IAlmanacDemo`、`IAlmanacDemoFrame` |
| 选关页、图鉴页、奖励界面、对话框、独立全屏界面 | `RegisterNewChallengePage`、`RegisterNewAlmanacPage`、`RegisterNewAwardScreen`、`RegisterNewDialog`、`RegisterNewGameScene` |
| 消息样式、关卡提示、文本、富文本、口令 | `RegisterNewMessageStyle`、`RegisterNewAdvice`、`RegisterNewLawnString`、`RegisterNewStringFormat`、`RegisterNewTypingCheck` |

更新自己的 Mod 时，同步 `ModInterface`、`PVZ` 和导入库后重新编译。在 [ModMetadata.xml](Mod/ModMetadata.xml) 中按所需功能声明最低版本。使用第 5 版的[图鉴特性演示](Mod/AlmanacDemo.md)时写 `<DependModId>pvz:ModAPI&gt;=5</DependModId>`。使用[对象影子回调](Mod/API_NOTES.md#shadows)时写 `<DependModId>pvz:ModAPI&gt;=4</DependModId>`。类型查询、缓存图和扩展存档需要第 3 版。[类型查询与扩展存档](Mod/TypeAndState.md) 给出 `getNewCursorStartType()`、`getNewPlantType(typeId)` 等用法。[自定义缓存图](Mod/API_NOTES.md#自定义缓存图) 说明图鉴、选卡和种植预览如何共用 `GetCachedImage`。接口调用、存档规则、原版容量和函数改名见 [对象扩展与迁移](Mod/API_NOTES.md#object-types)。

<a id="wrapped-text"></a>

### 中文和自动换行

在 Mod 的绘制回调里，使用 `TodDrawStringWarppedFix` 绘制自动换行的中文。函数名中的 `Warpped` 是接口的实际拼写。游戏里的 Mod 介绍也使用这个函数，切换条目时重新排版，滚动时只绘制可见行。

```cpp
#include "PVZ/PVZ.h"

void DrawIntroduction(Sexy::Graphics* g, Sexy::Font* font, const SexyString& text)
{
    if (!g || !font) return;
    Sexy::Rect area(280, 130, 490, 380);
    TodDrawStringWarppedFix(g, text, area, font, Sexy::Color::Black, DS_ALIGN_LEFT);
}
```

用 `TodGetStringWrappedHeightFix(area.mWidth, text, font)` 获取全文高度。单行用 `TodDrawStringFix`，带颜色标记的正文用 `g->WriteWordWrappedFix`。更多例子见 [文字绘制和排版复用](Mod/API_NOTES.md#wrapped-text)。

有 `Fix` 对应版本的旧文字接口已标为弃用，原函数和虚表仍保留，已有的 Mod DLL 可以继续使用。新代码请用修复版。需要调用原版函数、读取指定的字符串文件或临时切换格式表时，见 [文字接口兼容与字符串表](Mod/API_NOTES.md#legacy-text)。更新源码时请同步模板中的整个 `PVZ` 目录和工程文件，再重新编译 Mod。

<a id="level-music"></a>

### 给小游戏添加背景音乐

[音乐测试](Mod/MusicTest.inl)和「守住左三列」共用循环曲目。[UIAudio.inl](Mod/UIAudio.inl) 在 `ModInit` 期间为同一文件注册循环与单次两种播放方式，[Mod.cpp](Mod/Mod.cpp) 再注册关卡。**直接修改模板时，请在已有的 `GetLevelSettings` 中写入 `theSettings.mMusicTune = UIAudio::gTune;`。**

在自己的 Mod 中，把音频放进 `music` 目录，使用相对路径注册。[模板工程](Mod/Mod.vcxproj) 会将该目录下的 `.ogg`、`.wav`、`.mp3` 和 `.mo3` 文件复制到输出目录。下面以模板自带的曲目为例。在 `ModInit` 里先调用 `if (!RegisterLevelMusic(registry)) return false;`，再注册关卡。

```cpp
static MusicTune gLevelTune = MUSIC_TUNE_NONE;

static bool RegisterLevelMusic(IObjectRegistry* registry)
{
	gLevelTune = registry->RegisterNewMusic("music\\fudimo_marimba.ogg", true, 0);
	return gLevelTune != MUSIC_TUNE_NONE;
}
```

`true` 表示循环，`0` 表示从头播放。需要按名称查询或在文件改名后继续读档时，可以把稳定的曲目标识作为第四个参数。注册成功后，在小游戏类的 `GetLevelSettings` 中指定曲目。已有这个函数时只需加入赋值语句。

```cpp
void GetLevelSettings(MiniGameSettings& theSettings) override
{
	theSettings.mMusicTune = gLevelTune;
}
```

原版 `Music` 会在进关时选曲，并处理音量、暂停和恢复。请勿在 `Update` 中每帧调用 `Music::PlayMusic`，否则会反复重播开头。关卡的 `mMusicTune` 默认为 `-1`，此时继承背景的 `BackgroundSettings::mMusicTune`。两处都未指定或指定的文件加载失败时，游戏按原版规则选曲。

- **曲目与文件**　`RegisterNewMusic` 返回本次启动的 `MusicTune`，注册失败返回 `MUSIC_TUNE_NONE`。实际文件在音频系统就绪后加载。第 7 版中，同一 Mod 用同一路径注册不同的循环设置或起始偏移时，共用一个 `MusicFile`。
- **切换与停止**　在主线程用 `app->mMusic->PlayMusic(tune)` 从头或注册的偏移播放。希望同一首继续播放时用 `MakeSureMusicIsPlaying(tune)`。先核对 `mCurMusicTune == tune`，再读取 `mCurMusicFileMain` 或调用 `StopAllMusic()`，避免误停其他曲目。
- **处理续关**　Mod 加载顺序改变时，两个编号都可能变化。示例用 `IMiniGameSave` 保存播放模式。加载器还原当前曲目和位置后，由原版继续播放。示例见 `KeyDown`、`OnLoaded` 和 `Update`。

## 排查与反馈

- **找不到模组**　确认选择了包含 `PlantsVsZombies.exe` 的目录，检查 `mods\目录名\目录名.dll` 或 `mods\目录名\FudimoPack.ini` 是否存在，再按 `F5`。
- **模组未生效**　查看 Launcher 的「加载器日志」或游戏目录中的 `Fudimo_PVZModLoader_latest.log`。禁用清单 `Fudimo_PVZModLoader_DisableMods.txt` 每行记录一个 Mod 文件夹名。
- **音乐测试没有声音**　显示「曲目未播放」时，检查 `mods\ModTemplete\music\fudimo_marimba.ogg`，并在加载器日志中搜索「音频加载失败」。显示「音乐不可用」或播放中听不到声音时，检查游戏音乐音量和音频设备。
- **旧版模板在火炬树桩附近崩溃**　如果同时启用了「测试模组」，请更新 `mods\ModTemplete\ModTemplete.dll`。旧版豌豆事件会让解冻后的散射子弹再次分裂，耗尽子弹池并触发 `0x8`。新版已移除普通豌豆的螺旋散射。更新后可直接尝试续关，无需清理存档。
- **更新后无法续关**　如需保留原档，在清理或重开提示中选「否」，恢复保存时使用的框架和 Mod 版本后再尝试读取。

反馈问题时，请附上游戏版本、框架版本或提交号、已启用的 Mod 及版本、复现步骤和相关日志。若发生崩溃，请一并提供异常地址和调用栈。

## 许可证

本项目采用 [Apache License 2.0](LICENSE.txt)。第三方组件遵循各自的许可证。
