#pragma once

// Expand at the use site, where the enclosing class or switch is known to IntelliSense.
// Keep this order in sync with ModType. Aliases use the registration API spelling.
#define FUDIMO_FOR_EACH_MOD_TYPE(Existing, CursorQuery, Query) \
	Existing(Plant, Plant) \
	Query(SpecialSeedCard, SpecialSeedCard) \
	Existing(Projectile, Projectile) \
	Existing(Zombie, Zombie) \
	Existing(Reanimation, Reanimation) \
	Existing(LawnMower, LawnMower) \
	Existing(Coin, Coin) \
	Existing(GridItem, GridItem) \
	Existing(Background, Background) \
	CursorQuery(Cursor, Cursor) \
	Query(GameMode, GameMode) \
	Query(Particle, Particle) \
	Query(Trail, Trail) \
	Query(GridSquare, GridSquare) \
	Query(PlantRow, PlantRow) \
	Query(StorePage, StorePage) \
	Query(StoreItem, StoreItem) \
	Query(GameObject, GameObject) \
	Query(Garden, Garden) \
	Query(MessageStyle, MessageStyle) \
	Query(Advice, Advice) \
	Query(Helm, Helm) \
	Query(Shield, Shield) \
	Query(MagnetItem, MagnetItem) \
	Query(ProjectileMotion, ProjectileMotion) \
	Query(CoinMotion, CoinMotion) \
	Query(AttachEffect, AttachEffect) \
	Query(FilterEffect, FilterEffect) \
	Query(DrawVariation, DrawVariation) \
	Query(ScaryPot, ScaryPot) \
	Query(PottedPlantNeed, PottedPlantNeed) \
	Query(AlmanacPage, AlmanacPage) \
	Query(Award, Award) \
	Query(Dialog, Dialog) \
	Query(ChallengePage, ChallengePage) \
	Query(Emitter, Emitter) \
	Query(ParticleField, ParticleField) \
	Query(Curve, Curve) \
	Query(ZenTool, ZenTool) \
	Query(PlantingReason, PlantingReason) \
	Query(PoolEffect, PoolEffect) \
	Query(CutScene, CutScene) \
	Query(GameScene, GameScene) \
	Query(RenderItem, RenderItem) \
	Query(Music, Music) \
	Query(Foley, Foley) \
	Query(Sound, Sound)

#define FUDIMO_FOR_EACH_MOD_TYPE_ALIAS(Query) \
	Query(MiniGame, GameMode) \
	Query(ZenGarden, Garden) \
	Query(AwardScreen, Award) \
	Query(ParticleSystem, Particle) \
	Query(ParticleEmitter, Emitter)
