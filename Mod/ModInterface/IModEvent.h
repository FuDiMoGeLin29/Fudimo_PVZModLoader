#pragma once
#include "Internal/ModInterface.h"
#include "Internal/ModMessage.h"

class LawnApp;
class IModInformation;

/// <summary>
/// 接收 Mod 注册、资源就绪、重载和退出通知。
/// </summary>
class IModEvent : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 1;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 1。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }

	/// <summary>
	/// 在所有 Mod 注册完成且类型、标签和配置已就绪后执行。
	/// </summary>
	/// <param name="theInformation">加载器提供的 Mod 信息和类型查询接口。</param>
	/// <remarks>可在此检查可选依赖或发送 Mod 消息。</remarks>
	virtual void AfterRegistration(IModInformation* theInformation) {}
	/// <summary>
	/// 在所有 AfterRegistration 回调结束后接收排队的消息。
	/// </summary>
	/// <param name="theMessage">本次收到的消息，内容仅在回调期间有效。</param>
	virtual void OnMessage(const ModMessage& theMessage) {}
	/// <summary>
	/// 在原版和新增对象定义表建好后执行。
	/// </summary>
	/// <param name="theInformation">加载器提供的 Mod 信息和类型查询接口。</param>
	/// <remarks>此时尚未进入资源加载线程，可以查询定义表。</remarks>
	virtual void AfterDefinitions(IModInformation* theInformation) {}
	/// <summary>
	/// 游戏资源加载完成后执行。
	/// </summary>
	/// <param name="theApp">当前游戏的 LawnApp 实例。</param>
	/// <remarks>此时可以检查登记的图片、声音和字体是否加载成功。</remarks>
	virtual void LoadingCompleted(LawnApp* theApp) {}
	/// <summary>
	/// 在本轮配置校验通过并生效后更新依赖配置的状态。
	/// </summary>
	virtual void OnConfigReloaded() {}
	/// <summary>
	/// 在游戏资源释放前清理 Mod 持有的资源和引用。
	/// </summary>
	/// <param name="theApp">当前游戏的 LawnApp 实例。</param>
	/// <remarks>框架按注册的逆序通知各监听器。</remarks>
	virtual void Shutdown(LawnApp* theApp) {}
	/// <summary>
	/// 在所有数据包的定义表数值和掉落规则成功更新后执行。
	/// </summary>
	virtual void OnDataReloaded() {}
};
