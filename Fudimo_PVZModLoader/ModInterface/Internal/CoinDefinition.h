#pragma once
#include "ModLoaderAPI.h"
#include "../../PVZ/Lawn/Coin.h"
#include "../../PVZ/TodLib/Reanimator.h"

/// <summary>
/// 定义一种掉落物的尺寸、显示和消失规则。
/// </summary>
struct CoinDefinition
{
	/// <summary>加载器建立掉落物定义表时写入的实际类型编号。</summary>
	CoinType mCoinType = (CoinType)-1;
	/// <summary>掉落物宽度，单位为像素。</summary>
	int mWidth = 60;
	/// <summary>掉落物高度，单位为像素。</summary>
	int mHeight = 60;
	/// <summary>绘制顺序，-1 保留原版顺序。</summary>
	int mRenderOrder = -1;
	/// <summary>落地到消失的帧数，-1 沿用原版，0 表示不会超时。</summary>
	int mDisappearTime = -1;
	/// <summary>掉落物的初始缩放倍数。</summary>
	float mScale = 1.0f;
	/// <summary>随掉落物移动的可选附件动画，REANIM_NONE 表示不添加。</summary>
	ReanimationType mReanimationType = REANIM_NONE;
	/// <summary>附件动画播放的轨道名称。</summary>
	const char* mAnimTrack = nullptr;
	/// <summary>附件动画的播放速率。</summary>
	float mAnimRate = 12.0f;
};

/// <summary>
/// 按实际类型编号查询掉落物定义。
/// </summary>
/// <param name="theType">原版或已注册的掉落物类型。</param>
/// <returns>定义表中的只读条目。未注册的编号返回 mCoinType 为 -1 的空定义。</returns>
/// <remarks>可复制原版条目作为新增类型的基础参数。</remarks>
MODLOADOR_API const CoinDefinition& GetCoinDefinition(CoinType theType);
