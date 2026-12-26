#pragma once
#include "../../PVZ/Lawn/Board.h"

// 每个场上实例由框架持有。mID 和 mType 由框架分配，不要改写。不要保存跨关卡的裸指针。
class ModGameObject : public GameObject
{
public:
	GameObjectType mType = OBJECT_TYPE_NONE;
	unsigned int mID = 0;
	int mState = 0;
	int mCounter = 0;
	bool mDead = false;
	// 只用于运行时。可在 Initialize 或 ReadingData 分配，Dispose 释放。指针本身不写入存档。
	void* mUserData = nullptr;

	// 立即停止交互和绘制，当前更新结束或离开关卡时回收。
	void Die() { mDead = true; }
};
