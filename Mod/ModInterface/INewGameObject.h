#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModGameObject.h"

class INewGameObject : public ModInterface
{
public:
	int GetVTableVersion() override { return 1; }
	virtual const char* GetTypeId() = 0;
	// 新建时调用。可指定宽高、绘制顺序、状态等。读档时不重复调用。
	virtual void Initialize(ModGameObject* theObject) {}
	virtual void Update(ModGameObject* theObject) {}
	// g 已应用场地镜头变换，按 mX、mY 绘制。mRenderOrder 决定与其他对象的遮挡顺序。
	virtual void Draw(ModGameObject* theObject, Sexy::Graphics* g) {}
	// 菜单、卡槽、原版场上对象优先。默认按对象矩形命中，宽高为 0 时不拦截。
	virtual bool MouseHitTest(ModGameObject* theObject, int x, int y)
	{
		return theObject->mWidth > 0 && theObject->mHeight > 0 &&
			(unsigned)x - (unsigned)theObject->mX < (unsigned)theObject->mWidth &&
			(unsigned)y - (unsigned)theObject->mY < (unsigned)theObject->mHeight;
	}
	virtual bool MouseDown(ModGameObject* theObject, int x, int y, int theClickCount) { return false; }
	// 同场其他实例和自定义数据全部就绪后调用。Dispose 在死亡、重开和退出时调用一次。
	virtual void OnLoaded(ModGameObject* theObject) {}
	virtual void Dispose(ModGameObject* theObject) {}
};
