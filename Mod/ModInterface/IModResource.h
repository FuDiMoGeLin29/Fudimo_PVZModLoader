#pragma once
#include "Internal/ModInterface.h"

class IModResource : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 游戏加载完成后，从当前 Mod 目录加载音效，失败返回 -1
	/// </summary>
	virtual int LoadNewSound(const char* theFilename) = 0;
	virtual void PlayNewSound(int theSoundId) = 0;
	/// <summary>
	/// 游戏加载完成后，从当前 Mod 目录加载背景音乐，重复加载返回相同编号，失败返回 -1
	/// </summary>
	virtual int LoadNewMusic(const char* theFilename) = 0;
	virtual void PlayNewMusic(int theMusicId, bool theLoop) = 0;
	virtual void StopNewMusic(int theMusicId) = 0;
};
