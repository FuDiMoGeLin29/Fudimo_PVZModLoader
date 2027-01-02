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

/// <summary>
/// 在演示的更新、绘制或动作回调中访问当前场景。
/// </summary>
/// <remarks>0 号是图鉴主角，其他对象按配置顺序从 1 编号。获取的指针仅在本次回调期间有效，请勿长期保存。</remarks>
class IAlmanacDemoFrame : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 3。</returns>
	int GetVTableVersion() override { return 3; }
	/// <summary>
	/// 取得当前演示状态的编号。
	/// </summary>
	/// <returns>从 0 开始的状态编号，无有效选择时可为 -1。</returns>
	virtual int GetState() = 0;
	/// <summary>
	/// 取得当前状态播放到的帧号。
	/// </summary>
	/// <returns>从 0 开始的游戏更新帧号。</returns>
	virtual int GetFrame() = 0;
	/// <summary>
	/// 取得图鉴演示使用的场地。
	/// </summary>
	/// <returns>当前演示的 Board，仅供本次回调使用。</returns>
	virtual Board* GetBoard() = 0;
	/// <summary>
	/// 取得访问演示对象附加数据的接口。
	/// </summary>
	/// <returns>当前演示使用的 IExtraClass。</returns>
	virtual IExtraClass* GetExtraClass() = 0;
	/// <summary>
	/// 按演示对象编号取得当前植物实例。
	/// </summary>
	/// <param name="theActor">配置时的对象编号，0 表示主角。</param>
	/// <returns>仍然有效的植物指针。未出场、已移除或类型不符时返回 nullptr。</returns>
	virtual Plant* GetPlant(int theActor = 0) = 0;
	/// <summary>
	/// 按演示对象编号取得当前僵尸实例。
	/// </summary>
	/// <param name="theActor">配置时的对象编号，0 表示主角。</param>
	/// <returns>仍然有效的僵尸指针。未出场、已移除或类型不符时返回 nullptr。</returns>
	virtual Zombie* GetZombie(int theActor = 0) = 0;
	/// <summary>
	/// 显示或关闭当前演示的提示气泡。
	/// </summary>
	/// <param name="theText">第一行提示，传空文本关闭气泡。</param>
	/// <param name="theSecondLine">可选的第二行提示。</param>
	/// <param name="theIcon">可选的图标，显示期间由 Mod 或资源管理器持有。</param>
	/// <remarks>两行文字均在调用时复制。</remarks>
	virtual void SetHint(const char* theText, const char* theSecondLine = nullptr, Sexy::Image* theIcon = nullptr) = 0;
	/// <summary>
	/// 在主角周围显示作用范围。
	/// </summary>
	/// <param name="theRadius">半径，单位为地图像素。0 表示关闭，上限为 800。</param>
	virtual void SetRange(int theRadius) = 0;
	/// <summary>
	/// 显示演示进度、生命或冷却数值。
	/// </summary>
	/// <param name="theValue">当前值，限制在 0 到最大值之间。</param>
	/// <param name="theMax">进度上限，传 0 隐藏。</param>
	/// <param name="theLabel">可选的说明文字，调用时复制。</param>
	virtual void SetMeter(int theValue, int theMax, const char* theLabel = nullptr) = 0;

	/// <summary>
	/// 按演示对象编号取得当前场地物品实例。
	/// </summary>
	/// <param name="theActor">配置时的对象编号，0 表示主角。</param>
	/// <returns>仍然有效的场地物品指针。未出场、已移除或类型不符时返回 nullptr。</returns>
	virtual GridItem* GetGridItem(int theActor) = 0;
	/// <summary>
	/// 按演示对象编号取得当前子弹实例。
	/// </summary>
	/// <param name="theActor">配置时的对象编号，0 表示主角。</param>
	/// <returns>仍然有效的子弹指针。未出场、已移除或类型不符时返回 nullptr。</returns>
	virtual Projectile* GetProjectile(int theActor) = 0;
	/// <summary>
	/// 按演示对象编号取得当前掉落物实例。
	/// </summary>
	/// <param name="theActor">配置时的对象编号，0 表示主角。</param>
	/// <returns>仍然有效的掉落物指针。未出场、已移除或类型不符时返回 nullptr。</returns>
	/// <remarks>使用 AddSeedPacket 添加的掉落卡片也通过此接口获取。</remarks>
	virtual Coin* GetCoin(int theActor) = 0;
	/// <summary>
	/// 按演示对象编号取得当前小推车实例。
	/// </summary>
	/// <param name="theActor">配置时的对象编号，0 表示主角。</param>
	/// <returns>仍然有效的小推车指针。未出场、已移除或类型不符时返回 nullptr。</returns>
	virtual LawnMower* GetLawnMower(int theActor) = 0;
	/// <summary>
	/// 按演示对象编号取得当前独立场上对象实例。
	/// </summary>
	/// <param name="theActor">配置时的对象编号，0 表示主角。</param>
	/// <returns>仍然有效的独立场上对象指针。未出场、已移除或类型不符时返回 nullptr。</returns>
	virtual ModGameObject* GetGameObject(int theActor) = 0;
	/// <summary>
	/// 按演示对象编号取得当前动画实例。
	/// </summary>
	/// <param name="theActor">配置时的对象编号，0 表示主角。</param>
	/// <returns>仍然有效的动画指针。未出场、已移除或类型不符时返回 nullptr。</returns>
	virtual Reanimation* GetReanimation(int theActor) = 0;
	/// <summary>
	/// 按演示对象编号取得当前粒子系统实例。
	/// </summary>
	/// <param name="theActor">配置时的对象编号，0 表示主角。</param>
	/// <returns>仍然有效的粒子系统指针。未出场、已移除或类型不符时返回 nullptr。</returns>
	virtual TodParticleSystem* GetParticleSystem(int theActor) = 0;
	/// <summary>
	/// 按演示对象编号取得当前拖尾实例。
	/// </summary>
	/// <param name="theActor">配置时的对象编号，0 表示主角。</param>
	/// <returns>仍然有效的拖尾指针。未出场、已移除或类型不符时返回 nullptr。</returns>
	virtual Trail* GetTrail(int theActor) = 0;
	/// <summary>
	/// 按演示对象编号取得当前附件实例。
	/// </summary>
	/// <param name="theActor">配置时的对象编号，0 表示主角。</param>
	/// <returns>仍然有效的附件指针。未出场、已移除或类型不符时返回 nullptr。</returns>
	virtual Attachment* GetAttachment(int theActor) = 0;

	/// <summary>
	/// 读取正在播放的状态名。
	/// </summary>
	/// <returns>当前演示状态的名称。</returns>
	virtual const char* GetStateName() = 0;
	/// <summary>
	/// 统计当前状态中已配置的对象。
	/// </summary>
	/// <returns>包含主角和延迟出场对象在内的数量，未配置场景时为 0。</returns>
	virtual int GetActorCount() = 0;
	/// <summary>
	/// 查询当前状态的演示时长。
	/// </summary>
	/// <returns>以游戏更新帧计的时长，未配置场景时为 0。</returns>
	virtual int GetDuration() = 0;
	/// <summary>
	/// 在当前状态中按名称查找演示对象。
	/// </summary>
	/// <param name="theName">区分大小写的对象名。</param>
	/// <returns>匹配的对象编号，未找到返回 -1。</returns>
	/// <remarks>名称只在当前状态内有效。</remarks>
	virtual int FindActor(const char* theName) = 0;
	/// <summary>
	/// 读取演示对象的配置信息。
	/// </summary>
	/// <param name="theActor">配置中的对象编号，0 表示主角。</param>
	/// <param name="theInfo">接收种类、类型、相对位置和出场时间等信息。</param>
	/// <returns>找到配置并写入结果时返回 true。</returns>
	/// <remarks>对象尚未出场时也可查询。实际实例需要通过帧接口另行取得。</remarks>
	virtual bool GetActorInfo(int theActor, AlmanacDemoActorInfo& theInfo) = 0;
	/// <summary>
	/// 移动通过 AddAttachment 添加的独立附件组。
	/// </summary>
	/// <param name="theActor">独立附件组的演示编号。</param>
	/// <param name="theX">Board 坐标系中的横坐标。</param>
	/// <param name="theY">Board 坐标系中的纵坐标。</param>
	/// <returns>成功更新位置时返回 true。</returns>
	/// <remarks>位置保持到下次移动。</remarks>
	virtual bool SetAttachmentPosition(int theActor, float theX, float theY) = 0;
};

/// <summary>
/// 在 ConfigureAlmanacDemo 回调中配置图鉴特性演示。
/// </summary>
/// <remarks>
/// 先选择状态并调用 SetMap，再添加场上对象。每个状态的主角由图鉴自动创建，编号为 0。
/// 对象按出场时间和添加顺序生成。行列和帧号从 0 开始，位置相对主角的初始位置，不随主角移动。
/// </remarks>
class IAlmanacDemo : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 3。</returns>
	int GetVTableVersion() override { return 3; }
	/// <summary>
	/// 重新建立演示状态列表。
	/// </summary>
	/// <param name="theCount">演示状态总数，至少为 1。</param>
	/// <returns>数量为正且设置成功时返回 true。</returns>
	/// <remarks>成功后清空原有状态。单状态演示可直接调用 SetMap。</remarks>
	virtual bool SetStateCount(int theCount) = 0;
	/// <summary>
	/// 选择接下来要编辑的状态。
	/// </summary>
	/// <param name="theIndex">从 0 开始的状态编号。</param>
	/// <param name="theName">可选的显示名称，传 nullptr 保留原名。</param>
	/// <returns>索引有效时返回 true，失败后须重新选择状态。</returns>
	virtual bool SelectState(int theIndex, const char* theName = nullptr) = 0;
	/// <summary>
	/// 配置当前状态的背景、主角初始格子和演示时长。
	/// </summary>
	/// <param name="theBackground">原版或已注册的背景类型。</param>
	/// <param name="theColumn">主角的初始列号，从 0 开始。</param>
	/// <param name="theRow">主角的初始行号，从 0 开始。</param>
	/// <param name="theDuration">演示持续的更新帧数，默认 1000。</param>
	/// <param name="theLayout">可选的自定义地图，传 nullptr 时沿用背景地图或原版布局。</param>
	/// <returns>配置成功返回 true，背景、位置、时长或布局不合法时返回 false。</returns>
	/// <remarks>布局在调用时复制。再次成功设置会清空当前状态之前的布置。</remarks>
	virtual bool SetMap(BackgroundType theBackground, int theColumn, int theRow,
		int theDuration = 1000, const LawnMapDefinition* theLayout = nullptr) = 0;

	/// <summary>
	/// 向当前演示状态添加植物。
	/// </summary>
	/// <param name="theType">演示中要生成的植物类型。</param>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theOffsetX">相对主角起始位置的水平像素差，向右为正。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <param name="theImitaterType">模仿者的目标植物，不使用时传 SEED_NONE。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	/// <remarks>可以在同一行配置多个对象，并分别设置出场时间。</remarks>
	virtual bool AddPlant(SeedType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		SeedType theImitaterType = SEED_NONE) = 0;
	/// <summary>
	/// 向当前演示状态添加僵尸。
	/// </summary>
	/// <param name="theType">演示中要生成的僵尸类型。</param>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theOffsetX">相对主角起始位置的水平像素差，向右为正。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <param name="theHypnotized">出场时是否处于魅惑状态。</param>
	/// <param name="theBungeeDrop">是否由蹦极僵尸运送出场。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	/// <remarks>同一状态允许配置多只僵尸，出场位置不随主角移动。</remarks>
	virtual bool AddZombie(ZombieType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		bool theHypnotized = false, bool theBungeeDrop = false) = 0;
	/// <summary>
	/// 调整图鉴主角的出场时间及模仿者目标。
	/// </summary>
	/// <param name="theDelay">从状态开始到主角出场的帧数。</param>
	/// <param name="theImitaterType">模仿者的目标植物，其余情况使用 SEED_NONE。</param>
	/// <returns>设置成功返回 true，时间或目标不合法时返回 false。</returns>
	virtual bool SetSubject(int theDelay, SeedType theImitaterType = SEED_NONE) = 0;

	/// <summary>
	/// 为植物主角安排自动送卡和拿卡的时刻。
	/// </summary>
	/// <param name="theCardFrame">开始送卡的帧号，不小于 0。</param>
	/// <param name="thePickupFrame">自动拿起卡片的帧号。</param>
	/// <returns>满足时序并设置成功时返回 true。</returns>
	/// <remarks>先用 SetSubject 指定出场时间。送卡早于拿卡，拿卡早于主角出场，不会接管玩家鼠标。</remarks>
	virtual bool SetConveyor(int theCardFrame, int thePickupFrame) = 0;

	/// <summary>
	/// 植物在演示中创建后执行的初始化回调类型。
	/// </summary>
	/// <remarks>参数依次为植物实例、附加数据接口、状态编号和自定义整数。</remarks>
	typedef void (*PlantSetup)(Plant*, IExtraClass*, int theState, int theData);
	/// <summary>
	/// 僵尸在演示中创建后执行的初始化回调类型。
	/// </summary>
	/// <remarks>参数依次为僵尸实例、附加数据接口、状态编号和自定义整数。</remarks>
	typedef void (*ZombieSetup)(Zombie*, IExtraClass*, int theState, int theData);
	/// <summary>
	/// 演示更新或定时动作的回调类型。
	/// </summary>
	/// <remarks>参数依次为当前帧的场景访问接口和配置时传入的整数。</remarks>
	typedef void (*FrameUpdate)(IAlmanacDemoFrame*, int theData);
	/// <summary>
	/// 为当前状态的植物设置创建后回调。
	/// </summary>
	/// <param name="theSetup">用于初始化植物实例的回调。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <param name="theActor">对象编号，-1 表示最近配置的对象。</param>
	/// <returns>成功设置返回 true，编号或对象种类不匹配时返回 false。</returns>
	virtual bool SetPlantSetup(PlantSetup theSetup, int theData = 0, int theActor = -1) = 0;
	/// <summary>
	/// 为当前状态的僵尸设置创建后回调。
	/// </summary>
	/// <param name="theSetup">用于初始化僵尸实例的回调。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <param name="theActor">对象编号，-1 表示最近配置的对象。</param>
	/// <returns>成功设置返回 true，编号或对象种类不匹配时返回 false。</returns>
	virtual bool SetZombieSetup(ZombieSetup theSetup, int theData = 0, int theActor = -1) = 0;
	/// <summary>
	/// 设置或替换当前状态的逐帧更新回调。
	/// </summary>
	/// <param name="theUpdate">逐帧更新函数。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <returns>回调配置成功时返回 true。</returns>
	/// <remarks>在本帧对象出场后执行，从第 0 帧开始。暂停期间不调用。</remarks>
	virtual bool SetUpdate(FrameUpdate theUpdate, int theData = 0) = 0;
	/// <summary>
	/// 在演示场景之上绘制附加内容的回调类型。
	/// </summary>
	/// <remarks>参数依次为当前帧的场景接口、图形上下文和配置时传入的整数。</remarks>
	typedef void (*FrameDraw)(IAlmanacDemoFrame*, Sexy::Graphics*, int theData);
	/// <summary>
	/// 设置或替换当前状态的额外绘制回调。
	/// </summary>
	/// <param name="theDraw">额外绘制函数。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <returns>回调配置成功时返回 true。</returns>
	/// <remarks>绘制在场地之上、控制栏之下。暂停时也可能绘制，请勿在这里推进逻辑。</remarks>
	virtual bool SetDraw(FrameDraw theDraw, int theData = 0) = 0;
	/// <summary>
	/// 清空演示配置并关闭当前条目的演示入口。
	/// </summary>
	virtual void Disable() = 0;

	/// <summary>
	/// 读取已配置的状态槽位数。
	/// </summary>
	/// <returns>当前可选择的状态数量。</returns>
	virtual int GetStateCount() = 0;
	/// <summary>
	/// 统计当前状态中已配置的对象。
	/// </summary>
	/// <returns>包含主角和延迟出场对象在内的数量，未配置场景时为 0。</returns>
	virtual int GetActorCount() = 0;
	/// <summary>
	/// 保留已有状态并追加、选中一个新状态。
	/// </summary>
	/// <param name="theName">新状态的显示名称，调用时复制。</param>
	/// <returns>新增状态的编号，失败返回 -1。</returns>
	virtual int AppendState(const char* theName) = 0;

	/// <summary>
	/// 向当前演示状态添加场地物品。
	/// </summary>
	/// <param name="theType">演示中要生成的场地物品类型。</param>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theOffsetX">相对主角起始位置的水平像素差，向右为正。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	/// <remarks>按目标横坐标所在的列放置。</remarks>
	virtual bool AddGridItem(GridItemType theType, int theRowOffset, int theOffsetX, int theDelay = 0) = 0;
	/// <summary>
	/// 向当前演示状态添加子弹。
	/// </summary>
	/// <param name="theType">演示中要生成的子弹类型。</param>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theOffsetX">相对主角起始位置的水平像素差，向右为正。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <param name="theOffsetY">相对所在格顶部的垂直像素偏移，向下为正。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	virtual bool AddProjectile(ProjectileType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 5) = 0;
	/// <summary>
	/// 向当前演示状态添加掉落物。
	/// </summary>
	/// <param name="theType">演示中要生成的掉落物类型。</param>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theOffsetX">相对主角起始位置的水平像素差，向右为正。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <param name="theMotion">掉落物出场时使用的运动方式。</param>
	/// <param name="theOffsetY">相对所在格顶部的垂直像素偏移，向下为正。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	virtual bool AddCoin(CoinType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		CoinMotion theMotion = COIN_MOTION_COIN, int theOffsetY = 0) = 0;
	/// <summary>
	/// 向当前演示状态添加可拾取的卡片。
	/// </summary>
	/// <param name="theSeed">掉落卡片代表的植物类型。</param>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theOffsetX">相对主角起始位置的水平像素差，向右为正。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <param name="theOffsetY">相对所在格顶部的垂直像素偏移，向下为正。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	/// <remarks>通过 IAlmanacDemoFrame::GetCoin 取得实际对象。</remarks>
	virtual bool AddSeedPacket(SeedType theSeed, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 0) = 0;
	/// <summary>
	/// 向当前演示状态添加小推车。
	/// </summary>
	/// <param name="theType">演示中要生成的小推车类型。</param>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <param name="theStart">出场后是否立即启动小推车。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	/// <remarks>小推车从指定行的正常待命位置出发。</remarks>
	virtual bool AddLawnMower(LawnMowerType theType, int theRowOffset, int theDelay = 0, bool theStart = false) = 0;
	/// <summary>
	/// 向当前演示状态添加独立场上对象。
	/// </summary>
	/// <param name="theType">演示中要生成的独立场上对象类型。</param>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theOffsetX">相对主角起始位置的水平像素差，向右为正。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <param name="theOffsetY">相对所在格顶部的垂直像素偏移，向下为正。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	virtual bool AddGameObject(GameObjectType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 0) = 0;
	/// <summary>
	/// 向当前演示状态添加动画。
	/// </summary>
	/// <param name="theType">演示中要生成的动画类型。</param>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theOffsetX">相对主角起始位置的水平像素差，向右为正。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <param name="theOffsetY">相对所在格顶部的垂直像素偏移，向下为正。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	virtual bool AddReanimation(ReanimationType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 0) = 0;
	/// <summary>
	/// 向当前演示状态添加粒子系统。
	/// </summary>
	/// <param name="theType">演示中要生成的粒子系统类型。</param>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theOffsetX">相对主角起始位置的水平像素差，向右为正。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <param name="theOffsetY">相对所在格顶部的垂直像素偏移，向下为正。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	virtual bool AddParticleSystem(ParticleEffect theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 0) = 0;
	/// <summary>
	/// 向当前演示状态添加拖尾。
	/// </summary>
	/// <param name="theType">演示中要生成的拖尾类型。</param>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theOffsetX">相对主角起始位置的水平像素差，向右为正。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <param name="theOffsetY">相对所在格顶部的垂直像素偏移，向下为正。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	/// <remarks>初始只有一个轨迹点，后续在回调中用 Trail::AddPoint 添加。</remarks>
	virtual bool AddTrail(TrailType theType, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 0) = 0;

	/// <summary>
	/// 场地物品在演示中创建后执行的初始化回调类型。
	/// </summary>
	/// <remarks>参数依次为场地物品实例、附加数据接口、状态编号和自定义整数。</remarks>
	typedef void (*GridItemSetup)(GridItem*, IExtraClass*, int theState, int theData);
	/// <summary>
	/// 子弹在演示中创建后执行的初始化回调类型。
	/// </summary>
	/// <remarks>参数依次为子弹实例、附加数据接口、状态编号和自定义整数。</remarks>
	typedef void (*ProjectileSetup)(Projectile*, IExtraClass*, int theState, int theData);
	/// <summary>
	/// 掉落物在演示中创建后执行的初始化回调类型。
	/// </summary>
	/// <remarks>参数依次为掉落物实例、附加数据接口、状态编号和自定义整数。</remarks>
	typedef void (*CoinSetup)(Coin*, IExtraClass*, int theState, int theData);
	/// <summary>
	/// 小推车在演示中创建后执行的初始化回调类型。
	/// </summary>
	/// <remarks>参数依次为小推车实例、附加数据接口、状态编号和自定义整数。</remarks>
	typedef void (*LawnMowerSetup)(LawnMower*, IExtraClass*, int theState, int theData);
	/// <summary>
	/// 独立场上对象在演示中创建后执行的初始化回调类型。
	/// </summary>
	/// <remarks>参数依次为独立场上对象实例、附加数据接口、状态编号和自定义整数。</remarks>
	typedef void (*GameObjectSetup)(ModGameObject*, IExtraClass*, int theState, int theData);
	/// <summary>
	/// 动画在演示中创建后执行的初始化回调类型。
	/// </summary>
	/// <remarks>参数依次为动画实例、附加数据接口、状态编号和自定义整数。</remarks>
	typedef void (*ReanimationSetup)(Reanimation*, IExtraClass*, int theState, int theData);
	/// <summary>
	/// 粒子系统在演示中创建后执行的初始化回调类型。
	/// </summary>
	/// <remarks>参数依次为粒子系统实例、附加数据接口、状态编号和自定义整数。</remarks>
	typedef void (*ParticleSystemSetup)(TodParticleSystem*, IExtraClass*, int theState, int theData);
	/// <summary>
	/// 拖尾在演示中创建后执行的初始化回调类型。
	/// </summary>
	/// <remarks>参数依次为拖尾实例、附加数据接口、状态编号和自定义整数。</remarks>
	typedef void (*TrailSetup)(Trail*, IExtraClass*, int theState, int theData);
	/// <summary>
	/// 为当前状态的场地物品设置创建后回调。
	/// </summary>
	/// <param name="theSetup">用于初始化场地物品实例的回调。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <param name="theActor">对象编号，-1 表示最近配置的对象。</param>
	/// <returns>成功设置返回 true，编号或对象种类不匹配时返回 false。</returns>
	virtual bool SetGridItemSetup(GridItemSetup theSetup, int theData = 0, int theActor = -1) = 0;
	/// <summary>
	/// 为当前状态的子弹设置创建后回调。
	/// </summary>
	/// <param name="theSetup">用于初始化子弹实例的回调。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <param name="theActor">对象编号，-1 表示最近配置的对象。</param>
	/// <returns>成功设置返回 true，编号或对象种类不匹配时返回 false。</returns>
	virtual bool SetProjectileSetup(ProjectileSetup theSetup, int theData = 0, int theActor = -1) = 0;
	/// <summary>
	/// 为当前状态的掉落物设置创建后回调。
	/// </summary>
	/// <param name="theSetup">用于初始化掉落物实例的回调。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <param name="theActor">对象编号，-1 表示最近配置的对象。</param>
	/// <returns>成功设置返回 true，编号或对象种类不匹配时返回 false。</returns>
	virtual bool SetCoinSetup(CoinSetup theSetup, int theData = 0, int theActor = -1) = 0;
	/// <summary>
	/// 为当前状态的小推车设置创建后回调。
	/// </summary>
	/// <param name="theSetup">用于初始化小推车实例的回调。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <param name="theActor">对象编号，-1 表示最近配置的对象。</param>
	/// <returns>成功设置返回 true，编号或对象种类不匹配时返回 false。</returns>
	virtual bool SetLawnMowerSetup(LawnMowerSetup theSetup, int theData = 0, int theActor = -1) = 0;
	/// <summary>
	/// 为当前状态的独立场上对象设置创建后回调。
	/// </summary>
	/// <param name="theSetup">用于初始化独立场上对象实例的回调。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <param name="theActor">对象编号，-1 表示最近配置的对象。</param>
	/// <returns>成功设置返回 true，编号或对象种类不匹配时返回 false。</returns>
	virtual bool SetGameObjectSetup(GameObjectSetup theSetup, int theData = 0, int theActor = -1) = 0;
	/// <summary>
	/// 为当前状态的动画设置创建后回调。
	/// </summary>
	/// <param name="theSetup">用于初始化动画实例的回调。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <param name="theActor">对象编号，-1 表示最近配置的对象。</param>
	/// <returns>成功设置返回 true，编号或对象种类不匹配时返回 false。</returns>
	virtual bool SetReanimationSetup(ReanimationSetup theSetup, int theData = 0, int theActor = -1) = 0;
	/// <summary>
	/// 为当前状态的粒子系统设置创建后回调。
	/// </summary>
	/// <param name="theSetup">用于初始化粒子系统实例的回调。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <param name="theActor">对象编号，-1 表示最近配置的对象。</param>
	/// <returns>成功设置返回 true，编号或对象种类不匹配时返回 false。</returns>
	virtual bool SetParticleSystemSetup(ParticleSystemSetup theSetup, int theData = 0, int theActor = -1) = 0;
	/// <summary>
	/// 为当前状态的拖尾设置创建后回调。
	/// </summary>
	/// <param name="theSetup">用于初始化拖尾实例的回调。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <param name="theActor">对象编号，-1 表示最近配置的对象。</param>
	/// <returns>成功设置返回 true，编号或对象种类不匹配时返回 false。</returns>
	virtual bool SetTrailSetup(TrailSetup theSetup, int theData = 0, int theActor = -1) = 0;

	/// <summary>
	/// 创建独立附件组时的回调类型。
	/// </summary>
	/// <remarks>通过传入的空 AttachmentID 引用关联粒子、动画或拖尾。其余参数为当前帧接口和配置时传入的整数。</remarks>
	typedef void (*AttachmentSetup)(AttachmentID& theId, IAlmanacDemoFrame* theFrame, int theData);
	/// <summary>
	/// 向当前演示状态添加独立附件组。
	/// </summary>
	/// <param name="theSetup">在空附件组上添加粒子、动画或拖尾的回调。</param>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theOffsetX">相对主角起始位置的水平像素差，向右为正。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <param name="theOffsetY">相对所在格顶部的垂直像素偏移，向下为正。</param>
	/// <param name="theData">原样传给创建回调的整数。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	/// <remarks>通过 IAlmanacDemoFrame::SetAttachmentPosition 调整位置。</remarks>
	virtual bool AddAttachment(AttachmentSetup theSetup, int theRowOffset, int theOffsetX, int theDelay = 0,
		int theOffsetY = 0, int theData = 0) = 0;
	/// <summary>
	/// 向当前演示状态添加冰道。
	/// </summary>
	/// <param name="theRowOffset">相对主角初始行的行差，向下为正。</param>
	/// <param name="theOffsetX">相对主角起始位置的水平像素差，向右为正。</param>
	/// <param name="theDuration">冰道持续的更新帧数。</param>
	/// <param name="theDelay">从本状态开始到出场的更新帧数，0 表示立即出场。</param>
	/// <returns>成功加入出场计划时返回 true，参数无效或当前状态未就绪时返回 false。</returns>
	/// <remarks>冰道从指定横坐标铺到右侧。占用一个编号，不会产生可单独查询的对象。</remarks>
	virtual bool AddIceTrail(int theRowOffset, int theOffsetX, int theDuration, int theDelay = 0) = 0;
	/// <summary>
	/// 在指定帧执行一次自定义动作。
	/// </summary>
	/// <param name="theDelay">动作触发的帧号，从 0 开始。</param>
	/// <param name="theAction">操作当前演示场地的回调。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <returns>成功排入计划返回 true。</returns>
	/// <remarks>占用一个对象编号，不产生独立实例。可通过 GetBoard 操作其他场上对象。</remarks>
	virtual bool AddAction(int theDelay, FrameUpdate theAction, int theData = 0) = 0;

	/// <summary>
	/// 取得当前演示状态的编号。
	/// </summary>
	/// <returns>从 0 开始的状态编号，无有效选择时可为 -1。</returns>
	virtual int GetState() = 0;
	/// <summary>
	/// 按编号读取状态名，保留当前选择。
	/// </summary>
	/// <param name="theState">从 0 开始的状态编号。</param>
	/// <returns>状态名，找不到相应配置时返回 nullptr。</returns>
	virtual const char* GetStateName(int theState) = 0;
	/// <summary>
	/// 查询当前状态的演示时长。
	/// </summary>
	/// <returns>以游戏更新帧计的时长，未配置场景时为 0。</returns>
	virtual int GetDuration() = 0;
	/// <summary>
	/// 在当前状态中按名称查找演示对象。
	/// </summary>
	/// <param name="theName">区分大小写的对象名。</param>
	/// <returns>匹配的对象编号，未找到返回 -1。</returns>
	/// <remarks>名称只在当前状态内有效。</remarks>
	virtual int FindActor(const char* theName) = 0;
	/// <summary>
	/// 读取演示对象的配置信息。
	/// </summary>
	/// <param name="theActor">配置中的对象编号，0 表示主角。</param>
	/// <param name="theInfo">接收种类、类型、相对位置和出场时间等信息。</param>
	/// <returns>找到配置并写入结果时返回 true。</returns>
	/// <remarks>对象尚未出场时也可查询。实际实例需要通过帧接口另行取得。</remarks>
	virtual bool GetActorInfo(int theActor, AlmanacDemoActorInfo& theInfo) = 0;
	/// <summary>
	/// 为当前状态中的演示对象设置名称。
	/// </summary>
	/// <param name="theName">区分大小写的对象名，调用时立即复制。</param>
	/// <param name="theActor">对象编号，-1 表示最近成功添加的对象。</param>
	/// <returns>成功命名返回 true，名称为空或被其他对象占用时返回 false。</returns>
	virtual bool SetActorName(const char* theName, int theActor = -1) = 0;
	/// <summary>
	/// 调整演示对象的出场帧。
	/// </summary>
	/// <param name="theDelay">从状态开始到对象出场的更新帧数。</param>
	/// <param name="theActor">对象编号，-1 表示最近成功添加的对象。</param>
	/// <returns>设置成功返回 true，帧号越界或与主角的拿卡时序冲突时返回 false。</returns>
	virtual bool SetActorDelay(int theDelay, int theActor = -1) = 0;
	/// <summary>
	/// 调整当前状态的持续时间。
	/// </summary>
	/// <param name="theDuration">新的持续帧数，必须大于 0。</param>
	/// <returns>设置成功返回 true。若缩短时长会导致已有对象无法出场，返回 false 并保留原值。</returns>
	virtual bool SetDuration(int theDuration) = 0;
	/// <summary>
	/// 追加当前状态的逐帧更新回调。
	/// </summary>
	/// <param name="theUpdate">逐帧更新函数。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <returns>回调配置成功时返回 true。</returns>
	/// <remarks>在 SetUpdate 的回调之后按追加顺序执行。在本帧对象出场后执行，从第 0 帧开始。暂停期间不调用。</remarks>
	virtual bool AddUpdate(FrameUpdate theUpdate, int theData = 0) = 0;
	/// <summary>
	/// 追加当前状态的额外绘制回调。
	/// </summary>
	/// <param name="theDraw">额外绘制函数。</param>
	/// <param name="theData">原样传给回调的整数。</param>
	/// <returns>回调配置成功时返回 true。</returns>
	/// <remarks>在 SetDraw 的回调之后按追加顺序执行。绘制在场地之上、控制栏之下。暂停时也可能绘制，请勿在这里推进逻辑。</remarks>
	virtual bool AddDraw(FrameDraw theDraw, int theData = 0) = 0;
};
