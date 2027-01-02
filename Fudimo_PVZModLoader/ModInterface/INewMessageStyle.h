#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/MessageWidget.h"
#include "../PVZ/Lawn/Board.h"

/// <summary>
/// 定义游戏消息的显示方式。
/// </summary>
/// <remarks>注册后可将样式编号传给 MessageWidget::SetLabel 或 Board::DisplayAdvice。</remarks>
class INewMessageStyle : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此消息样式类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 指定初始化消息控件时沿用的原版样式。
	/// </summary>
	/// <returns>基础 MessageStyle，默认使用 MESSAGE_STYLE_HINT_LONG。</returns>
	virtual MessageStyle GetBaseStyle() { return MESSAGE_STYLE_HINT_LONG; }
	/// <summary>
	/// 初始化消息样式和显示时长。
	/// </summary>
	/// <param name="theWidget">当前消息控件。</param>
	/// <remarks>可修改 mDuration。持续帧数达到 10000 时消息常驻。</remarks>
	virtual void Initialize(MessageWidget* theWidget) {}
	/// <summary>
	/// 按当前显示进度更新消息控件。
	/// </summary>
	/// <param name="theWidget">当前消息控件。</param>
	virtual void Update(MessageWidget* theWidget) {}
	/// <summary>
	/// 为本条消息选择字体。
	/// </summary>
	/// <param name="theWidget">当前消息控件。</param>
	/// <returns>要使用的字体，返回 nullptr 沿用默认字体。</returns>
	virtual Sexy::Font* GetFont(MessageWidget* theWidget) { return nullptr; }
	/// <summary>
	/// 绘制当前消息。
	/// </summary>
	/// <param name="theWidget">当前消息控件。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <returns>返回 true 接管本次绘制，返回 false 继续原版绘制。</returns>
	virtual bool Draw(MessageWidget* theWidget, Sexy::Graphics* g) { return false; }
};

/// <summary>
/// 定义关卡提示的内容和样式。
/// </summary>
/// <remarks>游戏按提示编号记录是否显示过，同一消息样式可供多个提示使用。</remarks>
class INewAdvice : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此关卡提示类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 取得当前关卡中要显示的提示。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <returns>提示文字或 LawnStrings 本地化键。</returns>
	virtual const char* GetText(Board* theBoard) = 0;
	/// <summary>
	/// 指定本条提示使用的消息样式。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <returns>原版或新增样式，默认使用 MESSAGE_STYLE_HINT_LONG。</returns>
	virtual MessageStyle GetMessageStyle(Board* theBoard) { return MESSAGE_STYLE_HINT_LONG; }
};
