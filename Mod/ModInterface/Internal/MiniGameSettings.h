#pragma once

/// <summary>
/// 覆盖小游戏的选卡、出怪和初始场地状态。
/// </summary>
/// <remarks>选项为 -1 时沿用默认规则，开关可填 0 关闭或 1 开启。倒计时以游戏更新帧为单位。</remarks>
struct MiniGameSettings
{
	/// <summary>卡槽总数，超过 10 槽时自动分页。自由选卡时需要选满，可选卡不足时选完全部可用卡即可开始。</summary>
	int mSeedSlots = -1;
	/// <summary>是否进入自由选卡。开启时需有可用卡槽，且不能同时指定固定卡组或传送带。</summary>
	int mChooseSeeds = -1;
	/// <summary>是否显示铲子。</summary>
	int mShowShovel = -1;
	/// <summary>是否显示保龄球的投掷分界线。</summary>
	int mShowBowlingLine = -1;
	/// <summary>是否启用墓碑。</summary>
	int mGraveStones = -1;
	/// <summary>是否启用浓雾。</summary>
	int mFog = -1;
	/// <summary>原版 MusicTune 或 RegisterNewMusic 返回的曲目编号。</summary>
	int mMusicTune = -1;
	/// <summary>第一波出怪前的等待帧数，自定义时必须大于 0。</summary>
	int mFirstWaveDelay = -1;
	/// <summary>两波之间设置的出怪倒计时，自定义时必须大于 0。</summary>
	int mWaveInterval = -1;
	/// <summary>每隔多少波出现一面旗帜，可指定 1 到 MAX_ZOMBIE_WAVES。</summary>
	int mWavesPerFlag = -1;
	/// <summary>传送带两次发卡之间的等待帧数，自定义时必须大于 0。</summary>
	int mConveyorDelay = -1;
	/// <summary>首次自然掉落阳光前的倒计时。</summary>
	int mSunCountDown = -1;
	/// <summary>场地记录的产阳光植物数量上限。</summary>
	int mMaxSunPlants = -1;
	/// <summary>关卡开始时的挑战分数。</summary>
	int mChallengeScore = -1;
	/// <summary>当前挑战状态的初始计数值。</summary>
	int mChallengeStateCounter = -1;
	/// <summary>生存模式的初始阶段编号。</summary>
	int mSurvivalStage = -1;
	/// <summary>进入关卡时使用的原版 ChallengeState。</summary>
	int mChallengeState = -1;
	/// <summary>传送带开始运行时的计数值。</summary>
	int mConveyorBeltCounter = -1;
	/// <summary>传送带记录的上一张卡片类型。</summary>
	int mLastConveyorSeedType = -1;
	/// <summary>老虎机已经转动的次数。</summary>
	int mSlotMachineRollCount = -1;
	/// <summary>砸罐子模式的初始罐子计数。</summary>
	int mScaryPotterPots = -1;
	/// <summary>降雨效果的初始计数值。</summary>
	int mRainCounter = -1;
	/// <summary>本局场地使用的随机数种子。</summary>
	int mBoardRandSeed = -1;
	/// <summary>浓雾被吹散后到重新覆盖草坪的初始倒计时。</summary>
	int mFogBlownCountDown = -1;
	/// <summary>墓碑出怪的初始计数值。</summary>
	int mRiseFromGraveCounter = -1;
	/// <summary>时间停止效果的初始剩余帧数。</summary>
	int mTimeStopCounter = -1;
	/// <summary>开局时视作已自然掉落的阳光数量。</summary>
	int mNumSunsFallen = -1;
	/// <summary>是否开启僵尸胡须模式。</summary>
	int mMustacheMode = -1;
	/// <summary>是否开启超级小推车模式。</summary>
	int mSuperMowerMode = -1;
	/// <summary>是否开启未来眼镜模式。</summary>
	int mFutureMode = -1;
	/// <summary>是否开启彩纸模式。</summary>
	int mPinataMode = -1;
	/// <summary>是否开启舞蹈模式。</summary>
	int mDanceMode = -1;
	/// <summary>是否开启僵尸死亡后长出雏菊的模式。</summary>
	int mDaisyMode = -1;
	/// <summary>是否开启原版 Sukhbir 音效模式。</summary>
	int mSukhbirMode = -1;
};
