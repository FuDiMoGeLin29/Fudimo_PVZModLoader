#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "Internal/MiniGameWave.h"
#include "../PVZ/Lawn/LawnMower.h"

class Challenge;
class SeedBank;
class HitResult;
namespace Sexy { class Graphics; }

/// <summary>
/// 监听原版关卡和 Mod 关卡的公共场地事件。
/// </summary>
/// <remarks>通过 RegisterBoardEvent 登记。框架负责统一分发，无需重复安装同一事件的回调。</remarks>
class IBoardEvent : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 3;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 3。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }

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
	/// 在关卡初始化阶段调整挑战模式的状态。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theChallenge">此场地对应的 Challenge 实例。</param>
	virtual void InitLevel(Board* theBoard, Challenge* theChallenge) {}
	/// <summary>
	/// 新局正式开始时布置场地或启动玩法。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <remarks>续关会恢复原有状态，此时使用 OnLoaded。</remarks>
	virtual void StartLevel(Board* theBoard) {}
	/// <summary>
	/// 续关恢复场地和自定义数据后重建运行时状态。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <remarks>续关不会重新调用 Initialize、InitLevel 和 StartLevel。</remarks>
	virtual void OnLoaded(Board* theBoard) {}
	/// <summary>
	/// 在一波僵尸即将出场时处理本波逻辑。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theWave">即将出场的波次索引，从 0 开始。</param>
	virtual void OnWave(Board* theBoard, int theWave) {}
	/// <summary>
	/// 在可操作的战斗帧中更新全局场地逻辑。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	virtual void Update(Board* theBoard) {}
	/// <summary>
	/// 在关卡绘制时追加本局的画面内容。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	virtual void Draw(Board* theBoard, Sexy::Graphics* g) {}
	/// <summary>
	/// 关卡结束时处理胜负结果。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theWon">获胜时为 true，否则为 false。</param>
	virtual void EndLevel(Board* theBoard, bool theWon) {}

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
	/// 处理关卡内按下的键。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theKey">游戏收到的按键码。</param>
	/// <returns>返回 true 消费本次输入，返回 false 继续传递。</returns>
	virtual bool KeyDown(Board* theBoard, int theKey) { return false; }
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
	/// 调整本次增加的阳光数量。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theAmount">将要入账的阳光数，改为 0 或负数时取消本次收入。</param>
	virtual void AddSunMoney(Board* theBoard, int& theAmount) {}
	/// <summary>
	/// 按行调整初始小推车或备用小推车的类型。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theRow">从 0 开始的行号。</param>
	/// <param name="theType">原版已根据地形选定的类型，可以替换为已注册的新类型。</param>
	/// <remarks>显式创建的小推车不经过此回调。</remarks>
	virtual void ChooseLawnMower(Board* theBoard, int theRow, LawnMowerType& theType) {}

	/// <summary>
	/// 在战斗中优先于小游戏的 MapMouseWheel 处理滚轮。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="x">鼠标在游戏画面内的横坐标。</param>
	/// <param name="y">鼠标在游戏画面内的纵坐标。</param>
	/// <param name="theDelta">滚轮变化量，向上滚动为正。</param>
	/// <returns>返回 true 停止传递，返回 false 继续处理。</returns>
	virtual bool MouseWheel(Board* theBoard, int x, int y, int theDelta) { return false; }
	/// <summary>
	/// 选卡或战斗时在上方卡槽翻页后接收通知。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theBank">选卡或战斗时的卡槽栏。</param>
	/// <param name="theOldPage">切换前的页码，从 0 开始。</param>
	/// <param name="theNewPage">切换后的页码，从 0 开始。</param>
	/// <remarks>读档恢复页码时不触发，请勿在此回调中再次翻页。</remarks>
	virtual void SeedBankPageChanged(Board* theBoard, SeedBank* theBank, int theOldPage, int theNewPage) {}

	/// <summary>开始支持分阶段回调的最低虚表版本。</summary>
	static constexpr int StageVersion = 3;
	/// <summary>
	/// 在关卡场地操作的指定阶段决定是否继续原版处理。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theEvent">当前阶段及其上下文，所含指针仅在回调期间有效。</param>
	/// <returns>返回 true 请求跳过当前阶段及本次操作的后续原版处理，返回 false 保留原有决定。</returns>
	/// <remarks>已完成的阶段不会回滚。各阶段的可用字段见 Internal/EventStages.h。</remarks>
	virtual bool OnBoardStage(Board* theBoard, const BoardEventContext& theEvent) { return false; }
};
