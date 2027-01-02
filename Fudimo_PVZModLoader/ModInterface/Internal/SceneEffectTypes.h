#pragma once

/// <summary>
/// 选择场地使用的水面效果，也可以使用 RegisterNewPoolEffect 返回的编号。
/// </summary>
enum PoolEffectType
{
	/// <summary>沿用当前背景的原版水面规则。</summary>
	POOL_EFFECT_DEFAULT,
	/// <summary>关闭原版池水和反光。</summary>
	POOL_EFFECT_NONE
};

/// <summary>
/// 选择进入场景时使用的过场，也可以使用 RegisterNewCutScene 返回的编号。
/// </summary>
enum CutSceneType
{
	/// <summary>沿用游戏的默认过场。</summary>
	CUTSCENE_DEFAULT
};
