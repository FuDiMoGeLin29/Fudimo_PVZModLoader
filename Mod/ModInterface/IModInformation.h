#pragma once
#include "Internal/ModInterface.h"
#include <Windows.h>

class IExtraClass;
class IModResource;

class IModInformation : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 2;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	//获取Mod数量
	virtual int getModCount() = 0;
	/// <summary>
	/// 使用Mod的索引获取Mod的Id
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的Id</returns>
	virtual const char* getModId(int index) = 0;
	/// <summary>
	/// 获取Mod的名称
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的名称</returns>
	virtual const char* getModName(int index) = 0;
	/// <summary>
	/// 获取Mod的名称
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>Mod的名称</returns>
	virtual const char* getModName(const char* modId) = 0;
	/// <summary>
	/// 获取Mod的描述
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的描述</returns>
	virtual const char* getModDescription(int index) = 0;
	/// <summary>
	/// 获取Mod的描述
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>Mod的描述</returns>
	virtual const char* getModDescription(const char* modId) = 0;
	/// <summary>
	/// 获取Mod的作者
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的作者</returns>
	virtual const char* getModAuthor(int index) = 0;
	/// <summary>
	/// 获取Mod的作者
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>Mod的作者</returns>
	virtual const char* getModAuthor(const char* modId) = 0;
	/// <summary>
	///	获取Mod的版本
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的版本</returns>
	virtual const char* getModVersion(int index) = 0;
	/// <summary>
	/// 获取Mod的版本
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>Mod的版本</returns>
	virtual const char* getModVersion(const char* modId) = 0;
	/// <summary>
	/// 获取Mod的模块句柄
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的模块句柄</returns>
	virtual HMODULE getModuleHandle(int index) = 0;
	/// <summary>
	/// 获取Mod的模块句柄
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>Mod的模块句柄</returns>
	virtual HMODULE getModuleHandle(const char* modId) = 0;
	/// <summary>
	/// 获取Mod的Dll名称
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的Dll名称</returns>
	virtual const char* getModDllName(int index) = 0;
	/// <summary>
	/// 获取Mod的Dll名称
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns></returns>
	virtual const char* getModDllName(const char* modId) = 0;
	/// <summary>
	/// 获取Mod的Dll目录
	/// </summary>
	/// <param name="index">Mod所在的索引</param>
	/// <returns>Mod的Dll目录</returns>
	virtual const char* getModDllDirectory(int index) = 0;
	/// <summary>
	/// 获取Mod的Dll目录
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>Mod的Dll目录</returns>
	virtual const char* getModDllDirectory(const char* modId) = 0;
	//获取IExtraClass
	virtual IExtraClass* getIExtraClass() = 0;
	//获取当前Mod新子弹最开头的类型
	virtual int getNewProjectileStartType() = 0;
	/// <summary>
	/// 获取某mod新子弹最开头的类型
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>新子弹最开头的类型</returns>
	virtual int getNewProjectileStartType(const char* modId) = 0;
	//获取当前Mod新动画最开头的类型
	virtual int getNewReanimationStartType() = 0;
	/// <summary>
	/// 获取某mod新动画最开头的类型
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>新动画最开头的类型</returns>
	virtual int getNewReanimationStartType(const char* modId) = 0;
	//获取当前Mod新植物最开头的类型
	virtual int getNewPlantStartType() = 0;
	/// <summary>
	/// 获取某mod新植物最开头的类型
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <returns>新植物最开头的类型</returns>
	virtual int getNewPlantStartType(const char* modId) = 0;
	/// <summary>
	/// 获取当前Mod新特殊卡牌最开头的类型，由于原版植物和卡牌强耦合，所以采用后续获取的方式
	/// </summary>
	/// <param name="theReturnStartType">返回的最开头的类型</param>
	virtual void getNewSpecialSeedCardStartType(int& theReturnStartType) = 0;
	/// <summary>
	/// 获取某mod新特殊卡牌最开头的类型，由于原版植物和卡牌强耦合，所以采用后续获取的方式
	/// </summary>
	/// <param name="modId">Mod的Id</param>
	/// <param name="theReturnStartType">返回的最开头的类型</param>
	/// <returns>新特殊卡牌最开头的类型</returns>
	virtual void getNewSpecialSeedCardStartType(const char* modId, int& theReturnStartType) = 0;
	/// <summary>
	/// 获取当前 Mod 的第一个僵尸类型，在 ModInit 注册前即可查询
	/// </summary>
	virtual int getNewZombieStartType() = 0;
	/// <summary>
	/// 获取指定 Mod 的第一个僵尸类型，未知 Mod 返回 -1
	/// </summary>
	virtual int getNewZombieStartType(const char* modId) = 0;
	/// <summary>
	/// 获取音效和背景音乐接口
	/// </summary>
	virtual IModResource* getIModResource() = 0;
	//获取当前 Mod 或指定 Mod 的新小推车起始类型
	virtual int getNewLawnMowerStartType() = 0;
	virtual int getNewLawnMowerStartType(const char* modId) = 0;
	//获取当前 Mod 或指定 Mod 的新掉落物起始类型
	virtual int getNewCoinStartType() = 0;
	virtual int getNewCoinStartType(const char* modId) = 0;
	//获取当前 Mod 或指定 Mod 的新场地物品起始类型
	virtual int getNewGridItemStartType() = 0;
	virtual int getNewGridItemStartType(const char* modId) = 0;
	// 获取本 Mod 或指定 Mod 的背景起始类型，找不到 Mod 时返回 -1。
	virtual int getNewBackgroundStartType() = 0;
	virtual int getNewBackgroundStartType(const char* modId) = 0;
};
