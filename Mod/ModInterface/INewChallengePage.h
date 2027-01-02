#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/ChallengeScreen.h"

/// <summary>
/// 定义含 5 列、4 行关卡按钮的独立选关页。
/// </summary>
/// <remarks>通过 MiniGameDefinition::SetChallengePage 指定所属关卡页，注册时复制标题和标签。</remarks>
class INewChallengePage : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此选关页类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 取得选关页顶部的标题。
	/// </summary>
	/// <returns>标题文字或本地化键，注册时复制。</returns>
	virtual const char* GetTitle() = 0;
	/// <summary>
	/// 指定底部页签的短标签。
	/// </summary>
	/// <returns>页签文字，返回 nullptr 或空字符串时使用原版页码。</returns>
	virtual const char* GetTabLabel() { return nullptr; }
	/// <summary>
	/// 进入此选关页时更新页面状态。
	/// </summary>
	/// <param name="theScreen">当前选关窗口。</param>
	/// <remarks>回调中对同一窗口再次调用 SetPage 会返回 false。</remarks>
	virtual void Enter(ChallengeScreen* theScreen) {}
	/// <summary>
	/// 离开此选关页时清理页面状态。
	/// </summary>
	/// <param name="theScreen">当前选关窗口。</param>
	/// <remarks>回调中对同一窗口再次调用 SetPage 会返回 false。</remarks>
	virtual void Leave(ChallengeScreen* theScreen) {}
};
