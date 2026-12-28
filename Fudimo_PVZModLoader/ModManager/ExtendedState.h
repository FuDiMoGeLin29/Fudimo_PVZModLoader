#pragma once
#include "../ModInterface/Internal/ExtraClassKey.h"
#include <cstddef>

class ModInterface;
class ModInformation;
class LawnApp;

namespace ExtendedState
{
	bool InitHooks();
	bool Register(ModInformation* mod, const ExtraClassKey& key, size_t size, ModInterface* handler,
		int version, const char* saveName);
	void* Pointer(const ExtraClassKey& key, const void* object, unsigned index, unsigned second, const char* modId);
	size_t Size(const ExtraClassKey& key, const char* modId);

	// Restoring a board uses several phases in 1051. Dispatch a handler only after
	// its host objects are valid and before their first OnLoaded notification.
	enum class Phase { Effects, Board, Objects, All };
	void Begin(Board* board);
	void SwapAlmanacStorage();
	void ClearAlmanacStorage();
	void Restore(Board* board, Phase phase);
	void ReleaseObject(Board* board, unsigned id);
	void ClearSlot(ExtraClassTarget target, const void* object);
	void Shift(ExtraClassTarget target, const void* first, unsigned count);
	void AttachApp(LawnApp* app);
	// The object is no longer enumerable in Dispose, but its own data is live
	// until the owning Mod finishes releasing it.
	struct DisposalScope
	{
		ModGameObject* previous;
		explicit DisposalScope(ModGameObject* object);
		~DisposalScope();
		DisposalScope(const DisposalScope&) = delete;
		DisposalScope& operator=(const DisposalScope&) = delete;
	};
	struct PlayerScope
	{
		PlayerInfo* previous;
		explicit PlayerScope(PlayerInfo* player);
		~PlayerScope();
		PlayerScope(const PlayerScope&) = delete;
		PlayerScope& operator=(const PlayerScope&) = delete;
	};
}
