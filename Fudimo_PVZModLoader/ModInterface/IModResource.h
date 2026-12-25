#pragma once
#include "Internal/ModInterface.h"

enum MusicFile : int;

class IModResource : public ModInterface
{
private:
	//请不要随便修改此值！！！
	constexpr static int VTableVersion = 2;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }
public:
	/// <summary>
	/// 游戏加载完成后加载普通音效，可带扩展名。返回 PlaySample 的编号（可超过 255），失败返回 -1
	/// </summary>
	virtual int LoadNewSound(const char* theFilename) = 0;
	virtual void PlayNewSound(int theSoundId) = 0;
	/// <summary>
	/// 游戏加载完成后加载背景音乐。返回本次运行的 MusicTune，重复加载返回相同编号，失败返回 -1
	/// </summary>
	virtual int LoadNewMusic(const char* theFilename) = 0;
	virtual void PlayNewMusic(int theMusicId, bool theLoop) = 0;
	virtual void StopNewMusic(int theMusicId) = 0;

	// 将已加载的新增 MusicTune 转成底层 MusicFile。尚未加载或加载失败返回 MUSIC_FILE_NONE。
	virtual MusicFile GetMusicFile(int theMusicTune) = 0;
};
