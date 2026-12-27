#pragma once

// Expand in the owning enum, class or function. Keep instance and named ID order stable.
// The Garden and Award spellings share their state with ZenGarden and AwardScreen.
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
	Emit(SpecialSeedCard, SpecialSeedCard, Board) \
	Emit(Background, Background, Board) \
	Emit(Cursor, Cursor, Board) \
	Emit(GameMode, GameMode, Board) \
	Emit(StorePage, StorePage, Player) \
	Emit(StoreItem, StoreItem, Player) \
	Emit(ZenGarden, Garden, Player) \
	Emit(MessageStyle, MessageStyle, Board) \
	Emit(Advice, Advice, Player) \
	Emit(FilterEffect, FilterEffect, Player) \
	Emit(DrawVariation, DrawVariation, Player) \
	Emit(PottedPlantNeed, PottedPlantNeed, Player) \
	Emit(AlmanacPage, AlmanacPage, Player) \
	Emit(AwardScreen, Award, Player) \
	Emit(Dialog, Dialog, Player) \
	Emit(ChallengePage, ChallengePage, Player) \
	Emit(ParticleField, ParticleField, Board) \
	Emit(Curve, Curve, Board) \
	Emit(PlantingReason, PlantingReason, Board) \
	Emit(PoolEffect, PoolEffect, Board) \
	Emit(CutScene, CutScene, Board) \
	Emit(GameScene, GameScene, Player) \
	Emit(RenderItem, RenderItem, Board) \
	Emit(Music, Music, Player) \
	Emit(Foley, Foley, Player) \
	Emit(Sound, Sound, Player) \
	Emit(Garden, Garden, Player) \
	Emit(Award, Award, Player)

#define FUDIMO_FOR_EACH_NAMED_STATE(Emit) \
	Emit(Named) \
	Emit(Font) \
	Emit(Image) \
	Emit(TypingCheck) \
	Emit(UI)
