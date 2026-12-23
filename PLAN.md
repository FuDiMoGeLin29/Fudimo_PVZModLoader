# Fudimo_PVZModLoader 后续工作计划

> **硬性约定**（接口 VTableVersion 策略、编码限制、初始化注册点、游戏调用约定、构建命令）统一记录在仓库根目录 **ARCHITECTURE.md**，改代码前先读；本文件只记进度、方案与地址。
>
> 最新进展：完全权限下已可用 cp936 字节级补丁修改 GBK 文件；`ModManager::getCurrentMod` 缺返回值已修复（编译无 C4715）；Mod 模板示例已并入 `Mod.cpp` 的 `ExampleHooks`，`ModExamples.cpp` 已删除、工程配置已还原。

更新时间：2026-11-14（第二轮结束）

## 已完成

1. **HookAsm 框架替换**：新版 HookAsm + HookRelocator32 + asmjit 1.23 + Zydis 5.0.0；工程配置对齐模板（C++20/C17、静态 CRT、IncludePath、完整文件列表）；`HookAsmCompat.h` 提供全局兼容层，GBK 源码零改动；`/utf-8` 仅对 `HookRelocator32.cpp` 单独开启（全局开启会读坏 GBK）。
2. **Reanimation 存读档修复**：
   - 删除错误的 `SyncReanimationDef` 入口 Hook；主 Hook 在 0x481ABA（只做纯数据）；Mod 缺失时的 `ReanimationDie` 延迟到 0x481B91。
   - 定义槽位修复：Mod 顺序变化时释放旧槽位 → 按新类型文件名重载 → 读档结束后还原。
   - 额外类大小初始化、缓冲区清零/置空、存档边界校验。
   - 动画接口新增 `OverrideColor` / `OverrideMatrix`（VTableVersion 2，加载时校验），在 `DrawRenderGroup` 0x472E40 挂钩。
3. **图鉴分页（新植物）**：`AlmanacHook.cpp` 已实现并接入 `SeedChooserScreenHook::InitHooks()`：
   - 原版第 0 页完全不动；新增页 1..N，每页 48 个新植物（8×6，同原版坐标）。
   - 擦除用同一张 `IMAGE_ALMANAC_PLANTBACK` 的同区域重绘；翻页按钮用 `IMAGE_ZEN_NEXTGARDEN`（底栏 380,556）。
   - 替换 4 个虚表项（+0x54/+0x58/+0x68/+0xE0），`SeedHitTest` 在子页>0 时重定向到 `__stdcall` 实现。
   - 未做：僵尸图鉴分页（需要先有 `INewZombie`，当前加载器没有新增僵尸能力）。
4. **遗留问题**：`FudimoIExtraClass.cpp` 不再调用缺返回值的 `getCurrentMod`。

4. **BGM / 音效 / 场景背景 API（已实现并编译通过）**：新增独立接口 `ModInterface/IModResource.h` + 导出函数 `FudimoGetModResource()`（避免改 GBK 的 `IObjectRegistry.h`）：
   - `LoadNewSound(name)`→soundId、`PlayNewSound(id)`；`LoadNewMusic(name)`→musicId（按 Mod+文件名去重）、`PlayNewMusic(id, loop)`、`StopNewMusic(id)`；`RegisterNewBackground(image, offsetX)`→bgId（赋给 `Board::mBackground` 即生效）。
   - 实现：`ModManager/ModResourceManager.cpp`，游戏函数按固定地址调用（LoadSound 0x5C6B90 / LoadMusic 0x5C8A10 / PlayMusic 0x5C8D20 / StopMusic 0x5C8E50 / PlaySample 0x4560C0），字符串用 `std_string_PVZ` 以匹配游戏 ABI；相对路径按调用 Mod 目录解析。
   - 音频就绪标志 Hook `LawnApp::LoadingCompleted` 0x452CB0；背景绘制 Hook `Board::DrawBackdrop` 0x416290（arg1=Board、arg2=Graphics，先画自定义底图，再让原函数画附加层）。
   - 注意：`game/` 里的旧 DLL 未替换；Mod 工程如要调用新导出需更新 `Mod/Fudimo_PVZModLoader.lib`。

## 验证状态（第 5 轮）

- Release 与 Debug 均构建通过（Debug DLL 5,524,992 字节，Release 1,072,640 字节）。
- `IModResource` VTableVersion 2（新增 `RegisterMiniGame`，GameMode 从 73 起分配）已在两种配置下编译验证。
- Runner 构建通过（x86）。

## 验证状态（第 6 轮）

- `IModResource.h` 已加入两边的 `ModInterfaceIncludes.h` 汇总头（两边都是纯 ASCII，编辑安全）。
- Release 加载器与 ModTemplete(Win32, v145) 均重新构建通过，ModTemplete.dll 97,280 B。
- 上一轮验证的 Release/Debug 加载器、Runner 产物保持有效。

## 验证状态（第 8 轮，2026-11-15）

- **小游戏崩溃已定位并修复（根因不在小游戏本身，而在选卡翻页）**：旧实现把 6 个循环上限 `cmp reg, 31h` 后面的 `jl`（2 字节短跳转）当成 Hook 点，HookAsm 需要把这条短跳转移进蹦床，进入任何有选卡界面的关卡时会在蹦床里崩（`crash.txt` 的 EIP 落在堆上的蹦床地址，两个版本都是同一个现象）。已改为**原地改写 `cmp` 的 1 字节立即数**（`0x483E02/0x484ADD/0x484B7F/0x4852C1/0x485E02/0x485E70`），不再产生蹦床；同时去掉 0x48481B 的“阴影卡数量”改写，避免 49..52 号空枚举在每页留下 4 张幽灵剪影。
- **选卡翻页重构为数据层模型**（`SeedChooserScreenHook.cpp`）：新增 `ApplyPageVisibility()`，只把当前页的种子保持 `SEED_IN_CHOOSER`，其它未选种子置 `SEED_PACKET_HIDDEN`；原版 Draw/命中测试本来就会跳过隐藏种子，因此**删除了 0x4849CA/0x485DDE 两个指令级绘制/点击 Hook**，只保留 0x484844 一处用于跳过“隐藏种子的灰色阴影卡”（否则 Mod 页会铺满 48 张灰卡）。位置映射统一由 `gVisibleIndex`（可见序号）计算：`page = index / 48`，`slot = index % 48`。翻页按钮改到 (700,500) 的草坪空区，不再压住卡牌。
- **小游戏还原为“模板关卡”启动**：`MiniGameDefinition` 末尾新增 `mTemplateMode`（1..72，0 = `GAMEMODE_CHALLENGE_WAR_AND_PEAS`）。`RegisterMiniGame` 仍返回 73+ 的唯一 id（只用于记录/UI），但点击卡片时调用 `PreNewGame(mTemplateMode)`，不再把 73+ 直接丢给引擎（那是“进入小游戏没反应/崩溃”的另一半原因）。`Board::StartLevel` 钩子在 `Board::InitLevel` 之后套用 `mBackground` / `mStartingSun`。
- **小游戏卡片页**：`ChallengeScreen::DrawButton` 钩子按原版 5×4 卡片位置绘制 Mod 卡片（缩略图、金色边框、名称、奖杯），标题区/奖杯计数区用 `IMAGE_CHALLENGE_BACKGROUND` 同区域重绘后再画 “迷你游戏（Mod）” 和“已通关/总数”。奖杯图地址修正为 **0x6A7860**（0x6A74B4 是解锁动画的锁）。
- **页签按新增小游戏数量动态生成（按实机反馈修正了语义）**：页签列表 = 4 个原版页（第0..3页）+ `ceil(Mod 小游戏数 / 20)` 个 Mod 页（第4页起）；底部一屏最多显示 7 个页签，**左右箭头只滚动这一排页签，不改变当前页/卡片**；**点页签才真正翻页**（点第0..3页回原版页，点第4页起进 Mod 卡页）。页签滚到头双向回绕，不会出现“只能往左翻”。原版四个页按钮改为隐藏，全部由 `Widget::MouseDown`(0x539DD0，vtable +0xD8) 手写命中测试处理。
- **调试开关**：`FUDIMO_DEBUG_MINIGAMES=N` 会额外注册 N 个测试小游戏，用来在没有大量 Mod 时验证 7 页签窗口的滚动与翻页；不设置时完全不生效。
- **植物图鉴卡牌修复（实测通过）**：根因是 `DrawSeedPacket`(0x4876F0) 用 ECX 传灰度、8 个栈参数、函数以**普通 `ret` 结束（调用者清栈）**。旧代码用 cdecl 9 参数调用会让灰度取到垃圾、并多压一个参数；本轮先改成 `__fastcall` 模型后发现仍不对（`__fastcall` 认为被调用者清栈，但函数不清，每画一张卡 ESP 漂移 32 字节，第 2 页画到几十张时崩在 `Graphics::PopState`）。最终改为**内联汇编手动 `push` 8 个参数 + `mov ecx, 灰度` + `call` + `add esp,20h`**，实测图鉴第 2 页（Mod 植物）正常显示、翻页与关闭都不崩。
- **GridItem / LawnMower 还原 + 额外类**：
  - `PVZ/GridItem.h/.cpp` 补全 18 个成员函数、`PVZ/LawnMower.h/.cpp` 补全 9 个成员函数（地址/寄存器约定全部来自函数表，注释写明）；`GridItem` 增加构造函数。
  - 新增独立接口 `ModInterface/IModObjectExtraClass.h` + 导出 `FudimoGetModObjectExtraClass()`（不往 GBK 的 `IExtraClass.h` 里追加虚函数）：`RegisterGridItemExtraClass/RegisterLawnMowerExtraClass` + 指针/大小/写入接口。
  - `ModManager/ModObjectExtraClassManager.*`：Board 构造时按 `mLawnMowers.mMaxSize`(0x20)/`mGridItems.mMaxSize`(0x80) 分配，Board 析构时释放；对象索引用 `DataArrayGetID & 0xFFFF`，布局与植物/子弹额外类一致。

- Editor 说明：`SeedChooserScreenHook.cpp` 里 Hook 点签名、页码模型、数组扩展偏移（`this+0xD40`、`+0x30`）都写了注释；新增的 `GameCalls.h` 专门放非 cdecl 的游戏函数包装（`DrawSeedPacket` 的 ECX 灰度参数、`UpdateButtons` 的栈参数等）。
- 实机验证（测试副本 `build/gametest/`）：
  - 挑战屏页签列表显示 `第0页..第6页`（4 原版 + Mod 页），当前页高亮；点右箭头只把页签滚到 `第7页..第13页`，卡片不变；点左箭头滚回；点 `第4页` 才切到 Mod 卡片页（标题变“迷你游戏（Mod）”、218/218、18 张 Mod 卡 + 测试卡）；点 `第0页` 切回原版生存模式页。
  - 植物图鉴：第 1 页原版 48 卡正常；点右箭头到第 2 页，Mod 植物卡正常绘制、右侧详情正常、无崩溃。
  - 选卡界面：点 Mod 卡片能进入“选择你的植物”，翻页按钮切换页 0/1，不再崩溃。
- **Runner Mod 管理界面已重做（子代理完成并验证）**：`Form1.cs` / `Form1.Designer.cs` 重写为完整管理器：
  - 7 列复选框 ListView（启用/名称/版本/作者/ID/依赖/状态），FullRowSelect、表头排序、搜索过滤、“只看有问题的 Mod”、全部启用/禁用、刷新；双击/空格/右键切换启用。
  - 右侧详情/日志 Tab：名称、版本、作者、ID、文件夹、DLL 路径、依赖解析、红色依赖检查、描述；依赖缺失/版本不符/依赖被禁用/同 ID 多版本冲突都有提示。
  - 勾选立即写回 `Fudimo_PVZModLoader_DisableMods.txt`（每行一个 Mod 文件夹名、GBK/CRLF/无 BOM，兼容加载器的 `std::getline` 读取）。
  - 启动按钮保留 `RunGameAndInjectDll.dll` 调用；启动前检查依赖并确认，启动后显示“运行中”，轮询游戏进程退出后恢复；日志尾部可查看。
  - 构建：`msbuild ... /p:Configuration=Release /p:Platform=AnyCPU`（csproj 内 `PlatformTarget=x86`），产物 `build/out/Runner/Fudimo_PVZModLoader_Runner.exe` 76,800 B（PE machine 0x14C，32 位）。
- Release 1,091,072 B / Debug 5,598,208 B / Runner 76,800 B 均构建通过。

## 验证状态（第 9 轮，2026-11-15）

- **GridItem / LawnMower / Coin 事件与存档**：`IModObjectExtraClass` 追加 `IGridItemEvent`/`ILawnMowerEvent`/`ICoinEvent` 与 `IGridItemSave`/`ILawnMowerSave`/`ICoinSave` 及注册接口；事件在 GridItem Update/Die/DrawGridItem、LawnMower Update/Die、Coin Update/Die 入口分发（无 SEH 的安全入口）；存档在 `SyncBoard` 的 `SyncDataArray<Coin>`(0x481A2D) / `<LawnMower>`(0x481A3E) / `<GridItem>`(0x481A4F) 之后写入，EBX=SaveGameContext、EBP=Board，带 `'OBJ1'` 魔数，没有 Mod 使用时不写任何字节。Coin 的额外类在 Board 构造函数 0x407D59（`mCoins.mMaxSize` 写入后）分配。
- **AlmanacDialog 类还原**：`PVZ/AlmanacDialog.h/.cpp` 补全 17 个成员函数（构造/析构、ClearPlantsAndZombies、RemovedFromManager、SetupPlant、SetupZombie、SetPage、Update、DrawIndex、DrawPlants、DrawZombies、Draw、SeedHitTest、ZombieIsShown、ZombieHasDescription、ZombieHitTest、MouseUp、MouseDown）；5 个虚函数按 §8.3 改成 naked 虚表跳转（+0x54/+0x58/+0x68/+0xD8/+0xE0）。
- **新僵尸第一阶段**：新增 `ModInterface/INewZombie.h`（直接返回 `PVZ/Zombie.h` 的 `ZombieDefinition`、`INewZombieManager`，导出 `FudimoGetNewZombie()`）与 `ModManager/NewZombieManager.*`。首次注册时把 `gZombieDefs`(0x69DA80, stride 0x1C, 33 条) / `gZombieDefeated`(0x6A7178) 扩容为 33+64 条，拷贝原版条目，并把 **22 处 gZombieDefs 引用 + 12 处 gZombieDefeated 引用**（含清零例程 0x44A60F..0x44A637）按原 delta 重定向；没有 Mod 注册时不改任何字节。
  - **出怪**：`Board::StartLevel` 里 `Board::InitZombieWaves` 之后（0x40AD99）把每个新类型写入 `Board::mZombiesInWave` 的空槽（每波 50 个）并置 `mZombieAllowed[type]=true`；`mZombieAllowed` 本身是 `bool[100]`，33+64 个新类型都在范围内。`ZombiePicker`（33 个的临时权重结构）不扩容，新类型绕过权重直接进入最终出怪列表。
  - **注册接口**：按 `RegisterPlant` 的方式挂在 `IObjectRegistry::RegisterNewZombie`，不再有 `INewZombieManager`/`FudimoGetNewZombie` 独立导出；起始类型通过 `IModInformation::getNewZombieStartType()`（当前 Mod / 按 ModId）查询。`IObjectRegistry.h`/`IModInformation.h`/`FudimoObjectRegistry.h` 原本只有中文注释、无 ANSI 中文字符串，已重写为 ASCII（保留原 virtual 顺序，末尾追加新虚函数）。
  - **图鉴分页（僵尸）**：`AlmanacDialog` 僵尸页新增第 2 页起（每页 35 个，5×7 与原版同格）；分页时保留原版 `DrawZombies` 的 panel/格子，只把每格的原版僵尸用 `ZombieIsShown` 临时隐藏，再按原版格位画新僵尸的**基础类型 cached frame**；点击格子调用原版 `SetupZombie` 选中；页标签/左右箭头与植物页同一套样式。新僵尸的**自定义 reanim 肖像**暂未接入（cached zombie 枚举在 33/34 与原版缓存项冲突），当前显示基础类型外观。
  - 调试：`FUDIMO_DEBUG_NEWZOMBIE=1` 注册 Debug Zombie；`FUDIMO_DEBUG_NOMUSIC=1` 跳过 `Music::PlayFromOffset`。
  - 待做：图鉴新类型分页绘制/选中（`DrawZombies`/`ZombieHitTest`/`MouseUp`/`ZombieIsShown`）。
  - 实测：`FUDIMO_DEBUG_NEWZOMBIE=1` 注册一个 Debug Zombie 后，图鉴僵尸页 33 个原版僵尸显示/详情/动画正常、18 秒无崩溃，证明重定向后的读写路径正确。
  - 待做：新类型的图鉴分页绘制、`ZombieHitTest`/`MouseUp` 选中、`SpawnZombie` 接入。
- **Coin / SeedPacket / SeedBank / CursorObject 类还原**：
  - `PVZ/Coin.h/.cpp` 按函数表补全 25 个成员函数；`PVZ/SeedPacket.h/.cpp` 补全 SeedPacket 8 个 + SeedBank 10 个成员函数；新增 `PVZ/CursorObject.cpp` 补全 3 个成员函数。
  - Coin 的额外类/事件/存档已接入（`ICoinEvent` 的 Update/Die 分发；`Coin::Draw` 入口带 SEH 暂不分发 Draw），Board 构造 0x407D59 分配、SyncBoard 0x481A2D 存档。
  - 逐条注释寄存器/栈/清栈约定；`SeedBank::AddSeed`、`UpdateWidth`、`RefreshAllPackets` 等后续可用于固定选卡/传送带小游戏。
- **编码清理**：扫描并修掉新增 C++ 文件里的 UTF-8 中文（`ChallengeHook.cpp`、`ModUiStrings.h`、`GridItem.cpp`、`LawnMower.cpp`），现在这些文件全部是纯 ASCII；中文 UI 文案继续走 `ModUiStrings.h` 的 GBK 字节转义。Runner 的 C# 源码保持 UTF-8 BOM。
- **解决方案筛选器（第 11 项）**：加载器 `.vcxproj.filters` 补齐 `ModObjectExtraClassManager.*`、`NewZombieManager.*`、`IModObjectExtraClass.h`、`INewZombie.h`、`CursorObject.cpp`；Mod 项目也补上 `IModObjectExtraClass.h`/`INewZombie.h`。核对结果：加载器 **453/453**、Mod **187/187** 全覆盖。
- **贴图接口移入 IModResource**：`RegisterNewImage` / `RegisterNewImageFromFilename` 已加到 `IModResource`（`FudimoGetModResource()`），实现转发到 `gModManager->AddNewImage`；`IObjectRegistry` 保留旧入口兼容现有 Mod。
- **编码规则修正**：只有传给 PVZ / Windows `...A` API 的中文字符串所在文件必须 GBK；纯注释型 GBK 文件可用 UTF-8/ASCII。`IObjectRegistry.h`、`IModInformation.h`、`FudimoObjectRegistry.h` 已按此重写为 ASCII（保留 virtual 顺序）；`FudimoObjectRegistry.cpp` 因有中文 `MessageBoxA` 保持 GBK。
- **选卡银行/翻页背景修复**：`DrawCardBackground` 的 0x484844 Hook 有两个问题：① 把 `EBP` 当成了 `this`（实际在 `EDI`），读错状态导致银行卡底板被跳过；② 修正 `this` 后如果让“已选种子”继续画底板，翻到其它页时它会在原 slot 画出幽灵卡。现在：`this` 用 `EDI`；**只给当前页种子画格位底板**，银行里的卡牌由 `SeedBank::Draw` 自己绘制。实测：选完向日葵/豌豆后翻到 Mod 页，银行卡牌保留完整底板，Mod 页不再出现幽灵卡。
- **选卡翻页回退到已验证实现**：数据层 `ApplyPageVisibility`（改 `mChosenSeeds` 状态）会在“翻页 → 回第一页取消选卡”时把银行/卡槽状态弄乱，产生缺底板和幽灵卡。已从 git `HEAD` 恢复原来的“DrawCardBackground/DrawCard/CardClick 三处挂钩 + 循环边界 Hook”实现（源码可读性较差但行为正确），保留扩展数组/对象大小补丁；Release 体积也回到 1,084,928 B。后续如要重构，必须保持这三点挂钩语义，不能改 `mChosenSeeds` 状态。
- **选卡翻页可读性重构**：在恢复旧行为的基础上重写 `SeedChooserScreenHook.cpp`：命名常量（0xA4/0xC8/0x30/0x3C/48 槽）、`ChosenSeedAddress`/`ChosenSeedStateAddress` 辅助函数、14 个按寄存器命名的 `__stdcall` handler（替代巨型 switch + `reg.fromAddress` 分发）、`HookSite` 表安装、页面按钮/翻页/绘制过滤拆成独立函数。**钩子地址、寄存器/EIP 跳转、mSeedState 不修改** 的语义与旧版逐条对应；`HandleUpdateAgeAndChosenSeed` 保留“先取 seedType 再覆盖 EAX”的顺序。
- **初始化链修复**：恢复旧版 `SeedChooserScreenHook.cpp` 时把 `InitHooks()` 末尾的模块初始化调用一起覆盖掉了，导致小游戏页签/图鉴/对象注册全部没安装。现在恢复为：`AlmanacHook::InitHooks()` → `ModResourceManager::Init()` → `ModObjectExtraClassManager::Init()` → `NewZombieManager::Init()` → `ChallengeHook::InitHooks()`；实机已确认小游戏页签 `第0..第4页` 恢复。
- **小游戏页签细节修复**：`DrawPageTabs` 只重绘标签文字区域（`aX+3, 574, 64x22`）；页签的**鼠标命中/手型判定**缩小到文字条 `TAB_HIT_Y=566, TAB_HIT_HEIGHT=34`，上方卡片区域不再触发页签；`ChallengeScreen::Update` 的 `UpdatePageCursor` 悬停页签/箭头时 `SetCursor(CURSOR_HAND)`，离开恢复 `CURSOR_POINTER`。
- **MiniGameDefinition 对齐 ChallengeDefinition**：新增 `mUseCustomPlacement`/`mPage`/`mRow`/`mCol`，支持按原版挑战定义的页/行/列放置卡片；默认（0）仍按注册顺序自动排，旧 Mod 的 `{}` 初始化不受影响。`ChallengeHook` 增加 placement 表：先放显式行列，再放“只指定页”的条目，最后按原顺序自动填充空格。
- **新增按钮手型光标**：图鉴上一页/下一页、选卡下一页这类 `GameButton` 不是 `Widget`，没有 `mDoFinger`；已在 `AlmanacUpdateHook` / 选卡 `Update` Hook 里用 `GameButton::IsMouseOver()` + `LawnApp::SetCursor(CURSOR_HAND/CURSOR_POINTER)` 手动切换。
- **图鉴翻页保留选中**：`TurnAlmanacPage` 不再调用 `SelectFirstPlantOnPage`，翻页只改 `gAlmanacPlantPage`/`gAlmanacZombiePage`，右侧预览继续显示翻页前选中的植物/僵尸，直到用户点击新卡片。实测：第 1 页选中三线射手，翻到第 2 页后预览仍是三线射手。
- 构建：Release 1,122,816 B / Debug 5,751,296 B / Runner 76,800 B。
- 说明：测试机无音频设备，启动关卡会在 `Music::PlayFromOffset` 崩溃，因此“真正进关卡”无法在本机验证；选卡/图鉴/页签/管理器均已验证。

## 已完成（第 8 轮补充）

- 只有**要传给 PVZ 或 Windows `...A` API 的中文字符串**所在源码必须用 **GBK/cp936 无 BOM**；没有这类调用的文件可用 UTF-8/ASCII。用 GBK 字节转义（`ModUiStrings.h`）或 ASCII 英文注释都可以。规则已写入 ARCHITECTURE.md §2.3 / §7.5。

## 验证状态（第 7 轮，历史记录，已被第 8 轮取代）

- 旧版 `ChallengeHook`：把 Mod 小游戏写进 Limbo 页 15 个槽位（index 35..49），`ShowPageButtons` 强制 true，`ButtonDepress` 拦截 id 235..249 启动注册的 GameMode；最多 15 个、无缩略图/自定义页。
- 第 8 轮已改为“模板 GameMode + 原版卡片网格 + 动态页签”，见上。

## 待办（按优先级）

1. **僵尸图鉴分页（第二阶段）**：定义表/击败表扩容已完成（见上）。还需：
   - `AlmanacDialog::DrawZombies`(0x402C00) 对 page>0 接管绘制，用 `ReanimatorCache::DrawCachedZombie`(0x470170) 画新类型/后续页；
   - `ZombieHitTest`(0x403BB0) 与 `MouseUp`(0x403C60) 处理新页命中/选中；`ZombieIsShown`(0x403A10) 放行新类型；
   - 页签/箭头沿用植物图鉴样式（第2页起），页数 = ceil((33 + 新僵尸数)/每页数)；
   - `SpawnZombie` 接入新类型（当前只能通过 Mod 自己的 Hook 生成）。
2. **~~新增小游戏关卡 + 选关翻页~~（已完成，见第 8/9 轮）**
   - 模板 GameMode + 原版卡片网格 + 第0..3页/第4页起页签；箭头只滚页签、点页签翻页。
   - 仍待补：`mSeedTypes`/`mZombieTypes`/`mWaveCount`/`mConveyorBelt` 的数据套用（当前只套用 `mBackground`/`mStartingSun`）。
3. **~~BGM / 音效 / 场景背景~~（已完成，见上）**
   - BGM：`BassMusicInterface::LoadMusic(id≥5, "sounds\\x.ogg")` @0x5C8A10 + `PlayMusic` @0x5C8D20；**不要**用 `Music::TodLoadMusic`（`gMusicFileData[5]` 越界）。
   - 音效：`DSoundManager::LoadSound(string)→id` @0x5C6B90 + `LawnApp::PlaySample` @0x4560C0；槽位 256，原版占 167。
   - 背景：自定义 `BackgroundType≥10` + Hook `DrawBackdrop` 0x416290 / `PickBackground` 0x40A550；图片用现有 `RegisterNewImage` 注册；注意 `mBackground` 会写进存档。
   - 统一兑现在加载线程末尾 `ExtractLoadingSoundsResources` 的 0x47FB81（此时图片/音效/Bass 全部就绪，`reg.esi` = ResourceManager*）。
   - 需要扩 `IObjectRegistry`（末尾追加 `RegisterNewMusic/RegisterNewSound/RegisterNewBackground`，VTableVersion+1）与 `ModManager` 存储。
4. **其他游戏对象**：GridItem/LawnMower/Coin 的额外类 + 事件 + 存档均已完成（Coin Draw 事件因 SEH 入口暂未分发）。
5. **~~Runner 优化~~（已完成，见第 9 轮；新版 exe 在 build/out/Runner/）**
6. `.vcxproj.filters` 仍是旧 asmtk/capstone 条目（仅 VS 树显示问题）。

## 关键地址速查

- 图鉴：Draw 0x403810、DrawPlants 0x402060、DrawZombies 0x402C00、SeedHitTest 0x403940、ZombieHitTest 0x403BB0、MouseUp 0x403C60、DoAlmanacDialog 0x450180、虚表 0x6555C0；`mOpenPage`+0x180。
- 小游戏：gChallengeDefs 0x6A2BA0(72×0x18)、ChallengeScreen 大小 0x1E4、`mChallengeButtons`+0xA0、`ButtonDepress` 0x42F740、`ShowChallengeScreen` 0x44FC30、`PreNewGame` 0x44F560。
- 音频/背景：LoadMusic 0x5C8A10、PlayMusic 0x5C8D20、LoadSound 0x5C6B90、PlaySample 0x4560C0、DrawBackdrop 0x416290、PickBackground 0x40A550、mBackground+0x554C。

## 构建方法

```powershell
msbuild Fudimo_PVZModLoader\Fudimo_PVZModLoader.vcxproj /t:Build /p:Configuration=Release /p:Platform=Win32 `
  /p:OutDir=<abs>/build/out/Release/ /p:IntDir=<abs>/build/obj/Release/Fudimo_PVZModLoader/ /noautoresponse
```

## 约定

- **编码规则只管“传给游戏/ANSI A API 的中文字符串”**：这类字面量所在文件必须是 GBK/cp936 无 BOM（如 `MessageBoxA` 中文）；只有中文注释、没有这类调用的文件可以用 UTF-8/ASCII。UTF-8 文件仍建议避免中文注释（MSVC 按 936 读源码）。详见 ARCHITECTURE.md §2.3。
- 没有 GBK 写工具时：纯注释型 GBK 头文件重写为 ASCII（保留 virtual 顺序）；确有中文 ANSI 调用的文件继续用 cp936 读改写并做往返校验，或让用户用 VS 改。
- 游戏全局变量/函数通过绝对地址访问（参考 `PVZ/Reanimator.cpp`）。
- 还原源码：`D:\Microsoft Visual Studio\Code\LawnProject\src`（GBK）。
- **PVZ/ 与 ModInterface/Internal 的分工**：原版游戏类型（`ZombieDefinition`、`ChallengeDefinition` 等）必须先还原到 `PVZ/`；纯 Mod API 数据结构（`MiniGameDefinition`、`NewSpecialSeedCardDefinition`）放 `ModInterface/Internal/`。`MiniGameDefinition` 已从 `PVZ/` 移回 `ModInterface/Internal/MiniGameDefinition.h`（`PVZ/MiniGameDefinition.h` 留转发头兼容旧 include），并登记到两个项目的 `ModInterface\Internal` 筛选器。
- **已还原类型必须复用 PVZ 头文件定义**：`ZombieDefinition`、`ZombiePicker`、`ChallengeDefinition` 等直接用 `PVZ/*.h` 的原名原布局，禁止在 ModManager/ModInterface 另建同布局复制结构；接口也返回原始类型（`INewZombie::GetZombieDefinition` 返回 `ZombieDefinition`）。新增类型只能放在 `PVZ/` 对应源码文件里。规则详见 ARCHITECTURE.md §8.4。
- **新类实现参照已有风格**：游戏类放 `PVZ/`（ASCII/GBK、成员顺序、`//+0x..` 偏移、地址+寄存器注释）；管理器放 `ModManager/`（匿名 namespace、`Init()` 装 Hook、边界检查）。**注册入口统一挂 `IObjectRegistry`（参照 RegisterPlant），不要新开独立管理器/导出**；起始类型查 `IModInformation`。新增 `.h/.cpp` 必须同时登记到 `.vcxproj` 和 `.vcxproj.filters`。详见 ARCHITECTURE.md §8.4。
- **SexyAppFramework 虚函数必须走虚表**：框架基类按 `PVZ/*VFunc.asm` 的 `jmp dword ptr [vtable槽]` 实现（新 `.asm` 要登记进 `.vcxproj` 的 `<MASM>`）；游戏类的虚函数重载用 `__declspec(naked)` 的 `mov eax,ecx; mov eax,[eax]; jmp [eax+槽位]`，槽位来自函数表 `【虚函数】` 注释或反汇编 vtable。不要直接 `call` 虚函数的固定地址，否则绕过虚表、Mod 覆盖失效。规则详见 ARCHITECTURE.md §8.3。
