#pragma once
#include "ModLoaderAPI.h"
#include "../../PVZ/Lawn/LawnMower.h"
#include "../../PVZ/TodLib/Reanimator.h"
#include "../../PVZ/SexyAppFramework/Rect.h"

struct LawnMowerDefinition
{
	LawnMowerType mMowerType = (LawnMowerType)-1; // 建表时由加载器填写
	ReanimationType mReanimationType = REANIM_NONE; // 沿用地形选择的动画
	const char* mIdleTrack = nullptr;
	const char* mStartTrack = nullptr;
	float mScale = 0.85f;
	float mAnimRate = 70.0f;        // 启动后的播放速度
	float mSpeed = 3.33f;           // 每帧前进的像素数，碾压减速仍由原版处理
	float mInitialX = -160.0f;
	float mAltitude = 0.0f;
	Sexy::Rect mAttackRect = { 0, 0, 50, 80 }; // 相对小推车左上角
	bool mAutoTrigger = true;       // 关闭后需手动调用 StartMower
	bool mVisible = true;
};

// 按实际类型号查询。原版条目用于复制基础参数，未注册的编号返回类型为 -1 的空定义。
MODLOADOR_API const LawnMowerDefinition& GetLawnMowerDefinition(LawnMowerType theType);
