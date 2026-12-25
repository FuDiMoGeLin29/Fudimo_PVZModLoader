# Fudimo_PVZModLoader

面向 Windows 版《植物大战僵尸》**1.0.0.1051（32 位）** 的 C++ Mod 加载框架。玩家可以用 Launcher 管理模组，开发者可以从 [ModTemplete 示例工程](Mod/Mod.vcxproj) 开始制作自己的 Mod。

> [!WARNING]
> **本项目目前仅为测试版，尚未正式发布。**
>
> 测试期间，Mod 接口和存档格式都可能调整。更新框架、替换或移除 Mod 前，请先备份存档。建议使用独立的游戏副本和测试存档。
> 框架依赖 1051 版的程序布局，其他版本可能无法启动或在游戏中崩溃。

## 主要功能

- **管理 Mod**　搜索、启用或禁用模组，检查缺失依赖、循环依赖和重复 ID，查看加载器日志。
- **扩展游戏对象**　新增植物、僵尸、子弹、动画、特殊卡牌、小推车、掉落物和场地物品，也可以监听原版对象的事件。
- **制作小游戏**　设置卡组、出怪波次、旗帜和胜负条件，保存并恢复自定义玩法进度。
- **设计地图**　注册背景，自定义行列数、格子尺寸、高地和斜坡，在大地图上移动和缩放镜头。
- **扩展界面与音频**　在原版界面添加控件，为关卡注册音乐，使用按需扩容的普通音效和支持随机变调的 Foley。示例见 [UIAudio.inl](Mod/UIAudio.inl)。

## 安装和启动

请自行准备一份能正常运行的 1051 版游戏。如果只有源码，请先按[构建说明](#build)生成所需文件。

1. 将 `Fudimo_PVZModLoader.dll` 和 `RunGameAndInjectDll.dll` 放到 `PlantsVsZombies.exe` 同一目录，并创建 `mods` 文件夹。**Launcher 单文件包只包含启动器**，这两个 DLL 需要另行放置。
2. 将每个 Mod 解压到 `mods` 下的独立子目录。**目录名必须与 DLL 主文件名一致**，避免多套一层文件夹。保留随 Mod 提供的清单和资源目录。
3. 打开 `Fudimo_PVZModLoader_Launcher.exe`，确认游戏目录，按 `F5` 刷新。检查要启用的 Mod 及其依赖，点击「启动游戏」。

安装测试模组 `ModTemplete` 后，相关文件应按以下方式摆放。

```text
游戏目录/
├── PlantsVsZombies.exe
├── Fudimo_PVZModLoader_Launcher.exe
├── Fudimo_PVZModLoader.dll
├── RunGameAndInjectDll.dll
└── mods/
    └── ModTemplete/
        ├── ModTemplete.dll
        ├── FudimoMod.ini
        ├── main.pak
        ├── images/
        ├── music/
        └── properties/
```

Launcher 扫描时优先读取 `FudimoMod.ini`，没有清单时会尝试静态解析 DLL 中的常量。扫描过程不会执行 Mod 代码。**启动游戏后，加载器会执行已启用的 Mod，请只启用来源可信的模组。**

### 试试示例关卡

启用完整的 `ModTemplete` 测试包后，主菜单会多一个「试听」按钮。按下和松开可分别测试普通音效与 Foley。进入小游戏界面并切换到 Mod 页可体验以下关卡。

| 关卡 | 可以验证的效果 |
| --- | --- |
| 守住左三列 | 播放自定义循环音乐，暂停后恢复可检查播放位置。 |
| 高地防线 | 第 2 行的豌豆会被台阶挡住，僵尸走下高地后才能被击中。 |
| 层峦草坪 | 按住方向键移动镜头，用鼠标滚轮缩放，观察多层高地和斜坡。 |
| 坚守六十秒 | 中途保存后再续关，观察底部的计时条是否延续上次进度。 |

<a id="build"></a>

## 从源码构建

安装 Visual Studio 的「使用 C++ 的桌面开发」工作负载、MSVC `v145` 工具集、Windows SDK 和 .NET 10 SDK。在 [解决方案](Fudimo_PVZModLoader.sln) 中选择 **Release | x86**，对应 C++ 工程的 `Win32` 平台。

在 Visual Studio 开发者命令提示符中进入仓库根目录，执行以下命令。

```bat
msbuild Fudimo_PVZModLoader.sln /restore /m:3 /p:Configuration=Release /p:Platform=x86 /noautoresponse
dotnet publish .\Fudimo_PVZModLoader_Launcher\Fudimo_PVZModLoader_Launcher.csproj -c Release -r win-x86
```

| 输出位置 | 用途 |
| --- | --- |
| `Release\Fudimo_PVZModLoader.dll`、`Release\RunGameAndInjectDll.dll` | 复制到游戏根目录 |
| `Fudimo_PVZModLoader_Launcher\bin\Release\net10.0\win-x86\publish\` | 取出 NativeAOT 单文件启动器，运行时无需另装 .NET |
| `Release\ModTemplete.dll`、`Release\FudimoMod.ini`、`Release\images\`、`Release\music\`、`Release\properties\` | 复制到 `mods\ModTemplete\`，保留子目录结构 |

**模板资源提示**　构建会复制地图图片和资源清单，不会生成测试包的 `main.pak`。模板还引用了 `images\xiaohui` 和 `reanim\test.reanim`。更新已有测试包时请保留配套资源。仅使用源码制作新 Mod 时，请提供相应资源，或移除对应的示例注册和清单项。

## 开发自己的 Mod

1. 复制 `ModTemplete` 工程，编辑 [ModMetadata.xml](Mod/ModMetadata.xml) 中的名称、作者、版本和唯一的 `ModId`。每个依赖写一条 `DependModId`，填写对应模组的完整 ID，区分大小写。编译时会自动生成导出数据和 `FudimoMod.ini`。
2. 在 [Mod.cpp](Mod/Mod.cpp) 的 `ModInit(IObjectRegistry* registry)` 中注册对象和事件。例如，用 `RegisterPlant` 注册植物，用 `RegisterNewMiniGame` 注册关卡。可用接口见 [IObjectRegistry.h](Mod/ModInterface/IObjectRegistry.h)。
3. 为需要存档的对象、动画和关卡分别提供稳定的 `GetTypeId()`、`GetReanimationId()` 和 `GetLevelId()`。Mod 加载顺序变化时，运行时分配的类型编号也可能变化，请勿将这些编号写死在存档中。
4. 使用框架的资源接口时保留相对路径。例如，读取 `images\example.png` 时，框架先查已挂载的 PAK，再依次查当前 Mod 目录和游戏根目录。建议为资源的文件名和 ID 加上模组专属前缀，避免重名。

修改 C++ 源文件时请保留原有编码。`ModMetadata.xml` 使用 UTF-8，其中要导出给游戏的文字须能用 GBK（代码页 936）表示。

更多资料见 [接口与资源示例](Mod/API_NOTES.md)、[自定义地图](Fudimo_PVZModLoader/MiniGameMap.md)、[Mod 元信息格式](Fudimo_PVZModLoader_Launcher/ModMetadata.md)、[Launcher 使用说明](Fudimo_PVZModLoader_Launcher/README.md) 和 [离线测试](Fudimo_PVZModLoader/Tests/README.md)。

## 排查与反馈

- **找不到模组**　确认选择了包含 `PlantsVsZombies.exe` 的目录，检查 `mods\目录名\目录名.dll` 是否存在，再按 `F5`。
- **模组未生效**　查看 Launcher 的「加载器日志」或游戏目录中的 `Fudimo_PVZModLoader_latest.log`。禁用清单 `Fudimo_PVZModLoader_DisableMods.txt` 每行记录一个 Mod 文件夹名。
- **更新后无法续关**　如需保留原档，在清理或重开提示中选「否」，恢复保存时使用的框架和 Mod 版本后再尝试读取。

反馈问题时，请附上游戏版本、框架版本或提交号、已启用的 Mod 及版本、复现步骤和相关日志。若发生崩溃，请一并提供异常地址和调用栈。

## 许可证

本项目采用 [Apache License 2.0](LICENSE.txt)。第三方组件遵循各自的许可证。
