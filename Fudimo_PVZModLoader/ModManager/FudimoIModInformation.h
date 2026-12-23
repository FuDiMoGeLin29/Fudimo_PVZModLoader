#pragma once
#include "../ModInterface/IModInformation.h"

class FudimoIModInformation : public IModInformation
{
public:
	int getModCount() override;
	const char* getModId(int index) override;
	const char* getModName(int index) override;
	const char* getModName(const char* modId) override;
	const char* getModDescription(int index) override;
	const char* getModDescription(const char* modId) override;
	const char* getModAuthor(int index) override;
	const char* getModAuthor(const char* modId) override;
	const char* getModVersion(int index) override;
	const char* getModVersion(const char* modId) override;
	HMODULE getModuleHandle(int index) override;
	HMODULE getModuleHandle(const char* modId) override;
	const char* getModDllName(int index) override;
	const char* getModDllName(const char* modId) override;
	virtual const char* getModDllDirectory(int index) override;
	virtual const char* getModDllDirectory(const char* modId) override;
	virtual IExtraClass* getIExtraClass() override;
	virtual int getNewProjectileStartType() override;
	virtual int getNewProjectileStartType(const char* modId) override;
	virtual int getNewReanimationStartType() override;
	virtual int getNewReanimationStartType(const char* modId) override;
	virtual int getNewPlantStartType() override;
	virtual int getNewPlantStartType(const char* modId) override;
	virtual void getNewSpecialSeedCardStartType(int& theReturnStartType) override;
	virtual void getNewSpecialSeedCardStartType(const char* modId, int& theReturnStartType) override;
	virtual int getNewZombieStartType() override;
	virtual int getNewZombieStartType(const char* modId) override;
	virtual IModResource* getIModResource() override;
	virtual int getNewLawnMowerStartType() override;
	virtual int getNewLawnMowerStartType(const char* modId) override;
	virtual int getNewCoinStartType() override;
	virtual int getNewCoinStartType(const char* modId) override;
	virtual int getNewGridItemStartType() override;
	virtual int getNewGridItemStartType(const char* modId) override;
	// 获取本 Mod 或指定 Mod 的背景起始类型，找不到 Mod 时返回 -1。
	virtual int getNewBackgroundStartType() override;
	virtual int getNewBackgroundStartType(const char* modId) override;
};
