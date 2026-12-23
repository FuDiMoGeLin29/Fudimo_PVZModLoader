# PVZ 1.0.0.1051 接口验证

在 Win32 的 VS 开发人员命令提示符中进入加载器工程目录。测试代码独立编译，无须装入游戏。

~~~bat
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

MiniGameTests 直接使用加载器的关卡注册和回调逻辑。测试用内存模拟 Board、LawnApp、Challenge 和 SeedBank，使用假的游戏入口检查倒计时、卡组、波次和关卡切换。没有创建实际窗口或写入玩家档案。

小游戏编号测试覆盖 151 个新增 GameMode。检查传入 PreNewGame 的编号、位置冲突处理、关卡名称、高编号的通关记录及返回原版关卡。

存读档测试以 1051 的 SyncInt 和 SyncBytes 格式模拟缓冲区，检查以下行为。

- 第 2579 次更新保存，变更注册编号和显示名后恢复同一关卡、计时和传送带下标。验证 ReadingData 先于 OnLoaded，且不重复执行 StartLevel。
- 固定卡组、背景和自定义类型在注册顺序变化后使用新编号。未注册玩法存档接口的关卡也能恢复。原版场地不写 MG01。
- 版本或标识不符、缓冲区截断时拒绝读取。超限保存失败时仍释放回调返回的数据。
- 模拟旧场地延迟析构，检查新场地豌豆数据、已释放对象、对象池满载和空槽复用。
- 模拟卸载 Mod 后拒绝清理、同意清理两条路径，检查六类场地对象、卡片和波次，确认原始输入字节未被改写。
- 验证动画定义指针重绑、轨道恢复后的读取回调、缺失动画的跳过长度、同名覆盖贴图和损坏记录。
- 交换两个 Mod 的加载顺序，并交换同一个 Mod 的两种动画。分别检查场上动画类型和定义索引，校验缺失标识、轨道数变化以及无 RAN2 的旧档。

VirtualLayout 仅供编译和链接检查。其 construct 和 mkFont 会引用游戏构造函数，请勿在测试进程中调用。可在模板工程的临时 Release 构建中加入 VirtualLayout.obj 并强制保留下列两个符号，以检查 MASM 定义能否链接。

~~~text
/INCLUDE:?construct@@YAXPAVLawnApp@@@Z
/INCLUDE:?mkFont@@YAPAUMyFont@@XZ
~~~

- 同一 Mod 内交换植物、子弹、小推车、掉落物、场地物品和僵尸的注册顺序，再增加一种植物推动特殊卡整体移动。验证模仿目标、罐子、掉落卡片、盆栽、鼠标、卡槽和传送带，并检查 33 与 102 之间的跨界编号换算。
- 模拟保存花园盆栽、暂时移除再恢复 Mod、其他 Mod 已占用预留字段，以及读取下一局旧档时清除上一局的换算表。

## x86 虚表

依据 Docs/pvz1051函数表3.3743.1157.xlsx、LawnProject、1051 程序的虚表与 IDA 函数边界核对。以下地址适用于 1051。普通函数按原版寄存器和栈约定调用。虚函数使用类内声明和对应的 VFunc.asm，显式调用基类实现会跳到原版虚表。析构入口使用不释放对象内存的析构函数，释放由编译器生成的析构包装处理。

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

## 自定义地图

`MiniGameTests.cpp` 包含 `MiniGameMapTests.inl`。离线覆盖 12×8 格子往返、斜坡、镜头限位、禁种、跨行咖啡豆、工具命中、扩展格预览和高亮、25 种绘制项在 25 个镜头位置的平移、地表保留画面裁剪和绘图状态恢复、八行推车入场、跳过开场和旧档推车恢复、固定界面动画、阳光和钱币拾取、奖励飞行、出怪权重、钉耙、冰道贴图范围和雪橇队出场、特殊出生点、星星及反向僵尸出界、MG02 读写与截断。测试替代了游戏函数和寄存器，实机检查见[自定义地图说明](../MiniGameMap.md)。

背景测试覆盖两个 Mod 的连续编号、同名标识隔离、重复注册、延迟取图、绘制偏移和缺图回退。先切换关卡底图再存档，变更 Mod 顺序和内部注册顺序后续关，核对 TID2 映射、旧版 MG01 兼容及卸载 Mod 后的两种清理选择。

## 游戏内验收

1. 在小游戏中检查 22 张 Mod 卡分为两页，原版页和 Mod 页可往返切换。停在解谜模式时点右箭头，确认只显示第 4、5 页的页码，上方卡片和奖杯保持不变。点击第 5 页后，再点左箭头，上方仍应显示第 5 页，点击第 3 页才回到解谜模式。
2. 检查守住左三列在第四列拒绝种植，第 5、10 波出现指定的僵尸。检查夜间传送带发卡、卡满和重新空出位置。
3. 在坚守六十秒中间暂停并返回主菜单。再次选择同一关，点继续后检查进度条和下一次出怪时间。重复退出后选择重新开始，计时应复位。通关后检查独立奖杯，退出后进入原版植物僵尸核对关卡设置和记录。检查各关的开场、右下角标题和失败对话框。
4. 在场上保留带新增动画的对象，保存并退出。在测试档副本上调整两个 Mod 的加载顺序，再读档检查动画、颜色和轨道播放。
5. 使用原版和新增对象分别触发事件。确认取消处理、伤害修改和多个监听者的执行结果。上述实机行为不能单靠离线测试确定。
6. 在测试档中放入模仿者、掉落卡、带新增僵尸的罐子和特殊卡。保存后调整注册顺序，检查场上类型、罐子内容及下一波出怪。用缺少必要类型的配置读档，确认没有删除旧存档。
7. 仅在玩家档案副本上验证花园。给新增盆栽换序后重启游戏，检查种类和坐标。暂时撤下对应 Mod 时应显示金盏花，恢复后重新读取应显示原植物。
8. 在选卡界面分别选取第一页和第二页的卡片，左右循环翻页，检查页码、选中底图和顶部卡槽。跨页退卡后检查原位置能否重新选中，再测试模仿者、快速连续翻页和重新打开选卡界面。
