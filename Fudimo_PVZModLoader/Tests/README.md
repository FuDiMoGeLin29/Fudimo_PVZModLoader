# PVZ 1.0.0.1051 接口验证

在 Win32 的 VS 开发人员命令提示符中进入加载器工程目录。测试代码独立编译，无须装入游戏。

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

ChallengePageTabsTests 检查原版第 0～3 页独立成组、Mod 页每 7 页一组、左右循环、末组排版、页码点击和重置，覆盖 0 到 256 个 Mod 页面。

SeedChooserTests 检查选卡的 48 格布局、模仿者独立按钮、双向循环、页码格式、跨页卡槽、隐藏卡片重排和整页边界。覆盖新增 0 到 1024 张卡的页数及位置计算。

### 原版界面和音频

在加载器工程目录运行以下命令。测试通过 MASM 提供 1051 的控件、应用、音乐和音效虚表替身，不访问游戏进程或音频设备。

~~~bat
ml /nologo /c /coff /Fo"%TEMP%\UIAudioTestVFunc.obj" Tests\UIAudioTestVFunc.asm
cl /nologo /EHsc /MT /Gy /std:c++20 /DWIN32 /D_WINDOWS /D_UNICODE /DUNICODE /DASMJIT_STATIC /DZYDIS_STATIC_BUILD /DASMTK_STATIC /I. /IHookAsm Tests\UIAudioTests.cpp /Fo"%TEMP%\UIAudioTests.obj" /Fe"%TEMP%\UIAudioTests.exe" "%TEMP%\UIAudioTestVFunc.obj" /link /OPT:REF user32.lib
"%TEMP%\UIAudioTests.exe"
~~~

- `UIAudioTests` 验证 100 次界面开关、多 Mod 同时挂接、通用和专用界面筛选、控件被提前移除以及回调期间关界面。音频部分覆盖同名资源、加载失败、无可用编号、补载缺失音效后恢复 Foley 变体、Foley 实例容量与定义表、一次性音乐重播、暂停位置和退出清理。
- `UIAudioTests` 包含 `SoundSlotTests.inl`。测试让两个注册音效跨过 255/256，模拟 1,280 个连续音效源及单独的编号 1,000,000。检查原版 32 通道、基础音量和声道平衡、七个解码与缓存入口、重复加载、占位失败回收、编号复用、两个管理器隔离和整体释放。DirectSound 设备和解码结果使用替身。
- `MiniGameTests` 另测背景和关卡的音乐优先级，以及新增音乐不可用时允许原版继续选曲。

使用 Win32 Release 在测试目录验收时，保留 `ModTemplete/music/fudimo_marimba.ogg`。主菜单按下「试听」应播放普通音效，松开后播放随机变调的 Foley。多次进入其他界面再返回，检查按钮没有重复。进入「守住左三列」，在播放中暂停再恢复，然后退出并检查主菜单音乐。另用未放置该 OGG 文件的测试副本确认关卡仍可开始。

### PVZ 成员和模板导入库

在同一个 Win32 开发人员命令提示符下运行以下命令。测试会用临时目录内的 Release 配置编译 Mod 模板。

~~~bat
MSBuild.exe Tests\PVZMemberTests.proj /nologo /v:minimal
~~~

- `PVZMemberTests` 直接链接模板中 PVZ 的 C++ 和 MASM 对象文件，检查植物贴图空值、种类判断、僵尸出怪条件、跨行绘制顺序、动画缺失帧继承和默认构造值。测试还会链接派生自 `Sexy::Widget` 的控件与 MASM 虚函数，检查界面工厂及 `FoleyParams` 的初始状态。测试程序不链接 Mod 入口或游戏全局分配器。
- `ModImportTests` 只使用模板的头文件和导入库，检查图鉴、出怪、小推车、场地物品七个接口能否链接。生成的测试 DLL 无需装入游戏。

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

1. 在小游戏中检查 22 张 Mod 卡分为两页，原版页和 Mod 页可往返切换。停在解谜模式时点右箭头，确认只显示第 4、5 页的页码，上方卡片和奖杯保持不变。点击第 5 页后，再点左箭头，上方仍应显示第 5 页，点击第 3 页才回到解谜模式。
2. 检查守住左三列在第四列拒绝种植，第 5、10 波出现指定的僵尸。检查夜间传送带发卡、卡满和重新空出位置。
3. 在坚守六十秒中间暂停并返回主菜单。再次选择同一关，点继续后检查进度条和下一次出怪时间。重复退出后选择重新开始，计时应复位。通关后检查独立奖杯，退出后进入原版植物僵尸核对关卡设置和记录。检查各关的开场、右下角标题和失败对话框。
4. 在场上保留带新增动画的对象，保存并退出。在测试档副本上调整两个 Mod 的加载顺序，再读档检查动画、颜色和轨道播放。
5. 使用原版和新增对象分别触发事件。确认取消处理、伤害修改和多个监听者的执行结果。上述实机行为不能单靠离线测试确定。
6. 在测试档中放入模仿者、掉落卡、带新增僵尸的罐子和特殊卡。保存后调整注册顺序，检查场上类型、罐子内容及下一波出怪。用缺少必要类型的配置读档，选“否”应保留中途存档，选“是”应清理失效对象并尽量继续。再用关卡版本不兼容的副本检查重开提示，确认选“是”只重开当前关卡，选“否”保留原档。
7. 仅在玩家档案副本上验证花园。给新增盆栽换序后重启游戏，检查种类和坐标。暂时撤下对应 Mod 时应显示金盏花，恢复后重新读取应显示原植物。
8. 在选卡界面分别选取第一页和第二页的卡片，左右循环翻页，检查页码、选中底图和顶部卡槽。跨页退卡后检查原位置能否重新选中，再测试模仿者、快速连续翻页和重新打开选卡界面。
9. 在植物图鉴翻到新增植物页，确认左上角已解锁的模仿者完整显示，悬停图标底边仍高亮。点击后检查右侧详情，再点新增植物和空白格并翻回第一页。未解锁的档案应始终隐藏模仿者且不能点选。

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
