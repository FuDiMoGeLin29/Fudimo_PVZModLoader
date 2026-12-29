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

// 未注册额外数据或找不到对应对象时，返回值可能为 nullptr，使用前请检查。
// 额外数据随对象槽位复用。对象释放或切换场地后，请重新获取指针。
class IExtraClass : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 2;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	virtual void* getProjectileExtraClassPointer(int theProjectileIndex) = 0;
	virtual void* getProjectileExtraClassPointer(int theProjectileIndex, const char* theModId) = 0;
	virtual void* getProjectileExtraClassPointer(Projectile* theProjectile) = 0;
	virtual void* getProjectileExtraClassPointer(Projectile* theProjectile, const char* theModId) = 0;
	virtual size_t getModProjectileExtraClassSize() = 0;
	virtual size_t getModProjectileExtraClassSize(const char* theModId) = 0;
	virtual void setProjectileExtraClassData(int theProjectileIndex, const void* theData, size_t theSize) = 0;
	virtual void setProjectileExtraClassData(int theProjectileIndex, const void* theData, size_t theSize, const char* theModId) = 0;
	virtual void setProjectileExtraClassData(Projectile* theProjectile, const void* theData, size_t theSize) = 0;
	virtual void setProjectileExtraClassData(Projectile* theProjectile, const void* theData, size_t theSize, const char* theModId) = 0;
	virtual void setModProjectileExtraClassSize(size_t theSize) = 0;
	virtual void setModProjectileExtraClassSize(size_t theSize, const char* theModId) = 0;

	virtual void* getReanimationExtraClassPointer(int theReanimationIndex) = 0;
	virtual void* getReanimationExtraClassPointer(int theReanimationIndex, const char* theModId) = 0;
	virtual void* getReanimationExtraClassPointer(Reanimation* theReanimation) = 0;
	virtual void* getReanimationExtraClassPointer(Reanimation* theReanimation, const char* theModId) = 0;
	virtual size_t getModReanimationExtraClassSize() = 0;
	virtual size_t getModReanimationExtraClassSize(const char* theModId) = 0;
	virtual void setReanimationExtraClassData(int theReanimationIndex, const void* theData, size_t theSize) = 0;
	virtual void setReanimationExtraClassData(int theReanimationIndex, const void* theData, size_t theSize, const char* theModId) = 0;
	virtual void setReanimationExtraClassData(Reanimation* theReanimation, const void* theData, size_t theSize) = 0;
	virtual void setReanimationExtraClassData(Reanimation* theReanimation, const void* theData, size_t theSize, const char* theModId) = 0;
	virtual void setModReanimationExtraClassSize(size_t theSize) = 0;
	virtual void setModReanimationExtraClassSize(size_t theSize, const char* theModId) = 0;

	virtual void* getPlantExtraClassPointer(int thePlantIndex) = 0;
	virtual void* getPlantExtraClassPointer(int thePlantIndex, const char* theModId) = 0;
	virtual void* getPlantExtraClassPointer(Plant* thePlant) = 0;
	virtual void* getPlantExtraClassPointer(Plant* thePlant, const char* theModId) = 0;
	virtual size_t getModPlantExtraClassSize() = 0;
	virtual size_t getModPlantExtraClassSize(const char* theModId) = 0;
	virtual void setPlantExtraClassData(int thePlantIndex, const void* theData, size_t theSize) = 0;
	virtual void setPlantExtraClassData(int thePlantIndex, const void* theData, size_t theSize, const char* theModId) = 0;
	virtual void setPlantExtraClassData(Plant* thePlant, const void* theData, size_t theSize) = 0;
	virtual void setPlantExtraClassData(Plant* thePlant, const void* theData, size_t theSize, const char* theModId) = 0;
	virtual void setModPlantExtraClassSize(size_t theSize) = 0;
	virtual void setModPlantExtraClassSize(size_t theSize, const char* theModId) = 0;

	virtual void* getGridItemExtraClassPointer(int theGridItemIndex, const char* theModId = nullptr) = 0;
	virtual void* getGridItemExtraClassPointer(GridItem* theGridItem, const char* theModId = nullptr) = 0;
	virtual size_t getModGridItemExtraClassSize(const char* theModId = nullptr) = 0;
	virtual void setGridItemExtraClassData(int theGridItemIndex, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	virtual void setGridItemExtraClassData(GridItem* theGridItem, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;

	virtual void* getLawnMowerExtraClassPointer(int theLawnMowerIndex, const char* theModId = nullptr) = 0;
	virtual void* getLawnMowerExtraClassPointer(LawnMower* theLawnMower, const char* theModId = nullptr) = 0;
	virtual size_t getModLawnMowerExtraClassSize(const char* theModId = nullptr) = 0;
	virtual void setLawnMowerExtraClassData(int theLawnMowerIndex, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	virtual void setLawnMowerExtraClassData(LawnMower* theLawnMower, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;

	virtual void* getCoinExtraClassPointer(int theCoinIndex, const char* theModId = nullptr) = 0;
	virtual void* getCoinExtraClassPointer(Coin* theCoin, const char* theModId = nullptr) = 0;
	virtual size_t getModCoinExtraClassSize(const char* theModId = nullptr) = 0;
	virtual void setCoinExtraClassData(int theCoinIndex, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	virtual void setCoinExtraClassData(Coin* theCoin, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	virtual void* getZombieExtraClassPointer(int theZombieIndex, const char* theModId = nullptr) = 0;
	virtual void* getZombieExtraClassPointer(Zombie* theZombie, const char* theModId = nullptr) = 0;
	virtual size_t getModZombieExtraClassSize(const char* theModId = nullptr) = 0;
	virtual void setZombieExtraClassData(int theZombieIndex, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;
	virtual void setZombieExtraClassData(Zombie* theZombie, const void* theData, size_t theSize, const char* theModId = nullptr) = 0;

private:
	// v2. An object pointer and an array index are alternative ways to identify the same slot.
	virtual void* ExtendedPointer(const ExtraClassKey& key, const void* object, unsigned index,
		unsigned second, const char* modId) = 0;
	virtual size_t ExtendedSize(const ExtraClassKey& key, const char* modId) = 0;
	void* StatePointer(const ExtraClassKey& key, const void* object, unsigned index, unsigned second, const char* modId)
	{ return GetVTableVersion() >= 2 ? ExtendedPointer(key, object, index, second, modId) : nullptr; }
	size_t StateSize(const ExtraClassKey& key, const char* modId)
	{ return GetVTableVersion() >= 2 ? ExtendedSize(key, modId) : 0; }
	static bool CopyState(void* dst, size_t capacity, const void* src, size_t n)
	{
		if (!dst || !src || !n || n > capacity) return false;
		memmove(dst, src, n);
		return true;
	}
public:
	void* getTypeExtraClassPointer(ModType kind, int type, const char* modId = nullptr,
		ExtraClassScope scope = ExtraClassScope::Board)
	{ return type < 0 ? nullptr : StatePointer(ExtraClassKey::Type(kind, scope), nullptr, type, 0, modId); }
	size_t getModTypeExtraClassSize(ModType kind, const char* modId = nullptr, ExtraClassScope scope = ExtraClassScope::Board)
	{ return StateSize(ExtraClassKey::Type(kind, scope), modId); }
	bool setTypeExtraClassData(ModType kind, int type, const void* data, size_t size, const char* modId = nullptr,
		ExtraClassScope scope = ExtraClassScope::Board)
	{ return CopyState(getTypeExtraClassPointer(kind, type, modId, scope), getModTypeExtraClassSize(kind, modId, scope), data, size); }
	// 指定存储范围时也可以省略 ModId，直接访问调用方的数据。
	void* getTypeExtraClassPointer(ModType kind, int type, ExtraClassScope scope)
	{ return getTypeExtraClassPointer(kind, type, nullptr, scope); }
	size_t getModTypeExtraClassSize(ModType kind, ExtraClassScope scope)
	{ return getModTypeExtraClassSize(kind, nullptr, scope); }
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
#define FUDIMO_TYPE_STATE(Name, Kind, Scope) \
	void* get##Name##ExtraClassPointer(int type, const char* modId = nullptr) \
	{ return getTypeExtraClassPointer(ModType::Kind, type, modId, ExtraClassScope::Scope); } \
	size_t getMod##Name##ExtraClassSize(const char* modId = nullptr) \
	{ return getModTypeExtraClassSize(ModType::Kind, modId, ExtraClassScope::Scope); } \
	bool set##Name##ExtraClassData(int type, const void* data, size_t size, const char* modId = nullptr) \
	{ return setTypeExtraClassData(ModType::Kind, type, data, size, modId, ExtraClassScope::Scope); }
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
	FUDIMO_TYPE_STATE(MiniGame, GameMode, Board)
	FUDIMO_POINTER_STATE(Board, Board, Board)
	FUDIMO_POINTER_STATE(Player, PlayerInfo, Player)
	FUDIMO_FOR_EACH_INSTANCE_STATE(FUDIMO_INSTANCE_STATE)
	FUDIMO_FOR_EACH_TYPE_STATE(FUDIMO_TYPE_STATE)
	FUDIMO_FOR_EACH_NAMED_STATE(FUDIMO_NAMED_STATE)
#undef FUDIMO_NAMED_STATE
#undef FUDIMO_TYPE_STATE
#undef FUDIMO_INSTANCE_STATE
#undef FUDIMO_POINTER_STATE

	// ModGameObject::mID is a full 32-bit unsigned key, unlike a DataArray slot.
	void* getGameObjectExtraClassPointer(unsigned id, const char* modId = nullptr)
	{ return id ? StatePointer(ExtraClassKey::Object(ExtraClassTarget::GameObject), nullptr, id, 0, modId) : nullptr; }
	bool setGameObjectExtraClassData(unsigned id, const void* data, size_t size, const char* modId = nullptr)
	{ return CopyState(getGameObjectExtraClassPointer(id, modId), getModGameObjectExtraClassSize(modId), data, size); }

	void* getGridSquareExtraClassPointer(Board* b, int x, int y, const char* modId = nullptr)
	{ return !b || x < 0 || y < 0 ? nullptr : StatePointer(ExtraClassKey::Object(ExtraClassTarget::GridSquare), b, x, y, modId); }
	size_t getModGridSquareExtraClassSize(const char* modId = nullptr)
	{ return StateSize(ExtraClassKey::Object(ExtraClassTarget::GridSquare), modId); }
	bool setGridSquareExtraClassData(Board* b, int x, int y, const void* data, size_t size, const char* modId = nullptr)
	{ return CopyState(getGridSquareExtraClassPointer(b, x, y, modId), getModGridSquareExtraClassSize(modId), data, size); }
	void* getPlantRowExtraClassPointer(Board* b, int row, const char* modId = nullptr)
	{ return !b || row < 0 ? nullptr : StatePointer(ExtraClassKey::Object(ExtraClassTarget::PlantRow), b, row, 0, modId); }
	size_t getModPlantRowExtraClassSize(const char* modId = nullptr)
	{ return StateSize(ExtraClassKey::Object(ExtraClassTarget::PlantRow), modId); }
	bool setPlantRowExtraClassData(Board* b, int row, const void* data, size_t size, const char* modId = nullptr)
	{ return CopyState(getPlantRowExtraClassPointer(b, row, modId), getModPlantRowExtraClassSize(modId), data, size); }

	void* getEmitterExtraClassPointer(TodParticleEmitter* e, const char* modId = nullptr)
	{ return getParticleEmitterExtraClassPointer(e, modId); }
	void* getEmitterExtraClassPointer(int index, const char* modId = nullptr)
	{ return getParticleEmitterExtraClassPointer(index, modId); }
	size_t getModEmitterExtraClassSize(const char* modId = nullptr)
	{ return getModParticleEmitterExtraClassSize(modId); }
	bool setEmitterExtraClassData(TodParticleEmitter* e, const void* data, size_t size, const char* modId = nullptr)
	{ return setParticleEmitterExtraClassData(e, data, size, modId); }
	bool setEmitterExtraClassData(int index, const void* data, size_t size, const char* modId = nullptr)
	{ return setParticleEmitterExtraClassData(index, data, size, modId); }
};
