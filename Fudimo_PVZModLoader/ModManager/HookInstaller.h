#pragma once
#include "../HookAsm/HookAsm.h"
#include <vector>

namespace DataArrayHooks
{
	// 一组相关 Hook 全部安装成功后才启用。失败时按逆序恢复，避免分配与释放路径不配对。
	class Installer
	{
		std::vector<void*> mHooks;
		bool mSuccess = true;
	public:
		void Add(int address, HookCallBack callback, OriginalCodeLocation location = OriginalCodeLocation_Behind)
		{
			if (!mSuccess) return;
			auto target = reinterpret_cast<void*>(address);
			if (HookBegin(target, callback, location) == ErrorOk)
				mHooks.push_back(target);
			else
				mSuccess = false;
		}

		void ReplaceCall(int address, int target, HookCallBack callback)
		{
			int displacement;
			memcpy(&displacement, (void*)(address + 1), sizeof(displacement));
			if (*(BYTE*)address != 0xE8 || address + 5 + displacement != target)
				mSuccess = false;
			Add(address, callback, OriginalCodeLocation_Without);
		}

		bool Finish()
		{
			if (!mSuccess)
				for (auto i = mHooks.rbegin(); i != mHooks.rend(); ++i) HookStop(*i);
			return mSuccess;
		}
	};
}
