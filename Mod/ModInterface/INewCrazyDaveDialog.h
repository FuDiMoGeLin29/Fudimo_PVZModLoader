#pragma once
#include "Internal/ModInterface.h"
#include "Internal/CrazyDaveDialog.h"

/// <summary>
/// 定义带有步骤、完成条件和进度恢复的戴夫对话或教学。
/// </summary>
/// <remarks>通过 RegisterNewCrazyDaveDialog 登记，由 Board::StartCrazyDaveDialog 启动。</remarks>
class INewCrazyDaveDialog : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此戴夫对话类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 指定此对话脚本包含的步骤数量。
	/// </summary>
	/// <returns>至少为 1 的步骤总数。</returns>
	virtual int GetStepCount() = 0;
	/// <summary>
	/// 进入或恢复某一步骤时读取展示和教学配置。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theStep">从 0 开始的当前步骤编号。</param>
	/// <returns>该步的台词、提示、目标及完成条件。</returns>
	/// <remarks>返回的文本须保持有效至本次读取结束。恢复进度时会重新读取，请勿在这里发奖或创建对象。</remarks>
	virtual CrazyDaveStep GetStep(Board* theBoard, int theStep) = 0;
	/// <summary>
	/// 标识对话进度对应的脚本版本。
	/// </summary>
	/// <returns>从 1 开始的版本号。</returns>
	/// <remarks>步骤含义或顺序发生不兼容变化时请递增，旧进度不会用于新脚本。</remarks>
	virtual int GetSaveVersion() { return 1; }
	/// <summary>
	/// 进入本步时设置教学状态。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theStep">从 0 开始的当前步骤编号。</param>
	/// <param name="theRestored">从存档恢复本步时为 true，可据此避免重复发放物品。</param>
	virtual void OnStepBegin(Board* theBoard, int theStep, bool theRestored) {}
	/// <summary>
	/// 在正常游戏帧中检查本步的自定义完成条件。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theStep">从 0 开始的当前步骤编号。</param>
	/// <param name="theTicks">本步已进行的游戏更新次数。</param>
	/// <returns>返回 true 立即完成本步，返回 false 继续检查脚本条件。</returns>
	/// <remarks>菜单暂停期间不调用。</remarks>
	virtual bool UpdateStep(Board* theBoard, int theStep, int theTicks) { return false; }
	/// <summary>
	/// 在本步结束时清理指引并处理后续行为。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theStep">从 0 开始的当前步骤编号。</param>
	virtual void OnStepEnd(Board* theBoard, int theStep) {}
	/// <summary>
	/// 在整个脚本结束或中断时清理教学状态。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theCompleted">完整执行脚本时为 true，中途结束时为 false。</param>
	virtual void OnEnd(Board* theBoard, bool theCompleted) {}
};
