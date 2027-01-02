#pragma once
#include <Windows.h>
extern "C"
{
	/// <summary>
	/// 初始化加载器、读取已启用的 Mod 并准备游戏扩展。
	/// </summary>
	/// <param name="hModule">为加载器模块句柄保留的参数，当前实现未使用。</param>
	/// <remarks>由启动流程调用一次。Mod 的注册入口为各自导出的 ModInit。</remarks>
	__declspec(dllexport) void _stdcall ModLoaderInit(HMODULE hModule);
}

namespace Main
{
	/// <summary>
	/// 加载器 DLL 载入时预留的初始化回调。
	/// </summary>
	/// <param name="hModule">当前加载器的模块句柄。</param>
	void init_hook(HMODULE hModule);

	/// <summary>
	/// 加载器 DLL 载入后预留的后台任务入口。
	/// </summary>
	/// <param name="hModule">当前加载器的模块句柄。</param>
	void run(HMODULE hModule);

	/// <summary>
	/// 加载器 DLL 卸载时断开当前进程与扩展内存宿主的关联。
	/// </summary>
	void dll_exit();
}