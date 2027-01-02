#pragma once
#include "ModLoaderAPI.h"
#include "../../PVZ/Lawn/LawnMower.h"
#include "../../PVZ/TodLib/Reanimator.h"
#include "../../PVZ/SexyAppFramework/Rect.h"

/// <summary>
/// 定义一种小推车的动画、速度、触发范围和初始位置。
/// </summary>
struct LawnMowerDefinition
{
	/// <summary>加载器建立小推车定义表时写入的实际类型编号。</summary>
	LawnMowerType mMowerType = (LawnMowerType)-1;
	/// <summary>小推车使用的动画，REANIM_NONE 沿用地形对应的动画。</summary>
	ReanimationType mReanimationType = REANIM_NONE;
	/// <summary>待机时播放的轨道名称。</summary>
	const char* mIdleTrack = nullptr;
	/// <summary>启动时播放的轨道名称。</summary>
	const char* mStartTrack = nullptr;
	/// <summary>小推车动画的缩放倍数。</summary>
	float mScale = 0.85f;
	/// <summary>启动后的动画播放速率。</summary>
	float mAnimRate = 70.0f;
	/// <summary>启动后每帧前进的像素数，碾压时的减速由原版处理。</summary>
	float mSpeed = 3.33f;
	/// <summary>小推车的初始横坐标，单位为像素。</summary>
	float mInitialX = -160.0f;
	/// <summary>相对地面的初始高度，单位为像素。</summary>
	float mAltitude = 0.0f;
	/// <summary>相对小推车左上角的攻击判定矩形。</summary>
	Sexy::Rect mAttackRect = { 0, 0, 50, 80 };
	/// <summary>是否允许自动启动。关闭后需手动调用 StartMower。</summary>
	bool mAutoTrigger = true;
	/// <summary>创建时是否显示小推车。</summary>
	bool mVisible = true;
};

/// <summary>
/// 按实际类型编号查询小推车定义。
/// </summary>
/// <param name="theType">原版或已注册的小推车类型。</param>
/// <returns>定义表中的只读条目。未注册的编号返回 mMowerType 为 -1 的空定义。</returns>
/// <remarks>可复制原版条目作为新增类型的基础参数。</remarks>
MODLOADOR_API const LawnMowerDefinition& GetLawnMowerDefinition(LawnMowerType theType);
