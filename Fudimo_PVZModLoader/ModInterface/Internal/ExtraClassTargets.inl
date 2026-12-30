#pragma once

// Expand in the owning enum, class or function. Keep instance and named ID order stable.
#define FUDIMO_FOR_EACH_INSTANCE_STATE(Emit) \
	Emit(SeedPacket, SeedPacket, Board) \
	Emit(ParticleSystem, TodParticleSystem, Board) \
	Emit(ParticleEmitter, TodParticleEmitter, Board) \
	Emit(Particle, TodParticle, Board) \
	Emit(Trail, Trail, Board) \
	Emit(Attachment, Attachment, Board) \
	Emit(AttachEffect, AttachEffect, Board) \
	Emit(GameObject, ModGameObject, Board) \
	Emit(MagnetItem, MagnetItem, Board) \
	Emit(Helm, Zombie, Board) \
	Emit(Shield, Zombie, Board) \
	Emit(ProjectileMotion, Projectile, Board) \
	Emit(CoinMotion, Coin, Board) \
	Emit(ScaryPot, GridItem, Board) \
	Emit(ZenTool, GridItem, Board) \
	Emit(PottedPlant, PottedPlant, Player)

#define FUDIMO_FOR_EACH_TYPE_STATE(Emit) \
	Emit(SpecialSeedCard, Board) \
	Emit(Background, Board) \
	Emit(Cursor, Board) \
	Emit(GameMode, Board) \
	Emit(StorePage, Player) \
	Emit(StoreItem, Player) \
	Emit(MessageStyle, Board) \
	Emit(Advice, Player) \
	Emit(FilterEffect, Player) \
	Emit(DrawVariation, Player) \
	Emit(PottedPlantNeed, Player) \
	Emit(AlmanacPage, Player) \
	Emit(Dialog, Player) \
	Emit(ChallengePage, Player) \
	Emit(ParticleField, Board) \
	Emit(Curve, Board) \
	Emit(PlantingReason, Board) \
	Emit(PoolEffect, Board) \
	Emit(CutScene, Board) \
	Emit(GameScene, Player) \
	Emit(RenderItem, Board) \
	Emit(Music, Player) \
	Emit(Foley, Player) \
	Emit(Sound, Player) \
	Emit(Garden, Player) \
	Emit(Award, Player) \
	Emit(CrazyDaveDialog, Board)

#define FUDIMO_FOR_EACH_NAMED_STATE(Emit) \
	Emit(Named) \
	Emit(Font) \
	Emit(Image) \
	Emit(TypingCheck) \
	Emit(UI)
