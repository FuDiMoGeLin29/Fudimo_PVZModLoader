#pragma once
#include "MiniGameDefinition.h"
#include "../../PVZ/Lawn/Board.h"

// mTerrain 选择原版关卡地形或 BACKGROUND_CUSTOM。其余整数为 -1 时沿用原版，关卡显式设置的同名属性优先。
struct BackgroundSettings
{
	BackgroundType mTerrain = BACKGROUND_1_DAY; // 白天、黑夜、泳池、浓雾、屋顶、夜间屋顶
	int mGraveStones = -1;     // 0 禁用，1 启用
	int mFog = -1;             // 0 禁用，1 启用
	int mFogBlownCountDown = -1;
	int mRiseFromGraveCounter = -1;
	int mMusicTune = -1;        // -1 沿用默认设置，也可传入原版 MusicTune 或 RegisterNewMusic 的返回值
	int mStartingSun = -1;
	int mSunCountDown = -1;
	int mSuperMowerMode = -1;  // 0 关闭，1 开启
	int mFlags = 0;            // MINIGAME_NO_SUN、MINIGAME_NO_MOWERS，可按位组合

	// 第 3 版。仅 BACKGROUND_CUSTOM 使用。水路来自实际采用的地图，坡度由 mElevation 指定。
	bool mIsNight = false;
	bool mHasRoof = false;
};
