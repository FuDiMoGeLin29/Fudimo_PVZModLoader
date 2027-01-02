#pragma once
#include "ModTypeManager.h"
#include "HasWarning.h"
#include "../PVZ/Lawn/SaveGame.h"

namespace TypeSave
{
	// 原版索引和空值仍占 4 字节。仅新增项写入 -2 和完整 ModId:TypeId。
	// 结构损坏时返回 false，合法但已卸载的类型交给调用者移除。
	inline bool Sync(SaveGameContext* save, ModType kind, int first, int& type)
	{
		int marker = type >= first ? -2 : type;
		if (!save->mReading && type < -1) return false;
		save->SyncInt(marker);
		if (save->mFailed || marker < -2 || marker >= first) return false;
		if (marker != -2)
		{
			type = marker;
			return true;
		}
		std::string name;
		if (!save->mReading)
		{
			auto id = ModTypeManager::GetName(kind, type);
			if (!id || ModTypeManager::Find(kind, id) != type) return false;
			name = id;
		}
		int length = (int)name.size();
		save->SyncInt(length);
		if (save->mFailed || length < 3 || length > MAX_SYNCED_MOD_ID_SIZE * 2 + 1) return false;
		if (save->mReading) name.resize(length);
		save->SyncBytes(name.data(), length);
		if (save->mFailed || name.find('\0') != std::string::npos ||
			!ModTypeManager::ValidName(name.c_str()) || name.starts_with("pvz:")) return false;
		if (save->mReading)
		{
			type = ModTypeManager::FindSaved(kind, name.c_str());
			if (type < 0) HasWarning::ConfirmCleanup();
		}
		return true;
	}
}
