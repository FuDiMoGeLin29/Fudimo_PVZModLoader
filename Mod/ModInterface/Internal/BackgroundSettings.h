#pragma once
#include "MiniGameDefinition.h"
#include "../../PVZ/Lawn/Board.h"

/// <summary>
/// 指定背景提供的默认地形和关卡规则。
/// </summary>
/// <remarks>关卡显式设置的同名属性优先。取值为 -1 的选项沿用默认规则。</remarks>
struct BackgroundSettings
{
	/// <summary>原版地形，如白天、黑夜、泳池、浓雾、屋顶或夜间屋顶。自定义地形填 BACKGROUND_CUSTOM。</summary>
	BackgroundType mTerrain = BACKGROUND_1_DAY;
	/// <summary>墓碑开关，0 禁用，1 启用。</summary>
	int mGraveStones = -1;
	/// <summary>浓雾开关，0 禁用，1 启用。</summary>
	int mFog = -1;
	/// <summary>浓雾被吹散后的初始倒计时，单位为游戏更新帧。</summary>
	int mFogBlownCountDown = -1;
	/// <summary>僵尸从墓碑出现前的初始计数。</summary>
	int mRiseFromGraveCounter = -1;
	/// <summary>原版 MusicTune 或 RegisterNewMusic 返回的曲目编号。</summary>
	int mMusicTune = -1;
	/// <summary>开局的阳光数量。</summary>
	int mStartingSun = -1;
	/// <summary>首次自然掉落阳光前的倒计时，单位为游戏更新帧。</summary>
	int mSunCountDown = -1;
	/// <summary>超级小推车模式，0 关闭，1 开启。</summary>
	int mSuperMowerMode = -1;
	/// <summary>按位组合 MINIGAME_NO_SUN 与 MINIGAME_NO_MOWERS，控制自然阳光和初始小推车。</summary>
	int mFlags = 0;

	/// <summary>自定义地形是否使用夜间规则，从接口第 3 版开始支持。</summary>
	/// <remarks>仅 BACKGROUND_CUSTOM 使用，水路由实际生效的地图决定。</remarks>
	bool mIsNight = false;
	/// <summary>自定义地形是否使用屋顶规则，从接口第 3 版开始支持。</summary>
	/// <remarks>仅 BACKGROUND_CUSTOM 使用，整列坡度由地图的 mElevation 指定。</remarks>
	bool mHasRoof = false;
};
