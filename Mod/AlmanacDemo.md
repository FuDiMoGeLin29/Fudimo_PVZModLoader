# 图鉴特性演示

在植物或僵尸图鉴中选中已解锁的条目，点击「相关指南」，再点击一条演示。播放使用游戏内的植物、僵尸、子弹、动画和特效。已经启用的 Mod 对这些对象的改动也会生效。

- 「上一项」「下一项」立即切换。也可以展开底部列表，选定状态，点击「确认切换」。列表展开时战斗停下，收起后恢复原先的暂停状态。
- 按 **空格** 暂停或继续，按 **R** 重播。左右键切换相邻状态，上下键选择，回车确认。列表每屏显示 8 项，支持滚轮和箭头。
- 「目录」回到当前条目的指南。「返回图鉴」回到原条目。按 **Esc** 或右键先关闭展开的列表，再返回图鉴。到达播放时长后从头循环当前状态。
- 原版预设覆盖 53 种植物和 33 种僵尸的 107 个状态，含内部特殊类型。入口仍受图鉴可见性和解锁进度限制。樱桃炸弹展示送卡、投放、落种和爆炸，磁力菇可在铁桶与矿镐之间切换，撑杆跳僵尸可切换普通坚果和高坚果。

墓碑吞噬者先展示一座墓碑，第 100 帧才落种。蹦极僵尸能偷走植物、空投同伴，也会被叶子保护伞弹开。僵王博士的六项演示分别展示放出僵尸、踩踏、派出蹦极僵尸、砸车、吐火球和吐冰球。

## 演示怎样运行

1. 选中图鉴条目后，框架先放入内置预设，再依次调用新增对象和匹配事件的 `ConfigureAlmanacDemo`。每个状态都有一份独立的场景配置。对象按出场时间排序，同一帧按配置顺序出场。
2. 选择状态时创建临时 `Board`。例如豌豆射手的预设只需摆好射手和目标，瞄准、发射、碰撞和扣血由游戏对象和已启用的 Mod 处理。预设也可以指定初始状态、缩短等待或安排一次操作。
3. 图鉴每次更新调用 `Board::UpdateGameObjects` 等战场逻辑。绘制时调用 `Board::DrawGameObjects`，再叠加演示提示和控制栏。演示不启动正常关卡的出怪、通关和结算流程。
4. 到时循环、手动重播或切换状态都会销毁旧场地并重新创建。需要动态判断正在演示的代码可调用 `info->isAlmanacDemo()`。配置阶段和图鉴菜单中该值为假。

### 演示音效

照常通过当前场地的 `mApp->PlayFoley(...)` 或 `PlayFoleyPitch(...)` 播放原版及已注册的 Foley。框架复用游戏的音效资源和音量设置，每个演示场地单独记录播放实例。请从当前回调获取场地，避免缓存关卡的 `mSoundSystem`。

暂停或打开状态列表时，带 `FOLEYFLAGS_MUTE_ON_PAUSE` 标志的声音按原版规则暂停。重播、切换或退出时释放演示持有的 Foley 实例。普通 `PlaySample` 仍按原版短音效处理。使用 `SetConveyor` 时，框架在拿卡和落种帧自动播放原版音效，无需在绘制回调中重复播放。

## 接入 C++ Mod

在 [ModMetadata.xml](ModMetadata.xml) 的 `<Mod>` 中写入 `<DependModId>pvz:ModAPI&gt;=5</DependModId>`。同步 SDK 后按 Win32 编译。`IModInformation::hasAlmanacDemos()` 用于检查加载器能力。

| 用途 | 接口 | 版本 |
| --- | --- | --- |
| 给自有植物和僵尸配置演示 | `INewPlant`、`INewZombie` | 6 |
| 追加、修改或禁用已有条目的演示 | `IPlantEvent`、`IZombieEvent` | 4 |
| 查询支持情况和当前回调是否处于演示 | `IModInformation` | 5 起 |
| 构建场景和访问当前帧 | [IAlmanacDemo、IAlmanacDemoFrame](ModInterface/IAlmanacDemo.h) | 3 |

加载器保留已有虚函数顺序。调用第 2 版方法前检查 `demo->GetVTableVersion() >= 2`。按名称访问对象和追加回调需要第 3 版，依赖该功能时声明 `pvz:ModAPI>=6`。只收到帧接口时检查 `frame->GetVTableVersion()`。

在注册对象原有的类中覆写 `ConfigureAlmanacDemo`。新增对象没有配置场景时不显示入口。新增植物和僵尸若缺少名称翻译，会显示注册名。新增条目优先显示作者提供的 `[名称_DESCRIPTION]`，缺少该键时使用第一个有名称的演示标题。旧接口不会被调用新增的虚函数。可参考 [Mod.cpp](Mod.cpp) 中的 `MyPlant`、`MyNewZombie` 和 `MyPlantEvent`。

下面两个例子使用事件接口。把示例类放在已有 Mod 的源文件中，在 `ModInit` 里调用一次 `RegisterAlmanacExamples(registry)`。事件对象的生命周期须覆盖整个注册期。

### 植物与多个僵尸

```cpp
struct PlantGuideExample final : IPlantEvent
{
    int getPlantType() override { return SEED_THREEPEATER; }

    void ConfigureAlmanacDemo(SeedType, IAlmanacDemo* d) override
    {
        d->SetStateCount(2);
        d->SelectState(0, "三行目标");
        if (!d->SetMap(BACKGROUND_1_DAY, 2, 2, 1000)) return;
        d->AddZombie(ZOMBIE_NORMAL, -1, 320);
        d->AddZombie(ZOMBIE_PAIL,    0, 385);
        d->AddZombie(ZOMBIE_NORMAL,  1, 350, 120);

        d->SelectState(1, "夜间强化");
        if (!d->SetMap(BACKGROUND_2_NIGHT, 3, 2, 1200)) return;
        d->SetPlantSetup([](Plant* p, IExtraClass*, int, int rate) {
            p->mLaunchRate = rate;
            p->mLaunchCounter = 10;
        }, 80, 0);
        if (d->AddZombie(ZOMBIE_NORMAL, 0, 360))
        {
            d->SetZombieSetup([](Zombie* z, IExtraClass*, int, int hp) {
                z->mBodyHealth = z->mBodyMaxHealth = hp;
            }, 750);
        }
        d->AddZombie(ZOMBIE_NORMAL, -1, 330, 60);
        d->SetUpdate([](IAlmanacDemoFrame* f, int) {
            if (f->GetFrame() == 0) f->SetHint("观察中间一行", "目标生命提高了");
            auto z = f->GetZombie(1);
            if (z) f->SetMeter(z->mBodyHealth, z->mBodyMaxHealth, "目标生命");
            else f->SetMeter(0, 0);
        });
    }
};
```

### 僵尸与多个植物

```cpp
struct ZombieGuideExample final : IZombieEvent
{
    int getZombieType() override { return ZOMBIE_PAIL; }

    void ConfigureAlmanacDemo(ZombieType, IAlmanacDemo* d) override
    {
        // 保留已有演示，追加一项。
        if (d->AppendState("双线夹击") < 0) return;
        if (!d->SetMap(BACKGROUND_2_NIGHT, 7, 2, 1300)) return;
        d->SetZombieSetup([](Zombie* z, IExtraClass*, int, int hp) {
            z->mBodyHealth = z->mBodyMaxHealth = hp;
        }, 600, 0);
        d->AddPlant(SEED_THREEPEATER, -1, -400);
        d->AddPlant(SEED_THREEPEATER,  1, -320, 90);
        d->AddPlant(SEED_WALLNUT,       0, -160);
    }
};

void RegisterAlmanacExamples(IObjectRegistry* registry)
{
    static PlantGuideExample plant;
    static ZombieGuideExample zombie;
    registry->RegisterPlantEvent(&plant);
    registry->RegisterZombieEvent(&zombie);
}
```

## 状态、坐标和时间

- 默认有 1 个槽，选中 0。`SetStateCount(n)` 要求正整数，会重新建立全部配置。`SelectState(i, name)` 使用从 0 开始的编号。只展示已成功 `SetMap` 的状态，未命名的状态自动编号。`GetState()` 返回配置编号，列表显示的是从 1 开始的可播放序号。
- `GetStateCount()` 返回预留槽位数。`AppendState(name)` 保留已有配置，返回编号并选中新增状态。初始空配置从 0 开始。`Disable()` 清空所有状态。先配置原版预设或新增类型，再按注册顺序调用匹配的事件，每个事件从状态 0 开始。
- `SetMap(background, column, row, duration, layout)` 将当前状态重置为指定地图，仅保留名称并加入主角。行列从 0 开始。默认播放 1000 个游戏更新帧。支持白天、黑夜、泳池、浓雾、屋顶、月夜屋顶及已注册的背景。原版陆地通常为 9 列 5 行，泳池和浓雾为 9 列 6 行。
- 用 `AddPlant` 或 `AddZombie` 重复添加双方单位。同排为 0，上方一行为 -1，下方一行为 1。X 偏移单位为地图像素，左负右正。普通格宽 80。坐标相对主角配置的初始位置，延迟生成的单位也使用这个基准。原生特殊行为仍有自己的位置规则，例如僵王占用整个屋顶。
- `GetActorCount()` 包含主角。主角编号为 0，其他单位按成功添加的顺序从 1 编号，所有对象、冰道和定时动作共用一套编号。第 0 帧先生成所有延迟为 0 的单位，再调用一次 `SetUpdate` 对应的回调。同帧按配置顺序生成。延迟必须满足 `0 <= delay < duration`。
- `SetSubject(delay, mimic)` 设置主角的出场帧和可选模仿目标。`AddPlant(type, dy, dx, delay, mimic)` 同样允许给模仿者指定目标，默认模仿豌豆射手。使用新增类型时可用 `getNewPlantType(modId, typeId)` 和 `getNewZombieType(modId, typeId)` 查询实际编号，负值表示缺失。
- `AddZombie(type, dy, dx, delay, hypnotized, bungee)` 的最后两个参数可选。蹦极投放不能用于被魅惑的僵尸、蹦极僵尸、雪橇小队或僵王。投放者、雪橇乘员等自动生成的对象不占配置编号。
- `SetPlantSetup`、`SetZombieSetup` 在对象初始化和定位之后调用。省略对象编号时作用于最近一次成功定位的配置对象，推荐给主角显式传 0。回调参数依次为实例、扩展数据接口、状态编号和作者传入的整数。配置方法失败返回 `false`，不合法的类型、超出行列的坐标和不合法的时间不会加入场景。

## 把其他场上对象加入演示

`MyPlant` 的第三项「萤火虫与小推车」位于 [Mod.cpp](Mod.cpp)。下例展示如何给已有植物追加一个状态，在第 0 帧放好墓碑，第 100 帧再放下主角。

```cpp
void ConfigureAlmanacDemo(SeedType type, IAlmanacDemo* demo) override
{
    if (type != SEED_GRAVEBUSTER || demo->GetVTableVersion() < 2) return;
    if (demo->AppendState("清理墓碑") < 0) return;
    if (!demo->SetMap(BACKGROUND_2_NIGHT, 4, 2, 850)) return;
    demo->AddGridItem(GRIDITEM_GRAVESTONE, 0, 0);
    demo->SetSubject(100);
}
```

`dy` 是相对行数，`dx` 是相对主角初始位置的水平像素。`y` 是相对目标格顶边的垂直像素，向下为正。省略 `delay` 时默认第 0 帧出场。同帧动作可读取排在它之前的对象。每次成功添加前的 `GetActorCount()` 就是该项编号，重播时仍可用同一编号查询新实例。

| 第 2 版配置入口 | 当前帧如何访问 |
| --- | --- |
| `AddGridItem(type, dy, dx, delay)` 将位置换算成格子。支持墓碑、坑、梯子、罐子、传送门等原版物品及 Mod 类型 | `GetGridItem(i)` |
| `AddProjectile(type, dy, dx, delay, y)` 默认 `y = 5`。可在初始化时调整速度和运动方式 | `GetProjectile(i)` |
| `AddCoin(type, dy, dx, delay, motion, y)` 和 `AddSeedPacket(seed, dy, dx, delay, y)`。后者是场上可捡的种子卡 | 两者都用 `GetCoin(i)` |
| `AddLawnMower(type, dy, delay, start)` 从该行起点出场。`start` 默认为 `false` | `GetLawnMower(i)` |
| `AddGameObject(type, dy, dx, delay, y)` 使用已注册的自定义场上对象 | `GetGameObject(i)` |
| `AddReanimation`、`AddParticleSystem` 和 `AddTrail` 均接收 `(type, dy, dx, delay, y)`。拖尾已加入首点，可在更新时继续添加 | `GetReanimation(i)`、`GetParticleSystem(i)`、`GetTrail(i)` |
| `AddAttachment(setup, dy, dx, delay, y, data)` 在回调 `(AttachmentID& id, IAlmanacDemoFrame* frame, int data)` 中用 `AttachReanim` 等函数填充新的附件组 | `GetAttachment(i)` |
| `AddIceTrail(dy, dx, duration, delay)` 从指定位置向右铺冰，持续帧数须为正 | 通过 `GetBoard()` 读取行状态 |
| `AddAction(delay, callback, data)` 每次播放到指定帧时执行一次 | 回调接收帧接口和 `data` |

除子弹外，表中的 `y` 默认都是 0。使用 `SetGridItemSetup`、`SetProjectileSetup`、`SetCoinSetup`、`SetLawnMowerSetup`、`SetGameObjectSetup`、`SetReanimationSetup`、`SetParticleSystemSetup` 或 `SetTrailSetup` 可在对应对象出场时初始化，参数顺序与 `SetPlantSetup` 相同。对象还未出场、已移除、编号错误或类型不匹配时，查询返回 `nullptr`。即使其他对象复用了原槽位，也不会被当成原来的对象。

## 按名称修改和扩展演示

第 3 版让不同 Mod 可以在同一状态里找到目标，调整出场时间并各自追加逻辑。下面的代码假设已经选好一个时长超过 90 帧的状态。把调用放在 `ConfigureAlmanacDemo` 内。

```cpp
void AddTarget(IAlmanacDemo* demo)
{
    if (!demo || demo->GetVTableVersion() < 3 || demo->GetDuration() <= 90) return;
    if (demo->FindActor("ExampleMod.Target") >= 0) return;
    if (!demo->AddZombie(ZOMBIE_NORMAL, 0, 320, 60)) return;
    if (!demo->SetActorName("ExampleMod.Target")) return;
    demo->AddUpdate([](IAlmanacDemoFrame* frame, int) {
        if (frame->GetFrame() != 90) return;
        int id = frame->FindActor("ExampleMod.Target");
        if (id >= 0 && frame->GetZombie(id)) frame->SetRange(320);
    });
}
```

- `GetState()`、`GetDuration()`、`GetActorCount()` 在配置和运行时都可用。配置时通过 `GetStateName(i)` 查看其他状态标题，无需切换。运行时 `frame->GetStateName()` 返回当前标题。
- 名称在当前状态内区分大小写。`SetActorName(name, index)` 立即复制名称，空名或其他对象已占用的名称会失败。省略编号时作用于最近成功添加的对象。`FindActor(name)` 找不到时返回 -1，不能直接把 -1 传入设置方法。
- `AlmanacDemoActorInfo info;` 配合 `GetActorInfo(index, info)` 可以在出场前查询种类、类型、偏移、延迟等配置。`mName` 由框架持有，需要保留时请在修改场景前复制。活着的实际对象仍用 `GetZombie`、`GetLawnMower` 等方法读取。
- `SetActorDelay(delay, index)` 调整出场帧，传送带主角须晚于拿卡帧出场。`SetDuration(frames)` 会拒绝让已有对象来不及出场的时长。两者失败时保留原配置。要延长或缩短已有状态，先检查返回值。
- `AddUpdate` 和 `AddDraw` 按追加顺序在对应主回调之后执行。每个绘制回调单独保存和还原绘图状态。`frame->SetAttachmentPosition(index, x, y)` 使用 Board 坐标，只移动 `AddAttachment` 创建的独立附件组，后续帧保持新位置。

完整的兼容写法见 [Mod.cpp](Mod.cpp) 的 `MyPlant` 和 `MyPlantEvent`。第 3 版按 `TestMower` 找到小推车，第 2 版保存添加时的编号。两者都在第 180 帧启动。

<a id="example-mower"></a>

### 让标记跟着小推车移动

[Mod.cpp](Mod.cpp) 中的 `MowerDemo` 扩展了「萤火虫与小推车」。`MyPlant` 给推车和启动动作分别取名 `TestMower` 和 `StartMower`。配置时用 `GetState`、`GetStateName`、`FindActor` 和 `GetActorInfo` 读取当前场景及动作的延迟。用 `SetActorDelay` 将 `MowerMarker` 安排在发车前 60 帧，用 `SetDuration` 将本例缩短到 500 帧。

第 120 帧，`CreateMarker` 在演示场地新建金币动画，交给独立附件组。第 180 帧，原有动作启动推车并留下可收集的加号。金币只用来标记推车。`AddUpdate` 追加的 `Follow` 逐帧获取推车，调用 `SetAttachmentPosition` 移动标记。`AddDraw` 追加的回调用 `DrawPolylineF` 绘制箭头。按空格暂停、按 `R` 重播或切换状态，都不会复用上次演示的对象指针。

## 地图和演示辅助

`SetMap` 立即复制 [LawnMapDefinition](ModInterface/Internal/LawnMapDefinition.h) 的数组。省略布局时沿用背景自带布局。底栏位于 800 × 600 逻辑画面的下部，从 y = 531 开始。下面的地图将镜头定位在右下区域，给底栏留出空间。

```cpp
void SetLargeDemo(IAlmanacDemo* d)
{
    LawnMapDefinition layout;
    layout.mColumns = 12;
    layout.mRows = 8;
    layout.mViewHeight = 440;
    layout.mCameraX = 235;
    layout.mCameraY = 360;
    if (!d->SetMap(BACKGROUND_1_DAY, 8, 6, 900, &layout)) return;
    for (int row = -1; row <= 1; ++row)
        d->AddZombie(ZOMBIE_PAIL, row, 218);
}
```

以下流程适用于樱桃炸弹。第 120 帧送出卡片，第 205 帧蹦极投放三只僵尸，第 465 帧拿起卡片，第 545 帧落种。演示指针不移动玩家的真实鼠标。

```cpp
void SetCherryDemo(IAlmanacDemo* d)
{
    if (!d->SetMap(BACKGROUND_1_DAY, 4, 2, 845)) return;
    if (!d->SetSubject(545) || !d->SetConveyor(120, 465)) return;
    for (int row = -1; row <= 1; ++row)
        d->AddZombie(ZOMBIE_NORMAL, row, 65, 205, false, true);
    d->SetUpdate([](IAlmanacDemoFrame* f, int) {
        if (f->GetPlant()) f->SetRange(115);
        else if (f->GetFrame() >= 690) f->SetRange(0);
    });
}
```

- `SetHint(text, line2, icon)` 显示一行或两行提示和可选图标。文字立即复制，图片由 Mod 持有并保持有效。传 `nullptr` 关闭提示。`SetMeter(value, max, label)` 显示进度，最大值为 0 时隐藏。`SetRange(radius)` 使用地图像素，传 0 关闭。
- `SetDraw(callback, data)` 允许在战场上方、控制栏下方绘制。绘制可能在暂停时反复执行，请将推进逻辑放入 `SetUpdate`。每个状态各有一个主更新和主绘制回调，有对应 Setup 接口的对象各有一个初始化回调。再次调用 `SetUpdate` 或 `SetDraw` 只替换对应主回调，第 3 版中通过 `AddUpdate` 或 `AddDraw` 追加的回调会保留。
- `GetPlant(i)`、`GetZombie(i)` 在类型不匹配、未出场、已被移除或编号无效时返回 `nullptr`。`GetBoard()` 和 `GetExtraClass()` 只用于当前演示。不要把配置器、帧接口或游戏对象指针保存到回调之外。

## 对正式关卡的影响

演示使用单独的场地、临时玩家、效果系统、地图、对象池和扩展数据。切换或重播会重建场景。部分预设缩短第一次等待，玉米投手展示首发黄油。演示不写入关卡存档或解锁进度，也不会接管原关卡的循环音效。

对象初始化、更新和绘制仍会执行作者的代码。第三方 Mod 自行写入的文件、全局变量和外部奖励无法自动回滚。用 `info->isAlmanacDemo()` 跳过这些副作用。它仅在演示的场地回调期间为真，图鉴读取配置时为假。
