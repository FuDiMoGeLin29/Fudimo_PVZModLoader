#pragma once
#include "Internal/ModInterface.h"
#include "../PVZ/Lawn/Board.h"

/// <summary>
/// 在 INewRenderItem::Collect 中把绘制项加入当前帧的队列。
/// </summary>
/// <remarks>只在收集回调期间有效，队列按原版 mZPos 对所有项目排序。</remarks>
class IRenderQueue : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 将一个绘制项加入本帧队列。
	/// </summary>
	/// <param name="theRenderOrder">与原版 mZPos 一同排序的绘制顺序。</param>
	/// <param name="theValue">传给 Draw 的自定义值，保存在 RenderItem::mModValue 中。</param>
	virtual void Add(int theRenderOrder, unsigned int theValue = 0) = 0;
};

/// <summary>
/// 向场地绘制队列添加自定义图层。
/// </summary>
/// <remarks>可用于阴影、前景、攻击范围或独立界面层。每项只在本帧绘制期间有效。</remarks>
class INewRenderItem : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此绘制项类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 注册时指定绘制项的坐标系。
	/// </summary>
	/// <returns>返回 true 使用屏幕坐标，不受镜头影响。默认返回 false 使用世界坐标。</returns>
	virtual bool IsScreenSpace() { return false; }
	/// <summary>
	/// 收集本帧需要绘制的项目。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="theQueue">本次调用期间有效的队列，可多次调用 Add。</param>
	virtual void Collect(Board* theBoard, IRenderQueue* theQueue) = 0;
	/// <summary>
	/// 按排序结果绘制一个项目。
	/// </summary>
	/// <param name="theBoard">当前操作的关卡场地。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <param name="theItem">本次绘制项，mModValue 对应 Add 的第二个参数。</param>
	/// <remarks>如果传入的是对象 ID，应先检查对象是否仍然存活。</remarks>
	virtual void Draw(Board* theBoard, Sexy::Graphics* g, const RenderItem& theItem) = 0;
};
