#pragma once
#include "Internal/ModInterface.h"
#include "Internal/SceneEffectTypes.h"
#include "../PVZ/Lawn/Cutscene.h"
#include "../PVZ/Lawn/LawnApp.h"

/// <summary>
/// 控制关卡开场和僵尸进屋时的过场。
/// </summary>
/// <remarks>通过 Board::SetCutSceneType 启用，以 theScene 区分两种场景。</remarks>
class INewCutScene : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此过场类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 进入指定场景时初始化过场。
	/// </summary>
	/// <param name="theCutScene">正在运行的过场对象。</param>
	/// <param name="theScene">标识开场或僵尸进屋的游戏场景。</param>
	virtual void Start(CutScene* theCutScene, GameScenes theScene) {}
	/// <summary>
	/// 推进一帧过场。
	/// </summary>
	/// <param name="theCutScene">正在运行的过场对象。</param>
	/// <param name="theScene">标识开场或僵尸进屋的游戏场景。</param>
	/// <returns>返回 true 由 Mod 推进时间，返回 false 继续原版 CutScene::Update。</returns>
	virtual bool Update(CutScene* theCutScene, GameScenes theScene) { return false; }
	/// <summary>
	/// 在场地绘制结束后使用界面坐标绘制过场。
	/// </summary>
	/// <param name="theCutScene">正在运行的过场对象。</param>
	/// <param name="theScene">标识开场或僵尸进屋的游戏场景。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	virtual void Draw(CutScene* theCutScene, GameScenes theScene, Sexy::Graphics* g) {}
	/// <summary>
	/// 处理过场中的鼠标按下操作。
	/// </summary>
	/// <param name="theCutScene">正在运行的过场对象。</param>
	/// <param name="theScene">标识开场或僵尸进屋的游戏场景。</param>
	/// <returns>返回 true 消费输入并阻止原版跳过过场。</returns>
	virtual bool MouseDown(CutScene* theCutScene, GameScenes theScene) { return false; }
	/// <summary>
	/// 处理过场中的按键。
	/// </summary>
	/// <param name="theCutScene">正在运行的过场对象。</param>
	/// <param name="theScene">标识开场或僵尸进屋的游戏场景。</param>
	/// <param name="theKey">按下的游戏按键码。</param>
	/// <returns>返回 true 消费输入并阻止原版跳过过场。</returns>
	virtual bool KeyDown(CutScene* theCutScene, GameScenes theScene, Sexy::KeyCode theKey) { return false; }
	/// <summary>
	/// 结束过场并清理当前场景的临时状态。
	/// </summary>
	/// <param name="theCutScene">正在运行的过场对象。</param>
	/// <param name="theScene">标识开场或僵尸进屋的游戏场景。</param>
	virtual void End(CutScene* theCutScene, GameScenes theScene) {}
};
