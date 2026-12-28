#pragma once
#include "../PVZ/TodLib/TodFoley.h"
#include <vector>

namespace AlmanacDemo
{
	// 1051 indexes a flat array of FoleyTypeData. Keep the normal TodFoley layout
	// and reserve contiguous space for every registered type, including Mod types.
	class DemoAudio final
	{
		static_assert(sizeof(TodFoley) == MAX_FOLEY_TYPES * sizeof(FoleyTypeData));
		std::vector<TodFoley> storage;
		bool paused = false;

	public:
		explicit DemoAudio(int count) : storage(count > 0 ? 1 + (count - 1) / MAX_FOLEY_TYPES : 1) {}
		DemoAudio(const DemoAudio&) = delete;
		DemoAudio& operator=(const DemoAudio&) = delete;

		TodFoley* System() { return storage.data(); }

		void SetPaused(bool pause)
		{
			if (paused == pause) return;
			paused = pause;
			System()->GamePause(pause);
		}

		~DemoAudio()
		{
			// Release each owned instance once, even when several actors shared
			// the loop. StopFoley only drops one reference and may leave it running.
			for (auto& block : storage)
				for (auto& type : block.mFoleyTypeData)
					for (auto& sound : type.mFoleyInstances)
						if (sound.mInstance) sound.mInstance->Release();
		}
	};
}
