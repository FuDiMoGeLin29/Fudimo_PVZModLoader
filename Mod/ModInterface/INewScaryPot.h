#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/GridItem.h"

class IExtraClass;

/// <summary>
/// 定义砸罐子关卡中罐子隐藏的内容。
/// </summary>
/// <remarks>容器仍使用 GRIDITEM_SCARY_POT，mGridItemState 决定外壳，mScaryPotType 决定内容。</remarks>
class INewScaryPot : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 2。</returns>
	int GetVTableVersion() override { return 2; }
	/// <summary>
	/// 提供此罐子内容类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 透视罐子时在内层与半透明前盖之间绘制内容。
	/// </summary>
	/// <param name="thePot">正在透视的罐子。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <param name="theX">罐子左上角的横坐标。</param>
	/// <param name="theY">罐子左上角的纵坐标。</param>
	virtual void DrawContent(GridItem* thePot, Sexy::Graphics* g, int theX, int theY) {}
	/// <summary>
	/// 打开罐子时释放自定义内容。
	/// </summary>
	/// <param name="thePot">玩家打开的罐子。</param>
	/// <param name="theX">所在格子左上角的横坐标。</param>
	/// <param name="theY">所在格子左上角的纵坐标。</param>
	/// <remarks>框架随后处理破罐、通关检查、音效和碎片，请勿再次销毁罐子。</remarks>
	virtual void Open(GridItem* thePot, int theX, int theY) = 0;

	/// <summary>
	/// 调整罐子共用的场地物品阴影。
	/// </summary>
	/// <param name="thePot">当前罐子。</param>
	/// <param name="theIExtraClass">访问各 Mod 为对象预留的附加数据的接口。</param>
	/// <param name="theOffsetX">相对罐子左上角的水平偏移。</param>
	/// <param name="theOffsetY">相对罐子左上角的垂直偏移。</param>
	/// <param name="theScale">可读写的缩放倍数。</param>
	/// <param name="theStretch">在整体缩放基础上额外应用的水平拉伸倍数。</param>
	/// <remarks>从接口第 2 版开始支持。宽度乘以 theScale 和 theStretch，高度只乘以 theScale。</remarks>
	virtual void OverrideShadowOffsetAndScaleAndStretch(GridItem* thePot, IExtraClass* theIExtraClass,
		float& theOffsetX, float& theOffsetY, float& theScale, float& theStretch) {}
};
