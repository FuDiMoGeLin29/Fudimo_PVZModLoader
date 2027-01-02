#pragma once

namespace Sexy
{
	class Image;
}

enum ChallengePage : int;

enum MiniGameFlags
{
	MINIGAME_NO_SUN = 1,			//不掉落自然阳光
	MINIGAME_NO_MOWERS = 2,		//不放置初始小推车
	MINIGAME_MANUAL_SPAWN = 4	//由 Update 控制出怪和胜负
};

//注册时复制名称、种子和僵尸列表，封面图片由 Mod 保持有效。
struct MiniGameDefinition
{
	const char* mName = nullptr;
	// 原版小游戏缩略图表中的格子序号，从 0 开始，与关卡的 GameMode 无关。
	int mIconIndex = 0;
	// 非空时优先将这张图片缩放到选关界面的缩略图区域。关卡内的场景由 mBackground 指定。
	// 注册时为空会在进入该页时再次调用 GetMiniGameDefinition，只取同一关的封面。
	// 使用 RegisterNewImage 系列接口时，在该函数内把已登记的图片变量赋给 mCoverImage。
	Sexy::Image* mCoverImage = nullptr;
	int mBackground = -1;	//填写原版 BackgroundType 或 RegisterNewBackground 的返回值，-1 使用默认背景
	int mStartingSun = -1;	//-1 使用原版初始阳光
	int mConveyorBelt = -1; //-1 沿用标准小游戏规则，0 普通卡槽，1 传送带
	const int* mSeedTypes = nullptr; //普通卡组按数量分页。传送带按此列表循环发卡，容量由 mSeedSlots 决定
	int mSeedCount = 0;
	const int* mZombieTypes = nullptr;
	int mZombieTypeCount = 0;
	int mWaveCount = 0; //0 沿用标准小游戏规则，1 到 100 指定波数
	int mFlags = 0;
	int mTemplateMode = 0;	//仅保留旧版 MG01 存档校验，新增关卡使用注册返回的 GameMode
	int mUseCustomPlacement = 0;	//0 自动排版，1 旧版数字页，2 独立选关页
	int mPage = -1;	//Mod 页从 0 开始
	int mRow = -1;	//0 到 3
	int mCol = -1;	//0 到 4
	int mReserved[3] = {};

	// 只接受 RegisterNewChallengePage 的返回值。不指定行列时取该页第一个空位。
	void SetChallengePage(ChallengePage thePage, int theRow = -1, int theCol = -1)
	{
		mUseCustomPlacement = 2;
		mPage = (int)thePage;
		mRow = theRow;
		mCol = theCol;
	}
};
