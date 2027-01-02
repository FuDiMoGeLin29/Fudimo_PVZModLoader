#pragma once

namespace Sexy
{
	class Image;
}

enum ChallengePage : int;

/// <summary>
/// 按位组合的小游戏规则，填入 MiniGameDefinition::mFlags。
/// </summary>
enum MiniGameFlags
{
	/// <summary>停止自然掉落阳光。</summary>
	MINIGAME_NO_SUN = 1,
	/// <summary>跳过初始小推车的放置。</summary>
	MINIGAME_NO_MOWERS = 2,
	/// <summary>由小游戏的 Update 控制出怪和胜负。</summary>
	MINIGAME_MANUAL_SPAWN = 4
};

/// <summary>
/// 定义小游戏的选关入口、场景、卡组和出怪配置。
/// </summary>
/// <remarks>框架在注册时复制名称、卡片和僵尸列表。Mod 需要在选关界面使用封面期间保持图片有效。</remarks>
struct MiniGameDefinition
{
	/// <summary>选关和关卡内显示的名称，不能为空。</summary>
	const char* mName = nullptr;
	/// <summary>原版缩略图表中从 0 开始的格子序号，与关卡的 GameMode 无关。</summary>
	int mIconIndex = 0;
	/// <summary>选关页优先显示的自定义封面，自动缩放到缩略图区域。关卡场景请设置 mBackground。</summary>
	/// <remarks>
	/// 若注册时为空，进入该页时框架会再次调用 GetMiniGameDefinition，只读取本关封面。用 RegisterNewImage 登记图片后，在该函数中把已加载的图片赋给此字段。
	/// </remarks>
	Sexy::Image* mCoverImage = nullptr;
	/// <summary>原版 BackgroundType 或 RegisterNewBackground 的返回值，-1 使用默认背景。</summary>
	int mBackground = -1;
	/// <summary>开局阳光数，取值 0 到 9990。-1 沿用背景或游戏默认值。</summary>
	int mStartingSun = -1;
	/// <summary>卡槽模式，-1 使用默认规则，0 为普通卡槽，1 为传送带。</summary>
	int mConveyorBelt = -1;
	/// <summary>固定卡组的卡片类型数组。普通卡组按数量分页，传送带按列表循环发卡，扩展容量用 mSeedSlots 设置。</summary>
	const int* mSeedTypes = nullptr;
	/// <summary>mSeedTypes 中的元素数量，正数时必须提供数组。</summary>
	int mSeedCount = 0;
	/// <summary>允许本关使用的僵尸类型数组，支持原版和已注册的僵尸。</summary>
	const int* mZombieTypes = nullptr;
	/// <summary>mZombieTypes 中的元素数量，正数时必须提供数组。</summary>
	int mZombieTypeCount = 0;
	/// <summary>本关的总波数，0 使用默认规则，1 到 100 指定实际波数。</summary>
	int mWaveCount = 0;
	/// <summary>按位组合的 MiniGameFlags，默认不额外禁用原版规则。</summary>
	int mFlags = 0;
	/// <summary>仅供旧版 MG01 存档校验使用。新关卡保留 0，并使用注册返回的 GameMode。</summary>
	int mTemplateMode = 0;
	/// <summary>选关排版方式，0 自动，1 旧版数字页，2 独立选关页。</summary>
	int mUseCustomPlacement = 0;
	/// <summary>旧版 Mod 页从 0 开始。独立选关页请通过 SetChallengePage 设置。</summary>
	int mPage = -1;
	/// <summary>页面内的行号，范围 0 到 3，-1 表示自动放置。</summary>
	int mRow = -1;
	/// <summary>页面内的列号，范围 0 到 4，-1 表示自动放置。</summary>
	int mCol = -1;
	/// <summary>预留字段，保持为 0。</summary>
	int mReserved[3] = {};

	/// <summary>
	/// 将本关放入已注册的独立选关页。
	/// </summary>
	/// <param name="thePage">RegisterNewChallengePage 返回的页面编号。</param>
	/// <param name="theRow">目标行号，0 到 3。</param>
	/// <param name="theCol">目标列号，0 到 4。</param>
	/// <remarks>同时省略行列或都传 -1 时使用首个空位。指定位置时必须同时提供行列。</remarks>
	void SetChallengePage(ChallengePage thePage, int theRow = -1, int theCol = -1)
	{
		mUseCustomPlacement = 2;
		mPage = (int)thePage;
		mRow = theRow;
		mCol = theCol;
	}
};
