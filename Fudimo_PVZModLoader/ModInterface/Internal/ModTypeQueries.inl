#pragma once

// Expand at the use site, where the enclosing class or switch is known to IntelliSense.
// Keep the names and order in sync with ModType.
#define FUDIMO_FOR_EACH_MOD_TYPE(Existing, CursorQuery, Query) \
	Existing(Plant) \
	Query(SpecialSeedCard) \
	Existing(Projectile) \
	Existing(Zombie) \
	Existing(Reanimation) \
	Existing(LawnMower) \
	Existing(Coin) \
	Existing(GridItem) \
	Existing(Background) \
	CursorQuery(Cursor) \
	Query(GameMode) \
	Query(Particle) \
	Query(Trail) \
	Query(GridSquare) \
	Query(PlantRow) \
	Query(StorePage) \
	Query(StoreItem) \
	Query(GameObject) \
	Query(Garden) \
	Query(MessageStyle) \
	Query(Advice) \
	Query(Helm) \
	Query(Shield) \
	Query(MagnetItem) \
	Query(ProjectileMotion) \
	Query(CoinMotion) \
	Query(AttachEffect) \
	Query(FilterEffect) \
	Query(DrawVariation) \
	Query(ScaryPot) \
	Query(PottedPlantNeed) \
	Query(AlmanacPage) \
	Query(Award) \
	Query(Dialog) \
	Query(ChallengePage) \
	Query(Emitter) \
	Query(ParticleField) \
	Query(Curve) \
	Query(ZenTool) \
	Query(PlantingReason) \
	Query(PoolEffect) \
	Query(CutScene) \
	Query(GameScene) \
	Query(RenderItem) \
	Query(Music) \
	Query(Foley) \
	Query(Sound) \
	Query(CrazyDaveDialog)
