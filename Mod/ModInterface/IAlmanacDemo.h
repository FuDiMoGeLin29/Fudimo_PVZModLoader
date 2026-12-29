#pragma once
#include "Internal/ModInterface.h"
#include "Internal/AlmanacDemoActor.h"
#include "Internal/LawnMapDefinition.h"
#include "../PVZ/Lawn/SeedPacket.h"
#include "../PVZ/Lawn/Zombie.h"
#include "../PVZ/Lawn/Coin.h"

class IExtraClass;
class Plant;
class Zombie;
class ModGameObject;

// 对象按配置顺序编号，0 是图鉴主角，1..N 是依次添加的对象。
// 未出场、已死亡或类型不匹配时返回 nullptr。只在回调期间使用，不要保存指针。
class IAlmanacDemoFrame : public ModInterface
{
public:
	int GetVTableVersion() override { return 3; }
	virtual int GetState() = 0;
	virtual int GetFrame() = 0;
	virtual Board* GetBoard() = 0;
	virtual IExtraClass* GetExtraClass() = 0;
	virtual Plant* GetPlant(int theActor = 0) = 0;
	virtual Zombie* GetZombie(int theActor = 0) = 0;
	// 提示文字会立即复制。可选图片由作者持有，传空文本关闭气泡。
	virtual void SetHint(const char* theText, const char* theSecondLine = nullptr, Sexy::Image* theIcon = nullptr) = 0;
	// 以主角为中心的演示范围圈，半径为地图像素，0 表示关闭。
	virtual void SetRange(int theRadius) = 0;
	virtual void SetMeter(int theValue, int theMax, const char* theLabel = nullptr) = 0;

	// 第 2 版。编号与 GetPlant、GetZombie 共用，掉落卡片也用 GetCoin 读取。
	virtual GridItem* GetGridItem(int theActor) = 0;
	virtual Projectile* GetProjectile(int theActor) = 0;
	virtual Coin* GetCoin(int theActor) = 0;
	virtual LawnMower* GetLawnMower(int theActor) = 0;
	virtual ModGameObject* GetGameObject(int theActor) = 0;
	virtual Reanimation* GetReanimation(int theActor) = 0;
	virtual TodParticleSystem* GetParticleSystem(int theActor) = 0;
	virtual Trail* GetTrail(int theActor) = 0;
	virtual Attachment* GetAttachment(int theActor) = 0;

	// 第 3 版。未出场也可查询配置，实际对象仍用 GetPlant、GetZombie 等取得。
	virtual const char* GetStateName() = 0;
	virtual int GetActorCount() = 0;
	virtual int GetDuration() = 0;
	virtual int FindActor(const char* theName) = 0;
	virtual bool GetActorInfo(int theActor, AlmanacDemoActorInfo& theInfo) = 0;
	// 只移动用 AddAttachment 添加的独立附件。使用 Board 坐标，位置保留至下次移动。
	virtual bool SetAttachmentPosition(int theActor, float theX, float theY) = 0;
};

// 只在 ConfigureAlmanacDemo 中使用。地图会立即复制，演员按出场时间和添加顺序生成。
// 先 SetMap，再添加场地对象。再次 SetMap 会清空前面的布置。
// 主角由图鉴自动创建，坐标为从 0 开始的列和行。时间单位为游戏更新帧。
class IAlmanacDemo : public ModInterface
{
public:
	int GetVTableVersion() override { return 3; }
	// 单状态可直接 SetMap。重新设置数量会清空所有状态。编号从 0 开始。
	virtual bool SetStateCount(int theCount) = 0;
	virtual bool SelectState(int theIndex, const char* theName = nullptr) = 0;
	virtual bool SetMap(BackgroundType theBackground, int theColumn, int theRow,
		int theDuration = 1000, const LawnMapDefinition* theLayout = nullptr) = 0;

	// 相对主角初始位置。行差向下为正，X 差向右为正，单位为像素。
	// 允许重复添加、同排多只、双方支援和延迟入场。坐标不会跟随移动中的主角。
	virtual bool AddPlant(SeedType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		SeedType theImitaterType = SEED_NONE) = 0;
	virtual bool AddZombie(ZombieType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		bool theHypnotized = false, bool theBungeeDrop = false) = 0;
	// 配置主角出场时间。模仿者可选目标植物。
	virtual bool SetSubject(int theDelay, SeedType theImitaterType = SEED_NONE) = 0;

	// 植物主角可以在 SetSubject 之后设置自动送卡和拿起的时刻。
	// 需满足 0 <= 送卡 < 拿起 < 出场。不会接管玩家的鼠标。
	virtual bool SetConveyor(int theCardFrame, int thePickupFrame) = 0;

	// 创建后回调。省略编号时设置刚配置的对象。theData 原样传给回调。
	using PlantSetup = void (*)(Plant*, IExtraClass*, int theState, int theData);
	using ZombieSetup = void (*)(Zombie*, IExtraClass*, int theState, int theData);
	using FrameUpdate = void (*)(IAlmanacDemoFrame*, int theData);
	virtual bool SetPlantSetup(PlantSetup theSetup, int theData = 0, int theActor = -1) = 0;
	virtual bool SetZombieSetup(ZombieSetup theSetup, int theData = 0, int theActor = -1) = 0;
	// 当前状态每帧调用一次，从第 0 帧开始，在本帧对象出场后调用。暂停期间不调用。
	virtual bool SetUpdate(FrameUpdate theUpdate, int theData = 0) = 0;
	// 额外绘制位于战场之上、控制栏之下。可能在暂停时调用，不能在这里推进逻辑。
	using FrameDraw = void (*)(IAlmanacDemoFrame*, Sexy::Graphics*, int theData);
	virtual bool SetDraw(FrameDraw theDraw, int theData = 0) = 0;
	virtual void Disable() = 0;

	// 事件扩展示例。读取已有状态槽位数和当前场景对象数（含主角）。
	// AppendState 保留其他状态，返回新状态的编号并选中它。失败返回 -1。
	virtual int GetStateCount() = 0;
	virtual int GetActorCount() = 0;
	virtual int AppendState(const char* theName) = 0;

	// 第 2 版。均使用当前状态的出场时间和编号。格子物品按 X 所在列摆放。
	// 非格子对象的 Y 是所在格顶部加 theOffsetY。小推车从该行的正常待命位置出发。
	virtual bool AddGridItem(GridItemType theType, int theRowOffset, int theOffsetX, int theDelay = 0) = 0;
	virtual bool AddProjectile(ProjectileType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 5) = 0;
	virtual bool AddCoin(CoinType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		CoinMotion theMotion = COIN_MOTION_COIN, int theOffsetY = 0) = 0;
	virtual bool AddSeedPacket(SeedType theSeed, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 0) = 0;
	virtual bool AddLawnMower(LawnMowerType theType, int theRowOffset, int theDelay = 0, bool theStart = false) = 0;
	virtual bool AddGameObject(GameObjectType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 0) = 0;
	virtual bool AddReanimation(ReanimationType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 0) = 0;
	virtual bool AddParticleSystem(ParticleEffect theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 0) = 0;
	// 初始只有一个点，后续在回调中用 Trail::AddPoint 添加轨迹点。
	virtual bool AddTrail(TrailType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 0) = 0;

	using GridItemSetup = void (*)(GridItem*, IExtraClass*, int theState, int theData);
	using ProjectileSetup = void (*)(Projectile*, IExtraClass*, int theState, int theData);
	using CoinSetup = void (*)(Coin*, IExtraClass*, int theState, int theData);
	using LawnMowerSetup = void (*)(LawnMower*, IExtraClass*, int theState, int theData);
	using GameObjectSetup = void (*)(ModGameObject*, IExtraClass*, int theState, int theData);
	using ReanimationSetup = void (*)(Reanimation*, IExtraClass*, int theState, int theData);
	using ParticleSystemSetup = void (*)(TodParticleSystem*, IExtraClass*, int theState, int theData);
	using TrailSetup = void (*)(Trail*, IExtraClass*, int theState, int theData);
	virtual bool SetGridItemSetup(GridItemSetup theSetup, int theData = 0, int theActor = -1) = 0;
	virtual bool SetProjectileSetup(ProjectileSetup theSetup, int theData = 0, int theActor = -1) = 0;
	virtual bool SetCoinSetup(CoinSetup theSetup, int theData = 0, int theActor = -1) = 0;
	virtual bool SetLawnMowerSetup(LawnMowerSetup theSetup, int theData = 0, int theActor = -1) = 0;
	virtual bool SetGameObjectSetup(GameObjectSetup theSetup, int theData = 0, int theActor = -1) = 0;
	virtual bool SetReanimationSetup(ReanimationSetup theSetup, int theData = 0, int theActor = -1) = 0;
	virtual bool SetParticleSystemSetup(ParticleSystemSetup theSetup, int theData = 0, int theActor = -1) = 0;
	virtual bool SetTrailSetup(TrailSetup theSetup, int theData = 0, int theActor = -1) = 0;

	// 独立附件组。回调收到空 ID，在这里用 AttachParticle、AttachReanim、AttachTrail 等填入效果。
	using AttachmentSetup = void (*)(AttachmentID& theId, IAlmanacDemoFrame* theFrame, int theData);
	virtual bool AddAttachment(AttachmentSetup theSetup, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 0, int theData = 0) = 0;
	// 冰道从指定的 X 铺到右侧。动作在指定帧只调用一次，可通过 GetBoard 操作其他原版对象。
	// 二者均占一个出场编号，不产生可由 Get... 取得的独立对象。
	virtual bool AddIceTrail(int theRowOffset, int theOffsetX, int theDuration, int theDelay = 0) = 0;
	virtual bool AddAction(int theDelay, FrameUpdate theAction, int theData = 0) = 0;

	// 第 3 版。查询已有状态不会改变当前选择。对象名在各状态中独立，区分大小写，找不到返回 -1。
	virtual int GetState() = 0;
	virtual const char* GetStateName(int theState) = 0;
	virtual int GetDuration() = 0;
	virtual int FindActor(const char* theName) = 0;
	virtual bool GetActorInfo(int theActor, AlmanacDemoActorInfo& theInfo) = 0;
	// -1 指最近一次成功添加的对象。命名立即复制字符串，重名和空名返回 false。
	virtual bool SetActorName(const char* theName, int theActor = -1) = 0;
	virtual bool SetActorDelay(int theDelay, int theActor = -1) = 0;
	// 缩短到已有对象无法出场时失败，原配置不变。
	virtual bool SetDuration(int theDuration) = 0;
	// 分别在 SetUpdate 和 SetDraw 的回调后按追加顺序执行，不会替换其他 Mod 的回调。
	virtual bool AddUpdate(FrameUpdate theUpdate, int theData = 0) = 0;
	virtual bool AddDraw(FrameDraw theDraw, int theData = 0) = 0;
};
