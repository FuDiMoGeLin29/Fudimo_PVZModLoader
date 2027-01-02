#pragma once
#include "ModLoaderAPI.h"
#include "../../PVZ/Lawn/GridItem.h"
#include "../../PVZ/Lawn/GameObject.h"
#include "../../PVZ/TodLib/Reanimator.h"

/// <summary>
/// 定义一种场地物品的初始状态、存活时间和外观。
/// </summary>
struct GridItemDefinition
{
	/// <summary>加载器建立场地物品定义表时写入的实际类型编号。</summary>
	GridItemType mGridItemType = (GridItemType)-1;
	/// <summary>新建场地物品时使用的状态。</summary>
	GridItemState mState = GRIDITEM_STATE_NORMAL;
	/// <summary>正数表示由 mGridItemCounter 倒计时的帧数，0 表示由 Mod 控制存活时间。</summary>
	int mLifeTime = 0;
	/// <summary>相对格子左上角的水平偏移，单位为像素。</summary>
	float mOffsetX = 0.0f;
	/// <summary>相对格子左上角的垂直偏移，单位为像素。</summary>
	float mOffsetY = 0.0f;
	/// <summary>计算绘制顺序时使用的基础图层。</summary>
	RenderLayer mRenderLayer = RENDER_LAYER_PLANT;
	/// <summary>在基础图层和所在行之上附加的排序偏移。</summary>
	int mLayerOffset = 800;
	/// <summary>场地物品的动画类型，REANIM_NONE 表示不附加动画。</summary>
	ReanimationType mReanimationType = REANIM_NONE;
	/// <summary>动画播放的轨道名称。</summary>
	const char* mAnimTrack = nullptr;
	/// <summary>动画的播放速率。</summary>
	float mAnimRate = 12.0f;
	/// <summary>动画的缩放倍数。</summary>
	float mScale = 1.0f;
};

/// <summary>
/// 按实际类型编号查询场地物品定义。
/// </summary>
/// <param name="theType">原版或已注册的场地物品类型。</param>
/// <returns>定义表中的只读条目。未注册的编号返回 mGridItemType 为 -1 的空定义。</returns>
/// <remarks>可复制原版条目作为新增类型的基础参数。</remarks>
MODLOADOR_API const GridItemDefinition& GetGridItemDefinition(GridItemType theType);
