#pragma once
#include "../../PVZ/PVZForward.h"

/// <summary>
/// 注册一段戴夫对话后得到的类型编号。
/// </summary>
/// <remarks>区别于原版 CrazyDaveTalkIndex 的单句文本编号。注册失败返回 -1。</remarks>
enum CrazyDaveDialogType : int
{
	/// <summary>当前没有戴夫对话，值为 0。</summary>
	CRAZY_DAVE_DIALOG_NONE
};

/// <summary>
/// 指定教程步骤等待的动作或完成条件。
/// </summary>
enum class CrazyDaveAction : int
{
	/// <summary>播放戴夫进场、气泡和语音，左键、空格或回车继续。</summary>
	Say,
	/// <summary>等待玩家拿起指定卡片，指定槽位时自动翻页。</summary>
	SelectSeed,
	/// <summary>等待玩家实际种下新植物，已有植物不计入。</summary>
	Plant,
	/// <summary>等待玩家拿起铲子。</summary>
	PickShovel,
	/// <summary>等待玩家用铲子铲掉指定植物。</summary>
	Shovel,
	/// <summary>累计本步骤开始后实际增加的阳光，期间的花费不倒扣。</summary>
	CollectSun,
	/// <summary>等待 mTicks 个未暂停的更新帧。</summary>
	Wait,
	/// <summary>等待 UpdateStep 返回 true 或主动调用 AdvanceCrazyDaveDialog。</summary>
	Custom
};

/// <summary>
/// 指定教程指引箭头的位置。
/// </summary>
enum class CrazyDaveArrow : int
{
	/// <summary>根据步骤自动选择指向目标。</summary>
	Auto,
	/// <summary>不显示箭头。</summary>
	None,
	/// <summary>指向卡槽内的卡片。</summary>
	SeedPacket,
	/// <summary>指向目标格子。</summary>
	Grid,
	/// <summary>指向铲子。</summary>
	Shovel,
	/// <summary>在 mArrowX 和 mArrowY 指定的界面位置显示。</summary>
	Screen
};

/// <summary>
/// 决定当前教程步骤是否暂停场地逻辑。
/// </summary>
enum class CrazyDavePause : int
{
	/// <summary>仅在 Say 步骤暂停 Board::UpdateGame。</summary>
	Default,
	/// <summary>暂停场地逻辑，保留输入、界面和教程计时。</summary>
	Pause,
	/// <summary>继续更新场地，适用于需要场上对象运动的步骤。</summary>
	Continue
};

/// <summary>
/// 配置戴夫对话或操作教程中的一个步骤。
/// </summary>
struct CrazyDaveStep
{
	/// <summary>当前步骤的完成条件。</summary>
	CrazyDaveAction mAction = CrazyDaveAction::Say;
	/// <summary>直接显示的文字或 [字符串键]。Say 使用气泡，其余步骤显示操作提示。</summary>
	const char* mText = nullptr;
	/// <summary>要求使用的植物类型，支持新增植物，SEED_NONE 表示不限。</summary>
	SeedType mSeedType = (SeedType)-1;
	/// <summary>要求操作的列号，从 0 开始，-1 表示不限列。</summary>
	int mGridX = -1;
	/// <summary>要求操作的行号，从 0 开始，-1 表示不限行。</summary>
	int mGridY = -1;
	/// <summary>卡槽栏中从 0 开始的全局下标，跨页连续编号，-1 表示不限槽位。</summary>
	int mSeedIndex = -1;
	/// <summary>Wait 的等待帧数。Say 设为正数时在相应帧数后自动继续。</summary>
	int mTicks = 0;
	/// <summary>CollectSun 步骤需要累计收集的阳光数。</summary>
	int mSun = 25;
	/// <summary>本步骤的箭头定位方式。</summary>
	CrazyDaveArrow mArrow = CrazyDaveArrow::Auto;
	/// <summary>Screen 模式下为 Board 界面横坐标，其余模式为相对默认位置的水平偏移。</summary>
	int mArrowX = 0;
	/// <summary>Screen 模式下为 Board 界面纵坐标，其余模式为相对默认位置的垂直偏移。</summary>
	int mArrowY = 0;
	/// <summary>本步骤执行期间的场地暂停规则。</summary>
	CrazyDavePause mPause = CrazyDavePause::Default;
	/// <summary>是否限制无关卡片、格子和工具。仍可暂停或取消手中的卡。</summary>
	bool mRestrictInput = true;
	/// <summary>是否允许用空格或回车跳过操作步骤。</summary>
	bool mSkippable = false;
};
