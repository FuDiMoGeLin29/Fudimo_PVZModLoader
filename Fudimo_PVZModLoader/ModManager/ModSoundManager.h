#pragma once

namespace Sexy { class SoundManager; class DSoundManager; }

// 只扩展 1051 的音效源，设备和播放通道始终属于原版的 DSoundManager。
namespace ModSoundManager
{
	// 单独释放时传原编号。ReleaseSounds 和管理器析构时传 -1。
	using OnReleased = void (*)(Sexy::SoundManager* theManager, int theId);

	bool Init(OnReleased theCallback);
	void* GetSourcePage(Sexy::DSoundManager* theManager, int theId);
	bool IsValid(Sexy::SoundManager* theManager, int theId);
}
