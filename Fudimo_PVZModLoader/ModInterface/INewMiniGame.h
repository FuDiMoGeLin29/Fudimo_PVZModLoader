#pragma once
#include "Internal/EventStages.h"
#include "Internal/ModInterface.h"
#include "IObjectSave.h"
#include "IMiniGameMap.h"
#include "Internal/MiniGameDefinition.h"
#include "Internal/MiniGameSettings.h"
#include "Internal/MiniGameWave.h"
#include "../PVZ/Lawn/Board.h"
#include "../PVZ/Lawn/SeedPacket.h"
#include "../PVZ/Lawn/Zombie.h"

class HitResult;
/// <summary>
/// 以当前 Board 为存读档对象的小游戏自定义数据接口。
/// </summary>
typedef IObjectSave<Board> IMiniGameSave;

/// <summary>
/// 小游戏本次更新后请求的关卡状态。
/// </summary>
enum MiniGameResult
{
	/// <summary>
	/// 继续本局游戏。
	/// </summary>
	MINIGAME_PLAYING,
	/// <summary>
	/// 请求发放通关奖励。
	/// </summary>
	/// <remarks>首次通关发放奖杯，重玩发放钱袋。领取并结算后调用 EndLevel 并将 theWon 设为 true。</remarks>
	MINIGAME_WIN,
	/// <summary>
	/// 请求按失败流程结束本局。
	/// </summary>
	MINIGAME_LOSE
};

/// <summary>
/// 定义新增小游戏的关卡设置、玩法和存档行为。
/// </summary>
/// <remarks>
/// 只配置关卡时实现 GetMiniGameDefinition 即可。通过 IObjectRegistry::RegisterNewMiniGame 登记后，框架会分配独立的 GameMode。
/// </remarks>
class INewMiniGame : public ModInterface
{
public:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	static constexpr int VTableVersion = 8;
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 8。</returns>
	int GetVTableVersion() override { return VTableVersion; }
	/// <summary>
	/// 提供注册关卡所需的基础定义。
	/// </summary>
	/// <returns>包含标题、选关位置、背景、波数和卡组等内容的关卡定义。</returns>
	virtual MiniGameDefinition GetMiniGameDefinition() = 0;
	/// <summary>
	/// 指定用于关卡存档和奖杯记录的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的关卡标识。返回 nullptr 时按关卡名称识别。</returns>
	/// <remarks>修改关卡标题时保留此标识，可以继续关联原有的存档和奖杯记录。</remarks>
	virtual const char* GetLevelId() { return nullptr; }
	/// <summary>
	/// 新开或重开关卡时初始化本局状态。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <remarks>此时已确定场地背景，尚未生成出怪波次。续关时使用 OnLoaded。</remarks>
	virtual void Initialize(Board* theBoard) {}
	/// <summary>
	/// 在生成出怪表时调整指定波次的僵尸。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theWave">正在配置的波次索引，从 0 开始。</param>
	/// <param name="theZombies">可修改的本波名单。调用 Clear 后可用 Add 重新编排。</param>
	/// <remarks>名单会传给后续监听器，回调结束后不要保存它的地址。</remarks>
	virtual void PickZombieWave(Board* theBoard, int theWave, MiniGameWave& theZombies) {}
	/// <summary>
	/// 新局正式开始时布置场地或启动玩法。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <remarks>续关会恢复原有状态，此时使用 OnLoaded。</remarks>
	virtual void StartLevel(Board* theBoard) {}
	/// <summary>
	/// 在一波僵尸即将出场时处理本波逻辑。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theWave">即将出场的波次索引，从 0 开始。</param>
	virtual void OnWave(Board* theBoard, int theWave) {}
	/// <summary>
	/// 更新本局玩法并决定是否请求通关或失败。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <returns>继续游戏返回 MINIGAME_PLAYING，通关返回 MINIGAME_WIN，失败返回 MINIGAME_LOSE。</returns>
	/// <remarks>暂停、选卡和等待领取通关奖励时不推进此回调。</remarks>
	virtual MiniGameResult Update(Board* theBoard) { return MINIGAME_PLAYING; }
	/// <summary>
	/// 在关卡绘制时追加本局的画面内容。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	virtual void Draw(Board* theBoard, Sexy::Graphics* g) {}
	/// <summary>
	/// 在原版种植检查前增加种植限制。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theGridX">从 0 开始的格子列号。</param>
	/// <param name="theGridY">从 0 开始的格子行号。</param>
	/// <param name="theType">准备种植的植物类型。</param>
	/// <returns>返回 false 禁止种植，返回 true 继续其余检查。</returns>
	virtual bool CanPlantAt(Board* theBoard, int theGridX, int theGridY, SeedType theType) { return true; }
	/// <summary>
	/// 自定义传送带有空位时选择下一张卡。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theSeed">框架本次选出的候选卡片。</param>
	/// <param name="theNextDelay">下次尝试发卡前等待的更新次数，小于 1 时按 1 处理。</param>
	/// <returns>本次要发放的 SeedType，返回 SEED_NONE 跳过本次发卡。</returns>
	virtual SeedType PickConveyorSeed(Board* theBoard, SeedType theSeed, int& theNextDelay) { return theSeed; }
	/// <summary>
	/// 在基础关卡定义之上配置原版场地参数。
	/// </summary>
	/// <param name="theSettings">接收关卡参数的可写对象，保留默认值的项目沿用对应规则。</param>
	virtual void GetLevelSettings(MiniGameSettings& theSettings) {}
	/// <summary>
	/// 在关卡初始化阶段调整挑战模式的状态。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theChallenge">此场地对应的 Challenge 实例。</param>
	virtual void InitLevel(Board* theBoard, Challenge* theChallenge) {}
	/// <summary>
	/// 处理场地上的鼠标按下事件。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="x">相对 Board 控件的横坐标，单位为像素。</param>
	/// <param name="y">相对 Board 控件的纵坐标，单位为像素。</param>
	/// <param name="theClickCount">由游戏传入的鼠标点击计数。</param>
	/// <param name="theHit">游戏对本次点击的命中检测结果。</param>
	/// <returns>返回 true 消费本次点击，返回 false 继续传递。</returns>
	virtual bool MouseDown(Board* theBoard, int x, int y, int theClickCount, HitResult* theHit) { return false; }
	/// <summary>
	/// 处理场地上的鼠标释放事件。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <returns>返回 true 消费本次释放操作，返回 false 继续传递。</returns>
	virtual bool MouseUp(Board* theBoard) { return false; }
	/// <summary>
	/// 跟踪鼠标在场地控件上的移动。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="x">相对 Board 控件的横坐标，单位为像素。</param>
	/// <param name="y">相对 Board 控件的纵坐标，单位为像素。</param>
	virtual void MouseMove(Board* theBoard, int x, int y) {}
	/// <summary>
	/// 处理关卡内按下的键。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theKey">游戏收到的按键码。</param>
	/// <returns>返回 true 消费本次输入，返回 false 继续传递。</returns>
	virtual bool KeyDown(Board* theBoard, int theKey) { return false; }
	/// <summary>
	/// 关卡结束时处理胜负结果。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theWon">获胜时为 true，否则为 false。</param>
	virtual void EndLevel(Board* theBoard, bool theWon) {}

	/// <summary>
	/// 提供本关自定义玩法的存读档接口。
	/// </summary>
	/// <returns>生命周期与关卡一致的保存接口，返回 nullptr 表示没有额外数据。</returns>
	virtual IMiniGameSave* GetMiniGameSave() { return nullptr; }
	/// <summary>
	/// 标识本关自定义存档的数据格式。
	/// </summary>
	/// <returns>从 1 开始的存档版本号。</returns>
	/// <remarks>修改了与旧数据不兼容的布局时应提高版本号。</remarks>
	virtual int GetSaveVersion() { return 1; }
	/// <summary>
	/// 续关恢复场地和自定义数据后重建运行时状态。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <remarks>续关不会重新调用 Initialize、InitLevel 和 StartLevel。</remarks>
	virtual void OnLoaded(Board* theBoard) {}

	/// <summary>
	/// 为本关提供完整的地形和镜头设置。
	/// </summary>
	/// <param name="theMap">接收本关地图定义的对象。</param>
	/// <returns>返回 true 使用本关地图，返回 false 沿用背景地图。两者都未指定时使用原版场地。</returns>
	/// <remarks>本关地图整体覆盖背景地图，地形数组须在关卡注册完成前保持有效。</remarks>
	virtual bool GetMapDefinition(LawnMapDefinition& theMap) { return false; }
	/// <summary>
	/// 场地绑定自定义地图后初始化地图相关状态。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theMap">当前关卡绑定的自定义地图。</param>
	/// <param name="theLoading">续关恢复时为 true，新开关卡时为 false。</param>
	/// <remarks>地图接口由框架持有，仅在本局有效。</remarks>
	virtual void OnMapReady(Board* theBoard, IMiniGameMap* theMap, bool theLoading) {}
	/// <summary>
	/// 在底图和场景效果之后、场上单位之前绘制地图装饰。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theMap">当前关卡绑定的自定义地图。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>使用世界坐标。图形上下文已应用镜头平移、缩放和画面裁剪。</remarks>
	virtual void DrawMap(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) {}
	/// <summary>
	/// 处理落在自定义地图格子上的点击。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theMap">当前关卡绑定的自定义地图。</param>
	/// <param name="theCell">鼠标命中的格子及其世界坐标。</param>
	/// <param name="theClickCount">由游戏传入的鼠标点击计数。</param>
	/// <returns>返回 true 消费点击，返回 false 继续原版种植和工具处理。</returns>
	virtual bool MapMouseDown(Board* theBoard, IMiniGameMap* theMap, const MiniGameCell& theCell, int theClickCount) { return false; }

	/// <summary>
	/// 战斗中在地图视口内处理鼠标滚轮。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theMap">当前关卡绑定的自定义地图。</param>
	/// <param name="x">鼠标的游戏屏幕横坐标。</param>
	/// <param name="y">鼠标的游戏屏幕纵坐标。</param>
	/// <param name="theDelta">滚轮变化量，向上滚动为正。</param>
	/// <returns>返回 true 消费本次滚轮输入，返回 false 继续传给当前控件。</returns>
	/// <remarks>可把 x 和 y 作为 SetZoom 的缩放中心。</remarks>
	virtual bool MapMouseWheel(Board* theBoard, IMiniGameMap* theMap, int x, int y, int theDelta) { return false; }

	/// <summary>
	/// 在原版选择图片前绘制完整地图底图。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theMap">当前关卡绑定的自定义地图。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <returns>返回 true 跳过原版底图，返回 false 继续选择底图。</returns>
	/// <remarks>坐标系与 DrawMap 一致。局部装饰请放在 DrawMap 中绘制。</remarks>
	virtual bool DrawMapBackdrop(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) { return false; }

	/// <summary>
	/// 在僵尸进屋时绘制门内背景。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theMap">当前自定义地图。没有地图时为 nullptr。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <returns>返回 true 接管该层，可留空隐藏。返回 false 交给背景处理。</returns>
	/// <remarks>有地图时使用已应用镜头变换的世界坐标，否则使用 Board 坐标。各层独立处理，自定义地图默认隐藏原版门。</remarks>
	virtual bool DrawHouseDoorBottom(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) { return false; }
	/// <summary>
	/// 在僵尸进屋时绘制前景门框或墙面遮罩。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theMap">当前自定义地图。没有地图时为 nullptr。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <returns>返回 true 接管该层，可留空隐藏。返回 false 交给背景处理。</returns>
	/// <remarks>有地图时使用已应用镜头变换的世界坐标，否则使用 Board 坐标。各层独立处理，自定义地图默认隐藏原版门。</remarks>
	virtual bool DrawHouseDoorTop(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) { return false; }

	/// <summary>开始支持分阶段回调的最低虚表版本。</summary>
	static constexpr int StageVersion = 8;
	/// <summary>
	/// 在关卡场地操作的指定阶段决定是否继续原版处理。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theEvent">当前阶段及其上下文，所含指针仅在回调期间有效。</param>
	/// <returns>返回 true 请求跳过当前阶段及本次操作的后续原版处理，返回 false 保留原有决定。</returns>
	/// <remarks>仅在当前小游戏触发，先于全局 IBoardEvent。已完成的阶段不会回滚。各阶段的可用字段见 Internal/EventStages.h。</remarks>
	virtual bool OnBoardStage(Board* theBoard, const BoardEventContext& theEvent) { return false; }
};
