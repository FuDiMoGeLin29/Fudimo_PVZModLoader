# Fudimo_PVZModLoader 架构与开发约定

> 本文件是跨会话的“硬约束”记录。修改代码前先读这里，尤其是 **§1 接口版本** 与 **§2 编码**。
> Mod 接口与管理器部分已按本次预发布接口更新。

---

## 1. 接口版本（VTableVersion）约定

### 1.1 语义

`ModInterface` 基类有 `virtual int GetVTableVersion()`，每个接口自己声明 `constexpr static int VTableVersion = N`。

- 它表示**虚表布局的版本号**，用于判断“某个 Mod 编译时头文件是哪一版”。
- **Loader 版本 N + Mod 版本 M（M < N）**：Loader 可以在该 Mod 上调用的虚函数，只能截止到版本 M 就已存在的那批；M 之后新增的虚函数**不能调用**（Mod 的虚表比 Loader 期望的短，调用新槽位会跳进越界内存）。
- 反过来，**新版 Loader 必须兼容旧虚表**：不能因为 Mod 版本旧就拒绝加载，而是“按版本选择性调用”。
- **Mod 版本 > Loader 版本**（Mod 用更新的头文件编译）：Loader 无法预知新槽位，只能拒绝并提示更新 Loader。

### 1.2 当前状态（重要）

**加载器尚未正式发布，所有接口的 `VTableVersion` 一律保持 `1`，不要主动修改。**

发布时由项目作者（用户）指定哪些接口需要提升版本；在此之前新增虚函数直接追加在 vtable 末尾、版本号不动（因为不存在“已发布的旧 Mod”）。

### 1.3 发布后新增虚函数的流程

1. 新虚函数**追加在接口 vtable 末尾**，绝不插入中间（插入会改变已有槽位索引）。
2. 该接口头文件里的 `VTableVersion` +1（**仅发布后做，且由作者指定**）。
3. 同步 Loader 中的“支持版本”常量：
   - `ModManager/NewReanimationManager.cpp` 的 `SUPPORTED_NEW_REANIMATION_VTABLE` / `SUPPORTED_REANIMATION_EVENT_VTABLE`（以及将来其他接口的对应常量）。
4. 在**每个调用点**用版本判断包住新虚函数的调用，例如：

   ```cpp
   // 该回调是在接口 v2 引入的
   if (aInterface->GetVTableVersion() >= 2)
   {
       aInterface->NewlyAddedVirtual(...);
   }
   ```

   版本常量集中放在调用文件顶部（如 `ReanimationHook.cpp` 的 `VTABLE_WITH_REANIMATION_DRAW_CALLBACKS`），不要散落魔数。
5. 只有在“Mod 版本 > Loader 支持版本”时才拒绝（`NewReanimationManager.cpp` 的 `ValidateReanimationInterfaces` 已实现该策略），旧版本一律放行。

### 1.4 现有实现位置

| 内容 | 文件 |
|---|---|
| 版本校验与拒绝策略 | `ModManager/NewReanimationManager.cpp` |
| 绘制回调的版本 guard | `ModManager/ReanimationHook.cpp` |
| 各接口版本号声明 | `ModInterface/I*.h`（`Mod/ModInterface/` 是给 Mod 用的同步副本） |

---

## 2. 编码约定（不可违反）

1. **编码规则只约束“要传给游戏/系统 A 版本 API 的中文字符串”。** 只有当源码里的中文字符串会：
   - 传给 PVZ 引擎（例如 `TodDrawString`、`TodStringFile`、Mod 名称/描述等），或
   - 传给 **Windows ANSI API**（`MessageBoxA`、`CreateFileA`、`GetModuleFileNameA`、`SetWindowTextA` 等 `...A` 函数），
   才必须保证文件是 **GBK/cp936 无 BOM**，因为这些调用按系统代码页 936 解释字节；UTF-8 保存会乱码。
   这类文件包括 `ModManager.cpp`、`FudimoObjectRegistry.cpp`、`ModLoaderLogger.cpp` 等（都有 `MessageBoxA(...中文...)`）。
2. 保留现有文件编码。注册器与 Mod 信息头文件使用 GBK 中文注释，带 UTF-8 BOM 的头文件请保留 BOM。
3. 编辑器/编译约定：
   - 新写的 `.cpp/.h` 默认**纯 ASCII**（英文注释），最安全。
   - 需要中文 **界面字面量** 时，文件存 GBK/cp936 无 BOM；编辑时整体按 cp936 读改写并做往返校验。
   - UTF-8 文件（无 BOM）里的中文注释仍可能被 MSVC 按 GBK 误读（注释中的 `0x5C/0x22` 字节可能吞行），所以能用 ASCII 注释就用 ASCII。
   - 文档类文件（`.md`）不参与编译，仍用 UTF-8。
   - Launcher 的 C# 和 AXAML 使用 UTF-8。读取旧版 Mod 的导出字符串时仍使用代码页 936。
4. 判断 BOM/编码的方法（PowerShell）：

   ```powershell
   $b=[IO.File]::ReadAllBytes($path); ($b[0] -eq 0xEF -and $b[1] -eq 0xBB -and $b[2] -eq 0xBF)
   ```

5. `edit` 工具会**丢掉 BOM**：对带 BOM 且含中文的文件不要用 `edit`，只能整体 `write`（带 BOM）重写。

---

## 3. 初始化与注册约定

1. 加载器的入口是 `main.cpp` 的 `ModLoaderInit`。该文件用 GBK 保存。加载完所有 Mod 后，由入口依次初始化各管理器和 Hook。选卡模块只负责选卡界面。
2. 普通实现文件由项目独立编译。存档模板定义在 `ExtraClassSyncFuncs.cpp`，由 `ExtraClassSyncFuncs.h` 引入。
3. Hook 安装只允许在**主线程初始化阶段**（HookAsm 的容器非线程安全）。
4. 新对象注册统一追加到 `IObjectRegistry`（在末尾追加 `RegisterNewXxx`）；不要再新开独立接口/导出。

---

## 4. 调用游戏代码的约定

1. 游戏二进制基址 `0x400000`，全局变量/函数按**绝对地址**访问（参考 `PVZ/TodLib/Reanimator.cpp`）。地址来源：`pvz_funcs.csv` + `dumpbin /DISASM /SECTION:.text game\PlantsVsZombies.exe`。
2. 这个版本的 PvZ 有大量**自定义寄存器约定**（例如 `esi=this`、`eax=this`），**调用/挂钩前必须用反汇编确认序言与 `ret`**，不能按标准 thiscall 假设。
3. 跨 ABI 传游戏的 `std::string` 用 `PVZ/std_string_PVZ.h`（与游戏 VS2008 布局一致）。
4. 改 `.rdata` 里的虚表用 `PatchFunction.h` 的 `WriteMemoryType`（内部已 `VirtualProtect`）。
5. `__thiscall` 不能用于自由函数（MSVC C3865）；替换虚表函数用 `__fastcall` + 一个哑 `void*` 参数（ecx/edx 寄存器语义等价）。

### 4.6 Hook 点选择（崩溃教训）

1. **不要把函数入口当 Hook 点**，如果该函数以 SEH 序言开头（`push -1; push handler; mov eax,fs:[0]; push eax; mov fs:[0],esp; ...`）。蹦床会移动 `esp`，序言里用固定 `[esp+0xNN]` 读参数/`this` 的函数会读到错误值（`ChallengeScreen` 构造函数就是这样崩的，表现成后续 `UpdateButtons(this=1)` 访问空指针）。
   - 需要“函数结束后”执行逻辑时，改 Hook 该函数内部**稳定执行且无 SEH** 的指令，或改 Hook 别的函数（例如 `Board::InitLevel` 之后的数据在 `Board::StartLevel` 入口套用）。
2. **不要 Hook 短条件跳转（`jl/jne/...` 2 字节）或 2 字节指令后面紧跟相对 call 的位置**：蹦床要重定位相对分支，运行期会在堆上的蹦床里崩溃（`crash.txt` 的 EIP 不在游戏/DLL 区间内）。
   - 要改循环上限，直接**原地改写 `cmp reg, imm8` 的 1 字节立即数**（见 `SeedChooserScreenHook::PatchLoopLimit`）。
   - 要跳过一段绘制，优先改**数据状态**让原版循环自己跳过（见选卡翻页的 `ApplyPageVisibility`），而不是逐条 Hook 绘制指令。
3. 入口 Hook 只在“确实需要拦截整个函数且序言简单”时使用；`LawnApp::UpdateFrames`（0x452650）就是安全的（`push ebp; mov ebp,esp; and esp,...`，无 SEH）。
4. 从 Hook 回调里调用游戏函数要注意**回调自身还在特殊栈上**；会销毁当前对象的操作（`KillChallengeScreen` + `PreNewGame`）应延迟到下一帧（`gLaunchRequest` → `UpdateFrames`）。
5. **确认清栈方式再写包装**：看被调用函数的结尾是 `ret N`（被调用者清栈）还是裸 `ret`（调用者清栈）。反例：`DrawSeedPacket`(0x4876F0) 是“ECX 传灰度 + 8 个栈参数 + 裸 ret”，用 `__fastcall` 声明会让编译器误以为被调用者清 0x20 字节，每画一张卡 ESP 就漂 32 字节，最终崩在 `Graphics::PopState`。包装要写成内联汇编手动 `push` 参数、`mov ecx, ...`、`call`、`add esp, N`（见 `GameCalls.h`）。
6. 判断被调用函数用哪个寄存器传 `this`/第一个参数，必须看反汇编序言（PVZ 里 ecx/eax/edx/esi/edi 都有），不能按标准 thiscall 假设。

---

## 5. 构建与验证

```powershell
# Release / Debug（OutDir/IntDir 指到 build 下，避开旧 Release 目录的权限限制）
msbuild Fudimo_PVZModLoader\Fudimo_PVZModLoader.vcxproj /t:Build /p:Configuration=Release /p:Platform=Win32 `
  /p:OutDir=<abs>/build/out/Release/ /p:IntDir=<abs>/build/obj/Release/Fudimo_PVZModLoader/ /noautoresponse
```

- 必须同时保证 **Release 与 Debug** 构建通过。
- MSBuild 的 `MSBuild.rsp` 会干扰参数解析，**必须加 `/noautoresponse`**；`OutDir/IntDir` 用正斜杠。
- 工具集统一 `v145`（Mod 工程原本是 v143，本机没有，已修）。
- 解决方案里 `Any CPU` 已映射到 Win32（Mod 是 32 位，游戏也是 32 位）。
- 沙箱内 **不能写 `game/` 目录**：构建产物在 `build/out/`，需要用户手动复制 DLL 到游戏目录。
- 沙箱内的 `pwsh` 无法写入已存在的子目录（低完整性令牌），所以构建一律重定向 `OutDir/IntDir`。

---

## 6. 已实现模块与当前版本

| 模块 | 文件 | 接口版本 |
|---|---|---|
| Hook 框架（新） | `HookAsm/*` + `HookAsm/HookAsmCompat.h` | — |
| 动画存读档 + 绘制钩子 | `ModManager/ReanimationHook.cpp` | `INewReanimation`/`IReanimationEvent` = 1 |
| 植物和僵尸图鉴翻页 | `ModManager/AlmanacHook.*` | — |
| BGM 和音效 | `ModManager/FudimoIModResource.*` | `IObjectRegistry` 注册，原版 `Music`、`LawnApp` 与 `TodFoley` 播放。`IModResource` 第 4 版仅保留 `LoadNewSound` |
| 64 位内存扩展 | `ModManager/FudimoIModInformation.cpp`、`ModManager/Memory64.*` | `IModInformation` 第 7 版提供 `getIMemory64Api()`，`IMemory64Api::GetMemory64()` 按调用 DLL 取得 `IMemory64` |
| 背景和小游戏 | `ModManager/ModResourceManager.*` | `IObjectRegistry` |
| 小游戏选关（扩展关卡定义表 + 原版卡片网格 + 动态页签） | `ModManager/ChallengeHook.*` | — |
| 选卡翻页（数据层页可见性） | `ModManager/SeedChooserScreenHook.*` | — |
| 非 cdecl 游戏函数包装 | `ModManager/GameCalls.h` | — |
| GridItem / LawnMower / Coin 注册、创建、额外类、事件与存档 | `ExtraClassManager`、`GridItemHook`、`LawnMowerHook`、`CoinHook` | `IExtraClass`、各类型的事件接口和 `IObjectSave<T>` |
| 新僵尸（定义表、击败表、关卡表与原版栈数组扩容） | `ModManager/NewZombieManager.*` + `INewZombie.h`；注册入口 `IObjectRegistry::RegisterNewZombie`，起始类型 `IModInformation::getNewZombieStartType` | `IObjectRegistry`/`IModInformation` 末尾追加（IObjectRegistry 第 2 版） |
| Mod 管理界面 | [Fudimo_PVZModLoader_Launcher](Fudimo_PVZModLoader_Launcher/README.md)（Avalonia、x86 NativeAOT 单文件） | — |

[类型查询和扩展存档](Mod/TypeAndState.md) 使用 `ModInterface/Internal/ModTypeQueries.inl` 和 `ExtraClassTargets.inl` 维护公开接口。`ModTypeManager` 在注册期间查询已分配的类型，注册结束后按正式表与别名查找。`Sound` 查询音频目录的当前槽号。`ReanimatorCacheHook` 按实际注册数扩展植物、小推车和僵尸的缓存，原版撑杆姿势与新增僵尸的同号槽位分开处理。

`ExtendedState` 把新增目标绑定到场地或玩家。`ExtendedStateSave.inl` 通过 `BoardSave` 和 `PlayerSave` 接入 BRD1 和 PSV1。读取时先验证记录，再按效果、独立对象、场地的可用时机恢复。每个阶段先恢复 ExtraClass，再分发相应的 Save 回调。数组对象核对代次，按类型的记录用完整名称重新绑定。

在 `ModInit` 里，Mod 通过 `IObjectRegistry` 注册对象、事件、额外数据、存档回调、图片、背景和小游戏。运行时通过 `getIModInformation()` 取得 `IExtraClass`、`IModResource` 和 `IMemory64Api`。音频注册统一为 `RegisterNewMusic`、`RegisterNewSound`、`RegisterNewFoley`，可用最后一个参数指定稳定标识。原有注册槽位保持顺序，旧版资源接口的已移除槽位仅在加载器内部安全返回。依赖这些功能的 Mod 应更新代码并重新编译。

植物、子弹、动画、僵尸、场地物品、小推车和掉落物各自使用一份 ExtraClassManager，按对象槽位和 Mod 分配空间。植物、子弹和动画沿用原格式。场地物品、小推车和掉落物沿用 OBJ1，未注册数据或存档回调时不写入该块。

### 6.1 小游戏页面的数据约定

- ModResourceManager 在注册阶段复制关卡定义、出怪池和卡组，关闭注册后供 MiniGameManager 绑定到场地。IObjectRegistry 第 2 版追加 RegisterNewMiniGame 和 GetCurrentMiniGame。
- 每页 20 个位置，先安排指定格子，再分配空位。ChallengeHook 在下一帧直接用注册编号启动。新增 GameMode 从 NUM_GAME_MODES 开始，扩展定义表按 GameMode - 1 索引，开场、局内及结算直接读取注册名。原版四页和奖杯遍历仍只处理 72 项，新增通关记录按稳定标识另存。旧模板字段仅供 MG01 存档兼容校验。
- MiniGameManager 在 Board::InitLevel 绑定待启动的关卡。选背景、生成波次、初始化挑战、正式开局分别处理。重开保留关卡标识，退出释放场地绑定。
- IObjectRegistry 第 4 版配套 INewMiniGame 和 INewReanimation 第 2 版。中途存档沿用原版 SaveGameContext，文件按玩家、Mod 和关卡隔离。详见 Mod/API_NOTES.md 第 2.6 节。
- BoardTypeSave 先处理可选的 TID1 表，用 Mod 标识、类别和 GetTypeId 换算七类新增类型。旧档保留原类型区间。特殊卡和植物在运行时共享 SeedType，存档键分开。卡槽、鼠标和挑战记录在场地写回前统一换算。PlayerInfo 的盆栽另走 0x58 字节原版记录，使用空闲的末尾 8 字节保存标记。
- 随后处理可选的 MG01 关卡块及 RAN2 动画表。前者保存关卡标识、版本、原版背景、发卡位置、种子类型区间和 IMiniGameSave 字节块。后者保存活跃动画的 Mod、稳定标识和轨道数。未使用新功能的场地省略对应存档块。
- 读取时在覆盖场地前校验标识，通过原版 Board::LoadGame 后才回调 ReadingData 和 OnLoaded。动画对象与定义使用同一份编号映射表。

### 6.2 选卡页的数据约定

- `mChosenSeeds` 数组在 `this+0xD40`（原始 53 项之后）扩展；索引 ≥ `NUM_SEED_TYPES` 时统一 `+0x30`（见 `GetChosenSeedBase`）。
- 页可见性只改 `ChosenSeed::mSeedState`：当前页 → `SEED_IN_CHOOSER`，其它未选 → `SEED_PACKET_HIDDEN`；已进卡槽/飞行中的状态不动。
- 可见序号表 `gVisibleIndex`：0..47 原版，48+ 为 Mod 种子（先植物后特殊卡）；`page = index/48`，`slot = index%48`。

---

## 7. 自定义 UI 与虚函数重写约定（重要）

### 7.1 总原则

- 游戏类（`Widget`/`Dialog`/`ChallengeScreen` 等）的**虚函数不要用“替换”的方式实现**：不替换 vtable 槽、不改函数字节、不给游戏类新增虚函数。
- 需要扩展行为时，**用 C++ 派生类 + `override`**，在派生类里重写虚函数；需要原行为时显式调用基类实现。
- 参考实现：`ModManager/ModListDialogWidget.h/.cpp`（一个 `Sexy::Dialog` 派生类 + 自有 `GameButton`，重写 `Draw/Update/MouseMove/MouseDown/MouseUp/ButtonDepress`）。新的 `ModManager/ModChallengePageWidget.*` 也按同一模式编写。

### 7.2 派生 Dialog 的固定写法

1. 构造：`Dialog(theId, true, "", "", "", Sexy::Dialog::BUTTONS_NONE)`，随后设置 `mWidth/mHeight`（整屏用 800×600）。
2. 退出/关闭：`mApp->KillDialog(mId)`。
3. 打开：`theApp->AddDialog(dialog); theApp->mWidgetManager->SetFocus(dialog);`。
4. 资源：绘制前 `TodLoadResources("DelayLoad_...")`，且所有贴图/字体指针判空（资源加载完成前为 `nullptr`）。

### 7.3 按钮与点击（GameButton 不是 Widget）

- 创建：`GameButton* b = MakeButton(id, this, text)`，然后 `b->Resize(x, y, w, h)`。
- `GameButton` **不要** `AddWidget`；它需要手动 `Draw(g)` 和 `Update()`。
- 命中测试自己写：`x >= b->mX && x < b->mX + b->mWidth && y >= b->mY && y < b->mY + b->mHeight`。
- 光标：`MouseMove` 里命中就 `mApp->SetCursor(CURSOR_HAND)`，否则 `CURSOR_POINTER`。
- 点击：
  ```
  MouseDown: 命中 → ButtonPress(b->mId); b->mIsDown = true;
  MouseUp  : b->mIsDown && b->mIsOver → ButtonDepress(b->mId); b->mIsDown = false;
  ```
- 析构里 `delete` 所有自建 `GameButton`，避免泄漏。

### 7.4 重写虚函数的注意事项

1. **必须调用基类同名实现**（`Widget::Draw(g)`、`Widget::Update()`、`Widget::MouseMove/MouseDown/MouseUp(...)`），否则会丢掉基础绘制/事件分发。
2. 不要在其它对象的 `Draw`/`Update` 过程中给容器 `AddWidget`（正在遍历子控件，改动容器会失效/崩溃）；在构造函数或 `AddedToManager` 里创建，`RemovedFromManager` 里移除。
3. 重写的方法签名必须与基类完全一致（参数个数/类型、`override` 关键字），否则不会进虚表、永远不会被调用。
4. 只重写**已有的**虚函数；给游戏类新增虚函数会改变 vtable 布局，破坏二进制兼容，禁止。
5. 需要调用“原始实现”时，不要保存/交换 vtable 指针，直接写 `Base::Method(...)`。
6. 用到的游戏结构体偏移（如 `ChallengeScreen` 的 `mPageIndex`、`mChallengeButtons`）只在确实需要时读取，且要做越界/空指针校验。

### 7.5 编码注意

- 只有**要传给 PVZ 或 Windows `...A` API 的中文字符串**所在文件必须保存为 **GBK/cp936 无 BOM**（见 §2.3）。
- 用中文名做界面文字时，把整个文件按 cp936 读入、整体写回，并校验往返字节一致。
- 没有这类中文 ANSI 调用的文件可以用 UTF-8/ASCII；纯 ASCII 文件（如 `ChallengeHook.cpp`）最安全，不能出现中文。

### 7.6 两种按钮挂法的取舍

- `main.cpp` 的 `MakeButton` + `WidgetManager::AddWidget` 只适合**主菜单那种常驻按钮**（按钮跟着某个屏幕长期存在、全局可点）。
- 窗口内部的按钮（挑战窗口、小游戏窗口里的箭头/页签等）**不要**用全局 AddWidget：它会把按钮挂到全局并出现在其它界面上。应按 §7.8 的 `ModListDialogWidget` 做法，自己保存按钮对象、手动 `Draw/Update` 并做命中测试。
- 修改原版窗口本身按 §7.7 的「挂钩」方式做。
### 7.7 修改原版窗口采用「挂钩」形式

要改原版界面（例如挑战/小游戏窗口）时，**用挂钩（Hook）方式修改原版函数的行为**，不要新做一个平行页面去替代它。

- 挂钩点选择原版窗口自己的函数，例如：
  - `ChallengeScreen::DrawButton`（非虚，0x42E920，参数在栈上：`[esp+4]=screen, [esp+8]=Graphics*, [esp+0xC]=index`）——用来接管/追加卡片绘制；
  - `ChallengeScreen::ButtonDepress`——处理页签与卡片点击；
  - `ChallengeScreen::Update` / 鼠标相关函数——用来更新自建按钮状态、处理悬停。
- 页签（第 N 页）**直接改原版控件**：`ChallengeScreen::mPageButton[i]->mLabel`，不要另起一套页签。
- 挂钩里需要回调原实现时，先记录原函数地址再调用；不要交换 vtable。
- 挂钩只做“在原版流程里插入我们的逻辑”，原版界面的布局、美术、页签位置都保持不动。

### 7.8 自建按钮的正确用法（参考 `ModListDialogWidget`）

`ModListDialogWidget` 里按钮的用法是标准做法，**不要**再照 `main.cpp` 的 `WidgetManager::AddWidget` 全局挂法（那只适合主菜单常驻按钮）：

```cpp
// 创建（MakeButton 或 new GameButton 均可用）
mButton = MakeButton(theId, this, "文字");
mButton->Resize(x, y, w, h);

// 绘制：在自己的 Draw 里手动画
mButton->Draw(g);

// 更新：在自己的 Update 里手动更新
mButton->Update();

// 悬停：命中测试后设置 mIsOver，并切换光标
mButton->mIsOver = (x >= mButton->mX && x < mButton->mX + mButton->mWidth &&
                    y >= mButton->mY && y < mButton->mY + mButton->mHeight);
mApp->SetCursor(mButton->mIsOver ? Sexy::CURSOR_HAND : Sexy::CURSOR_POINTER);

// 按下/抬起：MouseDown 记录 mIsDown，MouseUp 命中才触发 ButtonDepress
MouseDown: mButton->mIsDown = true;
MouseUp  : if (mButton->mIsDown && mButton->mIsOver) ButtonDepress(mButton->mId);
           mButton->mIsDown = false;
```

要点：

- `GameButton`/`LawnStoneButton` 的 `mIsOver`、`mIsDown`、`mDisabled` 都由我们自己维护，引擎不会替我们派发点击。
- 删除按钮用 `delete`，在宿主对象析构里统一释放。
- 中文按钮文字必须写在 UTF-8 带 BOM 的源文件里。

## 8. 还原游戏类/函数（PVZ 文件夹模式）

**不要直接照抄还原源码里的类与函数。** 游戏是旧版 MSVC（VS2008 时代）编译的，`std::string` / `std::vector` / `std::map` 等标准库的内存布局与现在的编译器完全不同，照抄会导致字段偏移错误、参数错乱、直接崩溃。

约定（照 `PVZ/` 文件夹里已有实现来做）：

1. **标准库类型必须用项目里的包装**：
   - 字符串用 `std_string_PVZ`（布局：缓冲区在 +0，`_Mysize` 在 +0x14，`_Myres` 在 +0x18，共 0x1C 字节），构造/析构/`c_str()` 都是通过绝对地址调用游戏实现（见 `PVZ/std_string_PVZ.cpp`）；
   - 需要别的容器时，按同样方式手写“只包含布局字段”的包装类，不要 include 现代 STL 对应类型。
2. **只声明用到的部分**：结构体/类只写实际访问的字段并标注偏移（如 `//0x1C8`），虚函数只在需要调用时列出；不要整份照搬源码的成员。
3. **成员函数用绝对地址调用**：`_asm { mov ecx, this; call 0xXXXXXX; }`，参数按反汇编确认的约定压栈（游戏里 this 有时走 ecx、有时走栈，不能假设）。
4. **偏移必须来自反汇编验证**，并在注释里写明地址；写游戏对象内存前先做“预期值匹配 + 指针范围”校验，不匹配就跳过。
5. **不要用现代 C++ 容器替代游戏内字段**：只读时按偏移访问原始内存，不要构造一个 `std::vector` 去“还原”它。
6. 本次教训：`ButtonWidget::mLabel` 的真实偏移尚未确认（构造里是 `[esi+0xA0]`/`[esi+0xA4]`，与 `std_string_PVZ` 的 +0x14/+0x18 对不上），因此**放弃直接改 label**，改为隐藏原版页签 + 自绘文字 + 自己做命中测试，避免猜布局导致崩溃。
### 8.1 文件命名与归属按源码

- 还原的类、结构体、全局变量要放回**源码里原本所在的文件**，文件名保持一致：
  - `struct ChallengeDefinition` 和 `gChallengeDefs` 在源码 `Lawn/ChallengeScreen.h` 里 → 放到 `PVZ/Lawn/ChallengeScreen.h`；
  - 挑战屏成员（`mPageButton` 等）同样在 `PVZ/Lawn/ChallengeScreen.h`；
  - 图片/字体全局按 `Sexy/Resources.h` 的模式放 `PVZ/Lawn/Resources.h` + `PVZ/Lawn/Resources.cpp`。
- 不要为同一批内容另起新文件名（例如另建一个 `ChallengeDefinition.h` 再 include 进来），否则和源码结构对不上，后续对照源码会错位。

### 8.2 偏移必须反汇编验证

- 不确定的偏移**不要写进头文件**，先反汇编游戏主程序确认：
  ```
  dumpbin /DISASSEMBLY /SECTION:.text game\PlantsVsZombies.exe
  ```
- 已用这种方式验证过的挑战屏偏移：
  - `mPageButton[4]` = `+0x90`（构造函数 `mov dword ptr [ebp+edi*4+90h],eax`）
  - `mApp` = `+0x1C0`、`mPageIndex` = `+0x1C8`（构造函数里的读写）
- **未验证**的就不要声明：`mChallengeButtons` 的偏移目前没确认，所以头文件里没有它，代码也不会去写它。
- 偏移注释统一写成 `//0x90` 形式，并在头文件顶部写明来源（构造函数地址等）。

### 8.3 SexyAppFramework 虚函数必须走虚表

- 还原 `Sexy::Widget` / `Sexy::Dialog` / `Sexy::ButtonWidget` / `Sexy::WidgetContainer` / `Sexy::ListWidget` / `Sexy::Checkbox` / `Sexy::DialogButton` / `Sexy::LawnDialog` / `Sexy::ReanimationWidget` 这些框架类时，**虚函数本体不要写成对固定地址的直接 `call`**，要按 `PVZ/**/*VFunc.asm` 的方式做**虚表跳转**：
  - 框架基类：`PVZ/SexyAppFramework/DialogVFunc.asm`、`WidgetVFunc.asm` 等已经用 `jmp dword ptr [0066Fxxxh]` 的形式把每个虚函数转发到游戏里对应 vtable 槽位；新增/补全框架虚函数时沿用这个模式，并在 `.vcxproj` 的 `<MASM>` 列表里登记新的 `.asm`。
  - 游戏类自己的虚函数重载（例如 `AlmanacDialog::Update` 的槽位 `+0x58`、`Draw` `+0x68`、`MouseDown` `+0xD8`、`MouseUp` `+0xE0`、`RemovedFromManager` `+0x54`）：用 `__declspec(naked)` 写
    ```cpp
    mov eax, ecx; mov eax, [eax]; jmp dword ptr [eax + 58h];
    ```
    这样运行时从对象自己的 vptr 取槽位，既和游戏虚表一致，也能被 Mod 替换槽位；**不能**为了省事直接 `call 0x401D30`，否则绕过虚表、Mod 覆盖失效，且和 `PVZ/**/*VFunc.asm` 的还原风格不一致。
  - 槽位号来源：`pvz1051函数表3.3743.1157.xlsx` 的函数注释（如 `【虚函数】[[[(AlmanacDialog*)]+0]+58]`）或反汇编 vtable；`.h` 里按源码的 `virtual` 顺序声明，`.asm` 里按槽位实现，二者必须能对上。
- 非虚函数仍可直接按函数表地址调用（本文档其他章节的包装方式不变）；判断依据是函数表/反汇编里是否通过 vtable 槽位调用。

### 8.4 已还原类型必须复用 PVZ 头文件的定义

- **禁止**在 `ModManager/`、`ModInterface/` 或任何新文件里另建一个“布局相同”的复制结构（例如自己写 `VanillaZombieDefinition` / `MyZombieDefinition`）来替代 `PVZ/**/*.h` 里已经还原的类型。
- `ZombieDefinition`、`ZombiePicker`、`ChallengeDefinition`、`PlantDefinition` 等类型一律直接 `#include` 对应的 `PVZ/**/*.h` 并使用原名；接口（如 `INewZombie::GetZombieDefinition`）也返回原始类型，不能返回一个平行结构再转换。
- 这样做的原因：复制结构没有编译期布局校验，字段顺序/类型一改就和游戏内存错位；而且 Mod 与加载器必须共享同一个类型定义，否则 `sizeof`/成员偏移会分叉。
- 只能在**原始类型确实不存在**时才新增类型；新增时必须放在 `PVZ/` 对应源码文件里，并遵循源码的命名/成员顺序，而不是放到 ModManager 里。
- **新类/管理器要参照已有实现的代码与文件风格**：
  - 游戏类继续放 `PVZ/`，头文件做成 ASCII（需要中文注释时用 GBK 文件），成员顺序、偏移注释 `//+0x..`、函数注释（地址 + 寄存器/清栈约定）与 `GridItem`/`LawnMower`/`Coin` 保持一致。
  - 加载器管理器放在 `ModManager/`。接口实现在对应的 Fudimo 类中，各对象的事件分发和存档时机由各自的 Hook 处理。
  - 文件格式：C++ 源码默认 ASCII；仅当有要传给游戏/Windows `...A` API 的中文字符串时用 GBK/cp936 无 BOM，其余可用 UTF-8（但避免中文注释）；换行与现有文件一致；新增 `.cpp`/`.h` 必须同时加入 `.vcxproj` 和 `.vcxproj.filters` 的对应筛选器（`PVZ`/`ModManager`/`ModInterface` 等）。
- **区分“原版游戏类型”和“Mod API 数据”**：
  - 原版游戏里的类/结构/enum（`ZombieDefinition`、`ChallengeDefinition`、`ZombiePicker` …）必须先还原到 `PVZ/`，不能复制到接口层；详见上一条。
  - 加载器为 Mod 定义的纯 API 数据结构（`MiniGameDefinition`、`NewSpecialSeedCardDefinition` …）放 `ModInterface/Internal/`，不要放 `PVZ/`，也不要放在 `PVZ` 旁边冒充游戏类型。
  - `MiniGameDefinition` 已从 `IModResource.h`/`PVZ/` 移到 `ModInterface/Internal/MiniGameDefinition.h`（两个项目的副本同步）。两边均直接引用该文件，已删除原位置的转发头。
- **注册接口统一挂在 IObjectRegistry**：新对象类型一律在 `IObjectRegistry` 末尾追加 `RegisterNewXxx`（参照 `RegisterNewPlant` → `ModManager::getINewPlants()`），**不要**为某一种对象单独新建 `IXxxManager` 类或 `FudimoGetXxx()` 导出。类型号/起始号通过 `IModInformation` 的 `getNewXxxStartType()` 查询（当前 Mod 与按 ModId 两个重载），与 `getNewPlantStartType()` 保持一致。
- 已按此规则修正：`INewZombie` / `NewZombieManager` 使用 `PVZ/Lawn/Zombie.h` 的 `ZombieDefinition`（`static_assert(sizeof(ZombieDefinition) == 0x1C)`），注册走 `IObjectRegistry::RegisterNewZombie`，开始类型走 `IModInformation::getNewZombieStartType`；不再有 `INewZombieManager`/`FudimoGetNewZombie`。

## 9. 待办与已知限制

- 小游戏选关沿用原版卡片网格。底栏第 0～3 页为原版组，Mod 页从第 4 页起每 7 页一组。左右箭头循环切换底栏页码组，点击具体页码才切换关卡列表。当前页码在可见时以黄色高亮。
- 新僵尸：`INewZombie` + `IObjectRegistry::RegisterNewZombie` + `IModInformation::getNewZombieStartType`；`gZombieDefs`/`gZombieDefeated` 和关卡表统一扩容。原版 PickZombieWaves、PickZombieType 和 PlaceStreetZombies 的栈数组按原版 33 种加全部 Mod 注册数量分配。总数超过 127 时使用完整整数比较。Board 内的前 100 项出怪许可保留原布局，超出的部分按场地保存，长度由存档 TYP1 区间决定。图鉴第 2 页起每页容纳 25 个可见条目。绘制、命中和预览使用同一注册编号。僵尸注册编号 34 与原版带杆姿态分开存放。
- `ReanimatorCacheHook` 为每个游戏缓存按实际注册数量扩展植物、小推车、僵尸图像列表，保留原版结构和植物变体链表。三类 INew 接口从第 4 版起可用 `GetCachedImage` 提供源图。原图由提供者管理，每个缓存帧有自己的副本，图鉴、选卡、种植预览等通过同一缓存读取。
- GridItem、LawnMower、Coin 和 Zombie 通过 IObjectRegistry 注册和创建。类型区间和额外类在原版对象数组之后分别使用可选 TYP1、OBJ1 块。绘制事件已接入，详见 Mod/API_NOTES.md。
- 类还原进度：GridItem（18）、LawnMower（9）、Coin（25）、SeedPacket（8）、SeedBank（10）、CursorObject（3）、AlmanacDialog（17）已按函数表补全；`Zombie.h`/`LawnApp.h` 等 GBK 头文件受编码限制暂时不能直接用 UTF-8 工具编辑（需要 cp936 写回或另建 ASCII 头）。
- `ModLoaderLogger` 日志文件为空未核实（源码里其实有 `std::endl` + `flush()`，需实机确认）。
- 编辑含中文的 GBK 文件时，用 cp936 读写并检查字节往返。
- 工程和筛选器中的文件列表应同步，Mod 模板和加载器两份接口头应一致。

详细方案、地址表、分析报告：`build/notes/PLAN.md`；Mod 开发者接口说明：`Mod/API_NOTES.md`。
