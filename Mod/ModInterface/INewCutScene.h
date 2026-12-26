#pragma once
#include "Internal/ModInterface.h"
#include "Internal/SceneEffectTypes.h"
#include "../PVZ/Lawn/Cutscene.h"
#include "../PVZ/Lawn/LawnApp.h"

// Board::SetCutSceneType 对本关的开场和僵尸进家生效。通过 theScene 区分两种过场。
class INewCutScene : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	virtual void Start(CutScene* theCutScene, GameScenes theScene) {}
	// 返回 true 时本帧由 Mod 推进时间。返回 false 时继续执行 1051 的 CutScene::Update。
	virtual bool Update(CutScene* theCutScene, GameScenes theScene) { return false; }
	// 场地绘制结束后调用，使用界面坐标。处理输入后返回 true 可阻止原版跳过该过场。
	virtual void Draw(CutScene* theCutScene, GameScenes theScene, Sexy::Graphics* g) {}
	virtual bool MouseDown(CutScene* theCutScene, GameScenes theScene) { return false; }
	virtual bool KeyDown(CutScene* theCutScene, GameScenes theScene, Sexy::KeyCode theKey) { return false; }
	virtual void End(CutScene* theCutScene, GameScenes theScene) {}
};
