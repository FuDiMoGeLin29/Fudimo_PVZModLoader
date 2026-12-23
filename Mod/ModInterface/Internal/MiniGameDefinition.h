#pragma once

namespace Sexy
{
	class Image;
}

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
	int mIconIndex = 0;
	Sexy::Image* mCoverImage = nullptr;
	int mBackground = -1;	//-1 使用原版背景
	int mStartingSun = -1;	//-1 使用原版初始阳光
	int mConveyorBelt = -1; //-1 沿用模板，0 普通卡槽，1 传送带
	const int* mSeedTypes = nullptr;
	int mSeedCount = 0;
	const int* mZombieTypes = nullptr;
	int mZombieTypeCount = 0;
	int mWaveCount = 0; //0 沿用模板，1 到 100 指定波数
	int mFlags = 0;
	int mTemplateMode = 0;	//原版关卡类型，0 使用 GAMEMODE_CHALLENGE_WAR_AND_PEAS
	int mUseCustomPlacement = 0;	//1 指定位置，0 按注册顺序排列
	int mPage = -1;	//Mod 页从 0 开始
	int mRow = -1;	//0 到 3
	int mCol = -1;	//0 到 4
	int mReserved[3] = {};
};
