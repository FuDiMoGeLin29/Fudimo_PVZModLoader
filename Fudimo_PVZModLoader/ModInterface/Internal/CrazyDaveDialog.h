#pragma once
#include "../../PVZ/PVZForward.h"

// 与原版 CrazyDaveTalkIndex 的单句文本编号分开。注册失败为 -1，0 表示当前无对话。
enum CrazyDaveDialogType : int
{
	CRAZY_DAVE_DIALOG_NONE
};

enum class CrazyDaveAction : int
{
	Say,                // 原版进场、气泡、语音。左键、空格或回车继续。
	SelectSeed,         // 等待拿起指定卡片。指定槽位时自动翻页。
	Plant,              // 等待实际种下新植物，已有的植物不计。
	PickShovel,         // 等待拿起铲子。
	Shovel,             // 等待用铲子铲掉指定植物。
	CollectSun,         // 本步开始后实际增加的阳光，花费不倒扣。
	Wait,               // 等待 mTicks 个未暂停的更新帧。
	Custom              // 由 UpdateStep 返回 true 或主动 AdvanceCrazyDaveDialog 结束。
};

enum class CrazyDaveArrow : int
{
	Auto, None, SeedPacket, Grid, Shovel, Screen
};

enum class CrazyDavePause : int
{
	Default,            // 只在 Say 时暂停 Board::UpdateGame。
	Pause,              // 保留输入、界面和教程计时。依赖场上运动的步骤请使用 Continue。
	Continue
};

struct CrazyDaveStep
{
	CrazyDaveAction mAction = CrazyDaveAction::Say;
	const char* mText = nullptr;     // 原版文本或 [字符串键]。Say 显示气泡，其余步骤显示操作提示。
	SeedType mSeedType = (SeedType)-1; // SEED_NONE 表示不限类型。可使用注册的新植物。
	int mGridX = -1;                 // 从 0 开始。-1 表示不限该列或该行。
	int mGridY = -1;
	int mSeedIndex = -1;             // SeedBank 全局下标，不是当前页的相对下标。
	int mTicks = 0;                  // Say 非零时自动翻句，Wait 为等待帧数。
	int mSun = 25;
	CrazyDaveArrow mArrow = CrazyDaveArrow::Auto;
	int mArrowX = 0;                 // Screen 为 Board 界面坐标，其余为相对默认箭头位置的偏移。
	int mArrowY = 0;
	CrazyDavePause mPause = CrazyDavePause::Default;
	bool mRestrictInput = true;      // 限制错误卡片、目标格和工具。仍可暂停或取消手中的卡。
	bool mSkippable = false;         // 允许用空格或回车跳过操作步骤。
};
