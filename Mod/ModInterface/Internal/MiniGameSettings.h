#pragma once

//-1 使用标准小游戏规则。倒计时的单位是游戏更新次数。
struct MiniGameSettings
{
	int mSeedSlots = -1;         // 超过 10 槽时自动分页，选卡不足时选完所有可用卡即可开始
	int mChooseSeeds = -1;
	int mShowShovel = -1;
	int mShowBowlingLine = -1;
	int mGraveStones = -1;
	int mFog = -1;
	int mMusicTune = -1;        // -1 沿用默认设置，也可传入原版 MusicTune 或 RegisterNewMusic 的返回值
	int mFirstWaveDelay = -1;
	int mWaveInterval = -1;
	int mWavesPerFlag = -1;
	int mConveyorDelay = -1;
	int mSunCountDown = -1;
	int mMaxSunPlants = -1;
	int mChallengeScore = -1;
	int mChallengeStateCounter = -1;
	int mSurvivalStage = -1;
	int mChallengeState = -1;
	int mConveyorBeltCounter = -1;
	int mLastConveyorSeedType = -1;
	int mSlotMachineRollCount = -1;
	int mScaryPotterPots = -1;
	int mRainCounter = -1;
	int mBoardRandSeed = -1;
	int mFogBlownCountDown = -1;
	int mRiseFromGraveCounter = -1;
	int mTimeStopCounter = -1;
	int mNumSunsFallen = -1;
	int mMustacheMode = -1;
	int mSuperMowerMode = -1;
	int mFutureMode = -1;
	int mPinataMode = -1;
	int mDanceMode = -1;
	int mDaisyMode = -1;
	int mSukhbirMode = -1;
};
