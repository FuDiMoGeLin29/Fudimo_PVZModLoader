#pragma once
#include "../ModInterface/IPlayerSave.h"
#include "PlayerSave.h"
#include "ModTypeManager.h"
#include <climits>

// 玩家资料中的类型计数。独立写入 PSV1 的框架项，不扩大 PlayerInfo，更换 Mod 顺序后重新解析名字。
// 卸载的 Mod 没有回调，保留计数，装回后仍可读取。损坏的项不覆盖。
template<ModType Kind>
class PlayerTypeCounts : public IPlayerSave
{
	using Counts = std::map<std::string, int>;
	struct State
	{
		Counts mCounts;
		bool mReadOnly = false;
		bool mLoaded = false;
	};
	ModInformation mOwner;
	std::map<unsigned long, State> mPlayers;
	std::vector<uint8_t> mBuffer;

public:
	bool Init(const char* theName)
	{
		mOwner.mModId = "pvz";
		return PlayerSave::Register(&mOwner, theName, 1, this);
	}

	int* Get(PlayerInfo* thePlayer, int theType)
	{
		auto name = ModTypeManager::GetName(Kind, theType);
		if (!name || !thePlayer) return nullptr;
		return &mPlayers[thePlayer->mId].mCounts[name];
	}

	void ResetData(PlayerInfo* thePlayer, IExtraClass*) override { mPlayers.erase(thePlayer->mId); }

	bool ShouldSave(PlayerInfo* thePlayer) override
	{
		auto it = mPlayers.find(thePlayer->mId);
		if (it == mPlayers.end() || it->second.mReadOnly) return false;
		if (it->second.mLoaded) return true;
		for (const auto& [name, value] : it->second.mCounts)
			if (value) return true;
		return false;
	}

	void SavingData(uint8_t*& data, int& size, PlayerInfo* thePlayer, IExtraClass*) override
	{
		mBuffer.clear();
		auto& state = mPlayers[thePlayer->mId];
		for (const auto& [name, value] : state.mCounts)
		{
			if (!value) continue;
			mBuffer.insert(mBuffer.end(), name.c_str(), name.c_str() + name.size() + 1);
			mBuffer.insert(mBuffer.end(), (const uint8_t*)&value, (const uint8_t*)(&value + 1));
		}
		data = mBuffer.data();
		size = (int)mBuffer.size();
		state.mLoaded = true;
	}
	void SavingDataFree(uint8_t*) override {}

	void ReadingData(uint8_t* data, int size, PlayerInfo* thePlayer, IExtraClass*) override
	{
		auto& state = mPlayers[thePlayer->mId];
		state.mReadOnly = true;
		Counts counts;
		if (size < 0 || (size && !data)) return;
		while (size)
		{
			auto end = (uint8_t*)memchr(data, 0, size);
			if (!end || size - (end - data) < 1 + (int)sizeof(int)) return;
			std::string key((char*)data);
			if (!ModTypeManager::ValidName(key.c_str())) return;
			auto name = ModTypeManager::GetName(Kind, ModTypeManager::Find(Kind, key.c_str()));
			int value;
			memcpy(&value, end + 1, sizeof(value));
			auto [it, added] = counts.emplace(name ? name : key, value);
			// 多个历史名称合并时不能重复计算已购买的商品。
			if (!added && it->second < value) it->second = value;
			size -= int(end + 1 + sizeof(int) - data);
			data = end + 1 + sizeof(int);
		}
		state.mCounts = std::move(counts);
		state.mReadOnly = false;
		state.mLoaded = true;
	}
};
