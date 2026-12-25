# Fudimo Launcher

Avalonia 12.1.2，.NET 10，Windows x86。Launcher 独立读取模组元信息，设置保存在 %APPDATA%\Fudimo_PVZModLoader_Launcher\settings.ini。运行发布版无需安装 .NET。

## 编译和发布

安装 .NET 10 SDK 或兼容的较新 SDK、Visual Studio 的 C++ 桌面开发工作负载（含 x86 工具）及 Windows SDK。在本目录执行

~~~powershell
dotnet publish .\Fudimo_PVZModLoader_Launcher.csproj -c Release -r win-x86
~~~

也可以在 Visual Studio 中选择 Win-x86 发布配置。发布后的文件位于 `bin\Release\net10.0\win-x86\publish\Fudimo_PVZModLoader_Launcher.exe`，只需分发这一个 EXE。普通“生成”目录仍包含调试用文件。

### 单文件运行方式

- 发布时，`LauncherNative.targets` 从 NuGet 解析到的 win-x86 资源中提取 `av_libglesv2.dll`、`libHarfBuzzSharp.dll` 和 `libSkiaSharp.dll`，连同 SHA-256 校验值一起压缩嵌入 EXE。调试符号留在构建目录。
- 首次启动时，程序将这三个库写入 `%LOCALAPPDATA%\Fudimo_PVZModLoader_Launcher\native\win-x86`，需要约 16 MiB 空间。后续按文件内容复用缓存，缺失或校验失败时只重新释放受影响的库。
- 升级时只需更新 EXE。要回收旧缓存，关闭所有 Launcher 实例后可移除上述缓存目录，下次运行自动重建。此目录与 Launcher 设置、游戏存档和 Mod 目录相互独立。
- 游戏侧的 `Fudimo_PVZModLoader.dll` 与 `RunGameAndInjectDll.dll` 仍由游戏目录提供。

## 使用

- 启动时按原配置、当前目录、程序目录及上级目录查找游戏。可直接粘贴路径并按回车，或浏览选择目录。游戏目录中应有 PlantsVsZombies.exe、Fudimo_PVZModLoader.dll、RunGameAndInjectDll.dll 以及 mods 文件夹。
- Ctrl+F 搜索，F5 刷新当前页。下拉框提供全部七个排序字段。拖动列表和详情之间的分隔条可调节宽度。单击复选框、双击行或使用右键菜单启停。批量操作作用于全部模组，包含被筛选隐藏的项。
- [元信息格式](ModMetadata.md)见项目内说明。优先读取有效 Win32 模组旁的 FudimoMod.ini，缺失时只解析支持的常量导出。扫描过程不执行 DLL。启动游戏后会执行启用的模组，请只使用可信来源。
- 加载器按大小写精确匹配 Mod ID。界面保留版本约束提示，DLL 声明依赖时请使用完整 ID。循环、缺失、禁用依赖和重复 ID 可在异常筛选和详情里查看。
- 禁用清单每行一个文件夹名，按系统 ANSI 编码写入。手动编辑后按 F5 刷新。日志页显示末尾 128 KB，可打开完整文件。启动后只监视新出现的游戏进程，支持最小化及退出恢复。

## 离线验证

先生成 Release Win32 的 ModTemplete，保留输出目录中的 ModTemplete.dll 和 FudimoMod.ini。用 VS x86 开发者命令提示符，在本目录执行

~~~bat
cl /nologo /LD /MT /O2 Tests\Probe.cpp /Fo"%TEMP%\Probe.obj" /link /OUT:"%TEMP%\Probe.dll" /IMPLIB:"%TEMP%\Probe.lib"
dotnet run --project Tests\LauncherTests.csproj -c Release -- "%TEMP%\Probe.dll" "..\Release\ModTemplete.dll"
~~~

测试使用独立临时目录，不启动游戏。Probe 会在被加载时设置进程环境变量，测试会检查该变量没有改变。
