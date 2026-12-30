#pragma once
#include "Internal/EventStages.h"
#include "Internal/ModInterface.h"
#include "IObjectSave.h"
#include "IMiniGameMap.h"
#include "Internal/MiniGameDefinition.h"
#include "Internal/MiniGameSettings.h"
#include "Internal/MiniGameWave.h"
#include "../PVZ/Lawn/Board.h"
#include "../PVZ/Lawn/SeedPacket.h"
#include "../PVZ/Lawn/Zombie.h"

class HitResult;
using IMiniGameSave = IObjectSave<Board>;

enum MiniGameResult
{
	MINIGAME_PLAYING,
	// 请求原版掉落通关奖励。首次为奖杯，重玩为钱袋。领取并结算后才调用 EndLevel(..., true)。
	MINIGAME_WIN,
	MINIGAME_LOSE
};

class INewMiniGame : public ModInterface
{
public:
	static constexpr int VTableVersion = 8;
	int GetVTableVersion() override { return VTableVersion; }
	virtual MiniGameDefinition GetMiniGameDefinition() = 0;
	//同一个 Mod 内保持唯一。返回空指针时用关卡名称识别存档和奖杯。
	virtual const char* GetLevelId() { return nullptr; }
	//每次进关或重开都会调用。此时背景已经确定，尚未生成波次。
	virtual void Initialize(Board* theBoard) {}
	virtual void PickZombieWave(Board* theBoard, int theWave, MiniGameWave& theZombies) {}
	virtual void StartLevel(Board* theBoard) {}
	virtual void OnWave(Board* theBoard, int theWave) {}
	virtual MiniGameResult Update(Board* theBoard) { return MINIGAME_PLAYING; }
	virtual void Draw(Board* theBoard, Sexy::Graphics* g) {}
	virtual bool CanPlantAt(Board* theBoard, int theGridX, int theGridY, SeedType theType) { return true; }
	//仅在自定义传送带有空位时调用。返回 SEED_NONE 跳过本次发卡。
	virtual SeedType PickConveyorSeed(Board* theBoard, SeedType theSeed, int& theNextDelay) { return theSeed; }
	//原版字段和玩法扩展。处理输入时返回 true 可以阻止原版继续处理。
	virtual void GetLevelSettings(MiniGameSettings& theSettings) {}
	virtual void InitLevel(Board* theBoard, Challenge* theChallenge) {}
	virtual bool MouseDown(Board* theBoard, int x, int y, int theClickCount, HitResult* theHit) { return false; }
	virtual bool MouseUp(Board* theBoard) { return false; }
	virtual void MouseMove(Board* theBoard, int x, int y) {}
	virtual bool KeyDown(Board* theBoard, int theKey) { return false; }
	virtual void EndLevel(Board* theBoard, bool theWon) {}

	//第 2 版。保存接口的生命周期与关卡相同。修改不兼容的数据格式时提高版本号。
	virtual IMiniGameSave* GetMiniGameSave() { return nullptr; }
	virtual int GetSaveVersion() { return 1; }
	//原版场地和自定义数据已恢复。续关不会重新调用 Initialize、InitLevel 和 StartLevel。
	virtual void OnLoaded(Board* theBoard) {}

	//第 3 版。返回 true 时使用本关完整地图，返回 false 时沿用背景地图。两者都未设置时使用原版场地。地图接口由框架管理，仅在本局有效。
	virtual bool GetMapDefinition(LawnMapDefinition& theMap) { return false; }
	virtual void OnMapReady(Board* theBoard, IMiniGameMap* theMap, bool theLoading) {}
	//在背景之后、单位之前绘制。g 已按镜头平移和缩放，保留游戏画面的裁剪范围，使用世界坐标。
	virtual void DrawMap(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) {}
	//返回 true 消费点击，返回 false 继续原版的种植与工具处理。
	virtual bool MapMouseDown(Board* theBoard, IMiniGameMap* theMap, const MiniGameCell& theCell, int theClickCount) { return false; }

	//第 5 版。游戏进行中，鼠标位于地图视口内时调用。坐标为游戏屏幕坐标，向上滚动为正。
	//返回 true 消费滚轮事件，返回 false 继续传递给当前控件。
	virtual bool MapMouseWheel(Board* theBoard, IMiniGameMap* theMap, int x, int y, int theDelta) { return false; }

	// 第 6 版。在原版选取底图之前调用，使用与 DrawMap 相同的世界坐标。
	// 画完整张底图后返回 true，跳过原版底图。返回 false 时继续选图。
	// 局部装饰仍用 DrawMap，它在底图和原版场景效果之后调用。
	virtual bool DrawMapBackdrop(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) { return false; }

	// 第 7 版。僵尸进家时，Bottom 绘制门内背景，Top 在原版遮罩层绘制门框或墙面。
	// 有地图时用 DrawMap 的世界坐标，镜头变换已应用。无地图时 theMap 为空，使用 Board 坐标。
	// 每层独立处理。返回 true 表示已接管该层（可以留空），false 交给背景。
	// 自定义地图默认隐藏原版门，即使关卡借用了原版背景编号。
	virtual bool DrawHouseDoorBottom(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) { return false; }
	virtual bool DrawHouseDoorTop(Board* theBoard, IMiniGameMap* theMap, Sexy::Graphics* g) { return false; }

	// v8。只在当前小游戏内触发，优先于全局 IBoardEvent。
	static constexpr int StageVersion = 8;
	virtual bool OnBoardStage(Board* theBoard, const BoardEventContext& theEvent) { return false; }
};
