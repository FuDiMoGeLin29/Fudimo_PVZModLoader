#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/ChallengeScreen.h"

// 独立选关页保留原版 5×4 个按钮。用 MiniGameDefinition::SetChallengePage 填入关卡。
class INewChallengePage : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	// 注册时复制标题和可选短标签。标签为空时使用原版页码。标题也可返回本地化键。
	virtual const char* GetTitle() = 0;
	virtual const char* GetTabLabel() { return nullptr; }
	// 进入和离开期间再次对同一窗口调用 SetPage 会返回 false。
	virtual void Enter(ChallengeScreen* theScreen) {}
	virtual void Leave(ChallengeScreen* theScreen) {}
};
