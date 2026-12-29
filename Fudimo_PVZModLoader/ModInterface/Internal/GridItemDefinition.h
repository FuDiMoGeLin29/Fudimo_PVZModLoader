#pragma once
#include "ModLoaderAPI.h"
#include "../../PVZ/Lawn/GridItem.h"
#include "../../PVZ/Lawn/GameObject.h"
#include "../../PVZ/TodLib/Reanimator.h"

struct GridItemDefinition
{
	GridItemType mGridItemType = (GridItemType)-1; // 建表时由加载器填写
	GridItemState mState = GRIDITEM_STATE_NORMAL;
	int mLifeTime = 0;           // 正数时使用 mGridItemCounter 倒计时，0 由 Mod 自行处理
	float mOffsetX = 0.0f;       // 相对于格子左上角的像素偏移
	float mOffsetY = 0.0f;
	RenderLayer mRenderLayer = RENDER_LAYER_PLANT;
	int mLayerOffset = 800;
	ReanimationType mReanimationType = REANIM_NONE;
	const char* mAnimTrack = nullptr;
	float mAnimRate = 12.0f;
	float mScale = 1.0f;
};

// 按实际类型号查询。原版条目用于复制基础参数，未注册的编号返回类型为 -1 的空定义。
MODLOADOR_API const GridItemDefinition& GetGridItemDefinition(GridItemType theType);
