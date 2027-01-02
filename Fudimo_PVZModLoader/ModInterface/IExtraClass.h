#pragma once
#include "Internal/ExtraClassTargets.inl"
#include "Internal/ModInterface.h"
#include "Internal/ExtraClassKey.h"
#include <cstring>
#include "../PVZ/Lawn/Projectile.h"
#include "../PVZ/TodLib/Reanimator.h"

class GridItem;
class LawnMower;
class Coin;
class Zombie;

/// <summary>
/// 按实例、类型或名称访问 Mod 注册的附加数据。
/// </summary>
/// <remarks>
/// 附加数据可能随对象槽位复用。对象释放、切换场地或读档后应重新查询，使用前先检查指针。
/// 省略 ModId 时访问调用方登记的数据，显式指定时应使用对应 Mod 约定的数据布局。
/// getXxxExtraClassPointer 取得数据地址，getModXxxExtraClassSize 查询字节数，setXxxExtraClassData 校验长度后复制内容。
/// 实例可以用指针或相应下标定位。SeedPacket 使用全局槽号，GameObject 使用完整的无符号对象 ID。按名称定位时，名称和存储范围需与注册一致。
/// </remarks>
class IExtraClass : public ModInterface
{
private:
	/// <summary>当前接口的虚表版本号，由框架和 SDK 共同维护。</summary>
	constexpr static int VTableVersion = 2;
public:
	/// <summary>
	/// 查询此接口的虚表版本，供调用方判断支持的成员。
	/// </summary>
	/// <returns>当前头文件定义的版本号 2。</returns>
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 按槽位索引获取当前 Mod 的子弹附加数据。
	/// </summary>
	/// <param name="theProjectileIndex">子弹在对象池中的槽位索引，从 0 开始。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getProjectileExtraClassPointer(int theProjectileIndex) = 0;
	/// <summary>
	/// 按槽位索引获取指定 Mod 的子弹附加数据。
	/// </summary>
	/// <param name="theProjectileIndex">子弹在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getProjectileExtraClassPointer(int theProjectileIndex, const char* theModId) = 0;
	/// <summary>
	/// 按对象指针获取当前 Mod 的子弹附加数据。
	/// </summary>
	/// <param name="theProjectile">仍然有效的子弹实例。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getProjectileExtraClassPointer(Projectile* theProjectile) = 0;
	/// <summary>
	/// 按对象指针获取指定 Mod 的子弹附加数据。
	/// </summary>
	/// <param name="theProjectile">仍然有效的子弹实例。</param>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getProjectileExtraClassPointer(Projectile* theProjectile, const char* theModId) = 0;
	/// <summary>
	/// 查询当前 Mod 为每个子弹预留的附加数据大小。
	/// </summary>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	virtual size_t getModProjectileExtraClassSize() = 0;
	/// <summary>
	/// 查询指定 Mod 为每个子弹预留的附加数据大小。
	/// </summary>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	virtual size_t getModProjectileExtraClassSize(const char* theModId) = 0;
	/// <summary>
	/// 按槽位索引写入当前 Mod 的子弹附加数据。
	/// </summary>
	/// <param name="theProjectileIndex">子弹在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setProjectileExtraClassData(int theProjectileIndex, const void* theData, size_t theSize) = 0;
	/// <summary>
	/// 按槽位索引写入指定 Mod 的子弹附加数据。
	/// </summary>
	/// <param name="theProjectileIndex">子弹在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setProjectileExtraClassData(int theProjectileIndex, const void* theData, size_t theSize, const char* theModId) = 0;
	/// <summary>
	/// 按对象指针写入当前 Mod 的子弹附加数据。
	/// </summary>
	/// <param name="theProjectile">仍然有效的子弹实例。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setProjectileExtraClassData(Projectile* theProjectile, const void* theData, size_t theSize) = 0;
	/// <summary>
	/// 按对象指针写入指定 Mod 的子弹附加数据。
	/// </summary>
	/// <param name="theProjectile">仍然有效的子弹实例。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setProjectileExtraClassData(Projectile* theProjectile, const void* theData, size_t theSize, const char* theModId) = 0;
	/// <summary>
	/// 调整本 Mod 为每个子弹实例预留的附加数据大小。
	/// </summary>
	/// <param name="theSize">每个实例占用的字节数，传 0 可撤销仍允许调整的分配。</param>
	/// <remarks>仅在主线程初始化期间生效。分配完成后或已有其他 Mod 紧随此段分配时无法调整。</remarks>
	virtual void setModProjectileExtraClassSize(size_t theSize) = 0;
	/// <summary>
	/// 调整本 Mod 为每个子弹实例预留的附加数据大小。
	/// </summary>
	/// <param name="theSize">每个实例占用的字节数，传 0 可撤销仍允许调整的分配。</param>
	/// <param name="theModId">当前 Mod 的唯一标识，不允许修改其他 Mod 的布局。</param>
	/// <remarks>仅在主线程初始化期间生效。分配完成后或已有其他 Mod 紧随此段分配时无法调整。</remarks>
	virtual void setModProjectileExtraClassSize(size_t theSize, const char* theModId) = 0;

	/// <summary>
	/// 按槽位索引获取当前 Mod 的动画附加数据。
	/// </summary>
	/// <param name="theReanimationIndex">动画在对象池中的槽位索引，从 0 开始。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getReanimationExtraClassPointer(int theReanimationIndex) = 0;
	/// <summary>
	/// 按槽位索引获取指定 Mod 的动画附加数据。
	/// </summary>
	/// <param name="theReanimationIndex">动画在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getReanimationExtraClassPointer(int theReanimationIndex, const char* theModId) = 0;
	/// <summary>
	/// 按对象指针获取当前 Mod 的动画附加数据。
	/// </summary>
	/// <param name="theReanimation">仍然有效的动画实例。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getReanimationExtraClassPointer(Reanimation* theReanimation) = 0;
	/// <summary>
	/// 按对象指针获取指定 Mod 的动画附加数据。
	/// </summary>
	/// <param name="theReanimation">仍然有效的动画实例。</param>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getReanimationExtraClassPointer(Reanimation* theReanimation, const char* theModId) = 0;
	/// <summary>
	/// 查询当前 Mod 为每个动画预留的附加数据大小。
	/// </summary>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	virtual size_t getModReanimationExtraClassSize() = 0;
	/// <summary>
	/// 查询指定 Mod 为每个动画预留的附加数据大小。
	/// </summary>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	virtual size_t getModReanimationExtraClassSize(const char* theModId) = 0;
	/// <summary>
	/// 按槽位索引写入当前 Mod 的动画附加数据。
	/// </summary>
	/// <param name="theReanimationIndex">动画在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setReanimationExtraClassData(int theReanimationIndex, const void* theData, size_t theSize) = 0;
	/// <summary>
	/// 按槽位索引写入指定 Mod 的动画附加数据。
	/// </summary>
	/// <param name="theReanimationIndex">动画在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setReanimationExtraClassData(int theReanimationIndex, const void* theData, size_t theSize, const char* theModId) = 0;
	/// <summary>
	/// 按对象指针写入当前 Mod 的动画附加数据。
	/// </summary>
	/// <param name="theReanimation">仍然有效的动画实例。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setReanimationExtraClassData(Reanimation* theReanimation, const void* theData, size_t theSize) = 0;
	/// <summary>
	/// 按对象指针写入指定 Mod 的动画附加数据。
	/// </summary>
	/// <param name="theReanimation">仍然有效的动画实例。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setReanimationExtraClassData(Reanimation* theReanimation, const void* theData, size_t theSize, const char* theModId) = 0;
	/// <summary>
	/// 调整本 Mod 为每个动画实例预留的附加数据大小。
	/// </summary>
	/// <param name="theSize">每个实例占用的字节数，传 0 可撤销仍允许调整的分配。</param>
	/// <remarks>仅在主线程初始化期间生效。分配完成后或已有其他 Mod 紧随此段分配时无法调整。</remarks>
	virtual void setModReanimationExtraClassSize(size_t theSize) = 0;
	/// <summary>
	/// 调整本 Mod 为每个动画实例预留的附加数据大小。
	/// </summary>
	/// <param name="theSize">每个实例占用的字节数，传 0 可撤销仍允许调整的分配。</param>
	/// <param name="theModId">当前 Mod 的唯一标识，不允许修改其他 Mod 的布局。</param>
	/// <remarks>仅在主线程初始化期间生效。分配完成后或已有其他 Mod 紧随此段分配时无法调整。</remarks>
	virtual void setModReanimationExtraClassSize(size_t theSize, const char* theModId) = 0;

	/// <summary>
	/// 按槽位索引获取当前 Mod 的植物附加数据。
	/// </summary>
	/// <param name="thePlantIndex">植物在对象池中的槽位索引，从 0 开始。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getPlantExtraClassPointer(int thePlantIndex) = 0;
	/// <summary>
	/// 按槽位索引获取指定 Mod 的植物附加数据。
	/// </summary>
	/// <param name="thePlantIndex">植物在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getPlantExtraClassPointer(int thePlantIndex, const char* theModId) = 0;
	/// <summary>
	/// 按对象指针获取当前 Mod 的植物附加数据。
	/// </summary>
	/// <param name="thePlant">仍然有效的植物实例。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getPlantExtraClassPointer(Plant* thePlant) = 0;
	/// <summary>
	/// 按对象指针获取指定 Mod 的植物附加数据。
	/// </summary>
	/// <param name="thePlant">仍然有效的植物实例。</param>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getPlantExtraClassPointer(Plant* thePlant, const char* theModId) = 0;
	/// <summary>
	/// 查询当前 Mod 为每个植物预留的附加数据大小。
	/// </summary>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	virtual size_t getModPlantExtraClassSize() = 0;
	/// <summary>
	/// 查询指定 Mod 为每个植物预留的附加数据大小。
	/// </summary>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	virtual size_t getModPlantExtraClassSize(const char* theModId) = 0;
	/// <summary>
	/// 按槽位索引写入当前 Mod 的植物附加数据。
	/// </summary>
	/// <param name="thePlantIndex">植物在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setPlantExtraClassData(int thePlantIndex, const void* theData, size_t theSize) = 0;
	/// <summary>
	/// 按槽位索引写入指定 Mod 的植物附加数据。
	/// </summary>
	/// <param name="thePlantIndex">植物在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setPlantExtraClassData(int thePlantIndex, const void* theData, size_t theSize, const char* theModId) = 0;
	/// <summary>
	/// 按对象指针写入当前 Mod 的植物附加数据。
	/// </summary>
	/// <param name="thePlant">仍然有效的植物实例。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setPlantExtraClassData(Plant* thePlant, const void* theData, size_t theSize) = 0;
	/// <summary>
	/// 按对象指针写入指定 Mod 的植物附加数据。
	/// </summary>
	/// <param name="thePlant">仍然有效的植物实例。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setPlantExtraClassData(Plant* thePlant, const void* theData, size_t theSize, const char* theModId) = 0;
	/// <summary>
	/// 调整本 Mod 为每个植物实例预留的附加数据大小。
	/// </summary>
	/// <param name="theSize">每个实例占用的字节数，传 0 可撤销仍允许调整的分配。</param>
	/// <remarks>仅在主线程初始化期间生效。分配完成后或已有其他 Mod 紧随此段分配时无法调整。</remarks>
	virtual void setModPlantExtraClassSize(size_t theSize) = 0;
	/// <summary>
	/// 调整本 Mod 为每个植物实例预留的附加数据大小。
	/// </summary>
	/// <param name="theSize">每个实例占用的字节数，传 0 可撤销仍允许调整的分配。</param>
	/// <param name="theModId">当前 Mod 的唯一标识，不允许修改其他 Mod 的布局。</param>
	/// <remarks>仅在主线程初始化期间生效。分配完成后或已有其他 Mod 紧随此段分配时无法调整。</remarks>
	virtual void setModPlantExtraClassSize(size_t theSize, const char* theModId) = 0;

	/// <summary>
	/// 按槽位索引获取对应 Mod 的场地物品附加数据。
	/// </summary>
	/// <param name="theGridItemIndex">场地物品在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getGridItemExtraClassPointer(int theGridItemIndex, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按对象指针获取对应 Mod 的场地物品附加数据。
	/// </summary>
	/// <param name="theGridItem">仍然有效的场地物品实例。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getGridItemExtraClassPointer(GridItem* theGridItem, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 查询对应 Mod 为每个场地物品预留的附加数据大小。
	/// </summary>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	virtual size_t getModGridItemExtraClassSize(const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按槽位索引写入对应 Mod 的场地物品附加数据。
	/// </summary>
	/// <param name="theGridItemIndex">场地物品在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setGridItemExtraClassData(int theGridItemIndex, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按对象指针写入对应 Mod 的场地物品附加数据。
	/// </summary>
	/// <param name="theGridItem">仍然有效的场地物品实例。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setGridItemExtraClassData(GridItem* theGridItem, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;

	/// <summary>
	/// 按槽位索引获取对应 Mod 的小推车附加数据。
	/// </summary>
	/// <param name="theLawnMowerIndex">小推车在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getLawnMowerExtraClassPointer(int theLawnMowerIndex, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按对象指针获取对应 Mod 的小推车附加数据。
	/// </summary>
	/// <param name="theLawnMower">仍然有效的小推车实例。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getLawnMowerExtraClassPointer(LawnMower* theLawnMower, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 查询对应 Mod 为每个小推车预留的附加数据大小。
	/// </summary>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	virtual size_t getModLawnMowerExtraClassSize(const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按槽位索引写入对应 Mod 的小推车附加数据。
	/// </summary>
	/// <param name="theLawnMowerIndex">小推车在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setLawnMowerExtraClassData(int theLawnMowerIndex, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按对象指针写入对应 Mod 的小推车附加数据。
	/// </summary>
	/// <param name="theLawnMower">仍然有效的小推车实例。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setLawnMowerExtraClassData(LawnMower* theLawnMower, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;

	/// <summary>
	/// 按槽位索引获取对应 Mod 的掉落物附加数据。
	/// </summary>
	/// <param name="theCoinIndex">掉落物在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getCoinExtraClassPointer(int theCoinIndex, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按对象指针获取对应 Mod 的掉落物附加数据。
	/// </summary>
	/// <param name="theCoin">仍然有效的掉落物实例。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getCoinExtraClassPointer(Coin* theCoin, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 查询对应 Mod 为每个掉落物预留的附加数据大小。
	/// </summary>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	virtual size_t getModCoinExtraClassSize(const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按槽位索引写入对应 Mod 的掉落物附加数据。
	/// </summary>
	/// <param name="theCoinIndex">掉落物在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setCoinExtraClassData(int theCoinIndex, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按对象指针写入对应 Mod 的掉落物附加数据。
	/// </summary>
	/// <param name="theCoin">仍然有效的掉落物实例。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setCoinExtraClassData(Coin* theCoin, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按槽位索引获取对应 Mod 的僵尸附加数据。
	/// </summary>
	/// <param name="theZombieIndex">僵尸在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getZombieExtraClassPointer(int theZombieIndex, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按对象指针获取对应 Mod 的僵尸附加数据。
	/// </summary>
	/// <param name="theZombie">仍然有效的僵尸实例。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	virtual void* getZombieExtraClassPointer(Zombie* theZombie, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 查询对应 Mod 为每个僵尸预留的附加数据大小。
	/// </summary>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	virtual size_t getModZombieExtraClassSize(const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按槽位索引写入对应 Mod 的僵尸附加数据。
	/// </summary>
	/// <param name="theZombieIndex">僵尸在对象池中的槽位索引，从 0 开始。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setZombieExtraClassData(int theZombieIndex, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	/// <summary>
	/// 按对象指针写入对应 Mod 的僵尸附加数据。
	/// </summary>
	/// <param name="theZombie">仍然有效的僵尸实例。</param>
	/// <param name="theData">待复制的源数据地址。</param>
	/// <param name="theSize">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="theModId">附加数据所属的 ModId，传 nullptr 时使用调用方。</param>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	virtual void setZombieExtraClassData(Zombie* theZombie, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;

private:
	/// <summary>
	/// 按数据键查询附加数据地址。
	/// </summary>
	/// <param name="key">数据类别、名称与存储范围。</param>
	/// <param name="object">对象指针，按索引查找时可为空。</param>
	/// <param name="index">对象索引、类型编号或格子列号。</param>
	/// <param name="second">格子行号，不使用时为 0。</param>
	/// <param name="modId">数据所属的 ModId，省略时使用调用方。</param>
	/// <returns>目标地址，找不到时返回 nullptr。</returns>
	/// <remarks>第 2 版虚表的通用查询入口。</remarks>
	virtual void* ExtendedPointer(const ExtraClassKey& key, const void* object, unsigned index,
		unsigned second, const char* modId) = 0;
	/// <summary>
	/// 按数据键查询附加数据大小。
	/// </summary>
	/// <param name="key">数据类别、名称与存储范围。</param>
	/// <param name="modId">数据所属的 ModId，省略时使用调用方。</param>
	/// <returns>单项字节数，找不到时返回 0。</returns>
	/// <remarks>第 2 版虚表的通用查询入口。</remarks>
	virtual size_t ExtendedSize(const ExtraClassKey& key, const char* modId) = 0;
	/// <summary>
	/// 按数据键查询附加数据地址。
	/// </summary>
	/// <param name="key">数据类别、名称与存储范围。</param>
	/// <param name="object">对象指针，按索引查找时可为空。</param>
	/// <param name="index">对象索引、类型编号或格子列号。</param>
	/// <param name="second">格子行号，不使用时为 0。</param>
	/// <param name="modId">数据所属的 ModId，省略时使用调用方。</param>
	/// <returns>目标地址，找不到时返回 nullptr。</returns>
	/// <remarks>先检查虚表版本是否支持第 2 版扩展。</remarks>
	void* StatePointer(const ExtraClassKey& key, const void* object, unsigned index, unsigned second, const char* modId)
	{ return GetVTableVersion() >= 2 ? ExtendedPointer(key, object, index, second, modId) : nullptr; }
	/// <summary>
	/// 按数据键查询附加数据大小。
	/// </summary>
	/// <param name="key">数据类别、名称与存储范围。</param>
	/// <param name="modId">数据所属的 ModId，省略时使用调用方。</param>
	/// <returns>单项字节数，找不到时返回 0。</returns>
	/// <remarks>先检查虚表版本是否支持第 2 版扩展。</remarks>
	size_t StateSize(const ExtraClassKey& key, const char* modId)
	{ return GetVTableVersion() >= 2 ? ExtendedSize(key, modId) : 0; }
	/// <summary>
	/// 校验源地址和目标容量后复制附加数据。
	/// </summary>
	/// <param name="dst">目标数据地址。</param>
	/// <param name="capacity">目标可用字节数。</param>
	/// <param name="src">源数据地址。</param>
	/// <param name="n">要复制的字节数。</param>
	/// <returns>成功复制非空数据返回 true，校验失败返回 false。</returns>
	static bool CopyState(void* dst, size_t capacity, const void* src, size_t n)
	{
		if (!dst || !src || !n || n > capacity) return false;
		memmove(dst, src, n);
		return true;
	}
public:
	/// <summary>
	/// 按类型编号获取对应 Mod 的类型附加数据。
	/// </summary>
	/// <param name="kind">要查询的对象类别。</param>
	/// <param name="type">该类别在本次运行中的实际类型编号。</param>
	/// <param name="modId">附加数据所属的 ModId，省略时使用调用方。</param>
	/// <param name="scope">数据归属范围，按关卡或玩家区分。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>同一作用域内，同类同编号的实例共享这份数据。</remarks>
	void* getTypeExtraClassPointer(ModType kind, int type, const char* modId = nullptr,
		ExtraClassScope scope = ExtraClassScope::Board)
	{ return type < 0 ? nullptr : StatePointer(ExtraClassKey::Type(kind, scope), nullptr, type, 0, modId); }
	/// <summary>
	/// 查询对应 Mod 为每个类型预留的附加数据大小。
	/// </summary>
	/// <param name="kind">要查询的对象类别。</param>
	/// <param name="modId">附加数据所属的 ModId，省略时使用调用方。</param>
	/// <param name="scope">数据归属范围，按关卡或玩家区分。</param>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	/// <remarks>同一作用域内，同类同编号的实例共享这份数据。</remarks>
	size_t getModTypeExtraClassSize(ModType kind, const char* modId = nullptr, ExtraClassScope scope = ExtraClassScope::Board)
	{ return StateSize(ExtraClassKey::Type(kind, scope), modId); }
	/// <summary>
	/// 按类型编号写入对应 Mod 的类型附加数据。
	/// </summary>
	/// <param name="kind">要查询的对象类别。</param>
	/// <param name="type">该类别在本次运行中的实际类型编号。</param>
	/// <param name="data">待复制的源数据地址。</param>
	/// <param name="size">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="modId">附加数据所属的 ModId，省略时使用调用方。</param>
	/// <param name="scope">数据归属范围，按关卡或玩家区分。</param>
	/// <returns>复制成功返回 true，地址、长度或容量无效时返回 false。</returns>
	/// <remarks>同一作用域内，同类同编号的实例共享这份数据。</remarks>
	bool setTypeExtraClassData(ModType kind, int type, const void* data, size_t size, const char* modId = nullptr,
		ExtraClassScope scope = ExtraClassScope::Board)
	{ return CopyState(getTypeExtraClassPointer(kind, type, modId, scope), getModTypeExtraClassSize(kind, modId, scope), data, size); }
	/// <summary>
	/// 按类型编号获取当前 Mod 的类型附加数据。
	/// </summary>
	/// <param name="kind">要查询的对象类别。</param>
	/// <param name="type">该类别在本次运行中的实际类型编号。</param>
	/// <param name="scope">数据归属范围，按关卡或玩家区分。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>同一作用域内，同类同编号的实例共享这份数据。</remarks>
	void* getTypeExtraClassPointer(ModType kind, int type, ExtraClassScope scope)
	{ return getTypeExtraClassPointer(kind, type, nullptr, scope); }
	/// <summary>
	/// 查询当前 Mod 为每个类型预留的附加数据大小。
	/// </summary>
	/// <param name="kind">要查询的对象类别。</param>
	/// <param name="scope">数据归属范围，按关卡或玩家区分。</param>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	/// <remarks>同一作用域内，同类同编号的实例共享这份数据。</remarks>
	size_t getModTypeExtraClassSize(ModType kind, ExtraClassScope scope)
	{ return getModTypeExtraClassSize(kind, nullptr, scope); }
	/// <summary>
	/// 按类型编号写入当前 Mod 的类型附加数据。
	/// </summary>
	/// <param name="kind">要查询的对象类别。</param>
	/// <param name="type">该类别在本次运行中的实际类型编号。</param>
	/// <param name="data">待复制的源数据地址。</param>
	/// <param name="size">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="scope">数据归属范围，按关卡或玩家区分。</param>
	/// <returns>复制成功返回 true，地址、长度或容量无效时返回 false。</returns>
	/// <remarks>同一作用域内，同类同编号的实例共享这份数据。</remarks>
	bool setTypeExtraClassData(ModType kind, int type, const void* data, size_t size, ExtraClassScope scope)
	{ return setTypeExtraClassData(kind, type, data, size, nullptr, scope); }

#define FUDIMO_POINTER_STATE(Name, T, Scope) \
	void* get##Name##ExtraClassPointer(T* object, const char* modId = nullptr) \
	{ return object ? StatePointer(ExtraClassKey::Object(ExtraClassTarget::Name, ExtraClassScope::Scope), object, 0, 0, modId) : nullptr; } \
	size_t getMod##Name##ExtraClassSize(const char* modId = nullptr) \
	{ return StateSize(ExtraClassKey::Object(ExtraClassTarget::Name, ExtraClassScope::Scope), modId); } \
	bool set##Name##ExtraClassData(T* object, const void* data, size_t size, const char* modId = nullptr) \
	{ return CopyState(get##Name##ExtraClassPointer(object, modId), getMod##Name##ExtraClassSize(modId), data, size); }
#define FUDIMO_INSTANCE_STATE(Name, T, Scope) \
	FUDIMO_POINTER_STATE(Name, T, Scope) \
	void* get##Name##ExtraClassPointer(int index, const char* modId = nullptr) \
	{ return index < 0 ? nullptr : StatePointer(ExtraClassKey::Object(ExtraClassTarget::Name, ExtraClassScope::Scope), nullptr, index, 0, modId); } \
	bool set##Name##ExtraClassData(int index, const void* data, size_t size, const char* modId = nullptr) \
	{ return CopyState(get##Name##ExtraClassPointer(index, modId), getMod##Name##ExtraClassSize(modId), data, size); }
#define FUDIMO_TYPE_STATE(Name, Scope) \
	void* get##Name##ExtraClassPointer(int type, const char* modId = nullptr) \
	{ return getTypeExtraClassPointer(ModType::Name, type, modId, ExtraClassScope::Scope); } \
	size_t getMod##Name##ExtraClassSize(const char* modId = nullptr) \
	{ return getModTypeExtraClassSize(ModType::Name, modId, ExtraClassScope::Scope); } \
	bool set##Name##ExtraClassData(int type, const void* data, size_t size, const char* modId = nullptr) \
	{ return setTypeExtraClassData(ModType::Name, type, data, size, modId, ExtraClassScope::Scope); }
#define FUDIMO_NAMED_STATE(Name) \
	void* get##Name##ExtraClassPointer(const char* name, const char* modId = nullptr, ExtraClassScope scope = ExtraClassScope::Player) \
	{ return StatePointer(ExtraClassKey::Named(ExtraClassTarget::Name, name, scope), nullptr, 0, 0, modId); } \
	size_t getMod##Name##ExtraClassSize(const char* name, const char* modId = nullptr, ExtraClassScope scope = ExtraClassScope::Player) \
	{ return StateSize(ExtraClassKey::Named(ExtraClassTarget::Name, name, scope), modId); } \
	bool set##Name##ExtraClassData(const char* name, const void* data, size_t size, const char* modId = nullptr, ExtraClassScope scope = ExtraClassScope::Player) \
	{ return CopyState(get##Name##ExtraClassPointer(name, modId, scope), getMod##Name##ExtraClassSize(name, modId, scope), data, size); } \
	void* get##Name##ExtraClassPointer(const char* name, ExtraClassScope scope) \
	{ return get##Name##ExtraClassPointer(name, nullptr, scope); } \
	size_t getMod##Name##ExtraClassSize(const char* name, ExtraClassScope scope) \
	{ return getMod##Name##ExtraClassSize(name, nullptr, scope); } \
	bool set##Name##ExtraClassData(const char* name, const void* data, size_t size, ExtraClassScope scope) \
	{ return set##Name##ExtraClassData(name, data, size, nullptr, scope); }
	/// <summary>
	/// 取得当前关卡场地的附加数据。
	/// </summary>
	/// <param name="object">当前关卡的场地对象。</param>
	/// <param name="modId">数据所属的 Mod 标识，省略时使用调用方。</param>
	/// <returns>可读写的数据首地址。未登记或目标不可用时返回 nullptr。</returns>
	/// <remarks>getModBoardExtraClassSize 返回容量，setBoardExtraClassData 从指定地址复制数据。</remarks>
	FUDIMO_POINTER_STATE(Board, Board, Board)
	/// <summary>
	/// 取得当前玩家档案的附加数据。
	/// </summary>
	/// <param name="object">当前玩家的档案对象。</param>
	/// <param name="modId">数据所属的 Mod 标识，省略时使用调用方。</param>
	/// <returns>可读写的数据首地址。未登记或目标不可用时返回 nullptr。</returns>
	/// <remarks>getModPlayerExtraClassSize 返回容量，setPlayerExtraClassData 从指定地址复制数据。</remarks>
	FUDIMO_POINTER_STATE(Player, PlayerInfo, Player)
	/// <summary>
	/// 按对象指针或下标取得实例附加数据。
	/// </summary>
	/// <param name="object">要取得附加数据的有效实例指针。</param>
	/// <param name="modId">数据所属的 Mod 标识，省略时使用调用方。</param>
	/// <returns>可读写的数据首地址。未登记或目标不可用时返回 nullptr。</returns>
	/// <remarks>
	/// 同名的整数重载按对象池槽位查询。卡片使用跨页全局槽位，盆栽使用档案中的下标，独立场上对象使用对象 ID。
	/// 吸附物下标为植物槽位乘以 MAX_MAGNET_ITEMS 再加物品下标。附件效果下标为附件槽位乘以 MAX_EFFECTS_PER_ATTACHMENT 再加效果下标。
	/// </remarks>
	FUDIMO_FOR_EACH_INSTANCE_STATE(FUDIMO_INSTANCE_STATE)
	/// <summary>
	/// 按运行时类型编号取得同类型实例共享的附加数据。
	/// </summary>
	/// <param name="type">本次运行中分配的类型编号。</param>
	/// <param name="modId">数据所属的 Mod 标识，省略时使用调用方。</param>
	/// <returns>可读写的数据首地址。未登记或目标不可用时返回 nullptr。</returns>
	/// <remarks>查询和写入时传当前类型编号。音效编号可能在声音设备重建后发生变化，使用前重新获取。</remarks>
	FUDIMO_FOR_EACH_TYPE_STATE(FUDIMO_TYPE_STATE)
	/// <summary>
	/// 按资源名称和存储范围取得附加数据。
	/// </summary>
	/// <param name="name">登记时指定的本地名称。</param>
	/// <param name="modId">数据所属的 Mod 标识，省略时使用调用方。</param>
	/// <param name="scope">登记时指定的存储范围，默认跟随玩家档案。</param>
	/// <returns>可读写的数据首地址。未登记或目标不可用时返回 nullptr。</returns>
	/// <remarks>同名条目在关卡和玩家范围内分别存储。只指定 name 和 scope 时访问调用方的数据。</remarks>
	FUDIMO_FOR_EACH_NAMED_STATE(FUDIMO_NAMED_STATE)
#undef FUDIMO_NAMED_STATE
#undef FUDIMO_TYPE_STATE
#undef FUDIMO_INSTANCE_STATE
#undef FUDIMO_POINTER_STATE

	/// <summary>
	/// 按对象 ID 获取对应 Mod 的独立场上对象附加数据。
	/// </summary>
	/// <param name="id">ModGameObject::mID 的完整 32 位无符号值，传 0 无效。</param>
	/// <param name="modId">附加数据所属的 ModId，省略时使用调用方。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	void* getGameObjectExtraClassPointer(unsigned id, const char* modId = nullptr)
	{ return id ? StatePointer(ExtraClassKey::Object(ExtraClassTarget::GameObject), nullptr, id, 0, modId) : nullptr; }
	/// <summary>
	/// 按对象 ID 写入对应 Mod 的独立场上对象附加数据。
	/// </summary>
	/// <param name="id">ModGameObject::mID 的完整 32 位无符号值，传 0 无效。</param>
	/// <param name="data">待复制的源数据地址。</param>
	/// <param name="size">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="modId">附加数据所属的 ModId，省略时使用调用方。</param>
	/// <returns>复制成功返回 true，地址、长度或容量无效时返回 false。</returns>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	bool setGameObjectExtraClassData(unsigned id, const void* data, size_t size, const char* modId = nullptr)
	{ return CopyState(getGameObjectExtraClassPointer(id, modId), getModGameObjectExtraClassSize(modId), data, size); }

	/// <summary>
	/// 按场地坐标获取对应 Mod 的地块附加数据。
	/// </summary>
	/// <param name="b">当前格子或行所在的场地。</param>
	/// <param name="x">格子的列号，从 0 开始。</param>
	/// <param name="y">格子的行号，从 0 开始。</param>
	/// <param name="modId">附加数据所属的 ModId，省略时使用调用方。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	void* getGridSquareExtraClassPointer(Board* b, int x, int y, const char* modId = nullptr)
	{ return !b || x < 0 || y < 0 ? nullptr : StatePointer(ExtraClassKey::Object(ExtraClassTarget::GridSquare), b, x, y, modId); }
	/// <summary>
	/// 查询对应 Mod 为每个地块预留的附加数据大小。
	/// </summary>
	/// <param name="modId">附加数据所属的 ModId，省略时使用调用方。</param>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	size_t getModGridSquareExtraClassSize(const char* modId = nullptr)
	{ return StateSize(ExtraClassKey::Object(ExtraClassTarget::GridSquare), modId); }
	/// <summary>
	/// 按场地坐标写入对应 Mod 的地块附加数据。
	/// </summary>
	/// <param name="b">当前格子或行所在的场地。</param>
	/// <param name="x">格子的列号，从 0 开始。</param>
	/// <param name="y">格子的行号，从 0 开始。</param>
	/// <param name="data">待复制的源数据地址。</param>
	/// <param name="size">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="modId">附加数据所属的 ModId，省略时使用调用方。</param>
	/// <returns>复制成功返回 true，地址、长度或容量无效时返回 false。</returns>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	bool setGridSquareExtraClassData(Board* b, int x, int y, const void* data, size_t size, const char* modId = nullptr)
	{ return CopyState(getGridSquareExtraClassPointer(b, x, y, modId), getModGridSquareExtraClassSize(modId), data, size); }
	/// <summary>
	/// 按场地坐标获取对应 Mod 的种植行附加数据。
	/// </summary>
	/// <param name="b">当前格子或行所在的场地。</param>
	/// <param name="row">场地行号，从 0 开始。</param>
	/// <param name="modId">附加数据所属的 ModId，省略时使用调用方。</param>
	/// <returns>可读写的数据首地址，未登记或目标无效时返回 nullptr。</returns>
	/// <remarks>指针由框架管理，目标失效后需重新取得。</remarks>
	void* getPlantRowExtraClassPointer(Board* b, int row, const char* modId = nullptr)
	{ return !b || row < 0 ? nullptr : StatePointer(ExtraClassKey::Object(ExtraClassTarget::PlantRow), b, row, 0, modId); }
	/// <summary>
	/// 查询对应 Mod 为每个种植行预留的附加数据大小。
	/// </summary>
	/// <param name="modId">附加数据所属的 ModId，省略时使用调用方。</param>
	/// <returns>单项字节数，未登记或查询失败时返回 0。</returns>
	size_t getModPlantRowExtraClassSize(const char* modId = nullptr)
	{ return StateSize(ExtraClassKey::Object(ExtraClassTarget::PlantRow), modId); }
	/// <summary>
	/// 按场地坐标写入对应 Mod 的种植行附加数据。
	/// </summary>
	/// <param name="b">当前格子或行所在的场地。</param>
	/// <param name="row">场地行号，从 0 开始。</param>
	/// <param name="data">待复制的源数据地址。</param>
	/// <param name="size">写入的字节数，不得超过已登记的单项大小。</param>
	/// <param name="modId">附加数据所属的 ModId，省略时使用调用方。</param>
	/// <returns>复制成功返回 true，地址、长度或容量无效时返回 false。</returns>
	/// <remarks>源地址为空、长度为 0 或长度超过容量时不写入。</remarks>
	bool setPlantRowExtraClassData(Board* b, int row, const void* data, size_t size, const char* modId = nullptr)
	{ return CopyState(getPlantRowExtraClassPointer(b, row, modId), getModPlantRowExtraClassSize(modId), data, size); }

};
