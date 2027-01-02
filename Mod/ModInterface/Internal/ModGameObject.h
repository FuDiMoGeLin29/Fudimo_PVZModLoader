#pragma once
#include "../../PVZ/Lawn/Board.h"

/// <summary>
/// 由框架持有的独立场上对象实例。
/// </summary>
/// <remarks>类型和实例编号均由框架分配。请勿改写编号或跨关卡保存对象指针。</remarks>
class ModGameObject : public GameObject
{
public:
	/// <summary>创建此对象时使用的 GameObjectType。</summary>
	GameObjectType mType = OBJECT_TYPE_NONE;
	/// <summary>当前场地中的实例编号，用于重新查找对象。</summary>
	unsigned int mID = 0;
	/// <summary>由 Mod 定义的当前状态。</summary>
	int mState = 0;
	/// <summary>供 Mod 记录更新进度的计数器。</summary>
	int mCounter = 0;
	/// <summary>是否已标记为死亡，建议调用 Die 设置。</summary>
	bool mDead = false;
	/// <summary>仅供运行时使用的自定义数据指针，指针本身不写入存档。</summary>
	/// <remarks>可以在 Initialize 或 ReadingData 中分配，在 Dispose 中释放。</remarks>
	void* mUserData = nullptr;

	/// <summary>
	/// 标记对象死亡，立即停止交互和绘制。
	/// </summary>
	/// <remarks>框架在当前更新结束或离开关卡时回收对象。</remarks>
	void Die() { mDead = true; }
};
