# Fudimo Launcher

Avalonia 12.1.2，.NET 10，Windows x86。Launcher 独立读取模组元信息，设置保存在 %APPDATA%\Fudimo_PVZModLoader_Launcher\settings.ini。运行发布版无需安装 .NET。

## 编译和发布

安装 .NET 10 SDK 或兼容的较新 SDK、Visual Studio 的 C++ 桌面开发工作负载（含 x86 工具）及 Windows SDK。在本目录执行

~~~powershell
dotnet publish .\Fudimo_PVZModLoader_Launcher.csproj -c Release -r win-x86 -o ..\Release\Launcher
~~~

此命令生成 `..\Release\Launcher\Fudimo_PVZModLoader_Launcher.exe`，只需分发这一个 EXE。也可以在 Visual Studio 中选择 Win-x86 发布配置，输出目录以发布配置为准。

### 单文件运行方式

- 发布时，`LauncherNative.targets` 从 NuGet 解析到的 win-x86 资源中提取 `av_libglesv2.dll`、`libHarfBuzzSharp.dll` 和 `libSkiaSharp.dll`，连同 SHA-256 校验值一起压缩嵌入 EXE。调试符号留在构建目录。
- 首次启动时，程序将这三个库写入 `%LOCALAPPDATA%\Fudimo_PVZModLoader_Launcher\native\win-x86`，需要约 16 MiB 空间。后续按文件内容复用缓存，缺失或校验失败时只重新释放受影响的库。
- 升级时只需更新 EXE。要回收旧缓存，关闭所有 Launcher 实例后可移除上述缓存目录，下次运行自动重建。此目录与 Launcher 设置、游戏存档和 Mod 目录相互独立。
- 游戏侧的 `Fudimo_PVZModLoader.dll` 与 `RunGameAndInjectDll.dll` 仍由游戏目录提供。

## 使用

启用或禁用模组时，列表只刷新受影响的条目和依赖状态。当前模组仍在筛选结果中时会保留选择和详情，切换勾选不再重建整张列表。按下按钮时涟漪从指针处展开，键盘操作则从中央展开。关闭 Windows 动画效果后，这些动效会随之关闭。

主窗口和配置窗口采用淡蓝色像素花园主题。窗口较矮时，横幅会缩小，页签移到标志右侧。窄窗口中的模组目录、禁用清单和刷新按钮仅显示图标，悬停可查看用途。列表和详情邮票显示模组自己的图标，介绍上方可显示封面。没有图标时使用默认盆栽。详见[图标和封面配置](ModMetadata.md#artwork)。

- 启动时按原配置、当前目录、程序目录及上级目录查找游戏。可直接粘贴路径并按回车，或浏览选择目录。游戏目录中应有 PlantsVsZombies.exe、Fudimo_PVZModLoader.dll、RunGameAndInjectDll.dll 以及 mods 文件夹。
- Ctrl+F 搜索，F5 刷新当前页。下拉框提供全部七个排序字段。拖动列表和详情之间的分隔条可调节宽度。单击复选框、双击行或使用右键菜单启停。批量操作作用于全部模组，包含被筛选隐藏的项。
- [元信息格式](ModMetadata.md)见项目内说明。有 FudimoPack.ini 时按纯数据包处理。DLL 模组优先读取有效 Win32 模组旁的 FudimoMod.ini，同时合并能静态读出的依赖。缺失时尝试解析支持的常量导出。扫描过程不执行 DLL。启动游戏后会执行启用的模组，请只使用可信来源。
- 加载器按大小写精确匹配 Mod ID。支持版本要求和可选依赖，例如 `Core>=1.2` 和 `?SkinPack`。当前模板依赖 `pvz:ModAPI>=9` 时，会从加载器的 Windows 版本资源读取支持情况，无需另装同名 Mod。循环、缺失、禁用依赖和重复 ID 可在异常筛选和详情里查看。
- 「整合包」导入或导出 `.fudimopack`，记录启用项的精确版本、类型及优先级。导入时核对本机安装内容和依赖，确认后更新禁用清单。支持版本区间、`BEFORE:`、`AFTER:` 与 `!` 互斥关系。
- 作者填写 `UpdateUrl` 时，右键相应条目可确认检查更新。启动器读取版本和变更说明，不会自动下载或替换模组。详见[依赖与更新格式](../Mod/Api9.md#mod-依赖与整合包)。
- 禁用清单每行一个文件夹名，读取系统编码和带 BOM 的 UTF-8、UTF-16、UTF-32。保存时优先使用系统编码，遇到不能无损表示的目录名改用带 BOM 的 UTF-8。清单上限为 16 MiB。首尾带空白的目录名会自动加英文双引号，例如 `" Twin"`。兼容旧清单时，未加引号的缩进行同时匹配原名和去掉首尾空白的名字。手动编辑后按 F5 刷新。已启用模组的路径仍须能用游戏的系统代码页表示。
- 启动前检查游戏是否为 32 位 EXE。明确标为其他版本时会提示兼容性风险。部分补丁会移除版本资源，仍需确认游戏基于 1.0.0.1051。
- 日志页显示末尾 128 KB，可打开完整文件。启动后只监视新出现的游戏进程，支持最小化及退出恢复。

### 内存选项

在 64 位 Windows 上，可单独勾选任一项，也可以一起启用。两个选项写入 `settings.ini`，未设置时均关闭。

- `LargeAddressAware=1` 启用大内存。启动器使用同目录的临时 PE32 副本，原始 EXE 保持不变。启动组件只接受为本次启动生成的标识，启动器按返回的 PID 监视并清理副本。请同时更新 `RunGameAndInjectDll.dll`。
- `Memory64=1` 启用 64 位内存扩展。将同版本的 `Fudimo_Memory64.exe` 和 `Fudimo_PVZModLoader.dll` 放在游戏目录。启动器静态检查架构和协议标识，游戏加载器负责创建辅助进程与共享区。仅启动器使用 NativeAOT 单文件发布，辅助进程单独分发。
- `GroupMemory64=1` 默认勾选「合并进程显示」，只有同时启用 64 位内存扩展才生效。启动器为本局创建独立的 Fudimo_Memory64-标识 目录，加载器只把原助手复制到此目录，文件名与实际游戏进程相同。游戏仍是助手的父进程，两个进程按各自的 PID 运行。退出后启动器只删除本局的副本和空目录。
- 在 Windows 11 的任务管理器「进程」页按名称查看分组。「详细信息」页仍可看到两个独立 PID。Windows 版本和视图可能影响显示。若外部工具按名称选错进程，可以关闭此项，或选择 32 位游戏进程。合组目录不可用时仍尝试用原助手启动内存扩展。

游戏和模组仍是 x86。共享数据的适用范围与限制见[主说明](../README.md#memory-options)。

### 编辑参数与按键

启用有配置的 Mod 并运行游戏一次。刷新后，在模组详情或右键菜单选择「模组配置与键位」。可搜索、翻页、改绑按键、恢复有声明的默认值，按 Ctrl+S 保存。录制按键时 Esc 取消，Backspace 解除绑定。保存后重启游戏或使用 Mod 自己提供的重载按键，ModTemplete 默认为 F8。

窗口只编辑已有 `FudimoConfig.ini` 的 `[Config]` 与 `[Keys]`。框架新生成文件的注释提供说明、类型、范围与默认值。旧文件的其他段、未知键和注释会保留。文件在编辑期间被其他程序更改时，重新打开窗口再操作。关卡和数值规则另见[数据包说明](../Examples/README.md)。

## 离线验证

先生成 Release Win32 的加载器和 ModTemplete，保留输出目录中的 Fudimo_PVZModLoader.dll、ModTemplete.dll 和 FudimoMod.ini。用 VS x86 开发者命令提示符，在本目录执行

~~~bat
cl /nologo /LD /MT /O2 Tests\Probe.cpp /Fo"%TEMP%\Probe.obj" /link /OUT:"%TEMP%\Probe.dll" /IMPLIB:"%TEMP%\Probe.lib"
dotnet run --project Tests\LauncherTests.csproj -c Release -- "%TEMP%\Probe.dll" "..\Release\ModTemplete.dll" "..\Release\Fudimo_PVZModLoader.dll"
dotnet run --project Tests\ConfigWindow\ConfigWindowTests.csproj -c Release
~~~

测试使用独立临时目录，不启动游戏。Probe 会在被加载时设置进程环境变量，测试会检查该变量没有改变。
窗口测试通过 Avalonia Headless 加载实际界面和主题，检查 100%、125%、150% 缩放、分栏拖动、启停、依赖筛选、日志与快捷键、偏好恢复，以及配置窗口的搜索、改绑、恢复默认、跨页保存和取消。
