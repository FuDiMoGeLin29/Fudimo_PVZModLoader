#pragma once
#include "Internal/ModInterface.h"
#include <Windows.h>

class IModInformation : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	virtual int getModCount() = 0;
	virtual const char* getModId(int index) = 0;
	virtual const char* getModName(int index) = 0;
	virtual const char* getModName(const char* modId) = 0;
	virtual const char* getModDescription(int index) = 0;
	virtual const char* getModDescription(const char* modId) = 0;
	virtual const char* getModAuthor(int index) = 0;
	virtual const char* getModAuthor(const char* modId) = 0;
	virtual const char* getModVersion(int index) = 0;
	virtual const char* getModVersion(const char* modId) = 0;
	virtual HMODULE getModuleHandle(int index) = 0;
	virtual HMODULE getModuleHandle(const char* modId) = 0;
	virtual const char* getModDllName(int index) = 0;
	virtual const char* getModDllName(const char* modId) = 0;
	virtual const char* getModDllDirectory(int index) = 0;
	virtual const char* getModDllDirectory(const char* modId) = 0;
};

