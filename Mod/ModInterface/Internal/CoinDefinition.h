#pragma once
#include "ModLoaderAPI.h"
#include "../../PVZ/Lawn/Coin.h"
#include "../../PVZ/TodLib/Reanimator.h"

struct CoinDefinition
{
	CoinType mCoinType = (CoinType)-1; // 建表时由加载器填写
	int mWidth = 60;
	int mHeight = 60;
	int mRenderOrder = -1;       // -1 保留原版绘制顺序
	int mDisappearTime = -1;     // 落地后的帧数，-1 沿用原版，0 永不超时
	float mScale = 1.0f;
	ReanimationType mReanimationType = REANIM_NONE; // 可选，作为附件随物品移动
	const char* mAnimTrack = nullptr;
	float mAnimRate = 12.0f;
};

// 按实际类型号查询。原版条目用于复制基础参数，未注册的编号返回类型为 -1 的空定义。
MODLOADOR_API const CoinDefinition& GetCoinDefinition(CoinType theType);
