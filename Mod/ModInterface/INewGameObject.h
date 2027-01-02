#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModGameObject.h"

/// <summary>
/// 定义可独立更新、绘制和响应鼠标的场上对象。
/// </summary>
/// <remarks>一个类型接口可服务多个 ModGameObject 实例，实例状态应分别保存。</remarks>
class INewGameObject : public ModInterface
{
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	int GetVTableVersion() override { return 1; }
	/// <summary>
	/// 提供此独立场上对象类型的稳定标识。
	/// </summary>
	/// <returns>本 Mod 内唯一的本地标识，不含 ModId 前缀。</returns>
	/// <remarks>同类对象的标识不能重复，更新 Mod 或调整加载顺序时应保持不变。</remarks>
	virtual const char* GetTypeId() = 0;
	/// <summary>
	/// 新建对象时设置宽高、绘制顺序和初始状态。
	/// </summary>
	/// <param name="theObject">当前独立场上对象。</param>
	/// <remarks>读档恢复已有对象时只调用 OnLoaded。</remarks>
	virtual void Initialize(ModGameObject* theObject) {}
	/// <summary>
	/// 更新当前对象一帧的行为。
	/// </summary>
	/// <param name="theObject">当前独立场上对象。</param>
	virtual void Update(ModGameObject* theObject) {}
	/// <summary>
	/// 按对象的 mX、mY 绘制，遮挡顺序由 mRenderOrder 决定。
	/// </summary>
	/// <param name="theObject">当前独立场上对象。</param>
	/// <param name="g">本次绘制使用的图形上下文。</param>
	/// <remarks>图形上下文已应用场地镜头的平移和缩放。</remarks>
	virtual void Draw(ModGameObject* theObject, Sexy::Graphics* g) {}
	/// <summary>
	/// 在菜单、卡槽和原版场上对象均未命中时检查鼠标位置。
	/// </summary>
	/// <param name="theObject">当前独立场上对象。</param>
	/// <param name="x">鼠标在场地中的横坐标。</param>
	/// <param name="y">鼠标在场地中的纵坐标。</param>
	/// <returns>返回 true 表示命中。默认按对象矩形判断，宽或高为 0 时不命中。</returns>
	virtual bool MouseHitTest(ModGameObject* theObject, int x, int y)
	{
		return theObject->mWidth > 0 && theObject->mHeight > 0 &&
			(unsigned)x - (unsigned)theObject->mX < (unsigned)theObject->mWidth &&
			(unsigned)y - (unsigned)theObject->mY < (unsigned)theObject->mHeight;
	}
	/// <summary>
	/// 处理鼠标在该对象上的按下操作。
	/// </summary>
	/// <param name="theObject">当前独立场上对象。</param>
	/// <param name="x">鼠标在场地中的横坐标。</param>
	/// <param name="y">鼠标在场地中的纵坐标。</param>
	/// <param name="theClickCount">本次鼠标操作的点击计数。</param>
	/// <returns>返回 true 表示已处理，返回 false 继续分发点击。</returns>
	virtual bool MouseDown(ModGameObject* theObject, int x, int y, int theClickCount) { return false; }
	/// <summary>
	/// 同一场地的实例及其自定义数据全部恢复后，重建对象间的引用。
	/// </summary>
	/// <param name="theObject">当前独立场上对象。</param>
	virtual void OnLoaded(ModGameObject* theObject) {}
	/// <summary>
	/// 对象死亡、重开关卡或退出时释放该实例持有的资源。
	/// </summary>
	/// <param name="theObject">当前独立场上对象。</param>
	/// <remarks>每个被移除的实例只调用一次。</remarks>
	virtual void Dispose(ModGameObject* theObject) {}
};
