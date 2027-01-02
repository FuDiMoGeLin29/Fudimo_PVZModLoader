#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/LawnDialog.h"

/// <summary>
/// 通过 LawnApp::DoDialog 打开自定义对话框。
/// </summary>
/// <remarks>将注册编号传给原版入口，沿用原有的标题、正文、按钮组合和模态参数。</remarks>
class INewDialog : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此对话框类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 初始化本次创建的对话框。
	/// </summary>
	/// <param name="theDialog">新建的游戏对话框。</param>
	virtual void Initialize(Sexy::Dialog* theDialog) {}
	/// <summary>
	/// 响应对话框中的确认或取消操作。
	/// </summary>
	/// <param name="theDialog">当前对话框。</param>
	/// <param name="theButtonId">Sexy::Dialog::ID_YES 或 Sexy::Dialog::ID_NO。</param>
	/// <returns>返回 true 自动关闭对话框，返回 false 保持打开。</returns>
	virtual bool ButtonDepress(Sexy::Dialog* theDialog, int theButtonId) { return true; }
	/// <summary>
	/// 对话框移除时清理对应的状态。
	/// </summary>
	/// <param name="theDialog">即将移除的对话框。</param>
	virtual void Removed(Sexy::Dialog* theDialog) {}
};
