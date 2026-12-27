#pragma once
#include "ExtraClassTargets.inl"
#include "ModType.h"

class Board;
class PlayerInfo;
class SeedPacket;
class ModGameObject;
class PottedPlant;
class TodParticleSystem;
class TodParticleEmitter;
class TodParticle;
class Trail;
class Attachment;
class AttachEffect;
class MagnetItem;

enum class ExtraClassScope : int { Board, Player };

// Descriptors passed during a Save callback. Their addresses are valid only in the callback.
struct ModTypeState
{
	ModType mKind;   // ModType::Count for named resources
	int mType;       // -1 for named resources
	const char* mName;
	Board* mBoard;
	PlayerInfo* mPlayer;
};
struct ModGridSquareState { Board* mBoard; int mX; int mY; };
struct ModPlantRowState { Board* mBoard; int mRow; };

enum class ExtraClassTarget : int
{
	Board, Player, GridSquare, PlantRow, Type,
#define FUDIMO_INSTANCE_STATE(Name, T, Scope) Name,
#define FUDIMO_NAMED_STATE(Name) Name,
	FUDIMO_FOR_EACH_INSTANCE_STATE(FUDIMO_INSTANCE_STATE)
	FUDIMO_FOR_EACH_NAMED_STATE(FUDIMO_NAMED_STATE)
#undef FUDIMO_NAMED_STATE
#undef FUDIMO_INSTANCE_STATE
	Count
};

// Passed across the DLL boundary by reference. Names are copied at registration.
struct ExtraClassKey
{
	ExtraClassTarget mTarget;
	ExtraClassScope mScope;
	ModType mKind;
	const char* mName;

	static ExtraClassKey Object(ExtraClassTarget target, ExtraClassScope scope = ExtraClassScope::Board)
	{ return { target, scope, ModType::Count, nullptr }; }
	static ExtraClassKey Type(ModType kind, ExtraClassScope scope)
	{ return { ExtraClassTarget::Type, scope, kind, nullptr }; }
	static ExtraClassKey Named(ExtraClassTarget target, const char* name, ExtraClassScope scope)
	{ return { target, scope, ModType::Count, name }; }
};
