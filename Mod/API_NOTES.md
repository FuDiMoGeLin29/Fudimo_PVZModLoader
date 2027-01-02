# Fudimo_PVZModLoader Mod 接口补充说明

本文件记录新增接口及对应的模板示例。示例代码里的 `registry` 是 `ModInit(IObjectRegistry* registry)` 传入的注册器。

新增对象统一使用 `RegisterNew` 前缀。更新旧源码时，把新增植物、子弹和界面的调用分别改成 `RegisterNewPlant`、`RegisterNewProjectile` 和 `RegisterNewUI`，其他对象见 [IObjectRegistry.h](ModInterface/IObjectRegistry.h)。事件、存档和附加数据仍用 `RegisterPlantEvent`、`RegisterPlantSave`、`RegisterPlantExtraClass` 等原名。此次改名保留了虚表顺序，已编译的 Mod DLL 无需为此重新编译。

跨 Mod 注册表、事件优先级、按键、玩家存档及升级方式见 [扩展接口](Extensions.md)。不需要 C++ 的对象、关卡、布阵和数值示例见 [数据包](../Examples/README.md)。

模组列表的图标和封面通过 [ModMetadata.xml](ModMetadata.xml) 的 `ModIcon`、`ModCover` 设置。两个可选导出函数与 INI 由同一份配置生成。详见[清单覆盖与 DLL 内嵌图片](../Fudimo_PVZModLoader_Launcher/ModMetadata.md#artwork)。小游戏选择界面的封面仍由关卡的 `mCoverImage` 设置。

<a id="lightning-relay"></a>
## 在「闪电接力」里改一颗豌豆

打开 [LightningPea.inl](LightningPea.inl)，试着把文件开头的 `MaxJumps` 从 3 改成 1。用 **Release | Win32** 编译 ModTemplete，更新 `mods/ModTemplete/` 中的 DLL、清单和资源，重新启动游戏，在小游戏的 Mod 页新开「闪电接力」。第一发原本能击中四只僵尸，修改后只击中两只。改回 3 就恢复默认玩法。

- [Mod.cpp](Mod.cpp) 的 `ModInit` 调用 `LightningPea::Register`。模板只新增一种子弹，所以使用当前 Mod 的子弹起始编号。稳定标识沿用 `TestProjectile`，关卡标识为 `LightningRelay`。
- `Game` 配置夜间草坪、四张卡和十波进攻。`StartLevel` 摆好射手和四只僵尸，续关时直接还原场上对象。
- `Shooter::GetFireProjectileType` 只在本关返回电豌豆，其他关卡返回 `(ProjectileType)-1`。这样既保留原版瞄准和发射动作，又不会影响其他 Mod 使用普通豌豆。
- `Bolt::GetProjectileDef` 设置首击伤害 40。`Chain::OnImpact` 记录已经命中的僵尸 ID，每次从上一个目标附近寻找最近的可攻击目标，最多再跳 `MaxJumps` 次。每跳距离上限 `JumpRange` 默认为 170 像素，每跳伤害 `JumpDamage` 默认为 35。`return true` 让原版完成首击和销毁，切勿对首个目标再调用一次 `TakeDamage`。
- `Game::Draw` 用命中点和关卡计时器绘制电弧。画面暂停时特效也暂停，读档时清理余光。闪电不占用新子弹槽。第一次接力时的音效位于 [sounds/fudimo_zap.wav](sounds/fudimo_zap.wav)，多颗子弹同时命中时限制播放频率。

<a id="api8"></a>
## 第 9 版注册表、事件、数据与资源包、依赖

详见[第 9 版扩展接口](Api9.md)。[ShotRules.inl](ShotRules.inl) 演示 `BindType`、类型化注册表、存档改名、`SubscribeEvent`、数据段校验与资源重载。完整模板依赖 `pvz:ModAPI>=9`，仅使用历史接口的 Mod 可保留对应的最低版本。

## 第 8 版戴夫教程与分段事件

[用法和可编译示例](EventStages.md) · [完整关卡](DaveLesson.inl) · [各阶段参数](ModInterface/Internal/EventStages.h)

- 在 `ModInit` 中用第 10 版 `IObjectRegistry::RegisterNewCrazyDaveDialog` 注册脚本。在关卡内用 `Board::StartCrazyDaveDialog` 启动，步骤进度随关卡保存。
- 要让豌豆射手完全使用自定义发射流程，在 `OnPlantStage` 的 `FireBegin` 返回 `true`。要保留原版音效和坐标，在 `FireBeforeProjectile` 自己生成子弹，再返回 `true`。返回 `false` 则继续后面的监听和原版处理。
- 新回调追加在对应接口末尾。使用它们时请声明 `pvz:ModAPI>=8`，并同步 SDK、导入库和加载器。原有事件的返回值含义不变。

<a id="api7"></a>
## 第 7 版接口迁移

同步模板里的 `ModInterface` 目录并重新编译。下表中 `info` 来自 `registry->getIModInformation()`，`music` 来自 `app->mMusic`。使用前检查指针，播放和停止请在游戏主线程执行。

| 旧写法 | 新写法 |
| --- | --- |
| `resource->GetMemory64()` | 用 `auto api = info->getIMemory64Api()` 取得入口，再用 `api ? api->GetMemory64() : nullptr` 取得本 Mod 的块接口。详见[可选扩展和回退](Extensions.md#memory64)。 |
| `resource->LoadNewMusic(path)` | 在 `ModInit` 中用 `registry->RegisterNewMusic(path)` 取得 `MusicTune`，关卡自动播放可直接赋给 `mMusicTune`。 |
| `resource->PlayNewMusic(tune, loop)` | 注册时传入循环选项，播放时调用 `music->PlayMusic(tune)`。需要切换循环与单次时，按两种设置分别注册。见[音乐测试](MusicTest.inl)。 |
| `resource->StopNewMusic(tune)` | `if (music->mCurMusicTune == tune) music->StopAllMusic();` |
| `resource->GetMusicFile(tune)` | 当前曲目可用 `music->mCurMusicTune == tune ? music->mCurMusicFileMain : MUSIC_FILE_NONE`。框架不再提供查询任意未播放曲目文件编号的接口。 |
| `resource->PlayNewSound(id)` | `if (id >= 0) app->PlaySample(id);`。运行时补载仍用 `resource->LoadNewSound(path)`。 |
| `RegisterNamedMusic(id, path, loop, offset)` | `RegisterNewMusic(path, loop, offset, id)` |
| `RegisterNamedSound(id, path, soundId)` | `RegisterNewSound(path, soundId, id)` |
| `RegisterNamedFoley(id, params)` | `RegisterNewFoley(params, id)` |

[类型查询](TypeAndState.md#查询实际编号)统一使用表名。`ExtraClass` 和 `Save` 中，按类型的 `MiniGame`、`ZenGarden`、`AwardScreen` 入口分别改用 `GameMode`、`Garden`、`Award`。发射器实例用 `ParticleEmitter`，例如 `IParticleEmitterSave`。关卡自己的 `IMiniGameSave` 保留，按类型保存用 `IGameModeSave`。这些改名不会改变已有存档的类型键。

## 导出 Visual Studio 项目模板

VS 导出向导会跳过 `.lib` 文件。工程用 `Fudimo_PVZModLoader.lib.in` 携带导入库，新项目链接前会将它复制为 `$(IntDir)Fudimo_PVZModLoader.lib`。保留 `.lib.in` 即可再次导出，无需把它复制到游戏目录。

更新 SDK 时，把配套的 `Fudimo_PVZModLoader.lib` 放在 `.vcxproj` 旁，重新生成 Win32 工程后再导出。工程会优先使用这份库并同步更新模板副本。旧模板遇到 LNK1104 时，也可以把配套的 `.lib` 直接放在 `.vcxproj` 旁重新生成。

## 1. 新增动画（Reanimation）

`INewReanimation` 和 `IReanimationEvent` 提供以下两个绘制回调。

```cpp
class MyReanimation : public INewReanimation
{
public:
    ReanimationParams GetReanimationParams() override
    {
        return { (ReanimationType)gNewReanimationStartType, "reanim\\my.reanim", 0 };
    }
    // 绘制前回调：直接改 theColorOverride 的字段即可
    void OverrideColor(Reanimation* theReanim, IExtraClass* theExtraClass, ColorOverrider& theColor) override
    {
        theColor.mColorOverride = Sexy::Color(255, 200, 200);
        theColor.mFilterEffect = FILTER_EFFECT_WASHED_OUT;
    }
    // 绘制前回调：theMatrix 是叠加矩阵，可做缩放/位移
    void OverrideMatrix(Reanimation* theReanim, IExtraClass* theExtraClass, Sexy::SexyTransform2D& theMatrix) override
    {
        // theMatrix.Scale(...) / theMatrix.Translate(...)
    }
};
```

> 新增背景需要 IObjectRegistry 第 6 版和 IModInformation 第 2 版。更新加载器后，请使用同一版头文件重新编译 Mod。旧版资源和额外类的独立导出已移除。

## 2. 界面、音效、音乐和关卡资源

新接口需要 `IObjectRegistry` 版本 7。建议同时包含 `ModInterface/ModInterfaceIncludes.h` 和 `PVZ/PVZ.h`。在 `ModInit` 中注册界面工厂、音效和曲目，再注册引用它们的背景和关卡。完整示例见 [UIAudio.inl](UIAudio.inl)。

### 给原版界面添加控件

主菜单可使用两个独立的挂载点。底层 `GameSelector` 在原版菜单按钮和草叶动画下方。前景层 `GameSelectorOverlay` 在草叶上方，适合菜单底部的「试听」按钮。两层都支持点击，重叠时上层控件先接收鼠标。只需要一个按钮时，保留对应的那次注册即可。

```cpp
class MenuButton : public IUIExtension, public Sexy::ButtonListener
{
public:
    Sexy::Widget* CreateWidget(const UIScreenContext& screen) override
    {
        bool front = screen.mType == UIScreen::GameSelectorOverlay;
        auto button = MakeButton(front ? 2 : 1, this, front ? "前景" : "底层");
        if (button)
            button->Resize(front ? 220 : 120, front ? 550 : 210, 117, 46);
        return button;
    }

    void ButtonDepress(int id) override
    {
        // 1 对应底层，2 对应前景层。
    }
};

bool RegisterMenu(IObjectRegistry* registry)
{
    static MenuButton factory;
    return registry->GetVTableVersion() >= 7 &&
        registry->RegisterNewUI(UIScreen::GameSelector, &factory) &&
        registry->RegisterNewUI(UIScreen::GameSelectorOverlay, &factory);
}
```

原版石头按钮的宽度按左右两端和完整的中段贴图拼接。1051 默认贴图宽度为 `36 + 46 × n + 35`，高度为 46。例如一块中段使用 117 × 46，两块中段使用 163 × 46。上面的前景坐标和模板「试听」共用位置，一起使用时请错开。

`RegisterNewUI` 可为同一界面注册多个工厂。工厂由 Mod 持有，到游戏退出前一直有效。每个工厂每次收到 `CreateWidget` 时都应新建一个未挂接的控件，也可以返回 `nullptr` 跳过。可返回原版按钮或派生自 `Sexy::Widget` 的自定义面板，面板内部控件由面板管理。建议给每个按钮实现独立的监听器，或用不同的 ID 分发事件。

框架把返回的控件加入当前界面，使用原版的更新、绘制和鼠标处理。坐标相对 `screen.mHost`，单位是游戏逻辑像素。控件离开界面时会收到一次 `OnRemoved`，可在此清除保存的指针。框架通过 `SafeDeleteWidget` 延迟释放控件，Mod 不要再次添加、移除或释放。回调参数本身只在回调内有效，多个对话框可同时存在，需要按 `mHost` 区分。

| 目标 | `UIScreen` 枚举成员 |
| --- | --- |
| 启动、主菜单、战场、选卡 | `TitleScreen`、`GameSelector`、`Board`、`SeedChooserScreen` |
| 小游戏、解谜、生存、奖励、制作人员 | `ChallengeScreen`、`AwardScreen`、`CreditScreen` |
| 图鉴、商店、模仿者 | `AlmanacDialog`、`StoreScreen`、`ImitaterDialog` |
| 设置、用户、创建用户、继续游戏、失败 | `NewOptionsDialog`、`UserDialog`、`NewUserDialog`、`ContinueDialog`、`GameOverDialog` |
| 通用对话框 | `Dialog`、`LawnDialog` |
| 独立覆盖层 | `GameSelectorOverlay`、`CreditsOverlay`、`StoreScreenOverlay` |

`Any` 匹配上表除独立覆盖层外的界面。`AllDialogs` 匹配所有已识别的对话框，可按 `mDialogId` 再筛选。普通界面的 `mDialog` 为 `nullptr`，`mDialogId` 为 -1。小游戏、解谜和生存共用 `ChallengeScreen`，切换同一控件的分页不会重新创建扩展。

### 2.1 普通音效与 Foley

```cpp
static int bark1 = -1, bark2 = -1;
static FoleyType bark = FOLEY_NONE;

bool RegisterSounds(IObjectRegistry* registry)
{
    if (!registry->RegisterNewSound("sounds\\bark1.ogg", bark1) ||
        !registry->RegisterNewSound("sounds\\bark2.ogg", bark2))
        return false;

    FoleyParams params = {};
    params.mSfxID[0] = &bark1;
    params.mSfxID[1] = &bark2;
    params.mPitchRange = 1.5f;
    params.mFoleyFlags = 1u << FOLEYFLAGS_DONT_REPEAT;
    bark = registry->RegisterNewFoley(params);
    return bark != FOLEY_NONE;
}
```

- 普通音效可直接用 `if (bark1 >= 0) app->PlaySample(bark1);` 播放。音效编号在加载完成后回填，文件缺失、设备不可用或分配失败时保持 -1。注册时传入的编号变量必须长期有效。相同 Mod 的同名音效共享一个槽，扩展名可省略，建议使用 WAV 或 OGG。
- 原版管理器保留 0～255 号音效。从 256 起按需分配，每页存放 256 个音效源。注册、运行时加载和直接调用原版 `LoadSound` 都可以取得扩展编号。实际容量受 32 位进程内存、音效文件大小和设备资源限制。原版同时播放的通道数仍为 32。
- 编号请用 `int` 保存。用 `GetFreeSoundId()` 申请空位，用 `GetNumSounds()` 查询已占用数量。释放后会留下空位，数量不能用作下一个编号。使用 `PlaySample`、`GetSoundInstance`、`SetBaseVolume`、`SetBasePan` 访问音效。原版对象里的 `mSourceSounds` 等数组只有 256 项，切勿用扩展编号直接下标访问。
- 原版 `ReleaseSound`、`ReleaseSounds` 或按编号覆盖会使原先注册的编号变量回到 -1。用同一个 Mod 的 `LoadNewSound` 重新加载后，框架会更新编号及关联的 Foley。使用 `LoadNewSound` 返回值自行保存的副本需要手动更新。
- Foley 定义按值复制，`mFoleyType` 自动分配。`mSfxID` 连续填写最多 10 个长期有效的编号地址。不可用的变体会被过滤，只剩一个变体时允许连续选中它。原版每个类型保留 8 个实例位，类型表与实例区根据注册数量扩展。
- 使用 `app->PlayFoley(bark)` 随机播放，`app->PlayFoleyPitch(bark, 1.0f)` 指定变调，`app->mSoundSystem->IsFoleyPlaying(bark)` 查询，`app->mSoundSystem->StopFoley(bark)` 停止。标志枚举表示位序号，用 `1u << FOLEYFLAGS_LOOP`、`1u << FOLEYFLAGS_ONE_AT_A_TIME`、`1u << FOLEYFLAGS_MUTE_ON_PAUSE`、`1u << FOLEYFLAGS_USES_MUSIC_VOLUME` 或 `1u << FOLEYFLAGS_DONT_REPEAT` 按位组合。

### 2.2 关卡音乐

启用 ModTemplete 后，进入「小游戏」的 Mod 页，选择「音乐测试」。[UIAudio.inl](UIAudio.inl) 为 `music/fudimo_marimba.ogg` 注册循环和单次两个曲目，[MusicTest.inl](MusicTest.inl) 通过 `mMusicTune` 让原版进入关卡时自动播放。「守住左三列」共用循环曲目。

这关没有选卡和出怪。按 **1** 从头循环，按 **2** 从头播放一次，按 **3** 停止，数字小键盘也可以使用。暂停和恢复沿用原版菜单，按 **回车** 完成关卡。屏幕中间显示当前状态和本次启动的两个编号。若显示「曲目未播放」，请检查 `mods/ModTemplete/music/fudimo_marimba.ogg` 是否存在，再查看加载器日志。加载失败时依然可以按回车结束。

暂停后恢复会从原位置继续播放。退出这关再读档时，`IMiniGameSave` 只保存试听模式。第 6 版及以上加载器会按曲目恢复可用的播放位置。没有位置记录时，确认继续后按保存的模式从头试听。已停止或播完的曲目保持静音。

```cpp
static MusicTune tune = MUSIC_TUNE_NONE;

// 在 ModInit 里登记，保存到 Mod 的成员或静态变量。
tune = registry->RegisterNewMusic("music\\fudimo_marimba.ogg", true, 0);

// 在 GetLevelSettings 或 GetBackgroundSettings 中使用本次注册的编号。
settings.mMusicTune = tune;

// 加载完成后，事件中也可以主动切歌。
if (tune != MUSIC_TUNE_NONE)
    app->mMusic->MakeSureMusicIsPlaying(tune);
```

`MusicTune` 是曲目编号，`MusicFile` 是文件编号。第 7 版中，同一 Mod 同一路径的曲目即使循环方式或起始偏移不同，也共用一个 `MusicFile`。关卡和 `Music::PlayMusic`、`Music::MakeSureMusicIsPlaying` 接收 `MusicTune`。两者都按本次启动分配，不能跨启动写死。注册失败返回 `MUSIC_TUNE_NONE`。注册成功只代表分配了编号，实际加载发生在原版完成加载时。关卡指定的音乐优先，-1 时继承背景，资源缺失时交回游戏按关卡选曲。

参数依次为文件名、是否循环、起始偏移和可选的本地标识。传入标识后可按名称查询并在文件更名时保持[存档兼容](TypeAndState.md#新增音乐与续关)。OGG、WAV、MP3 走原版流式播放，偏移以解码后的字节计，默认从头播放。MO3 模块用低 16 位表示段序号，高 16 位表示段内行号。切歌、暂停、恢复、音乐音量与停止都通过原版 `Music` 对象处理。新增曲目使用一条主音轨，鼓点与镲片分轨留空。

`Music::PlayMusic(tune)` 从指定曲目的默认位置开始播放。只想在切歌时播放，可用 `Music::MakeSureMusicIsPlaying(tune)`。在游戏主线程检查 `music->mCurMusicTune == tune` 后，可读取 `music->mCurMusicFileMain` 或调用 `music->StopAllMusic()`。先检查可以避免停止已经切换的菜单音乐。

[IModResource](ModInterface/IModResource.h) 第 4 版只保留普通音效补载。游戏加载完成后，在主线程用 `info->getIModResource()->LoadNewSound(filename)` 取得音效编号，失败返回 -1。播放请使用 `app->PlaySample(id)`。旧版资源接口的虚表已变，使用已移除方法的 Mod 必须迁移并重新编译。

### 2.2.1 文件夹资源和高地防线

1051 按实际请求的文件名先查已挂载的 PAK。查包未命中时，仅从发起请求的 Mod 目录和游戏根目录依次查找，保留完整的相对路径。以 `aaa\\bbb\\c.png` 为例，依次尝试 `mods/当前Mod/aaa/bbb/c.png` 和 `aaa/bbb/c.png`，不搜索其他 Mod 的文件夹。延迟加载的清单资源在解析时记录所属目录，以免不同 Mod 的同名图片共享缓存。清单中的路径是相对于 Mod 根目录的路径，建议用独立的文件名和资源 ID。

将构建产物中的 images、music 和 properties 子目录与 ModTemplete.dll 放在一起，保留原有 main.pak。LoadingImages 包含包内的 IMAGE_XIAOHUI 和文件夹中的 IMAGE_FUDIMO_TERRACES，后者对应 images/fudimo_terraces.png。

「高地防线」使用 IMAGE_FUDIMO_HIGH_GROUND（images/fudimo_high_ground.png，1400×600），9 列 6 行，每格 80×85。完整底图在 `DrawMapBackdrop` 中绘制，成功时返回 true 跳过默认底图。图片尚未加载或尺寸不符时，用原版 background1.jpg 分段绘制同一布局。两张图均不可用时返回 false，沿用默认选图流程。需要保留底图的局部装饰仍在 `DrawMap` 中绘制。

只启用模板时，「高地防线」在第二个 Mod 页第 5 格。前四行的第 5–9 列是高地，使用原版 GRIDSQUARE_HIGH_GROUND 和 30 像素高度。开局看第 2 行的低处豌豆撞到台阶，第 3 行的台上豌豆和第 5 行的平地豌豆正常命中。第 2 行僵尸走下台阶后可以被击中。续关不重复放置开局单位。

### 2.2.2 直接调用原版资源函数

在游戏图像系统就绪后，可以从已登记的 Mod DLL 直接调用原版函数。传入相对路径即可。下面两行展示路径写法，实际使用时按需加载，避免每帧重复创建图片。

```cpp
auto image = theApp->GetImage("images\\111.png", true);
auto nested = theApp->GetImage("aaa\\bbb\\c.png", true);
```

1051 加载器根据调用者地址识别当前 Mod。原版的 `GetImage`、`GetSharedImage`、`SetSharedImage`、`ImageLib::GetImage`、`ReadBufferFromFile`、`ParseResourcesFile`、两个 `LoadSound` 重载和 `LoadMusic` 都会传递资源归属。原版 `p_fopen` 的只读请求也支持目录回退。

PAK 索引由游戏和各个 Mod 共享，包内同名文件沿用游戏的挂载结果。只有查包失败才依次查当前 Mod 目录、游戏目录。共享图片和音效的文件名缓存按 Mod 区分。原版资源 ID 仍然全局共享。

自动识别依赖返回地址位于已登记的 Mod DLL 内。其他 DLL 代为调用、编译器消除调用栈帧或跨线程转发时无法保证识别。直接使用 CRT 的 `fopen` 或 Win32 的 `CreateFile` 会按各自的原有规则打开文件。

### 2.3 场景背景

在 `ModInit` 中注册背景，随后用返回的类型注册关卡。示例中的图片路径相对于 Mod DLL 所在目录。

```cpp
class MeadowBackground : public INewBackground
{
public:
    Sexy::Image* mImage = nullptr;
    const char* GetTypeId() override { return "Meadow"; }
    Sexy::Image* GetImage() override { return mImage; }
    void GetBackgroundSettings(BackgroundSettings& s) override
    {
        s.mTerrain = BACKGROUND_2_NIGHT;
        s.mGraveStones = 1;
        s.mStartingSun = 150;
    }
};

class MeadowGame : public INewMiniGame
{
public:
    int mBackground = -1;
    MiniGameDefinition GetMiniGameDefinition() override
    {
        MiniGameDefinition d;
        d.mName = "草地测试";
        d.mBackground = mBackground;
        return d;
    }
};

bool RegisterMeadow(IObjectRegistry* registry)
{
    if (registry->GetVTableVersion() < 6) return false;
    auto info = registry->getIModInformation();
    if (info->GetVTableVersion() < 2) return false;

    static MeadowBackground meadow;
    registry->RegisterNewImageFromFilename("images\\meadow.jpg", meadow.mImage);
    int type = registry->RegisterNewBackground(&meadow);
    if (type < 0) return false;

    static MeadowGame game;
    game.mBackground = type;
    return registry->RegisterNewMiniGame(&game) >= 0;
}
```

- `BackgroundType` 从原版最后一个背景之后连续分配。调用 `info->getNewBackgroundStartType()` 获取本 Mod 的起始编号，或用 `info->getNewBackgroundStartType("OtherMod")` 查询已加载的其他 Mod。运行中可将注册结果转为 `BackgroundType` 赋给 `Board::mBackground`。
- 背景对象和接收图片的变量须保持有效。绘制时才调用 `GetImage()`，返回空指针时使用所选地形的原版底图。默认偏移为 (-220, 0)，可重写 `GetOffsetX()` 和 `GetOffsetY()`。第 1 版背景仍按白天草地处理。
- 第 2 版 `INewBackground` 的 `GetBackgroundSettings` 在注册时调用一次。`mTerrain` 可以选用 `BACKGROUND_1_DAY` 至 `BACKGROUND_6_BOSS` 六种地形。夜间屋顶不自动开启僵王战。地图未指定的行高、水行与斜坡沿用所选地形，实际背景编号保持为注册时的返回值。
- 可设置 `mGraveStones`、`mFog`、`mSuperMowerMode` 开关，以及 `mStartingSun`、`mMusicTune`、`mSunCountDown`、`mFogBlownCountDown` 和 `mRiseFromGraveCounter`。默认值 -1 表示沿用原版，开关取 0 或 1。关卡中显式填写的同名属性优先。`mFlags` 允许禁用自然阳光和初始小推车，与关卡标志按位合并。
- 地形在开局时建立。进行中直接改 `Board::mBackground` 不会重建地形数组或场上对象。
- `GetTypeId()` 在本 Mod 的背景中保持唯一且固定，最多 509 字节。存档用 Mod ID 和这个标识重新定位背景。没有指定时使用本 Mod 内的注册顺序。仅使用新增背景时写入 TID2 类型表，旧档仍可读取。
- 传入现成图片的 `RegisterNewBackground(image, x)` 仍可用。在 `ModInit` 中调用时占用一个正式编号，初始化结束后调用只产生本次运行的临时背景，续关时回到关卡定义的背景。

### 2.4 背景地图和关卡地图

`INewBackground` 和 `INewMiniGame` 共用 `LawnMapDefinition`。两个接口的地图回调均从第 3 版开始。关卡返回 true 时，以关卡的整套地图为准。未设置关卡地图时继承背景地图。两边都未设置时使用原版场地。

```cpp
void GetBackgroundSettings(BackgroundSettings& s) override
{
    s.mTerrain = BACKGROUND_CUSTOM;
    s.mIsNight = true;
    s.mHasRoof = false;
}

bool GetMapDefinition(LawnMapDefinition& d) override
{
    static const PlantRowType rows[] = {
        PLANTROW_NORMAL, PLANTROW_POOL, PLANTROW_NORMAL, PLANTROW_POOL, PLANTROW_NORMAL
    };
    d.mRows = _countof(rows);
    d.mPlantRows = rows;
    return true;
}
```

自定义地形的水路取自实际地图，水面由 `DrawMap` 绘制。背景地图被覆盖时，背景的地表绘制也会停用。昼夜、屋顶、墓碑等属性独立于地图，关卡显式设置的同名参数优先。修改不兼容的尺寸或格子布局时递增地图的 `mVersion`。

### 2.4.1 每格高度与斜坡

「层峦草坪」使用 16×8 格、10 波和方向键镜头。前三行分别从地面、24 像素和 48 像素平台开火，在第 4、7、10 列遇到下一层。最高平台为 72 像素。第 4、5 行使用连续坡面，分别放置卷心菜投手和豌豆射手。第 6、7 行有两处独立突起，右侧平台本身有坡。第 8 行只跟随整列的公共坡面。

`mElevation` 控制整列共享的坡面。单格左端在此基础上增加 `mGroundHeight`，右端增加 `mGroundHeight + mSlopeHeight`。两项以像素为单位，分别接受 −65536 到 65536。正值向上，负值向下，层数无需预先声明。普通格用 `GRIDSQUARE_GRASS`，沿用原版 `GRIDSQUARE_HIGH_GROUND` 且未指定高度时默认升高 30 像素。

```cpp
bool GetMapDefinition(LawnMapDefinition& d) override
{
    static MiniGameTile tiles[5 * 9] = {};
    // 第二行第 3 列直接升到 30，第 4 列从 30 爬到 60，第 5 列接平，再升到 90。
    tiles[9 + 2].mGroundHeight = 30;
    tiles[9 + 3].mGroundHeight = 30;
    tiles[9 + 3].mSlopeHeight = 30;
    tiles[9 + 4].mGroundHeight = 60;
    tiles[9 + 5].mGroundHeight = 90;
    d.mTiles = tiles;
    return true;
}
```

- `GetCell` 的 `mY` 和 `mRightY` 是格子自身左右端的世界纵坐标。`GetRowY` 在格内线性插值，边界上取右侧格子。绘制台阶时需要分别读左右两格。重叠部分优先选中前排，垂直断面不接受种植。
- 豌豆、冰豌豆、火豌豆、孢子和星星遇到高于发射平台的上升断面时进入原版撞击流程。连续坡面沿用原版离地距离判定，追踪、反向及抛物线运动不走这个断面判断。僵尸按脚下高度逐帧移动，推车、投掷物和弹影使用同一坡面。
- `SetTile` 能在局中修改高度。整张 PNG 不会随修改重绘。动态关卡应当用 `DrawMap` 读取格子绘制地表。「层峦草坪」的静态背景按 `TerraceTerrain.inl` 的坐标预先生成。
- 使用新版地图需用第 4 版 `INewBackground` 和 `INewMiniGame` 头文件重新编译相应的 Mod。第 3 版的格子数组步长较小，加载器会拒绝注册旧版的自定义地图。关卡未使用独立高度时仍走原版单层高地逻辑。修改已有地图的布局时递增 `mVersion`。

### 2.5 GridItem / LawnMower / Coin 额外类

在 ModInit 内注册额外数据。事件和存档回调直接接收 IExtraClass，也可以通过 Mod 信息接口获取。

```cpp
#include "ModInterface/ModInterfaceIncludes.h"

static IExtraClass* gObjects = nullptr;

MOD_API bool ModInit(IObjectRegistry* registry)
{
    gObjects = registry->getIModInformation()->getIExtraClass();
    registry->RegisterGridItemExtraClass(sizeof(MyGridItemData)); // 每个场地物品一份
    registry->RegisterLawnMowerExtraClass(sizeof(MyMowerData));    // 每台小推车一份
    return true;
}
```

使用（在能拿到对象的回调/钩子里）：

```cpp
MyGridItemData* data = (MyGridItemData*)gObjects->getGridItemExtraClassPointer(theGridItem);
MyMowerData* mower = (MyMowerData*)gObjects->getLawnMowerExtraClassPointer(theLawnMower);
```

- 存储按 Board 分配：Board 创建时按 `mGridItems`/`mLawnMowers` 的槽位数量分配，Board 销毁时释放；**不要跨关卡缓存指针**。
- 对象索引来自 `DataArrayGetID(obj) & 0xFFFF`，与植物/子弹额外类的布局一致（stride = 所有 Mod 注册大小之和）。

事件（可选，每种对象每个 Mod 注册一个）：

```cpp
class MyGridItemEvent : public IGridItemEvent
{
public:
    int getGridItemType() override { return GRIDITEM_RAKE; } // -1 = 全部类型
    void Update(GridItem* theItem, IExtraClass* theExtraClass) override {}
    void Draw(GridItem* theItem, IExtraClass* theExtraClass, Sexy::Graphics* g) override {}
    void Die(GridItem* theItem, IExtraClass* theExtraClass) override {}
};
registry->RegisterGridItemEvent(new MyGridItemEvent());
registry->RegisterLawnMowerEvent(new MyLawnMowerEvent());
```

- 新小推车在原版初始化后收到 `Initialize`，随后可处理 Update、Draw、StartMower 和 Die。小推车的原版绘制仍会执行。
- GridItem 的 Draw 回调画在原版贴图**下面**；需要画在上层时请在回调里用独立图形状态并在原版之后自行重复绘制。

Coin 同样支持额外类 / 事件 / 存档：

```cpp
registry->RegisterCoinExtraClass(sizeof(MyCoinData));
registry->RegisterCoinEvent(new MyCoinEvent()); // getCoinType() 返回 CoinType，-1 = 全部
registry->RegisterCoinSave(new MyCoinSave());
```

- 新版 `INewCoin`（虚表版本 3）在原有方法末尾增加了三个虚函数。已编译的旧版 Mod 仍在 `Collect` 后立即移除物品。使用新头文件重新编译时，建议将奖励逻辑移到 `ScoreCoin`。
- `Collect` 在拾取时调用一次，`mCollectX/Y` 记录起点。大地图会先转换成屏幕坐标，后续飞行不跟随镜头。
- `GetCollectTarget(Coin*, IExtraClass*, float& theX, float& theY)` 每帧返回目标位置，对应 800×600 画面中的 `mPosX/Y`。默认目标为起点，原版阳光槽为 (15, 0)。
- `UpdateCollected(Coin*, IExtraClass*, float theTargetX, float theTargetY)` 每帧返回是否到达。默认每帧走剩余距离的 1/21，距离小于 8 像素时结算。可重写该函数，用从 1 开始的 `mDisappearCounter` 控制轨迹和 `mScale`。自定义 `Draw` 需应用该缩放。
- `ScoreCoin(Coin*, IExtraClass*)` 在到达或原版过关提前结算时调用一次。此时已执行 `Die`，仍可读取物品和场地。单独调用 `Die` 只移除物品。
- Coin 存档点在 `SyncDataArray<Coin>` 之后（0x481A2D），与 GridItem/LawnMower 相同的 `'OBJ1'` 块格式。

存档（可选，每 Mod 每种对象一个）：

```cpp
class MyGridItemSave : public IGridItemSave
{
public:
    void SavingData(uint8_t*& data, int& size, GridItem* item, IExtraClass* extra) override;
    void SavingDataFree(uint8_t* data) override;
    void ReadingData(uint8_t* data, int size, GridItem* item, IExtraClass* extra) override;
};
registry->RegisterGridItemSave(new MyGridItemSave());
registry->RegisterLawnMowerSave(new MyLawnMowerSave());
```

- 四类对象在各自的原版数组后按需写入类型表（TYP1）和额外数据（OBJ1）。缺少可选块时保持下一项的读取位置。类型按 Mod ID 和注册偏移换算，读档时也会更新僵尸波次与允许列表。缺失仍在使用的类型会导致读档失败。
- 读档时按当前注册的大小校验：大小不匹配的条目会被跳过（仍会消费字节），未知 Mod 的条目被丢弃。

### 2.6 新增小游戏关卡

在 `ModInit` 中先注册关卡使用的背景、植物和僵尸，再调用 `registry->RegisterNewMiniGame(INewMiniGame*)`。只需配置参数的关卡实现 `GetMiniGameDefinition()` 即可，其他虚函数按需重写。成功返回本次加载分配的 `GameMode`，失败返回 `-1`。注册表已移除两个旧虚函数，使用旧版头文件的 Mod 需要重新编译。

```cpp
class MyLevel : public INewMiniGame
{
public:
	const char* GetLevelId() override { return "ThreeColumns"; }
	MiniGameDefinition GetMiniGameDefinition() override
	{
		static const int aPool[] = { ZOMBIE_NORMAL, ZOMBIE_TRAFFIC_CONE };
		MiniGameDefinition aDef;
		aDef.mName = "三列防守";
		aDef.mZombieTypes = aPool;
		aDef.mZombieTypeCount = 2;
		aDef.mStartingSun = 300;
		aDef.mWaveCount = 10;
		return aDef;
	}
	void GetLevelSettings(MiniGameSettings& s) override
	{
		s.mFirstWaveDelay = 800;
		s.mWavesPerFlag = 5;
	}
	void PickZombieWave(Board*, int theWave, MiniGameWave& aWave) override
	{
		if (theWave == 9)
		{
			aWave.Clear();
			aWave.Add(ZOMBIE_FLAG);
			aWave.Add(ZOMBIE_TRAFFIC_CONE, 6);
		}
	}
	bool CanPlantAt(Board*, int x, int, SeedType) override { return x < 3; }
};

// 在 ModInit 中注册，实例在关卡运行期间必须有效。
// static MyLevel aLevel;
// int aMode = registry->RegisterNewMiniGame(&aLevel);
```

#### 关卡定义与设置

| 设置 | 用法 |
|---|---|
| 名称和封面 | `mName` 必填。自定义封面 `mCoverImage` 会缩放到原版缩略图区域，图片不可用时显示 `mIconIndex` 对应的图标。 |
| 位置 | `mUseCustomPlacement = 1` 后用 `mPage/mRow/mCol`，均从 0 开始，每页 4 行 5 列。空缺和冲突的位置自动分配。 |
| 模式和地形 | 新关卡直接使用注册返回的 `GameMode`。`mTemplateMode` 仅保留 MG01 存档兼容性，旧 Mod 应显式配置所需玩法。未指定地形时默认使用白天草地。 |
| 卡槽 | `mConveyorBelt` 取 -1、0、1，分别为继承、普通卡槽、传送带。`mSeedTypes/mSeedCount` 用于预设卡组或循环发卡。超过 10 槽自动分页。主动选卡不能同时指定固定卡组或开启传送带。 |
| 出怪 | `mZombieTypes/mZombieTypeCount` 指定候选池，`mWaveCount` 取 0 沿用通用波数或 1 到 100。每波上限 50。新僵尸使用注册后的类型编号，原版生成但不在池中的类型会替换为池中的类型。 |
| 阳光和规则 | `mStartingSun` 为 -1 或 0 到 9990。`mFlags` 可组合 `MINIGAME_NO_SUN`、`MINIGAME_NO_MOWERS`、`MINIGAME_MANUAL_SPAWN`。手动出怪必须实现关卡回调，自行生成僵尸和判定胜负。 |

`GetLevelSettings` 在注册时调用，字段默认 -1 表示继承，开关用 0 或 1。计时单位是游戏更新次数。

- 用 `mSeedSlots/mChooseSeeds` 设置选卡，用 `mConveyorBeltCounter/mConveyorDelay/mLastConveyorSeedType` 设置初始发卡倒计时、间隔和前一张卡。
- [多页卡槽](Extensions.md#多页卡槽)支持自由选卡、固定卡组和传送带。每页 10 槽，未显示页的冷却照常更新。
- 用 `mFirstWaveDelay/mWaveInterval/mWavesPerFlag` 设置首波、后续波次和旗帜间隔。间隔须为正数。旗帜提示等原版流程仍可能增加等待时间。
- 用 `mSunCountDown/mNumSunsFallen/mMaxSunPlants` 设置阳光进度。用 `mShowShovel/mShowBowlingLine/mGraveStones/mFog` 设置场地。`mMusicTune` 支持原版曲目 1 到 13 和 `RegisterNewMusic` 返回的曲目。
- 用 `mChallengeState/mChallengeStateCounter/mChallengeScore/mSurvivalStage` 设置挑战状态。老虎机、砸罐子、雨天等专属字段仅适用于对应玩法。计时、随机种子、彩蛋模式等见 `INewMiniGame.h`。专属对象需要由玩法自行初始化。

#### 自定义胜负和通关奖励

在 `INewMiniGame::Update` 中返回 `MINIGAME_WIN` 即可触发原版清场和奖励。首次通关掉落奖杯，已通关时掉落钱袋。点击奖励后由游戏发放钻石或金币、回收推车并淡出，结算后调用 `EndLevel(theBoard, true)`。自定义地图的奖励落在当前视口内。

- 判定胜负后不再调用本局的 `Update`。失败返回 `MINIGAME_LOSE`，不发通关奖励。
- 不要自行设置 `mLevelComplete` 或提前写通关记录。前者会直接跳过拾取流程，后者会使首次奖励变成钱袋。
- 自行调用了 `theBoard->mChallenge->SpawnLevelAward(x, y)` 时，框架不会再生成一份奖励。普通波次关卡可以保持 `MINIGAME_PLAYING`，由原版在最后一只僵尸死亡时判定。

#### 延迟加载的封面

在 `ModInit` 中调用 `registry->RegisterNewImageFromFilename("images\\cover.jpg", gCover);`，使用全局或静态的 `Sexy::Image* gCover = nullptr;` 保存结果。游戏加载图片后才会给这个变量赋值。

在 `GetMiniGameDefinition()` 内每次执行 `def.mCoverImage = gCover;`。注册时封面为空，框架会在打开该页时再次调用此函数。它按 `GetLevelId()`（未指定时用 `mName`）核对关卡，只读取封面，其他设置仍以注册时为准。避免在这个函数中注册资源或创建关卡对象。

#### 运行顺序

1. `Initialize` 在选好背景后、生成波次前执行。每波先让原版选怪，再调用 `PickZombieWave`。波次从 0 开始，调用 `Clear` 和 `Add` 可重排，越界添加返回 false。
2. `InitLevel` 在原版 Challenge 初始化后执行，可以设置预置植物、格子和挑战专用数据。原版启动时会重新写入部分字段，所以框架在 `StartLevel` 回调前再次应用显式设置。每次重开都应重置 Mod 自身计时。
3. `OnWave` 在实际出波时调用。`PickConveyorSeed` 可修改下一张卡和间隔，返回 `SEED_NONE` 跳过本次。`Update` 返回 `MINIGAME_PLAYING/WIN/LOSE`。暂停和选卡不推进计时。`Draw` 用于叠加绘制。
4. `CanPlantAt` 返回 false 追加禁种条件，返回 true 仍需通过原版判断。`MouseDown/MouseUp/KeyDown` 返回 true 消费输入，`MouseMove` 仅通知。`EndLevel` 在清理场地前执行，退出、重开也会调用。

通过 `GetCurrentMiniGame(board)` 查询注册编号，原版关卡返回 -1。新增编号从 `NUM_GAME_MODES` 开始，局内 `board->mApp->mGameMode` 等于该编号。用 `GetChallengeDefinition(mode - 1)` 获取关卡名称、图标和位置。原版 `mChallengeButtons`、`mChallengeRecords` 的长度不变，禁止用新增编号索引这两个数组。通关标记保存在 `%LOCALAPPDATA%\\Fudimo_PVZModLoader\\MiniGames.ini`，按玩家、Mod 和 `GetLevelId()` 区分，未提供时用关卡名称。同一 Mod 的标识不可重复。请保持标识稳定。

#### 2.6.1 中途存档和继续

普通关卡无需注册存档回调。游戏中途返回主菜单后，重新选择同一关卡会进入原版的继续游戏流程。中途存档位于游戏数据目录的 `userdata\fudimo_<玩家编号>_<关卡键>.dat`。关卡键由 Mod 标识和 `GetLevelId()` 生成。通关标记单独保存。

- 保持 Mod 标识和 `GetLevelId()` 稳定。关卡未指定标识时会使用名称，改名后将找不到先前的存档。
- 有自定义进度时，实现 `IMiniGameSave`，即 `IObjectSave<Board>`，并在 `GetMiniGameSave()` 返回该接口。加载器在注册时获取接口，关卡和回调实例必须一直有效。
- `SavingData` 返回字节指针和大小，每关上限 4 MiB。指针非空时，框架在复制后调用 `SavingDataFree`，超限拒绝保存时也会释放。不要把进程指针、临时类型编号或包含这类字段的整个对象写入档案。
- `ReadingData` 在原版修复场地指针后调用。前两个参数为框架拥有的临时缓冲区及字节数，零长度时指针为空。需要长期使用的内容应在回调内复制。之后调用 `OnLoaded`，可以重新绑定场地对象。继续游戏不重复执行 `Initialize`、`InitLevel` 和 `StartLevel`。重新开始仍走新局初始化。
- `GetSaveVersion()` 默认返回 1。数据结构发生不兼容变化时提高版本号。关卡标识、旧版存档兼容字段、玩法版本或存档接口有无不匹配时拒绝读取，返回选关页并保留原文件。若要舍弃不兼容的进度，可先将该关的 dat 文件移出 userdata 备份。

模板 `MySurvivalGame` 同时实现两个接口，只保存 `mTicks`。通过注册重新获取僵尸类型。进入「坚守六十秒」玩到进度条约一半后返回主菜单，重新进关点继续，进度条和出怪计时应接着走。选择重新开始应恢复满进度条。

#### 2.6.2 新增动画的稳定标识

`INewReanimation` 第 2 版增加 `GetReanimationId()`。同一 Mod 内保持唯一，在变更注册顺序或替换文件路径时保持此值不变。模板 `MyReanimation` 使用 `TestPlant`。未指定标识时按文件路径和同路径出现次序匹配，同一路径多次注册且顺序可能改变时请显式提供标识。

新档记录场上实际使用的新增动画。读档时同时换算动画对象和动画定义的编号，缺少定义、标识冲突、轨道数不匹配会拒绝恢复。原有存档仍按 Mod 标识和 Mod 内相对序号读取，旧档无法推断同一 Mod 内此前未记录的顺序变化。含新存档块的文件应使用新版加载器读取。

### 2.7 新增僵尸（定义表 / 出怪）

```cpp
#include "ModInterface/INewZombie.h"

class MyZombie : public INewZombie
{
public:
    ZombieDefinition GetZombieDefinition() override
    {
        ZombieDefinition d = {}; // 直接使用 PVZ/Lawn/Zombie.h 的原始类型
        d.mReanimationType = myReanimType; // 新动画类型（INewReanimation 注册，或原版类型）
        d.mZombieValue = 1;
        d.mStartingLevel = 1;
        d.mFirstAllowedWave = 1;
        d.mPickWeight = 1000;
        d.mZombieName = const_cast<SexyChar*>("我的僵尸");
        return d;
    }
};

// 在 ModInit 里通过 IObjectRegistry 注册（与 RegisterNewPlant 完全相同的方式）
registry->RegisterNewZombie(new MyZombie());

// 需要知道自己这段连续类型从几开始时（和 getNewPlantStartType 一样）：
int firstType = registry->getIModInformation()->getNewZombieStartType(); // 当前 Mod
int otherType = registry->getIModInformation()->getNewZombieStartType("OtherMod");
```

- **注册方式**：必须走 `IObjectRegistry::RegisterNewZombie`（和 `RegisterNewPlant` 相同的路径），**不要**再新开 `INewZombieManager`/`FudimoGetNewZombie` 之类的独立类或导出。类型号通过 `IModInformation::getNewZombieStartType()` 查询（当前 Mod / 指定 ModId 两个重载），与 `getNewPlantStartType()` 一致。
- 新僵尸类型从 33 开始。所有启用的 Mod 完成 ModInit 后，加载器用原版 33 种加上各 Mod 的注册数量，统一分配定义表、击败表、关卡表和出怪数组。图鉴隐藏的类型也计入总数。
- 新增僵尸的冒险关卡许可默认开启。原版按 mStartingLevel、mFirstAllowedWave、mZombieValue 和 mPickWeight 选取。原版首次介绍、旗帜波补齐等特殊规则仍生效。选怪、波次计数和街道预览按实际类型总数分配栈空间，每波最多 50 只。小游戏和生存模式各自决定允许哪些类型。
- Board::mZombieAllowed 仍只有 100 项，Mod 请勿用 100 及以上的类型号直接访问。加载器按场地管理超出部分，随僵尸类型区间存读档。类型总数超过 100 的存档需要支持动态扩容的加载器。极大数量仍受游戏线程可用栈空间限制。
- `mZombieType` 只记录注册编号，由加载器填写。可用 Initialize、Update、Draw、Die 补充行为，或注册 IZombieEvent、僵尸额外类和 IZombieSave。
- 僵尸图鉴第 1 页保留原版布局，第 2 页起按注册顺序显示可见的新僵尸，每页 5×5。IsShownInAlmanac() 返回 false 的类型不占格子。头像、悬停和右侧预览使用同一个注册类型。缺少翻译时直接显示 mZombieName，缺失的介绍在有演示标题时显示首个标题，其余留空。
- **头文件路径**　请直接包含定义所在的子目录，例如 `PVZ/Lawn/Projectile.h`、`PVZ/SexyAppFramework/Graphics.h` 和 `PVZ/TodLib/Reanimator.h`。小游戏定义使用 `ModInterface/Internal/MiniGameDefinition.h`。旧目录下的转发头已移除，汇总头 `PVZ/PVZ.h` 仍可用。
- **类型定义规则**：必须直接使用 `PVZ/Lawn/Zombie.h` 的 `ZombieDefinition`，不要另建同布局结构（加载器内部也一样，见 ARCHITECTURE §8.4）。

<a id="almanac-demo"></a>
#### 植物和僵尸图鉴特性演示

[图鉴演示指南](AlmanacDemo.md) 给出植物和僵尸的多状态示例、布局、延迟投放、动态数据、气泡与进度条的用法。最低依赖为 `pvz:ModAPI>=5`。

`IAlmanacDemo` 和 `IAlmanacDemoFrame` 第 2 版补充场地物品、子弹、掉落物、场上卡片、小推车、自定义场上对象、动画、粒子、拖尾、附件组、冰道和定时动作。使用这些方法前检查 `GetVTableVersion() >= 2`。

`pvz:ModAPI>=6` 提供第 3 版演示接口。模板 `MyPlant` 的第三项演示按名称查找小推车并延迟启动，在第 2 版保留按编号查找的分支。第 3 版还允许追加更新和绘制回调，见[按名称修改和扩展演示](AlmanacDemo.md#按名称修改和扩展演示)。

第 6 版的 [IModInformation](ModInterface/IModInformation.h) 可查当前地图、读写卡槽页和读取任意槽位。用 `hasBoardExtensions()` 检查。相关事件见[多页卡槽](Extensions.md#读写当前页和监听翻页)，游戏对象 ID 和新增曲目的续关规则见[类型和状态](TypeAndState.md#跨帧跟踪场上对象)。

新增对象从 `INewPlant` 或 `INewZombie` 第 6 版覆写 `ConfigureAlmanacDemo`，修改已有对象可用 `IPlantEvent` 或 `IZombieEvent` 第 4 版。`IModInformation` 第 5 版的 `isAlmanacDemo()` 供对象回调判断是否需要跳过关卡奖励。静态卡面和种植预览继续使用 `GetCachedImage`。

<a id="shadows"></a>
#### 影子偏移、缩放与横向拉伸

使用新增的影子回调时，在 `ModMetadata.xml` 中声明 `<DependModId>pvz:ModAPI&gt;=4</DependModId>`。需要兼容旧加载器时，可用 `info->hasShadowExtensions()` 查询支持情况。原有子弹接口保持不变。

| 对象 | 新增类型 | 事件 | 偏移起点 |
| --- | --- | --- | --- |
| 植物 | `INewPlant` | `IPlantEvent` | 传入 `DrawShadow` 的植物绘制位置 |
| 僵尸 | `INewZombie` | `IZombieEvent` | 僵尸绘制原点，Y 已计入陆地或水面高度 |
| 小推车 | `INewLawnMower` | `ILawnMowerEvent` | `mPosX`、`mPosY` |
| 罐子 | `INewScaryPot` | `IGridItemEvent` | 罐子左上角，传入 `GridItem*`，事件类型为 `GRIDITEM_SCARY_POT` |
| 自定义场地物品 | `INewGridItem` | `IGridItemEvent` | `mPosX`、`mPosY` |
| 子弹 | `INewProjectile` | `IProjectileEvent` | 子弹绘制原点，Y 仍由游戏叠加投影高度 |

回调先交给该类型的 New 接口，再依次传给匹配的 Event。四个 `float&` 保存当前值，包括前一个回调的修改。横向倍率为 `scale * stretch`，纵向倍率为 `scale`。例如希望影子向右 6 像素、向上 2 像素，宽度放大到当前的 1.5 倍而高度不变，可以注册以下事件。

~~~cpp
struct PeaShadow : IPlantEvent
{
    int getPlantType() override { return SEED_PEASHOOTER; }
    void OverrideShadowOffsetAndScaleAndStretch(
        Plant*, IExtraClass*, float& x, float& y, float& scale, float& stretch) override
    {
        x += 6.0f;
        y -= 2.0f;
        stretch *= 1.5f;
    }
};

// 在 ModInit 中调用 RegisterShadow(registry)
void RegisterShadow(IObjectRegistry* registry)
{
    static PeaShadow peaShadow;
    registry->RegisterPlantEvent(&peaShadow);
}
~~~

- 原版有影子时，回调收到游戏计算出的参数。屋顶小推车的两个倍率本来就不同，保留原值可以保持其外观。原版跳过阴影的情况仍然跳过，例如睡莲、已入水的泳池小推车和下方已有植物的咖啡豆。
- 对新增的影子回调，将最终 `scale` 或 `stretch` 设为 0 只隐藏这次影子，不影响本体绘制。自定义场地物品初始参数为 `(-5, 72, 0, 1)`，给 `scale` 赋正值即可在 `Draw` 前画出影子。已销毁的物品不绘制。
- 迁移旧植物代码时，删除原先接收二维向量的重写。如果旧值是横纵倍率 `sx`、`sy`，设置 `scale = sy`、`stretch = sy != 0 ? sx / sy : 1`。旧 DLL 的虚表位置保留，旧回调不再调用。自定义阴影需要改用新签名并重编。

#### 自定义缓存图

`INewPlant`、`INewZombie`、`INewLawnMower` 第 4 版末尾各有一个可选方法。下面三个方法分别写在对应的派生类中。用 `RegisterNewImage` 或 `RegisterNewImageFromFilename` 注册源图即可。

~~~cpp
// INewPlant。可以为模仿者另配图片，或返回 nullptr 让游戏生成该外观。
Sexy::Image* GetCachedImage(SeedType type, DrawVariation variation) override
{
    return variation == VARIATION_NORMAL ? myPlantImage : nullptr;
}

// INewZombie
Sexy::Image* GetCachedImage(ZombieType type) override { return myZombieImage; }

// INewLawnMower
Sexy::Image* GetCachedImage(LawnMowerType type) override { return myMowerImage; }
~~~

- 参数是实际注册编号。植物图鉴、选卡、种植预览等共用缓存图。只提供植物本体，种子包边框、文字仍由游戏画。默认植物画布 120 × 120，左上相对种植位置偏移 (-20, -20)。僵尸画布 200 × 210，小推车画布 90 × 100。自定义图按原始像素复制，沿用游戏的偏移、缩放和裁剪。
- 每个 `ReanimatorCache` 按注册数量扩展 `mPlantImages`、`mZombieImages`、`mLawnMowers`，访问时使用真实编号。首次需要某帧时创建，后续绘制复用。植物非普通外观以类型和 `DrawVariation` 配对保存在 `mImageVariationList`。缓存重建后重新取图。
- 源图由 Mod 或资源管理器持有。加载器直接复制 1051 原生 MemoryImage 与 DDImage 可读的像素，其他图片使用绘制方式复制。游戏清理缓存时只释放缓存副本。不要每次返回无人管理的新图片，也不要在取图方法里再请求同一缓存帧。
- 不重写、返回 `nullptr` 和旧版接口均保留默认绘制。纯静态植物继续使用原图的分帧规则。直接调用 `MakeCached...Frame` 是创建独立图片，调用方负责释放。动画对象的实时绘制继续独立运行。

### 2.8 注册和创建新小推车、掉落物、场地物品

加载器在 Mod 注册完毕后建立三张按类型号索引的连续表。前段是 1051 的基础参数，后段是注册的类型。每个新版类型的定义回调只在建表时执行一次。可在回调中复制原版条目再修改。原版游戏中依赖关卡、地形、贴图尺寸或随机数的分支仍由原版执行。复制原版定义只继承表中的参数，额外的行为由回调实现。

```cpp
LawnMowerDefinition GetLawnMowerDefinition() override
{
    auto def = ::GetLawnMowerDefinition(LAWNMOWER_LAWN);
    def.mSpeed = 4.0f;
    def.mAttackRect = Sexy::Rect(0, 0, 55, 80);
    return def;
}
```

- `::GetLawnMowerDefinition(type)` 提供待机和启动轨道、动画类型、播放速度、缩放、初始位置和高度、可见性、速度、攻击矩形与自动触发开关。关闭自动触发时由 Mod 调用 `StartMower()`。
- `::GetCoinDefinition(type)` 提供尺寸、绘制顺序、倍率、落地后消失时间和可选的附件动画。飞行和结算见 2.5。自绘加号复制阳光的基础参数并清除动画。
- `::GetGridItemDefinition(type)` 提供状态、位置偏移、图层、寿命和动画。正寿命使用原版对象的 `mGridItemCounter` 保存剩余帧数，零表示不自动倒计时。
- 这些全局函数返回只读引用。定义回调内可复制原版条目，所有 Mod 的新增条目在建表完成后才能查询。无效编号返回类型为 -1 的定义。类型号由加载器回填，跨存档使用稳定的 `GetTypeId()`。轨道名请使用字符串常量或生命周期覆盖整个游戏的字符串。
- 三个接口均为虚表版本 3。请同步更新头文件、加载器和导入库后重新编译。旧版二进制仍走兼容分支。


在 ModInit 中为每种类型注册一个接口实例，实例应在 Mod 工作期间保持有效。每类对象的第一个类型由 IModInformation 返回，后续按本 Mod 的注册顺序加一。

```cpp
// MyMower、MyCoin、MyGridItem 分别继承 INewLawnMower、INewCoin、INewGridItem。
static MyMower aMower;
static MyCoin aCoin;
static MyGridItem aGridItem;
registry->RegisterNewLawnMower(&aMower);
registry->RegisterNewCoin(&aCoin);
registry->RegisterNewGridItem(&aGridItem);
auto info = registry->getIModInformation();
auto mowerType = (LawnMowerType)info->getNewLawnMowerStartType();
auto coinType = (CoinType)info->getNewCoinStartType();
auto gridType = (GridItemType)info->getNewGridItemStartType();
```

注册器版本 5 已移除四个创建接口，后续虚函数的位置有变化，请同步更新头文件、导入库和加载器，并重新编译 Mod。保存注册时分配的类型号，在当前场地的主线程回调中使用。行列从 0 开始，掉落物使用像素坐标。

```cpp
if (board->mLawnMowers.CanAlloc())
{
    LawnMower* mower = board->mLawnMowers.DataArrayAlloc();
    mower->LawnMowerInitialize(2, mowerType);
}
if (board->mGridItems.CanAlloc())
{
    GridItem* item = board->mGridItems.DataArrayAlloc();
    item->GridItemInitialize(3, 2, gridType);
}
if (board->mCoins.CanAlloc())
    board->AddCoin(300, 200, coinType, COIN_MOTION_COIN);
if (board->mZombies.CanAlloc())
    board->AddZombieInRow((ZombieType)firstType, 2, -1);
```

- 注册本身不会在关卡中额外放置小推车、掉落物或场地物品。自定义场地物品在 Initialize 中可以修改位置和绘制顺序。
- 读档时不能依赖原始对象里的旧指针。调整 Mod 顺序后，加载器按类型区间换算。请保持同一 Mod 内的注册顺序稳定。
- IPlantEvent 的 GetFireProjectileType 默认返回 -1，保留已有子弹类型。需要覆盖时返回有效的 ProjectileType。读取新增定义请用 GetPlantDefinition、GetZombieDefinition 或 Projectile::GetProjectileDef。
- 子弹的 OnImpact 返回 false 时保留本次命中伤害与特效，跳过原版末尾的销毁。对象和事件有任一方返回 false 即生效。

### 2.9 植物、子弹和僵尸事件

植物、子弹和僵尸的事件表为第 2 版，对应新增对象接口为第 3 版。新增方法追加在原表之后。加载器只对第 2 版及以上对象分发以下事件。

- 植物新增 Update、Draw、Die、Squish、DoSpecial、SetSleeping、UpdateProductionPlant、UpdateShooting。
- 子弹新增 Die、CheckForCollision、DoSplashDamage、ConvertToFireball、ConvertToPea。
- 僵尸新增 TakeDamage、EatPlant、StartEating、StopEating、UpdateActions、ApplyChill、HitIceTrap、ApplyButter、RemoveColdEffects、DropLoot、DieWithLoot。

TakeDamage 的伤害和标记按引用传递。新增的 bool 回调返回 true 会跳过对应原版处理。注册示例见 Mod.cpp 的 MyZombieEvent。

### 2.10 新增类型的稳定标识

[按名称查实际编号与注册扩展存档](TypeAndState.md) 列出 48 类查询、时机、附加数据目标和代码示例。使用基础查询时声明 `pvz:ModAPI>=3`，使用戴夫对话时声明 `pvz:ModAPI>=8`，并一起更新 `ModInterface/Internal` 中的 `.inl` 文件。

使用第 4 版 IObjectRegistry 和配套头文件。INewPlant、INewProjectile、INewZombie 第 3 版，以及 INewLawnMower、INewCoin、INewGridItem、INewSpecialSeedCard 第 2 版，都在末尾增加了一个可选方法。

~~~cpp
const char* GetTypeId() override { return "IcePea"; }
~~~

同一 Mod 的同一类对象内，给每种类型指定唯一、固定的标识。界面文字、注册顺序、当前 Type 和加载顺序都可能改变，避免用这些值生成标识。植物和特殊卡可以使用相同的标识。未提供标识时按 Mod 内的相对序号兼容旧接口，此时仍需保持该类对象的注册顺序。

- 运行时使用本次注册获得的 Type。保存自己的二进制数据时应保存稳定标识，在读档回调中用本次的注册结果恢复引用。加载器无法识别任意自定义字节里的数字。
- 场地存档记录实际引用到的新增类型。读档时先核对标识，再恢复对象、出怪表、模仿目标、罐子内容、掉落卡片、鼠标持卡和传送带。仅在许可表中出现的僵尸被移除后，清除这项许可。场上或波次仍需要的类型缺失时停止恢复。
- 特殊卡位于所有植物之后。`getNewSpecialSeedCardStartType` 在所有 Mod 注册完毕后回填最终编号，接收变量必须在此之前一直有效。已复制到小游戏的有效特殊卡编号也会随植物数量一起调整。
- 花园盆栽使用 1051 原有的 8 字节预留字段保存稳定标记。写档时把副本的种类设为金盏花，暂缺 Mod 时仍可显示。恢复 Mod 后，未被出售、移除或替换且保有标记的盆栽可以恢复。已被其他 Mod 占用的预留字段保持不变。
- 旧档没有稳定标识，只能按旧档实际保存的信息换算。先在原来的 Mod 版本和注册顺序下用新版加载器重新存档，再调整顺序。不要用旧加载器读取新版存档。

### 可选的 64 位内存扩展

第 7 版从 `info->getIMemory64Api()` 取得 `IMemory64Api`，再用 `GetMemory64()` 获取当前 Mod 的块接口。先后检查两个指针。读写时传入块 ID、64 位偏移和本地缓冲区。详见[使用说明](Extensions.md#memory64)及[模板中的 M 键测试](BoardApiTest.inl)。

## 3. 已知限制

- 自定义关卡可在游戏中途保存。模板自身的特殊玩法和资源依赖仍有效。
- 新增音乐使用原版播放器，每首曲目对应一个文件。原版草地音乐的多层分轨混音仅适用于原版曲目。
- 选卡翻页依赖扩展 `SeedChooserScreen` 的 `mChosenSeeds`（对象尾部追加，`this+0xD40`）；mod 新植物数量不要超过 ~50（`cmp imm8` 上限 127）。

## 4. 战场光标、字体和动态数组

[CursorExample.inl](CursorExample.inl) 是完整例子。用本次的加载器、头文件和导入库重新编译 Mod。原来的二进制已经把数组步长编进了机器码，单独更新加载器不会改变旧 DLL 的下标运算。新光标和字体接口需要 `IObjectRegistry` 第 8 版，原有接口顺序不变。

### 注册和使用光标

`getNewCursorStartType()` 和 `getNewCursorStartType(modId)` 提供分配起点。`getNewCursorType("GridRuler")` 查当前 Mod 的光标，`getNewCursorType("OtherMod", "GridRuler")` 查另一 Mod 的光标。注册结束后可用旧名，查不到时返回 `CURSOR_TYPE_INVALID`。在 `ModInit` 里查询其他 Mod 的工具时，先声明依赖。

`INewCursor` 对应战场上拿在手里的工具。注册对象由 Mod 保管，生命周期覆盖整局游戏。让 `GetTypeId()` 返回本 Mod 内唯一且不随版本变化的字符串。在 `ModInit` 中调用 `RegisterNewCursor`，成功时返回从 `NUM_CURSOR_TYPES` 开始分配的 `CursorType`，失败返回 `CURSOR_TYPE_INVALID`。

```cpp
// 在游戏主线程的关卡回调里调用。ruler 是注册返回值。
bool ToggleRuler(IObjectRegistry* registry, Board* board, CursorType ruler)
{
    if (!board || !board->mCursorObject || ruler == CURSOR_TYPE_INVALID) return false;
    bool held = board->mCursorObject->mCursorType == ruler;
    return registry->SetCursorType(board, held ? CURSOR_TYPE_NORMAL : ruler);
}
```

- 拿起工具前先归还手里的卡片。原版花园工具持有植物、关卡暂停或场地未就绪时，拿起可能失败。使用 `SetCursorType` 可以收到 `OnPickedUp` 和 `OnCleared` 回调。
- `Update`、`Draw`、`DrawPreview` 和鼠标事件共用 `CursorContext`。`mX/mY` 相对场地控件，`mBoardX/mBoardY` 可交给场地对象。只有 `mOnLawn` 为真时才读 `mCell`。格子下标从 0 开始。
- `Draw` 在鼠标热点绘制，单位为屏幕像素。`DrawPreview` 的原点在格子左上角，自动跟随地图平移和缩放。请勿重复扣除镜头偏移。
- 左键 `MouseDown` 返回 `true` 保留工具并接收松开事件，返回 `false` 放下。右键和 Esc 走原版取消流程。
- 保存时若正持有新增工具，TID3 会记录 Mod ID 和工具标识。读档时按标识换算编号，工具缺失时沿用未知 Mod 数据清理提示。恢复场地和关卡数据后会调用一次 `OnLoaded`，默认转发到 `OnPickedUp`。若拿起工具有一次性的消耗，请重写 `OnLoaded` 处理恢复。工具对象自己的状态需要通过关卡存档另存。

### 注册字体

在 `ModInit` 中登记。用全局变量或长期存活的成员接收 `Sexy::Font*`，避免传入局部指针。注册的返回值表示登记成功，游戏加载完成后再判断指针是否为空。

```cpp
Sexy::Font* label = nullptr;
Sexy::Font* value = nullptr;

bool RegisterFonts(IObjectRegistry* registry)
{
    SysFontSettings style;
    style.mPointSize = 11;
    style.mBold = true;
    return registry->RegisterNewFont("FONT_FUDIMO_RULER", label) &&
           registry->RegisterNewSysFont("Arial", value, style);
}
```

| 入口 | 字体来源 |
| --- | --- |
| `RegisterNewFont` | 在 `properties/resources.xml` 声明的字体 ID，模板示例为 `FONT_FUDIMO_RULER`。原版 `ResourceManager` 持有该字体。 |
| `RegisterNewFontFromFilename` | 1051 的 `ImageFont` 描述文件，例如 `fonts\\labels.txt`。描述文件引用的贴图也要随 Mod 发布。 |
| `RegisterNewSysFont` | 已安装的系统字体，支持字号、粗体、斜体、下划线和阴影。 |
| `RegisterNewCustomFont` | 实现 `INewFont::CreateFont(LawnApp*)`，返回交给框架管理的新对象。可以继承 `Sexy::Font`，重写 `StringWidth`、`DrawString` 和 `Duplicate` 等虚函数。 |

绘制时先检查指针，再调用 `g->SetFont(label)` 和 `g->DrawStringFix(...)`。退出时框架清空接收指针并释放它拥有的字体。请勿手动释放登记的字体，也不要把资源管理器持有的字体直接作为工厂返回值。

### 在绘制回调中画线和区域

包含 `FudimoLib/FudimoCommon.h`，独立工程还应编译 `FudimoLib/GraphicsEx.cpp`。在已有的 `Draw` 回调中可以复制当前画布。副本与原对象共用目标图像，平移和裁剪状态各自独立。回调结束前销毁副本即可。

```cpp
void DrawMarker(Sexy::Graphics* g, Sexy::Rect zone)
{
    if (!g) return;
    Fudimo::GraphicsEx pen(*g);
    const Fudimo::RectEx bounds(zone);
    auto c = bounds.getCenter();
    Sexy::FPoint center(c.mX, c.mY);
    Sexy::Color ink(255, 220, 32, 220);
    pen.DrawLineF(center, {center.mX + 48, center.mY}, ink, 3);
    pen.DrawCircleF(center, 18, ink, 2);
}
```

- `DrawPolylineF` 画开放折线，`DrawPolygonF` 自动闭合。相邻重复点会合并。`DrawPolygonFilledF` 可填充顺时针或逆时针的简单凹多边形，不支持孔洞和自交轮廓。
- `DrawCircleF` 与 `DrawCircleFilledF` 可省略末尾的段数参数，默认 32 段。原有 float 参数向下取整，少于 3 段、半径或线宽非正时跳过绘制。透明度为零时不提交三角形。

<a id="wrapped-text"></a>

### 文字绘制和排版复用

`TodDrawStringWarppedFix` 的六个参数顺序和原来的 `TodDrawStringWrapped` 相同。注意新名字拼作 `WarppedFix`。头文件可包含 `PVZ/PVZ.h`。使用独立工程时，把 `PVZ/TodLib/TodTextLayout.cpp`、`PVZ/TodLib/TodTextMatrix.cpp` 和 `PVZ/Lawn/LawnText.cpp` 一起加入工程，并保留原版的 C++ 与 MASM 绑定。

```cpp
Sexy::Rect area(280, 130, 490, 380);
int height = TodGetStringWrappedHeightFix(area.mWidth, text, font);
TodDrawStringWarppedFix(g, text, area, font, Sexy::Color::Black, DS_ALIGN_LEFT);
```

测量和绘制共用同一套换行规则。按字体测量完整文字段，中文可以逐字换行，英文单词和数字尽量保留在同一行。支持 CRLF、LF、单独的 CR、空行和超长单词。正高度的矩形会与当前裁剪区取交集。高度为零时沿用现有的纵向裁剪区。宽度小于等于零时返回零。需要滚动时使用全文高度减去可见区域高度，最小值取零。

**经常重绘的长介绍**可以在控件内保留一个 `TodWrappedText`。下面的两个方法分别在内容变化时和绘制时调用。

```cpp
class Description
{
    TodWrappedText mText;
    int mMaxScroll = 0;

public:
    void SetText(const SexyString& text, Sexy::Font* font)
    {
        int height = mText.SetText(text, 490, font, Sexy::Color::Black);
        mMaxScroll = height > 380 ? height - 380 : 0;
    }

    void Draw(Sexy::Graphics* g, int scroll) const
    {
        if (!g) return;
        if (scroll < 0) scroll = 0;
        if (scroll > mMaxScroll) scroll = mMaxScroll;
        Sexy::GraphicsAutoState state(g);
        g->ClipRect(280, 130, 490, 380);
        Sexy::Rect area(280, 130 - scroll, 490, 380 + scroll);
        TodDrawStringWarppedFix(g, mText, area, DS_ALIGN_LEFT);
    }
};
```

排版结果保存文字并借用字体指针。内容、字体、颜色、格式定义、语言或宽度变更后重新调用 `SetText`。字体释放后不要再绘制旧排版。只改变滚动位置时无需再测量。

| 场合 | 接口和约定 |
| --- | --- |
| 单行与格式 | `TodDrawStringFix` 的 y 是基线，`TodStringTranslateFix` 只翻译完整的 `[KEY]`。`TodWriteStringFix` 和自动换行支持已注册的 `{格式名}`。测量时可用 `drawString = false`。 |
| 段落与对齐 | `TodDrawStringWrappedHelperFix` 同时提供全文高度和可选绘制。用 `DS_ALIGN_LEFT`、`DS_ALIGN_CENTER`、`DS_ALIGN_RIGHT`，或对应的 `_VERTICAL_MIDDLE` 让整段文字在矩形内垂直居中。 |
| 字体与普通字符串 | `Font` 和 `Graphics` 有 `StringWidthFix`、`DrawStringFix`，`ImageFont` 另有 `DrawStringExFix`。这组接口按字面绘制。自定义字体继续通过原虚函数测量和绘制。 |
| 彩色文字 | `Graphics` 和 `Widget` 有 `WriteStringFix`、`WriteWordWrappedFix`、`GetWordWrappedHeightFix`。对齐参数为 -1 左、0 中、1 右。启用 `mWriteColoredString` 时，`^ff0000^红色^oldclr^` 会恢复原色，`^^` 输出一个 ^。带标记的单行用 `WriteStringFix` 的测量模式取宽度。 |
| 其他控件 | `Graphics::DrawStringWordWrappedFix` 从基线开始，可指定宽度。`Widget::WriteCenteredLineFix` 有普通和阴影两个版本。`TextWidget` 提供 `DrawColorStringFix`、`DrawColorStringHilitedFix`、`GetStringIndexFix` 和 `GetColorStringWidthFix`。 |
| 关卡界面 | `DrawStoneButtonFix` 保留原版石头按钮的状态和按压偏移。`ToolTipWidget::CalculateSizeFix` 与 `DrawFix` 使用相同的提示框行宽。`AwardScreen::DrawBottomFix` 绘制奖励页的标题、奖励名和正文。 |
| 变换与逐字动画 | `TodDrawStringMatrixFix` 的矩阵原点是首字基线左端。`MessageWidget::DrawReanimatedTextFix` 读取已创建的原版字幕动画，按完整字符取动画编号。 |

**编码与兼容性**　原版 `SexyString` 保存窄字符串。文字应与运行环境的 Windows 代码页和渲染器配置一致。中文版示例沿用 CP936。偏移、长度、选区和光标索引仍按字节计算，切片会跳过不完整的首尾字符。代码不会自动转码，也不能补齐字体缺少的字形。中文版旧位图渲染器的几款小字体无法容纳完整汉字时，修复版会使用游戏的 `FONT_BRIANNETOD16`。SDL 的 FreeType 路径使用补丁已加载的渲染器。无法创建渲染目标时，矩阵文字在基线原点按普通文字绘制。

<a id="legacy-text"></a>
### 文字接口兼容与字符串表

每个已有 `Fix` 版本的旧文字接口都标为弃用。旧函数继续使用原版流程，字体仍可重写原虚函数。调用时一般把函数名加上 `Fix` 即可，`TodDrawStringWrapped` 对应 `TodDrawStringWarppedFix`。换行辅助函数 `TodDrawStringWrappedHelperFix` 同时接受颜色在对齐方式之前和颜色在末尾的写法。`TodWriteWordWrappedHelperFix` 的 `theMaxChars` 限制的是从字符串开头计算的字节位置，负数表示不限。

MSVC 对旧的 `TodDrawStringWrapped` 报 C4995，其他旧文字函数报 C4996，并提示替代名称。单独包含头文件或使用修复版不会触发这些诊断。开启 `/sdl` 后，MSVC 会把 C4996 升为错误。如果特意要保留原版效果，可只在需要的调用附近把 C4996 改回警告。

```cpp
#pragma warning(push)
#pragma warning(3: 4996)
TodDrawString(g, text, x, y, font, color, DS_ALIGN_LEFT);
#pragma warning(pop)
```

如果工程启用了 `/WX`，可紧挨旧调用的上一行写 `#pragma warning(suppress: 4996)`。调用 `TodDrawStringWrapped` 时对应的编号是 4995。

**字符串文件**　1051 的无参 `TodStringListReadFile()` 和 `TodStringListLoad()` 固定读取 `Properties\LawnStrings.txt`。给它们传入相对路径时，会通过游戏的资源接口读取指定文件，再交给原版 `TodStringListReadItems` 解析。`ReadFile` 返回成功与否，`Load` 在失败时显示错误框。请在游戏已初始化字符串表后调用，避免在每一帧重复读取。已经由加载器自动读取的 Mod 默认文件无需再加载。

```cpp
if (TodStringListReadFile("properties\\ExtraStrings.txt"))
{
    SexyString text = TodStringTranslateFix("[MYMOD_TITLE]");
    // TodStringListFind("MYMOD_TITLE") 使用不带方括号的键。
}
```

解析单条记录时，`TodStringListReadName` 可写入 `SexyString` 或 `std::string`，`TodStringListReadValue` 写入 `SexyString`，二者都会更新传入的读取指针。普通 Mod 添加格式优先使用注册接口。`TodStringListSetColors` 会直接替换整个游戏的活动格式表，只借用数组、名称和字体指针。临时替换前保存 `gTodStringFormats` 与 `gTodStringFormatCount` 的值，在数组失效前恢复。游戏初始化时装入 `gLawnStringFormats` 的 12 项，`gTodDefaultStringFormats` 只有最初的 2 项。

### 继续用原成员名读写

```cpp
void ChangeCell(Board* board, int col, int row)
{
    if (!board || !board->mGridSquareType.Contains(col, row)) return;
    board->mGridSquareType[col][row] = GRIDSQUARE_GRASS;
    board->mGridCelLook[col][row] = 3;
    board->mGridCelOffset[col][row][0] = -2;
    board->mGridCelOffset[col][row][1] = 1;
    board->mGridCelFog[col][row] = 120;
}
```

| 成员 | 访问范围与含义 |
| --- | --- |
| `Board::mGridSquareType` | 先列后行。写入同时更新地图类型和泳池判定，保留格子的高度、坡度、自定义编号和种植限制。 |
| `mGridCelLook`、`mGridCelOffset`、`mGridCelFog` | 图案、两个偏移分量、雾浓度。偏移的最后一维只用 0 和 1。雾多一行，允许 `row == map->GetRows()`。 |
| `mPlantRow`、`mRowPickingArray`、`mWaveRowGotLawnMowered`、`mIceMinX`、`mIceTimer`、`mIceParticleID`、`mFwooshID` | 按地图行数访问。地图须保留至少一条非泥地行，设置最后一条可用行时请先启用其他行。`mFwooshID[row][i]` 每行仍为 12 个槽位。 |
| `SeedBank::mSeedPackets` | 用 `mNumPackets` 遍历全部卡槽，`mSeedPackets[i]` 始终按全局下标返回实际卡片引用。第 11 槽下标为 10，翻页不改变引用。 |
| `mZombieAllowed`、`gZombieAllowedLevels`、`ZombiePicker` 两组计数 | 本局出怪许可、冒险关卡许可、当前波和全关计数。使用 `PVZArray::GetZombieTypeCount()` 获取包含注册类型的数量。用 `ZombiePicker picker{};` 正常构造和复制，不要用 `malloc` 或整块复制代替构造。 |
| `SeedChooserScreen::mChosenSeeds`、`ReanimatorCache::mPlantImages` | 当前选卡界面的扩展种子、按植物类型索引的缓存。缓存条目可能还没有生成贴图。 |
| `PlayerInfo::mChallengeRecords`、`ChallengeScreen::mChallengeButtons` | 下标为 `GameMode - 1`。自定义分数按玩家、Mod 和关卡标识保存。只有当前展示页的新增关卡有可访问的按钮。 |
| `TodFoley::mFoleyTypeData`、`Sexy::DSoundManager` 的音效源、文件名、大小、音量和声像数组 | 使用当前 Foley 实例和已分配的普通音效页。播放音效仍调用原版播放接口。 |

保留了 1051 对象的大小和成员偏移。用 `Contains` 检查下标，直接对成员使用 `[]`。扩展项不保证连续，指针偏移、`_countof`、`sizeof` 和整块 `memcpy` 无法遍历扩展项。不要跨关卡或跨界面缓存元素引用。

`mGridSquareType`、`mPlantRow`、`mZombieAllowed`、`mChallengeRecords` 的写入需要同步其他状态，非 const 下标返回代理。要保留读出的值或传给 `printf` 一类的可变参数函数，请先写成 `GridSquareType ground = board->mGridSquareType[x][y];` 这样的显式类型，避免用 `auto` 保留代理。

<a id="object-types"></a>

### 对象扩展与迁移

使用本节的第 2 级对象扩展时，在 `ModMetadata.xml` 声明 `<DependModId>pvz:ModAPI&gt;=2</DependModId>`，编译后把新生成的 `FudimoMod.ini` 与 DLL 一同更新。注册对象的实例要在 Mod 的整个使用期内存活。若需要自行判断加载器能力，在调用新接口前检查 `registry->getIModInformation()->hasObjectExtensions()`。各入口的失败返回值见头文件，部分枚举的空值为 0。

#### 可交互的独立场上对象

下面的对象能在战场绘制。完整的点击、种植限制、粒子和关卡接入见 [ObjectExamples.inl](ObjectExamples.inl)。

```cpp
class Marker : public INewGameObject
{
public:
    const char* GetTypeId() override { return "Marker"; }

    void Initialize(ModGameObject* obj) override
    {
        obj->mWidth = obj->mHeight = 24;
        obj->mVisible = true;
        obj->mRenderOrder = RENDER_LAYER_PARTICLE + obj->mRow * RENDER_LAYER_ROW_OFFSET;
    }

    void Draw(ModGameObject* obj, Sexy::Graphics* g) override
    {
        g->SetColor(Sexy::Color(255, 238, 112));
        g->FillRect(obj->mX, obj->mY, obj->mWidth, obj->mHeight);
    }

    bool MouseDown(ModGameObject* obj, int, int, int clicks) override
    {
        if (clicks <= 0) return false;
        obj->Die();
        return true;
    }
};

static Marker gMarker;
static GameObjectType gMarkerType = OBJECT_TYPE_NONE;

// 在 ModInit 中调用一次。
bool RegisterMarker(IObjectRegistry* registry)
{
    gMarkerType = registry->RegisterNewGameObject(&gMarker);
    return gMarkerType != OBJECT_TYPE_NONE;
}

// 只在新开局生成。读档由框架恢复。
void PlaceMarker(Board* b)
{
    b->AddGameObject(gMarkerType, b->GridToPixelX(2, 1), b->GridToPixelY(2, 1), 1);
}
```

- `Board::IterateGameObjects` 的指针初值为 `nullptr`。需跨帧引用对象时，记录 `GameObjectGetID` 的返回值，用 `GameObjectTryToGet` 检查是否仍然存活。`Die()` 立即停止绘制和交互，`Dispose` 负责释放实例资源。
- 框架保存 ID、类型、位置、大小、可见性、行、绘制顺序、`mState` 和 `mCounter`。`mUserData` 指针不写入存档。附加数据使用 `RegisterNewGameObject(&gMarker, &save, 1)` 和 `IObjectSave<ModGameObject>`。单个实例最多 4 MiB，一局独立对象的附加数据合计最多 16 MiB。先恢复全部实例，再调用 `ReadingData` 和 `OnLoaded`。
- 使用 `ModId:TypeId` 查询运行时编号。例如 `info->getType(ModType::GameObject, "ExampleMod:Firefly")`。不要把本次分配的类型编号直接放进自己的存档。框架管理的对象类型随存档重映射，Mod 自己保存在整数或字节数组里的编号仍需自行处理。

#### 接入原版流程

| 对象 | 在哪里使用注册结果 |
| --- | --- |
| 格子、行、种植限制 | 将编号填入 `mTiles` 的 `mGround`、`mPlantRows` 或 `Board::mGridSquareType[x][y]`、`mPlantRow[y]`。`GetBaseType` 决定原版规则。`IsBlocked` 也用于预览，实际拒种的提示放在 `OnRejected`。 |
| 水面、过场、额外绘制 | 用 `Board::SetPoolEffectType` 和 `SetCutSceneType` 选择。新局先执行背景的 `Initialize`，再执行关卡的 `Initialize`。`INewRenderItem::Collect` 可提交多个不同绘制顺序的项。界面层用 `IsScreenSpace`，绘制时只访问有效对象，不能保留队列指针。 |
| 装备、运动、罐子 | 使用 `Zombie::EquipHelm` 和 `EquipShield`。子弹设置 `mMotionType`，掉落物将运动编号传给 `Board::AddCoin`。罐子用 `mScaryPotType`，预览与砸开分别处理。 |
| 粒子、拖尾、附件 | 可指定文件或复制原版模板，使用 `LawnApp::AddTodParticle`、`AddTrail`、`CreateEffectAttachment`。发射器、粒子场和曲线写入独立定义。原版每条拖尾最多 20 个点，每个附件最多 16 个效果，每组粒子场不超过 `MAX_PARTICLE_FIELDS`。 |
| 商店、花园 | 每个商店页 8 格。`PlayerInfo::mPurchases[type]` 按玩家保存，价格 1 对应界面上的 $10。将花园编号填入 `PottedPlant::mWhichZenGarden`，交给 `ZenGarden::AddPottedPlant`。坐标均为 -1 时自动找空位。每个自定义花园使用 9×6 以内的布局，玩家仍共用原版 200 盆上限。工具使用 `ZenGarden::UseZenTool`。 |
| 选关页、全屏界面 | `MiniGameDefinition::SetChallengePage(page, row, col)` 指定原版 5 列 4 行页面的位置，省略行列时自动排列。`LawnApp::ShowGameScene` 从主菜单或另一个独立界面进入，返回一个新的根控件交给游戏管理。`KillGameScene()` 默认返回主菜单。 |
| 提示、文字和输入 | `Board::DisplayAdvice` 可传注册的提示编号。`RegisterNewLawnString` 和 `RegisterNewStringFormat` 返回带括号的标记。连续口令支持英文字母、数字、空格，字母不分大小写。`OnMatch` 在主菜单收到空的 Board 指针。 |

新增图片、字体和音效可用 `Sexy::GetIdByImage`、`GetIdByFont`、`GetIdBySound` 取得本次运行的资源编号。请按资源种类使用对应的读取函数。`mPlantImages`、`mZombieImages`、`mLawnMowers` 使用当前 `ReanimatorCache` 实例的缓存，继续按原成员下标访问。

#### 已合并的函数名

两份 PVZ 接口都只保留每个入口的一种写法。`Board::IterateGridItems` 对应 1051 的 `0x41CAD0`，`Board::IterateParticleSystems` 对应 `0x41CB30`。两者都传指针引用，第一次调用前把指针置空。

| 类 | 旧写法 | 当前写法 |
| --- | --- | --- |
| Board | `IterateGriditems` | `IterateGridItems` |
| Board | `IterateParticles` | `IterateParticleSystems` |
| Board | `GetGriditemAt` | `GetGridItemAt` |
| Board | `GetGraveStoneCount` | `GetGraveStonesCount` |
| Board | `CountEnemyZombiesOnScreen` | `CountZombiesOnScreen` |
| Board | `CountEmptyPotsOrLillies` | `CountEmptyPotsOrLilies` |
| Board | `IsValidCabCannonSpotHelper` | `IsValidCobCannonSpotHelper` |
| Plant | `MakeSun` | `MakesSun` |
| CutScene | `IsInShovelToturial` | `IsInShovelTutorial` |
| Zombie | `IsImmobilizied` | `IsImmobilized` |
| Zombie | `PlayZombieReanimation` | `PlayZombieReanim` |
| ToolTipWidget | `CaculateSize` | `CalculateSize` |

## 5. ModTemplete 里的验证示例

示例由 `Mod.cpp` 中的 `ModInit` 注册。界面与音频注册见 [UIAudio.inl](UIAudio.inl)，独立试听关卡见 [MusicTest.inl](MusicTest.inl)。

[ExampleEvents.inl](ExampleEvents.inl) 演示按标签统计射击、共享接口、跨关卡保存和配置。F7 显示统计，F8 重载参数，F9 重载数值、掉落和自定义动态段，F11 重载资源覆盖。跨局统计与额外加号掉落默认关闭。卡槽事件 ISeedPacketEvent 支持修改费用、冷却、点击、闪光和绘制，见[卡槽示例](Extensions.md#卡槽费用和冷却)。

[PeashooterExample.inl](PeashooterExample.inl) 的 `Enable` 默认为 `false`。需要演示原版的头部挂接与卡面缓存时再开启并编译。其他植物即使用相同动画也不会自动走这个分支。

在「起伏的草坪」「层峦草坪」或「月下山坡」中按 F6 拿起格子标尺。移动到原版范围外，滚轮缩放或用方向键移动镜头，检查黄框贴合当前格。左键切换行列号和详细读数。G 表示地形，L 表示图案，括号内为两个偏移分量，F 表示雾浓度。右键、Esc 或再次按 F6 放下。

示例内容与验证方法：

| # | 验证点 | 示例行为 | 怎么看 |
|---|---|---|---|
| 1 | 小游戏注册 | 通过 RegisterNewMiniGame 注册 8 个关卡 | 单独加载测试 Mod 时检查 8 张关卡卡片。进入守住左三列验证禁种和第 5、10 波，进入夜间传送带验证发卡，进入坚守六十秒验证重开和 6000 次更新后的胜利。 |
| 2 | 动画显示回调 | `ExampleReanimationEvent` 对 `REANIM_PEASHOOTER` 设置 `FILTER_EFFECT_WASHED_OUT` | 场上豌豆射手动画变淡色（验证 `IReanimationEvent::OverrideColor` 与版本 guard） |
| 3 | 自定义场景背景 | 在 ModInit 中注册六种地形背景 | 检查六种背景的类型编号连续。「月下溪谷」继承 9×5 背景地图，「月下山坡」使用同一背景但由关卡覆盖为 12×8 的旱地。 |
| 4 | 界面、普通音效与 Foley | 在主菜单按住「试听」再松开 | 按下时播放普通音效，松开时播放两种 tap 之一。离开主菜单再返回，只出现一个按钮。 |
| 5 | 僵尸图鉴 | 默认注册 100 种，隐藏 002 | 仅启用本模板时，共 5 页。第 2 至 5 页首项依次是 001、027、052、077。第 5 页最后一格为空，前一格选中 Test Zombie 100。检查左右回绕、返回目录再进入、空格不改变选中项 |
| 6 | 自然出怪 | 最后一种权重为 1000，其他测试种类权重为 0 | 普通冒险关按原版规则选怪，出现时有青色血条，初始本体生命值为 500。每波不保证出现 |
| 7 | 新小推车 | 在选卡界面带上免费的小推车卡，放到草地空格 | 小推车从该格启动，上方有青色标记 |
| 8 | 新掉落物 | 小推车启动时掉落蓝底黄色加号 | 飞到阳光槽后增加 50 阳光，上限 9990 |
| 9 | 新场地物品 | 放卡的位置显示绿色倒计时条 | 经过 600 次更新后消失。可中途存档再读档，检查剩余时间是否延续 |
| 10 | 原版音乐管理 | 进入「音乐测试」 | 按 2 后等待 16 秒，确认显示「播放结束」。按 1 后暂停并恢复，检查音乐从暂停位置继续。按 3 停止，按回车完成关卡。 |

在 Config.h 里修改 TEST_ZOMBIE_COUNT 后重新编译 Release Win32。设为 1 可只测试自然出怪，设为 26 可检查 25 个可见条目刚好占满一页的情况，设为 27 可检查下一页只有一个条目。更换注册数量后请新开一局测试。

## 6. 编译与链接

- 模板通过注册器访问资源和额外类接口。
- 工程平台必须是 **Win32/x86**（游戏是 32 位进程）；解决方案已把 `Any CPU` 映射到 Win32。
- 工具集使用 `v145`。
