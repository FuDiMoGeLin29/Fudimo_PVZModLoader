# PVZ 1.0.0.1051 接口验证

[API 8 发布前检查](ReleaseAudit.md)记录本轮修复、独立客户端实测结果和正式发布前建议。

在 Win32 的 VS 开发人员命令提示符中进入加载器工程目录。测试代码独立编译，无须装入游戏。

- [AlmanacDemoTests](AlmanacDemoTests.inl) 在 `MiniGameTests` 内核对 53 种植物、33 种僵尸的 107 项预设、6 种背景、相对坐标、延迟入场、蹦极投放、传送带、追加状态、场地物品与其他场上对象、定时动作、自定义地图、回调和旧版接口。`ExtensionObjectTests` 检查演示对象释放与原关卡恢复。
- [ProjectileEffectTests](ProjectileEffectTests.inl) 使用 1051 的调用参数执行发布版回调，覆盖地面、负高度、正高度、不同帧宽高和缺失的篮球贴图。逐项比对特效的横纵坐标及相邻参数，确认子弹本身没有被改动。
- [EventStageTests](EventStageTests.inl) 验证新旧接口并存、拦截顺序、同一对象重入、零费用、空卡片查询和动画取消后的析构路径。
- [CrazyDaveDialogTests](CrazyDaveDialogTests.inl) 验证引导目标、菜单暂停、补领阳光、卡槽翻页、续关与脚本移除。要在游戏里验证完整流程，打开[戴夫的第一课](../../Mod/DaveLesson.inl)，在防守期间退出续关并按提示铲除植物。
- `MiniGameTests` 包含 [TypeQueryTests](TypeQueryTests.inl) 和 [ExtendedStateTests](ExtendedStateTests.inl)。覆盖 48 张表的统一命名、本 Mod 和跨 Mod 查询、特殊卡待回填、按名称恢复类型、玩家隔离、实例槽位重用、附件移动和存档校验。
- [PVZArrayTests](PVZArrayTests.inl) 检查植物、僵尸、小推车各 70,003 个扩展槽，包含旧接口、撑杆姿势、普通预览和外观参数。`ModLoadingTests` 单独编译两个使用相同本地 ID 的 Mod，核对起点、光标别名、音效加载和释放、按 Mod 隔离的 ExtraClass 与 Save 注册。
- 调用方测试用两个 DLL 注册同名类型、标签和条目。分别验证无参元数据、带范围的扩展数据、本地短名、跨 Mod 完整名、自发消息、事件、找不到调用者以及退出阶段的行为。

~~~bat
cl /nologo /EHsc /MT /std:c++20 /I. Tests\ModLoadChecks.cpp /Fo"%TEMP%\ModLoadChecks.obj" /Fe"%TEMP%\ModLoadChecks.exe"
"%TEMP%\ModLoadChecks.exe"
cl /nologo /EHsc /MT /Gy /std:c++20 /DWIN32 /D_WINDOWS /D_UNICODE /DUNICODE /DASMJIT_STATIC /DZYDIS_STATIC_BUILD /DASMTK_STATIC /I. /IHookAsm Tests\MiniGameTests.cpp /Fo"%TEMP%\MiniGameTests.obj" /Fe"%TEMP%\MiniGameTests.exe" /link /OPT:REF user32.lib
"%TEMP%\MiniGameTests.exe"
cl /nologo /EHsc /MT /std:c++20 /DWIN32 /D_WINDOWS /D_UNICODE /DUNICODE /I. Tests\SeedChooserTests.cpp /Fo"%TEMP%\SeedChooserTests.obj" /Fe"%TEMP%\SeedChooserTests.exe"
"%TEMP%\SeedChooserTests.exe"
cl /nologo /EHsc /MT /std:c++20 /I. Tests\ChallengePageTabsTests.cpp /Fo"%TEMP%\ChallengePageTabsTests.obj" /Fe"%TEMP%\ChallengePageTabsTests.exe"
"%TEMP%\ChallengePageTabsTests.exe"
cl /nologo /c /EHsc /MT /Od /std:c++20 /I. /FAs /Fa"%TEMP%\VirtualLayout.asm" /Fo"%TEMP%\VirtualLayout.obj" Tests\VirtualLayout.cpp
~~~

[MiniGameTests](MiniGameTests.cpp) 用独立的玩家记录验证自定义胜负。覆盖首次胜利、已有成绩的重玩、Mod 主动掉落、领奖前保存、结算期间退出、重复回调、失败和原版最后一个奖杯。大地图测试同时检查镜头移动和缩放后的落点。离线测试模拟原版掉落函数，不启动游戏。

实机验证可以用模板的「音乐测试」按回车完成关卡。首次领取奖杯应弹出 1 颗钻石，重玩领取钱袋应弹出 5 枚金币。领取前退出再续关，应能继续领取同一份奖励。拾取后立即退出，重新打开玩家存档时应已收到奖励。

ChallengePageTabsTests 检查原版第 0～3 页独立成组、Mod 页每 7 页一组、左右循环、末组排版、页码点击和重置，覆盖 0 到 256 个 Mod 页面。

SeedChooserTests 检查选卡的 48 格布局、模仿者独立按钮、双向循环、页码格式、跨页卡槽、隐藏卡片重排和整页边界。覆盖新增 0 到 1024 张卡的页数及位置计算。

### 扩展接口、数据包与存档

在加载器目录、VS 的 **x86** 开发人员命令提示符运行。需要同一份解决方案的 `Mod` 和 `Examples` 目录。

~~~bat
MSBuild.exe Tests\ModLoadingTests.proj /nologo /v:minimal
~~~

- [ModLoadingTests](ModLoadingTests.cpp) 链接加载器 Release 对象，排除游戏入口、DllMain 和游戏全局分配器。在独立临时目录用两个 [ModProbe](ModProbe.cpp) DLL 和两个数据包走实际扫描、依赖、注册、消息、配置、自定义段、事件和退出流程。被禁用、损坏清单、同名数据包旁边的探针都不应执行。探针仅为本测试编译。两个探针还会共用 `IMemory64Api`，启动实际 x64 助手，验证跨 DLL 调用时的 Mod 归属、块 ID 隔离、未注册调用方和关闭后的失效处理。
- [第 9 版扩展](../../Mod/Api9.md)用两个 SDK DLL 检查延迟条目、前向引用、契约、冻结、跨 Mod 取消与恢复、统计及退订，使用生成的 `FudimoMod.ini` 检查 DLL 依赖合并与前后顺序。`ShotPractice` 覆盖射击拦截、错误回滚和提示文字刷新。
- [ModExtensionsTests.inl](ModExtensionsTests.inl) 随 `MiniGameTests` 验证版本区间与互斥、嵌套分发、条件表达式、首份动态规则文件、冲突及事务回滚、名称迁移和资源变更。`Memory64Tests` 检查重载中的临时像素保护及之后的再次换出。
- 同一个目标还会链接模板的真实 Release 对象，在另一个进程只替换游戏分配器和导入库，运行实际的 `ModInit`。核对四个示例包和模板的 19 个关卡（含「闪电接力」「萤火草坪」和戴夫教程）、音乐测试与守住左三列共用循环曲目、单次曲目共用同一 OGG 文件、按名称查卡、默认不启用的绑定示例、跨 Mod 标签和 F7、F8、F9、F11。配置热重载后也检查减费和冷却对普通卡、模仿者和不在标签内的卡分别生效。手动打开 [PeashooterExample.inl](../../Mod/PeashooterExample.inl) 的开关后，可在上述 MSBuild 命令后追加 `/p:ExpectBoundPea=true`，验证额外植物、标签、特殊卡编号和改价。
- [闪电接力](../../Mod/LightningPea.inl) 验证动态弹种、固定卡组、普通关卡隔离、满池时不分裂、落地时无目标和放电音效资源。实机开局第一发应对四只僵尸分别造成 40、35、35、35 点伤害。把 `MaxJumps` 改成 1，重新编译后应只击中两只。
- [SeedBankTests](SeedBankTests.inl) 验证上方卡槽的独立翻页、自动跳到第 11 槽、跨页退卡、未显示页冷却、传送带补位、可选卡不足和续关校验。另用 65,537 槽检查大下标。跨 DLL 测试还在第 3 页用 SDK 的 `mSeedPackets[i]` 访问三页卡片，验证常量引用和越界保护。
- [SeedPacketTests](SeedPacketTests.inl) 在 `MiniGameTests` 内按 1051 的调用约定传入寄存器和栈参数。覆盖两处内联冷却、名称和提示的返回空间、点击和闪光拦截、绘制状态、同卡调用原绘制、跨卡槽嵌套调用、模仿者费用与冷却重入、失效卡槽、拒绝操作后退费及传送带。
- 上面的 `MiniGameTests.exe` 自动运行 [ModExtensionsTests](ModExtensionsTests.inl) 和 [PlayerSaveTests](PlayerSaveTests.inl)。涵盖稳定名称、别名、标签、无新增关卡时的原版事件、掉落、开局布阵、配置与数据重载回滚、关卡存档、玩家切换、编号复用、文件占用和版本迁移。测试使用独立的临时文件。
- [Launcher 测试](../../Fudimo_PVZModLoader_Launcher/README.md#离线验证) 单独验证静态读取、依赖提示、配置文件保留和无窗口交互。离线测试不会执行 PVZ 的游戏入口。
- 游戏内可用 [ModTemplete](../../Mod/Extensions.md) 和 [数据包](../../Examples/README.md) 检查 F7～F9、两旗出怪、晶豆伤害、封印消失、掉落结算和读档后不重复布阵。请使用独立测试档。

### 对象扩展与删除重复接口

- [ExtensionObjectTests.inl](ExtensionObjectTests.inl) 由 `MiniGameTests.cpp` 直接运行。覆盖独立对象在更新中创建、死亡和延迟回收，最后一个对象死亡后的 ID 保存，截断存档，两种清理选择，地形、商店、发射器、粒子场、曲线、文本、口令、资源编号、过场退出和绘制队列。
- `PVZMemberTests.proj` 校验模板导入库、两种遍历函数的签名，以及不同缓存实例的植物、僵尸和小推车下标。`ModLoadingTests.proj` 用模板的真实 `ModInit` 注册「萤火草坪」，检查独立选关页、全屏界面、固定六卡、粒子、水面和种植限制。
- 实机验收请使用 1051 的独立副本和测试玩家。主菜单输入 `FUDIMO`，从说明页进入「扩展示例 → 萤火草坪」。检查起始 300 阳光，3 个高亮格不能种植。点击第一行的萤火，检查阳光增加 50、计数变为 2、原格可种植。存档再读，检查剩下两格、场上对象和水面效果。
- 跨进程检查时，在同一类别提前注册另一个类型，让目标编号发生变化。确认 `Board::IterateGridItems`、`Board::IterateParticleSystems` 能遍历恢复的对象。再用缺少提供者的副本分别测试「否」保留存档和「是」清理后重新保存。实验前备份原始测试存档，每次从同一份副本开始。
- 读档失败只用隔离副本测试。分别截断 Music 数据块、改坏文件末尾校验值。选「否」后检查文件字节不变、返回关卡选择或主菜单时能继续播放音乐。选「是」应只询问一次并清理异常档重开。正常存档还应恢复演奏进度，`mApp` 和 `mMusicInterface` 始终指向当前进程的对象。

### 自定义光标、字体和扩展成员

- `MiniGameTests` 包含 `CursorTests.inl` 和 `PVZArrayTests.inl`。覆盖拿起和放下工具、归还手中卡片、原版工具分支、格子预览、镜头缩放、TID3 换序和缺失类型清理。
- 同一组测试对比原版、3×2 和 12×8 地图，检查原生区域、扩展行列、墓碑图案与出土粒子偏移、不等宽列下的弹坑、边缘雾、两种驱雾范围、MG05 往返与截断存档。另测 33 与 133 种僵尸的局部和游戏栈计数、种子、缓存、按钮、音效页以及临时目录中的玩家分数。
- `UIAudioTests` 包含 `FontTests.inl`。它替代游戏中的字体构造函数，验证资源清单、描述文件、系统样式、Mod 工厂、加载失败和释放顺序。字形、实际字号和透明度需在游戏内验收。
- 游戏中进入「起伏的草坪」「层峦草坪」或「月下山坡」，按 F6。移动镜头并缩放，确认格框随地图移动，鼠标旁的读数保持原大小。移到第十列或第七行后左键切换详情。测试右键、Esc、再次按 F6 以及拿着工具存盘后续关。

### 中文文字绘制

在 Win32 开发人员命令提示符下，单独运行文字回归用例。

~~~bat
cl /nologo /EHsc /MT /Gy /W3 /sdl /std:c++14 Tests\TodTextTests.cpp /Fo"%TEMP%\TodTextTests.obj" /Fe"%TEMP%\TodTextTests.exe" /link /OPT:REF
"%TEMP%\TodTextTests.exe"
~~~

- `TodTextTests` 使用真实排版代码和可记录绘制结果的测试字体。检查 CP936、GB18030、UTF-8 边界，汉字尾字节与格式符冲突，长英文、数字、空行、字距、六种对齐方式、颜色、字体切换、平移裁剪、排版复用和旧位图字体回退。测试字体只记录调用，不需要游戏进程。
- `PVZMemberTests.proj` 还会编译两次 `TodTextDiagnostics.cpp`。在 `/sdl` 下，新调用应能通过 `/WX`，旧调用必须编译成功并输出 C4995。
- 实机分别开关 SDL 的 FreeType 选项，检查「多页卡槽」的描述结尾、长介绍上下滚动、切换条目后的位置、提示框汉字上下边缘、逐字动画和矩阵文字的基线位置。测试时请在游戏副本内切换设置。

### 原版界面和音频

在加载器工程目录运行以下命令。测试通过 MASM 提供 1051 的控件、应用、音乐和音效虚表替身，不访问游戏进程或音频设备。

~~~bat
ml /nologo /c /coff /Fo"%TEMP%\UIAudioTestVFunc.obj" Tests\UIAudioTestVFunc.asm
cl /nologo /EHsc /MT /Gy /std:c++20 /DWIN32 /D_WINDOWS /D_UNICODE /DUNICODE /DASMJIT_STATIC /DZYDIS_STATIC_BUILD /DASMTK_STATIC /I. /IHookAsm Tests\UIAudioTests.cpp /Fo"%TEMP%\UIAudioTests.obj" /Fe"%TEMP%\UIAudioTests.exe" "%TEMP%\UIAudioTestVFunc.obj" /link /OPT:REF user32.lib
"%TEMP%\UIAudioTests.exe"
~~~

- `UIAudioTests` 检查模组介绍的中文、英文、数字、手动换行和超长文本。实机可打开「多页卡槽」，确认“23 张固定卡和 12 槽传送带”完整显示。长介绍在右侧滚动到末行时应与作者栏分开，切换模组后从首行开始。
- `UIAudioTests` 验证主菜单底层和前景层同时创建与分别移除、用户列表滚动和拖动边界，以及 65,535、65,536、65,537 条用户摘要的计数。
- `UIAudioTests` 验证 100 次界面开关、多 Mod 同时挂接、通用和专用界面筛选、控件被提前移除以及回调期间关界面。音频部分覆盖同名资源、加载失败、无可用编号、补载缺失音效后恢复 Foley 变体、Foley 实例容量与定义表、循环与单次曲目共用文件、无音频设备和文件缺失时仅尝试加载一次、单次音乐重播、暂停位置和退出清理。
- `UIAudioTests` 在图鉴演示期间分别用临时场地和原关卡的 `TodFoley` 调用播放、变调、停止和查询入口，检查缺失资源、无音效管理器、暂停切换、扩容后的最后一个实例，以及多个对象共用循环声时的释放次数。
- 在 1051 内分别从主菜单和暂停的关卡进入「相关指南」。检查豌豆的发射声与命中声，樱桃炸弹的拿卡、落种和爆炸声，以及矿工的循环声。展开状态列表、按空格暂停、重播、切换、退出后确认演示循环声按预期暂停或结束。回到关卡后原本暂停的同类声音应能继续。
- 在白天草坪和屋顶分别触发叶子保护伞反弹篮球。比较 `PARTICLE_UMBRELLA_REFLECT` 的发射器中心与子弹当前帧的 `(mPosX + 帧宽 / 2, mPosY + mPosZ + 帧高 / 2)`，按浮点计算。移除保护伞后应当直接扣除目标生命。再检查豌豆、冰豌豆、孢子、星星、僵尸豌豆和火豌豆的命中与转换，卷心菜、黄油和西瓜继续使用原有的上一帧高度。
- 墓碑吞噬者出场前应已有且仅有一座可见墓碑，啃食后一起消失。僵王页面依次检查放出僵尸、踩踏、空投、砸车、火球和冰球。蹦极僵尸检查偷取、投送和保护伞拦截。模板 `TestPlant` 的第三项在第 20 帧生成萤火虫、第 60 帧生成路障僵尸、第 180 帧启动小推车。
- `UIAudioTests` 包含 `SoundSlotTests.inl`。测试让两个注册音效跨过 255/256，模拟 1,280 个连续音效源及单独的编号 1,000,000。检查原版 32 通道、基础音量和声道平衡、七个解码与缓存入口、重复加载、占位失败回收、编号复用、两个管理器隔离和整体释放。DirectSound 设备和解码结果使用替身。
- [MusicTestGameTests.inl](MusicTestGameTests.inl) 将 ModTemplete 的「音乐测试」接入上述音频测试。用错开原版起点的动态编号检查曲目与文件、界面文案、数字键与小键盘、单次播放结束与重播、暂停恢复、停止、完成关卡、隐藏空卡槽和资源缺失。模拟旧编号被其他曲目占用，确认续关只恢复本关的播放模式。退出时其他已播放的音乐应保持不变。
- `MiniGameTests` 另测背景和关卡的音乐优先级，以及新增音乐不可用时允许原版继续选曲。

使用 Win32 Release 在测试目录验收时，保留 `ModTemplete/music/fudimo_marimba.ogg`。主菜单按下「试听」应播放普通音效，松开后播放随机变调的 Foley。多次进入其他界面再返回，检查按钮没有重复。进入「音乐测试」等待至少 16 秒验证循环。按 2 从头播放一次，等结束后再按 2 验证重播。按 3 停止，按 1 循环，暂停游戏再恢复，按回车完成关卡。进入「守住左三列」确认仍有配乐，退出后检查菜单音乐。另用未放置该 OGG 文件的测试副本确认「曲目未播放」提示和回车结算。

### PVZ 成员和模板导入库

在同一个 Win32 开发人员命令提示符下运行以下命令。测试会用临时目录内的 Release 配置编译 Mod 模板。

~~~bat
MSBuild.exe Tests\PVZMemberTests.proj /nologo /v:minimal
~~~

- `PVZMemberTests` 直接链接模板中 PVZ 的 C++ 和 MASM 对象文件，检查植物贴图空值、种类判断、僵尸出怪条件、跨行绘制顺序、动画缺失帧继承和默认构造值。测试还会链接派生自 `Sexy::Widget` 的控件与 MASM 虚函数，检查界面工厂及 `FoleyParams` 的初始状态。测试程序不链接 Mod 入口或游戏全局分配器。
- `ModImportTests` 只使用模板的头文件和导入库，检查原版调用、数组访问和光标、字体、场地及出怪器布局。生成的测试 DLL 无需装入游戏。
- 同一工程把 `MiniGameTests.cpp` 的数组解析代码编译成 `ArrayHost.dll`，再用 Mod 目录的头文件按 C++14 编译 `ModArrayTests.cpp`。客户端跨 DLL 验证格子、行、出怪许可、局部和游戏栈上的两组计数。此测试不会加载正式加载器或 Mod。

- 同一项目还会运行 [PlantBindingTests](PlantBindingTests.cpp)。它通过模板中的可选示例检查身体和头部的创建顺序、缺失轨道、重复初始化保护及独立卡面缓存。游戏动画函数由测试替身实现。

### 监听器虚表

`ListenerTests` 直接链接项目的 `ListenerVFunc.asm`。通过多重继承的对象检查默认转发、C++ 重写和两个 `ButtonPress` 重载的槽位，另外调用带有 `bool` 和 `double` 参数的虚函数。

~~~bat
ml /nologo /c /coff /safeseh /Fo"%TEMP%\ListenerVFunc.obj" PVZ\SexyAppFramework\ListenerVFunc.asm
cl /nologo /std:c++20 /EHsc /MT /I. Tests\ListenerTests.cpp "%TEMP%\ListenerVFunc.obj" /Fo"%TEMP%\ListenerTests.obj" /Fe"%TEMP%\ListenerTests.exe"
"%TEMP%\ListenerTests.exe"
~~~

### TodList 和 TodAllocator

`TodListTests` 预先填入两块与 1051 相同布局的内存，覆盖节点复用、正反向迭代、头尾和中间插入、删除、复制、移动、自插入、元素构造失败和整块释放。此测试无需调用游戏里的 `Grow`。

~~~bat
cl /nologo /std:c++20 /EHsc /MT /I. /c PVZ\TodLib\TodList.cpp /Fo"%TEMP%\TodList.obj"
cl /nologo /std:c++20 /EHsc /MT /I. Tests\TodListTests.cpp "%TEMP%\TodList.obj" /Fo"%TEMP%\TodListTests.obj" /Fe"%TEMP%\TodListTests.exe"
"%TEMP%\TodListTests.exe"
~~~

### DataArray 和绘制队列

同一条命令也运行 `DataArrayTests.inl`。它从 1 个槽位增长到 65,535 个，检查指针、对象 ID、空闲链、Mod 附加数据、读档扩容和超限拒绝。绘制测试创建 4,096 发子弹，连同阴影、模拟的僵王部件、冰道和界面共 8,207 项，检查排序和遍历入口拿到的地址。测试替代了原版函数和寄存器，不启动游戏。

MiniGameTests 直接使用加载器的关卡注册和回调逻辑。测试用内存模拟 Board、LawnApp、Challenge 和 SeedBank，使用假的游戏入口检查倒计时、卡组、波次和关卡切换。没有创建实际窗口或写入玩家档案。

小游戏编号测试覆盖 151 个新增 GameMode。检查传入 PreNewGame 的编号、位置冲突处理、关卡名称、高编号的通关记录及返回原版关卡。

存读档测试以 1051 的 SyncInt 和 SyncBytes 格式模拟缓冲区，检查以下行为。

- 第 2579 次更新保存，变更注册编号和显示名后恢复同一关卡、计时和传送带下标。验证 ReadingData 先于 OnLoaded，且不重复执行 StartLevel。
- 固定卡组、背景和自定义类型在注册顺序变化后使用新编号。未注册玩法存档接口的关卡也能恢复。原版场地不写 MG01。
- 版本或标识不符、缓冲区截断时拒绝读取。超限保存失败时仍释放回调返回的数据。
- 模拟旧场地延迟析构，检查新场地豌豆数据、已释放对象、对象池满载和空槽复用。
- 模拟卸载 Mod 和更新后缺少类型，检查六类场地对象、卡片和波次的清理，确认原始输入字节未被改写。
- 冒险模式、原版挑战和新增关卡分别覆盖直接读档失败与清理后失败。检查“是”进入原版重开流程，“否”跳过删档并返回选择界面，同一次读档只询问一次，默认选“否”。
- 验证动画定义指针重绑、轨道恢复后的读取回调、缺失动画的跳过长度、同名覆盖贴图和损坏记录。
- 交换两个 Mod 的加载顺序，并交换同一个 Mod 的两种动画。分别检查场上动画类型和定义索引，校验缺失标识、轨道数变化以及无 RAN2 的旧档。

VirtualLayout 仅供编译和链接检查。其 construct、construct1051 和 mkFont 会引用游戏构造函数，请勿在测试进程中调用。可在模板工程的临时 Release 构建中加入 VirtualLayout.obj 并强制保留下列三个符号，以检查 MASM 定义能否链接。

~~~text
/INCLUDE:?construct@@YAXPAVLawnApp@@@Z
/INCLUDE:?mkFont@@YAPAUMyFont@@XZ
/INCLUDE:?construct1051@@YAXPAVLawnApp@@@Z
~~~

- 同一 Mod 内交换植物、子弹、小推车、掉落物、场地物品和僵尸的注册顺序，再增加一种植物推动特殊卡整体移动。验证模仿目标、罐子、掉落卡片、盆栽、鼠标、卡槽和传送带，并检查 33 与 102 之间的跨界编号换算。
- 模拟保存花园盆栽、暂时移除再恢复 Mod、其他 Mod 已占用预留字段，以及读取下一局旧档时清除上一局的换算表。

## 4GB 大地址下的动画图集

[ReanimAtlasTests.inl](ReanimAtlasTests.inl) 需要 1051 游戏进程。把 Mod 模板根目录加入测试 Mod 的包含目录，在已包含 `ModInterfaceIncludes.h` 和游戏头文件的源文件中引入此测试。用启动器对独立游戏副本开启「启用大内存」，在 `IModEvent::LoadingCompleted` 中调用 `TestReanimAtlasHighImages(theApp)`，结果应为 `true`。分别关闭和开启「64 位内存扩展」运行一次。测试代码无需随正式 Mod 发布。

测试用同一组轨道比较 2 GiB 分界线两侧的 `Image*`。18×12 的贴图应编码成图集编号 1，260×24 的贴图应保留指针。检查取图、空图、轨道矩阵以及整个绘制结果。仅把像素缓冲区放在高地址无法覆盖此问题。

在主菜单反复打开图鉴，切换植物、僵尸和投石车僵尸的特性演示，再回到索引。旧版在高地址图片被误当成编号时可能崩在 `Reanimation::DrawTrack` 的 `0x0047269B`。对照普通模式时应使用相同的随机种子和动画帧。

## 64 位内存扩展

先用 Win32 配置编译加载器，构建会同时生成 x64 的 `Fudimo_Memory64.exe`。从加载器项目目录用 x86 开发人员命令提示符执行以下命令，最后一个参数指向同版本的辅助程序。

```bat
cl /nologo /std:c++20 /EHsc /MT /W4 /WX /I. Tests\Memory64Tests.cpp ModManager\Memory64.cpp /Fe:"%TEMP%\FudimoMemory64Tests.exe"
"%TEMP%\FudimoMemory64Tests.exe" "%CD%\..\Release\Fudimo_Memory64.exe"
```

覆盖 5 GiB 加 17 字节的稀疏区、跨 4 GiB 的分窗读写、越界、并发访问、不同 Mod 的 ID 隔离、只读映射、地图副本和引用稳定性、服务退出与重新启动。默认仅提交访问过的区域。测试还会让两个模拟 Mod 同时持有合计 6 GiB 的稀疏块，并强制经过共享页完成多窗口传输。

贴图测试逐项核对 300 次更新的闲置阈值、活跃与固定地址、ARGB 尾部校验值、调色板、原生透明度数据、地址复用、销毁和辅助进程停止后的恢复。序列帧测试把预算缩小到三张图，在第一次更新前连续登记十二张，核对同帧淘汰顺序、循环播放两轮、跨 Mod 边界、预取目标销毁后复用地址、加载线程与主线程交接，以及渲染器繁忙时取消和重试纹理回收。

实机验证时，用同一组 Mod 图片分别测试带图集和禁用图集的新增动画，比较换出前后绘制结果。另保留一张持续绘制的图和一张已通过 GetBits 取得指针的图，检查两轮闲置之后的指针和像素。

给命令追加 `--full` 可实际写入并校验 4,429,185,024 字节（两个各 2,112 MiB 的块），请预留至少 12 GiB 的空闲物理内存和系统提交额度。测试完成会释放所有块。

启动器的 `Tests/LauncherTests.csproj` 检查两个选项的持久化、PE 架构、LAA 修改范围、重复启动和清理。另在游戏里按[场地接口测试](../../README.md#board-api-test)的说明验证 `M` 键。

## x86 虚表

依据 Docs/pvz1051函数表3.3743.1157.xlsx、LawnProject、1051 程序的虚表与 IDA 函数边界核对。以下地址适用于 1051。普通函数按原版寄存器和栈约定调用。虚函数使用类内声明和对应的 VFunc.asm 或模块的 Bindings.asm。显式调用基类实现时，通过原版虚表或核对过的入口调用。析构入口使用不释放对象内存的析构函数，释放由编译器生成的析构包装处理。

| 类 | 主虚表 | 注意事项 |
|---|---|---|
| Board | 0x656CA8 | Widget 有 70 个槽，Update 在 +0x58，Draw 在 +0x68 |
| AlmanacDialog | 0x6555C0 | 继承 LawnDialog，大小 0x7E4 |
| ChallengeScreen | 0x657A18 | 对象 +0x88 为 ButtonListener，次虚表 0x657B30 |
| SeedChooserScreen | 0x66D578 | ButtonPress 和 ButtonDepress 在主表 +0x118 和 +0x11C |
| Sexy::Font | 0x67259C | 12 个槽，大小 0x14，Duplicate 仍为纯虚函数 |

查看 VirtualLayout.asm 的 calls。MSVC x86 对同名重载的声明顺序很敏感。

| 调用 | 相对虚表偏移 |
|---|---|
| MouseDown 三、四参数 | 0xD8、0xD4 |
| MouseUp 二、三、四参数 | 0xE4、0xE0、0xDC |
| ButtonListener::ButtonPress 单参数、ButtonDepress | 0x04、0x08 |

编写派生类时使用 override。使用新增植物的选卡扩容时，请沿用加载器的分配路径，原版大小的 SeedChooserScreen 不包含追加的选卡数据。现有游戏对象不会因为定义了一个派生类而自动换成该派生类。

## Mod 直接调用原版资源函数

`DirectResourceTests.inl` 用两个已加载模块的地址模拟两个 Mod 的调用者，使用临时目录中的不同文件验证读取结果。测试覆盖 9 个入口、6 个 `p_fopen` 返回点、共享图片与音效缓存键、音效扩展名处理、嵌套调用后的目录恢复和非 Mod 调用。测试替换了原版函数和字符串构造，不启动游戏。实机复核时可让两个 Mod 在各自目录放入不同的同名图片，先确认各自的图像，再在 PAK 中放入同路径文件确认两者都优先读取包内资源。

## 自定义地图

`MapZoomTests.inl` 检查滚轮焦点、暂停和界面拦截、鼠标锚点、五种倍率下 128 个格子的绘制、种植和拾取，以及放大到 200% 滚到右下角后用 MG04 存读档。默认倍率仍使用 MG02 或 MG03。另用七种倍率检查待命推车的缓存贴图、泳池推车的水面裁剪框，以及 128 格种植预览相对地形的尺寸和偏移。卡牌冷却测试模拟粒子分配后的回调，检查光效中心和尺寸、镜头移动、粒子池已满和同一槽位复用。

`MapPreviewTests.inl` 复用 16×8 关卡，在已移动镜头的情况下检查开场缩放、跳过动画、选卡暂停、右侧预览队列、鼠标和提示框坐标往返、矩形和动画矩阵绘制、固定界面与开战复位。只模拟 1051 回调和坐标，不包含窗口截图比对。

`TerraceTests.inl` 使用模板的 `TerraceTerrain.inl` 检查 128 格的地表、镜头与种植坐标，以及连续台阶、投掷物、僵尸脚下取样、推车、运行时修改、MG03 读档与截断保护。另用 101 个窄格验证连续 100 级台阶。投手测试在移动镜头下逐帧核对卷心菜、玉米粒、黄油、西瓜和冰瓜的旋转中心。每种投掷物模拟 121 帧，检查画面偏移、场地震动和世界坐标。

用 VS 的 x86 开发者命令提示符在加载器目录执行以下命令，可以将地图的实际坐标导出并绘制到临时目录。渲染器以 `grass.png` 为纹理，生成带有道路、树篱、挡土墙和草皮边缘的完整游戏背景。确认结果后放到 ModTemplete 的 images 目录。

~~~bat
cl /nologo /EHsc /MT /std:c++20 /Gy /I. Tests\Terraces\Cells.cpp /Fo"%TEMP%\Cells.obj" /Fe"%TEMP%\Cells.exe" /link /OPT:REF
"%TEMP%\Cells.exe" > "%TEMP%\cells.txt"
"%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe" /nologo /r:System.Drawing.dll /out:"%TEMP%\Terraces.exe" Tests\Terraces\Render.cs
"%TEMP%\Terraces.exe" "%TEMP%\cells.txt" Tests\Terraces\grass.png "%TEMP%\fudimo_terraces.png"
~~~

`HighGroundTests.inl` 使用模板实际的高地关卡定义。它按声明的行数检查每格地形、台阶两侧的豌豆判定、30 像素高差和三组开局单位。文件测试创建两个临时 Mod 和一个游戏目录，覆盖同名文件、任意子目录、游戏目录回退、嵌套调用及延迟加载时的资源归属。

`MiniGameTests.cpp` 包含 `MiniGameMapTests.inl`。离线覆盖 12×8 格子往返、斜坡、镜头限位、禁种、跨行咖啡豆、工具命中、扩展格预览和高亮、25 种绘制项在 25 个镜头位置的平移、地表保留画面裁剪和绘图状态恢复、八行推车入场、跳过开场和旧档推车恢复、固定界面动画、阳光和钱币拾取、奖励飞行、出怪权重、钉耙、冰道贴图范围和雪橇队出场、特殊出生点、星星及反向僵尸出界、MG02 读写与截断。测试替代了游戏函数和寄存器，实机检查见[自定义地图说明](../MiniGameMap.md)。

自定义地形测试覆盖仅提供定义的关卡和重写回调的关卡继承背景地图、旧版无玩法数据的 MG02 存档迁移、关卡整图覆盖、非法地图拒绝注册、绘制回调、独立水路、键盘移动、禁种、重开隔离和 MG02 续关。

背景规则测试覆盖六种地形、原版缺图回退、自定义地图默认水行和斜坡、关卡显式关闭背景选项、只实现 GetMiniGameDefinition 的关卡初始值及第 1 版背景兼容。背景测试覆盖两个 Mod 的连续编号、同名标识隔离、重复注册、延迟取图、绘制偏移和缺图回退。先切换关卡底图再存档，变更 Mod 顺序和内部注册顺序后续关，核对 TID2 映射、旧版 MG01 兼容及卸载 Mod 后的两种清理选择。

## 游戏内验收

1. 仅启用模板时有 8 张 Mod 关卡卡片，同时启用三个示例数据包时有 14 张，均在第 4 页。停在解谜模式点右箭头，确认下方只显示第 4 页的页码，上方卡片和奖杯保持不变。点击第 4 页后再点左箭头，上方仍显示第 4 页，点击第 3 页才回到解谜模式。
2. 检查守住左三列在第四列拒绝种植，第 5、10 波出现指定的僵尸。检查夜间传送带发卡、卡满和重新空出位置。
   - 单独启用 [多页卡槽](../../Examples/SeedBankPages) 后进「十二选卡」，选第 11 张时检查上方跳到第 2 页，下方保持原页。退掉第 1 页第 9 张，检查第 11 张补位。未满时不能开始。「全员上阵」选完可用卡后应允许开始。
   - 「三页防线」应显示 10、10、3 张。用第 2 页的卡后翻页，确认冷却继续。在第 3 页退回菜单再续关，检查页码、卡片和冷却。用「长传送带」检查第 11、12 张进入第 2 页，消耗前页卡片后向前补位。
   - 同时启用模板和多页卡槽，在「长传送带」同一行左侧种豌豆射手、右侧种火炬树桩。确认普通豌豆经过火炬树桩后变成火豌豆，途中没有额外子弹和连锁闪电。传送带满 12 张时退回第 11 张，再拿卡、切页并种植，保存退出后续关重测。
3. 在坚守六十秒中间暂停并返回主菜单。再次选择同一关，点继续后检查进度条和下一次出怪时间。重复退出后选择重新开始，计时应复位。通关后检查独立奖杯，退出后进入原版植物僵尸核对关卡设置和记录。检查各关的开场、右下角标题和失败对话框。
4. 在场上保留带新增动画的对象，保存并退出。在测试档副本上调整两个 Mod 的加载顺序，再读档检查动画、颜色和轨道播放。
5. 使用原版和新增对象分别触发事件。确认取消处理、伤害修改和多个监听者的执行结果。上述实机行为不能单靠离线测试确定。
6. 在测试档中放入模仿者、掉落卡、带新增僵尸的罐子和特殊卡。保存后调整注册顺序，检查场上类型、罐子内容及下一波出怪。用缺少必要类型的配置读档，选“否”应保留中途存档，选“是”应清理失效对象并尽量继续。再用关卡版本不兼容的副本检查重开提示，确认选“是”只重开当前关卡，选“否”保留原档。
7. 仅在玩家档案副本上验证花园。给新增盆栽换序后重启游戏，检查种类和坐标。暂时撤下对应 Mod 时应显示金盏花，恢复后重新读取应显示原植物。
8. 在选卡界面分别选取第一页和第二页的卡片，左右循环翻页，检查页码、选中底图和顶部卡槽。跨页退卡后检查原位置能否重新选中，再测试模仿者、快速连续翻页和重新打开选卡界面。
9. 在植物图鉴翻到新增植物页，确认左上角已解锁的模仿者完整显示，悬停图标底边仍高亮。点击后检查右侧详情，再点新增植物和空白格并翻回第一页。未解锁的档案应始终隐藏模仿者且不能点选。
10. 默认构建不应新增 `BoundPea`。在独立副本启用 [绑定示例](../../Mod/PeashooterExample.inl) 并重编模板，检查额外一张豌豆射手卡面、种下后的头身挂接和读档后没有重复头部。关闭示例时请使用没有该植物的测试档。

## 影子和接口检查

`MiniGameTests.cpp` 包含 `ShadowTests.inl`，模拟 1051 绘制入口并执行加载器回调。检查类型过滤、旧虚表、New 与 Event 的修改顺序、咖啡豆预览的空棋盘分支、陆地与水面僵尸、屋顶小推车、罐子和自定义场地物品。实机验证时可以参考[影子示例](../../Mod/API_NOTES.md#shadows)，分别在白天和夜间检查偏移，再将缩放设为零确认本体仍然可见。

在 VS 同时打开 `IModInformation.h`、`ModTypeQueries.inl`、`NativeTypeNames.inl`、`ExtraClassTargets.inl` 和 `ExtraClassKey.h`。清单的宏应当在类、枚举和函数内部展开。验证错误列表时同时检查加载器和 Mod 项目。

## 绘图扩展

`PVZMemberTests.proj` 会使用 C++14 和 `/WX` 构建 `GraphicsExTests.cpp`。离线测试捕获传给 `DrawTrianglesTex` 的顶点，检查线宽、重复点、闭合边、折返、凹多边形、圆形段数、无效输入和纹理创建失败。另在 1051 的 `MemoryImage` 上对照原版的三角形颜色，确认画布副本平移后原有坐标不变、凹口和圆心外的空白未被填充。

## 第 6 版接口和存档回归

- `MiniGameTests.cpp` 包含 `MusicSaveTests.inl`、`DataArrayTests.inl`、`SeedBankTests.inl`、`MapZoomTests.inl` 和 `AlmanacDemoTests.inl`。分别检查音乐重排和截断、对象 ID 与空闲链、分页边界与通知重入、坐标转换、演示命名与多回调。
- 打开 ModTemplete 的「场地接口测试」。卡牌刚亮起时，立刻从第 1 页翻到只有三张卡的第 3 页，空槽应保持干净。重复选当前页或传入越界页码，已有光效应继续播放。测试也覆盖同一粒子槽被复用、场地上另有同款粒子的情况。
- 在上述光效播放时保存并立即续关，确认第 3 页、镜头和原场地对象保留，瞬时卡牌光效不重播。对照存档副本与运行中对象，验证操作只修改副本中对应粒子的 `mDead`，保存后原场地仍可正常更新。
- `ModLoadingTests.proj` 编译两个独立的 Mod。一个在自身的 `ModInit` 中调用另一个 DLL 的函数，确认对方直接使用短名时解析到它自己的接口。用 `PVZMemberTests.proj` 检查 Board 和 LawnApp 的 ID 方法及游戏结构布局。
- 实机测试使用独立的 1051 副本和玩家目录。先保存带命名或未命名新增音乐的中途档，再换注册顺序重启续关，核对曲目、音轨、暂停及循环。移除对应曲目后分别选“否”和“是”，前者应保留原文件，后者应重新选曲。另用副本测试错误槽号和循环空闲链，勿改玩家原档。
- 对照第 5 版加载器与新版模板、第 6 版加载器与旧模板。分别查看测试植物的三个状态，第三项在第 180 帧启动小推车。检查切换演示后原关卡的播放状态。使用滚轮、翻页时同时检查普通战场和带缩放地图。

## 新增的 1051 接口检查

从 `PVZ/PVZ.h` 包含整个接口，也可按 LawnProject 目录单独包含头文件，例如 `PVZ/Lawn/TitleScreen.h`。根目录保留旧头文件的转发入口。修改接口后需要同时重新编译加载器和 Mod。

`VirtualLayout.cpp` 包含 `PVZ1051Layout.inl`，编译时检查类大小和成员偏移。使用上面的 /Od /FAs 命令编译，检查 calls1051 中通过虚表读取的偏移。下面的偏移以字节计。

| 调用 | 子对象偏移 | 虚表槽位 |
|---|---|---|
| MemoryImage::SetBits | 0 | 0x74 |
| ResourceManager::LoadResources | 0 | 0x3C |
| SoundManager::LoadSound(id, name) | 0 | 0x0C |
| SoundManager::LoadSound(name) | 0 | 0x08 |
| TitleScreen::MouseDown(x, y, clicks) | 0 | 0xD8 |
| TitleScreen::ButtonPress(id) | 0x88 | 0x04 |
| GameSelector::ButtonPress(id, clicks) | 0x88 | 0x00 |

函数表按压栈顺序记录栈参数。C++ 声明按调用方顺序排列，汇编封装另行设置寄存器、this 和隐藏返回地址。例如表中 0x48E650 仅写了 x 和 y，1051 的函数以 ret 0Ch 返回，对应 Widget 的三参数 MouseDown。按原表的两个参数声明会在派生类中多开一个槽位。

0.9.9.1029 的 PDB 用于核对类型和名称。1051 的类布局需要额外核对，例如 TitleScreen 的大小为 0xC8。PVZContainers.h 中的容器用于表示游戏持有的存储，不能交给当前 MSVC 的 STL 分配和释放。

CursorWidget、TextWidget、FlashWidget、FModSoundInstance、FModSoundManager 仅有 LawnProject 声明，尚未确认 1051 入口。ScrollbarWidget 中没有确认入口的虚函数保留为纯虚函数。布局测试和链接检查不会启动游戏，无法覆盖实际资源加载、窗口事件和对象销毁。
