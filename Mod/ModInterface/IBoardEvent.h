#pragma once
#include "Internal/ModInterface.h"
#include "Internal/EventStages.h"
#include "Internal/MiniGameWave.h"
#include "../PVZ/Lawn/LawnMower.h"

class Challenge;
class SeedBank;
class HitResult;
namespace Sexy { class Graphics; }

// 同时适用于原版和 Mod 关卡。由框架分发，Mod 无需另装同一地址的 Hook。
class IBoardEvent : public ModInterface
{
private:
	constexpr static int VTableVersion = 3;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }

	virtual void Initialize(Board* theBoard) {}
	virtual void PickZombieWave(Board* theBoard, int theWave, MiniGameWave& theZombies) {}
	virtual void InitLevel(Board* theBoard, Challenge* theChallenge) {}
	virtual void StartLevel(Board* theBoard) {}
	virtual void OnLoaded(Board* theBoard) {}
	virtual void OnWave(Board* theBoard, int theWave) {}
	virtual void Update(Board* theBoard) {}
	virtual void Draw(Board* theBoard, Sexy::Graphics* g) {}
	virtual void EndLevel(Board* theBoard, bool theWon) {}

	// 在原版种植检查前额外限制，返回 false 阻止种植，true 继续检查。
	virtual bool CanPlantAt(Board* theBoard, int theGridX, int theGridY, SeedType theType) { return true; }
	// 输入返回 true 消费该次操作，传给未消费输入的坐标相对 Board 控件。
	virtual bool KeyDown(Board* theBoard, int theKey) { return false; }
	virtual bool MouseDown(Board* theBoard, int x, int y, int theClickCount, HitResult* theHit) { return false; }
	virtual bool MouseUp(Board* theBoard) { return false; }
	virtual void MouseMove(Board* theBoard, int x, int y) {}
	// 可修改阳光收入。改为 0 或负数将取消这次收入。
	virtual void AddSunMoney(Board* theBoard, int& theAmount) {}
	// 原版已按行和地形选择初始或备用小推车。可改为注册的小推车类型，显式创建的对象不经过这里。
	virtual void ChooseLawnMower(Board* theBoard, int theRow, LawnMowerType& theType) {}

	// v2。战斗中优先于小游戏的 MapMouseWheel。返回 true 阻止后续处理。
	virtual bool MouseWheel(Board* theBoard, int x, int y, int theDelta) { return false; }
	// 选卡和战斗的上方卡槽共用，页码从 0 开始。读档还原页码时不触发，回调中不可再次翻页。
	virtual void SeedBankPageChanged(Board* theBoard, SeedBank* theBank, int theOldPage, int theNewPage) {}

	// v3。返回 true 接管当前阶段及其后续处理，详见 Internal/EventStages.h。
	static constexpr int StageVersion = 3;
	virtual bool OnBoardStage(Board* theBoard, const BoardEventContext& theEvent) { return false; }
};
