#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModMessage.h"

class LawnApp;
class IModInformation;

class IModEvent : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }

	// 所有 Mod 注册结束，类型、标签和配置已经就绪。可查可选依赖和发送消息。
	virtual void AfterRegistration(IModInformation* theInformation) {}
	virtual void OnMessage(const ModMessage& theMessage) {}
	// 原版和新增对象的定义表已经建立，尚未进入资源加载线程。
	virtual void AfterDefinitions(IModInformation* theInformation) {}
	// 此时可使用通过注册器申请的图片、声音和字体。
	virtual void LoadingCompleted(LawnApp* theApp) {}
	virtual void OnConfigReloaded() {}
	// 在资源释放前按注册的逆序调用。
	virtual void Shutdown(LawnApp* theApp) {}
	// 所有数据包的定义表数值和掉落规则均更新成功后调用。
	virtual void OnDataReloaded() {}
};
