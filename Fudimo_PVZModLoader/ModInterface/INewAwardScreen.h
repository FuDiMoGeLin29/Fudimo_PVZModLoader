#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/AwardScreen.h"

/// <summary>
/// 定义沿用原版淡入效果和按钮的奖励界面。
/// </summary>
/// <remarks>使用 LawnApp::ShowAwardScreen 创建。</remarks>
class INewAwardScreen : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此奖励界面类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 奖励界面创建后初始化本次展示的内容。
	/// </summary>
	/// <param name="theScreen">当前奖励界面。</param>
	virtual void Initialize(AwardScreen* theScreen) {}
	/// <summary>
	/// 更新奖励界面的动画和交互状态。
	/// </summary>
	/// <param name="theScreen">当前奖励界面。</param>
	virtual void Update(AwardScreen* theScreen) {}
	/// <summary>
	/// 绘制奖励界面的自定义内容。
	/// </summary>
	/// <param name="theScreen">当前奖励界面。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	virtual void Draw(AwardScreen* theScreen, Sexy::Graphics* g) = 0;
	/// <summary>
	/// 处理鼠标、回车或空格触发的开始按钮操作。
	/// </summary>
	/// <param name="theScreen">当前奖励界面。</param>
	/// <returns>返回 true 表示已自行处理，返回 false 按原版流程回到主菜单。</returns>
	virtual bool StartButtonPressed(AwardScreen* theScreen) { return false; }
	/// <summary>
	/// 在奖励界面移除时清理本次展示的引用。
	/// </summary>
	/// <param name="theScreen">当前奖励界面。</param>
	virtual void Removed(AwardScreen* theScreen) {}
};
