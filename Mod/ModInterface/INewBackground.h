#pragma once
#include "Internal/ModInterface.h"

namespace Sexy { class Image; }

class INewBackground : public ModInterface
{
private:
	constexpr static int VTableVersion = 1;
public:
	virtual int GetVTableVersion() override { return VTableVersion; }

	// 绘制时才取图。可以返回 RegisterNewImage 或 RegisterNewImageFromFilename 回填的指针。
	// 尚未加载时返回 nullptr，使用原版白天草地作为底图。
	virtual Sexy::Image* GetImage() = 0;
	// 原版 1400×600 的关卡背景从 (-220, 0) 开始绘制。
	virtual int GetOffsetX() { return -220; }
	virtual int GetOffsetY() { return 0; }
	// 在本 Mod 的背景中保持唯一、固定。未指定时按本 Mod 内的注册顺序存读档。
	virtual const char* GetTypeId() { return nullptr; }
};
