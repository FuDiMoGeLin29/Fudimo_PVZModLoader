#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/MessageWidget.h"
#include "../PVZ/Lawn/Board.h"

// MessageWidget::SetLabel 和 Board::DisplayAdvice 可直接传入新增样式。
class INewMessageStyle : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual MessageStyle GetBaseStyle() { return MESSAGE_STYLE_HINT_LONG; }
	// 可修改持续帧数 mDuration，10000 及以上为常驻。
	virtual void Initialize(MessageWidget* theWidget) {}
	virtual void Update(MessageWidget* theWidget) {}
	virtual Sexy::Font* GetFont(MessageWidget* theWidget) { return nullptr; }
	virtual bool Draw(MessageWidget* theWidget, Sexy::Graphics* g) { return false; }
};

// 提示编号记录是否已显示，独立于消息样式。文本可返回 LawnStrings 的键。
class INewAdvice : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual const char* GetText(Board* theBoard) = 0;
	virtual MessageStyle GetMessageStyle(Board* theBoard) { return MESSAGE_STYLE_HINT_LONG; }
};
