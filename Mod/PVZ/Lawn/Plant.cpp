#include "Plant.h"
#include "LawnApp.h"
#include "Board.h"
#include "Coin.h"
#include <stdint.h>

PlantDefinition* gPlantDefs = (PlantDefinition*)0x69F2B0;

PlantDefinition& GetPlantDefinition(SeedType theSeedType)
{
	return (*(PlantDefinition**)0x467C29)[theSeedType];
}

Plant::Plant()
{
	uintptr_t func = 0x401B20;

	_asm
	{
		mov eax, this;
		call func;
	}
}

void Plant::PlantInitialize(int theGridX, int theGridY, SeedType theSeedType, SeedType theImitaterType)
{
	uintptr_t func = 0x45DB60;

	_asm
	{
		push theImitaterType;
		push theSeedType;
		mov eax, theGridY;
		mov ecx, theGridX;
		push this;
		call func;
	}
}

void Plant::Update()
{
	uintptr_t func = 0x463E40;

	_asm
	{
		mov eax, this;
		call func;
	}
}

void Plant::Draw(Sexy::Graphics* g)
{
	uintptr_t func = 0x465A90;

	_asm
	{
		push g;
		push this;
		call func;
	}
}

void Plant::DoSpecial()
{
	uintptr_t func = 0x4666A0;

	_asm
	{
		push this;
		call func;
	}
}

void Plant::Fire(Zombie* theTargetZombie, int theRow, PlantWeapon thePlantWeapon)
{
	uintptr_t func = 0x466E00;
	_asm
	{
		push thePlantWeapon;
		push theRow;
		push theTargetZombie;
		push this;
		call func;
	}
}

Zombie* Plant::FindTargetZombie(int theRow, PlantWeapon thePlantWeapon)
{
	uintptr_t func = 0x4675C0;
	Zombie* result = nullptr;

	_asm
	{
		mov ecx, thePlantWeapon
		push theRow
		push this
		call func
		mov result, eax
	}
	return result;
}

void Plant::Die()
{
	uintptr_t func = 0x4679B0;

	_asm
	{
		push this;
		call func;
	}
}

int Plant::GetCost(SeedType theSeedType, SeedType theImitaterType)
{
	uintptr_t func = 0x467B00;
	int result;

	_asm
	{
		mov eax, theSeedType;
		mov edx, theImitaterType;
		call func;
		mov result, eax;
	}
	return result;
}

std_string_PVZ Plant::GetNameString(SeedType theSeedType, SeedType theImitaterType)
{
	std_string_PVZ result;
	std_string_PVZ* pResult = &result;
	uintptr_t func = 0x467C00;
	_asm
	{
		push theImitaterType;
		push theSeedType;
		push pResult;
		call func;
		add esp, 0xC;
	}
	return result;
}

bool Plant::IsFlying(SeedType theSeedtype)
{
	return theSeedtype == SEED_INSTANT_COFFEE;
}

void Plant::Squish()
{
	uintptr_t func = 0x462B80;

	_asm
	{
		push this;
		call func;
	}
}

int Plant::GetDamageRangeFlags(PlantWeapon thePlantWeapon)
{
	uintptr_t func = 0x45EB10;
	int result;
	_asm
	{
		push thePlantWeapon;
		mov eax, this;
		call func;
		mov result, eax;
	}
	return result;
}

Sexy::Rect Plant::GetPlantRect()
{
	uintptr_t func = 0x467EF0;
	Sexy::Rect result;
	Sexy::Rect* pResult = &result;
	_asm
	{
		mov eax, pResult;
		mov ecx, this;
		call func;
	}
	return result;
}

Sexy::Rect Plant::OriginalGetPlantRect()
{
	Sexy::Rect aRect;
	if (mSeedType == SEED_TALLNUT)
	{
		aRect = Sexy::Rect(mX + 10, mY, mWidth, mHeight);
	}
	else if (mSeedType == SEED_PUMPKINSHELL)
	{
		aRect = Sexy::Rect(mX, mY, mWidth - 20, mHeight);
	}
	else if (mSeedType == SEED_COBCANNON)
	{
		aRect = Sexy::Rect(mX, mY, 140, 80);
	}
	else
	{
		aRect = Sexy::Rect(mX + 10, mY, mWidth - 20, mHeight);
	}

	return aRect;
}

bool Plant::NotOnGround()
{
	uintptr_t func = 0x463EF0;
	bool result;

	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

bool Plant::OriginalNotOnGround()
{
	if (mSeedType == SEED_SQUASH)
	{
		if (mState == STATE_SQUASH_RISING || mState == STATE_SQUASH_FALLING || mState == STATE_SQUASH_DONE_FALLING)
			return true;
	}

	return mSquished || mOnBungeeState == RISING_WITH_BUNGEE || mDead;
}

void Plant::GetPeaHeadOffset(int& theOffsetX, int& theOffsetY)
{
	uintptr_t func = 0x465380;

	_asm
	{
		push theOffsetY;
		push theOffsetX;
		mov eax, this;
		call func;
	}
}

void Plant::PlayBodyReanim(const char* theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate)
{
	uintptr_t func = 0x45FD90;

	_asm
	{
		push theAnimRate;
		mov ecx, theBlendTime;
		push theLoopType;
		push theTrackName;
		mov eax, this;
		call func;
	}
}

MagnetItem* Plant::GetFreeMagnetItem()
{
	uintptr_t func = 0x4615D0;
	MagnetItem* result;

	_asm
	{
		mov edx, this;
		call func;
		mov result, eax;
	}
	return result;
}

void Plant::StarFruitFire()
{
	uintptr_t func = 0x45F720;

	_asm
	{
		mov esi, this;
		call func;
	}
}

bool Plant::IsOnBoard()
{
	return mBoard != nullptr && IsInPlay();
}

bool Plant::IsInPlay()
{
	uintptr_t func = 0x4638F0;
	bool result;

	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

void Plant::GoldMagnetFindTargets()
{
	uintptr_t func = 0x4624B0;

	_asm
	{
		mov eax, this;
		call func;
	}
}

//void Plant::UpdateLilypad()
//{
//	PlantsOnLawn Plants;
//	int thsTotalCost = 0;
//	this->mBoard->GetPlantsOnLawn(this->mPlantCol, mRow, &Plants);
//	if (Plants.mNormalPlant)
//	{
//		thsTotalCost += GetCost(Plants.mNormalPlant->mSeedType, Plants.mNormalPlant->mImitaterType);
//	}
//	if (Plants.mPumpkinPlant)
//	{
//		thsTotalCost += GetCost(Plants.mPumpkinPlant->mSeedType, Plants.mPumpkinPlant->mImitaterType);
//	}
//	if (Plants.mFlyingPlant)
//	{
//		thsTotalCost += GetCost(Plants.mFlyingPlant->mSeedType, Plants.mFlyingPlant->mImitaterType);
//	}
//	thsTotalCost /= 25;
//
//	Reanimation* aReanim = this->mApp->ReanimationTryToGet(this->mBodyReanimID);
//	if (aReanim)
//	{
//		ReanimatorTrackInstance* aReanimatorTrackInstance = aReanim->GetTrackInstanceByName("Lilypad_Light");
//		aReanimatorTrackInstance->mTrackColor.mAlpha = min(255 / 10 * thsTotalCost, 255);
//	}
//
//	if (mState == STATE_NOTREADY && mStateCountdown == 0)
//	{
//		if (mState == STATE_LILYPAD_INVULNERABLE)
//		{
//			mState = STATE_NOTREADY;
//		}
//		mStateCountdown = 600;
//		Zombie* aZombie = nullptr;
//		while (this->mBoard->IterateZombies(aZombie))
//		{
//			int aRowDeviation = aZombie->mRow - this->mRow;
//			if (aZombie->mZombieType == ZOMBIE_BOSS)
//			{
//				aRowDeviation = 0;
//			}
//			if (!(aRowDeviation < -1 || aRowDeviation>1) && aZombie->IsOntheGridX(this->mPlantCol - 1, 2) && aZombie->EffectedByDamage(this->GetDamageRangeFlags()))
//			{
//				if (thsTotalCost != 0)
//				{
//					aZombie->TakeDamage(3 * thsTotalCost, 0U);
//					mApp->PlayFoley(FOLEY_SPLAT);
//				}
//			}
//		}
//	}
//}
//
//void Plant::UpdateGarlic()
//{
//	Projectile* aProjectile = nullptr;
//	while (this->mBoard->IterateProjectiles(aProjectile))
//	{
//		if (((ProjectileExtra*)aProjectile)->mLastGarlic != this->mBoard->PlantGetID((PlantExtra*)this))
//		{
//			if (this->mRow == aProjectile->mRow)
//			{
//				Sexy::Rect aPlantRect = this->OriginalGetPlantRect();
//				Sexy::Rect aProjectileRect = aProjectile->GetProjectileRect();
//				aPlantRect.mX = aPlantRect.mX + aPlantRect.mWidth / 2 - 20;
//				aPlantRect.mY = aPlantRect.mY + aPlantRect.mHeight / 2 - 20;
//				aPlantRect.mWidth = aPlantRect.mHeight = 40;
//				if (GetCircleRectOverlap(aProjectileRect.mX + aProjectileRect.mWidth / 2, aProjectileRect.mY + aProjectileRect.mHeight / 2, 1, aPlantRect))
//				{
//					if (aProjectile->mPosZ == 0.0 && aProjectile->mVelZ == 0.0 && aProjectile->mAccZ == 0.0)
//					{
//						if (aProjectile->mVelX == 0.0 && aProjectile->mVelY == 0.0)
//						{
//							aProjectile->mVelX = (aProjectile->mMotionType != MOTION_BACKWARDS) ? 3.33 : -3.33;
//						}
//						aProjectile->mMotionType = MOTION_STAR;
//						std::swap(aProjectile->mVelX, aProjectile->mVelY);
//						aProjectile->mVelY = -aProjectile->mVelY;
//						((ProjectileExtra*)aProjectile)->mLastGarlic = this->mBoard->PlantGetID((PlantExtra*)this);
//					}
//				}
//			}
//		}
//	}
//}
//
//bool Plant::IsAt(int theGridX, int theGridY)
//{
//	if (theGridX < 0 || theGridX >= MAX_GRID_SIZE_X || theGridY < 0 || theGridY >= MAX_GRID_SIZE_Y)
//		return false;
//
//	return (mRow == theGridY && mPlantCol == theGridX) || ((mSeedType == SEED_SPIKEWEED || mSeedType == SEED_SPIKEROCK) && mRow == theGridY) || (mSeedType == SEED_COBCANNON && mRow == theGridY && !(mPlantCol < theGridX - 1 || mPlantCol > theGridX));
//}
//
//void Plant::UpdateGloomShroom()
//{
//	if (mStateCountdown == 0 && mState != PlantState::STATE_DOINGSPECIAL)
//	{
//		mState = PlantState::STATE_DOINGSPECIAL;
//		mDisappearCountdown = 100;
//		PlayBodyReanim("anim_shooting", ReanimLoopType::REANIM_LOOP, 20, 14.0f * 6.0f);
//		mShootingCounter = 100;
//	}
//}

int Plant::CalcRenderOrder()
{
	uintptr_t func = 0x45E7C0;
	int result;
	_asm
	{
		mov esi, this
		call func
		mov result, eax
	}
	return result;
}

bool Plant::IsOnHighGround()
{
	uintptr_t func = 0x45EBD0;
	bool result;
	_asm
	{
		mov ecx, this
		call func
		mov result, al
	}
	return result;
}

void Plant::SpikeRockTakeDamage()
{
	uintptr_t func = 0x45EC00;
	_asm
	{
		mov esi, this
		call func
	}
}

TodParticleSystem* Plant::AddAttachedParticle(int thePosX, int thePosY, int theRenderPosition, ParticleEffect theEffect)
{
	uintptr_t func = 0x45EEA0;
	TodParticleSystem* result;
	_asm
	{
		mov edi, this
		push theEffect
		push theRenderPosition
		push thePosY
		push thePosX
		call func
		mov result, eax
	}
	return result;
}

bool Plant::FindTargetAndFire(int theRow, PlantWeapon thePlantWeapon)
{
	uintptr_t func = 0x45EF10;
	bool result;
	_asm
	{
		mov eax, this
		push thePlantWeapon
		push theRow
		call func
		mov result, al
	}
	return result;
}

void Plant::LaunchThreepeater()
{
	uintptr_t func = 0x45F2A0;
	_asm
	{
		mov edi, this
		call func
	}
}

bool Plant::FindStarFruitTarget()
{
	uintptr_t func = 0x45F470;
	bool result;
	_asm
	{
		push this
		call func
		mov result, al
	}
	return result;
}

void Plant::LaunchStarFruit()
{
	uintptr_t func = 0x45F6E0;
	_asm
	{
		mov esi, this
		call func
	}
}

void Plant::UpdateShooter()
{
	uintptr_t func = 0x45F8A0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::UpdateProductionPlant()
{
	uintptr_t func = 0x45F9A0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Plant::UpdateSunShroom()
{
	uintptr_t func = 0x45FB70;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::UpdateGraveBuster()
{
	uintptr_t func = 0x45FC70;
	_asm
	{
		push this
		call func
	}
}

void Plant::UpdatePotato()
{
	uintptr_t func = 0x45FE20;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::UpdateTanglekelp()
{
	uintptr_t func = 0x460060;
	_asm
	{
		push this
		call func
	}
}

void Plant::SpikeweedAttack()
{
	uintptr_t func = 0x460320;
	_asm
	{
		mov esi, this
		call func
	}
}

void Plant::UpdateSpikeweed()
{
	uintptr_t func = 0x460370;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::UpdateScaredyShroom()
{
	uintptr_t func = 0x460420;
	_asm
	{
		push this
		call func
	}
}

void Plant::UpdateTorchwood()
{
	uintptr_t func = 0x460610;
	_asm
	{
		push this
		call func
	}
}

void Plant::DoSquashDamage()
{
	uintptr_t func = 0x4606F0;
	_asm
	{
		push this
		call func
	}
}

Zombie* Plant::FindSquashTarget()
{
	uintptr_t func = 0x4607E0;
	Zombie* result;
	_asm
	{
		push this
		call func
		mov result, eax
	}
	return result;
}

void Plant::UpdateSquash()
{
	uintptr_t func = 0x4609D0;
	_asm
	{
		push this
		call func
	}
}

void Plant::UpdateDoomShroom()
{
	uintptr_t func = 0x460DD0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::UpdateBlover()
{
	uintptr_t func = 0x460F00;
	_asm
	{
		mov edi, this
		call func
	}
}

void Plant::UpdateCoffeeBean()
{
	uintptr_t func = 0x460F60;
	_asm
	{
		mov ecx, this
		call func
	}
}

void Plant::UpdateUmbrella()
{
	uintptr_t func = 0x460FA0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::UpdateCobCannon()
{
	uintptr_t func = 0x461020;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::UpdateCactus()
{
	uintptr_t func = 0x4611F0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::UpdateChomper()
{
	uintptr_t func = 0x461320;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::MagnetShroomAttactItem(Zombie* theZombie)
{
	uintptr_t func = 0x461610;
	_asm
	{
		mov ebx, theZombie
		push this
		call func
	}
}

bool Plant::DrawMagnetItemsOnTop()
{
	uintptr_t func = 0x461CD0;
	bool result;
	_asm
	{
		mov ebx, this
		call func
		mov result, al
	}
	return result;
}

void Plant::UpdateMagnetShroom()
{
	uintptr_t func = 0x461D90;
	_asm
	{
		push this
		call func
	}
}

Coin* Plant::FindGoldMagnetTarget()
{
	uintptr_t func = 0x462390;
	Coin* result;
	_asm
	{
		mov edi, this
		call func
		mov result, eax
	}
	return result;
}

bool Plant::IsAGoldMagnetAboutToSuck()
{
	uintptr_t func = 0x4625D0;
	bool result;
	_asm
	{
		mov edi, this
		call func
		mov result, al
	}
	return result;
}

void Plant::UpdateGoldMagnetShroom()
{
	uintptr_t func = 0x462680;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::RemoveEffects()
{
	uintptr_t func = 0x4629F0;
	_asm
	{
		mov esi, this
		call func
	}
}

void Plant::UpdateBowling()
{
	uintptr_t func = 0x462CE0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Plant::UpdateAbilities()
{
	uintptr_t func = 0x463150;
	_asm
	{
		mov eax, this
		call func
	}
}

bool Plant::IsPartOfUpgradableTo(SeedType theUpgradedType)
{
	uintptr_t func = 0x463420;
	bool result;
	_asm
	{
		mov eax, theUpgradedType
		mov esi, this
		call func
		mov result, al
	}
	return result;
}

bool Plant::IsUpgradableTo(SeedType theUpgradedType)
{
	uintptr_t func = 0x463470;
	bool result;
	_asm
	{
		mov ecx, this
		push theUpgradedType
		call func
		mov result, al
	}
	return result;
}

void Plant::UpdateReanimColor()
{
	uintptr_t func = 0x4635C0;
	_asm
	{
		push this
		call func
	}
}

void Plant::UpdateReanim()
{
	uintptr_t func = 0x463920;
	_asm
	{
		mov ebx, this
		call func
	}
}

Reanimation* Plant::AttachBlinkAnim(Reanimation* theReanimBody)
{
	uintptr_t func = 0x463F30;
	Reanimation* result;
	_asm
	{
		mov edi, theReanimBody
		mov eax, this
		call func
		mov result, eax
	}
	return result;
}

void Plant::DoBlink()
{
	uintptr_t func = 0x464230;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::EndBlink()
{
	uintptr_t func = 0x464390;
	_asm
	{
		mov esi, this
		call func
	}
}

void Plant::UpdateBlink()
{
	uintptr_t func = 0x464410;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::AnimateNuts()
{
	uintptr_t func = 0x464480;
	_asm
	{
		mov edi, this
		call func
	}
}

void Plant::AnimateGarlic()
{
	uintptr_t func = 0x464680;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::AnimatePumpkin()
{
	uintptr_t func = 0x464760;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::UpdateShooting()
{
	uintptr_t func = 0x464820;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::Animate()
{
	uintptr_t func = 0x464DB0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Plant::DrawMagnetItems(Sexy::Graphics* g)
{
	uintptr_t func = 0x465460;
	_asm
	{
		mov ebx, this
		push g
		call func
	}
}

void Plant::DrawShadow(Sexy::Graphics* g, float theOffsetX, float theOffsetY)
{
	uintptr_t func = 0x465680;
	_asm
	{
		mov eax, this
		push theOffsetY
		push theOffsetX
		push g
		call func
	}
}

void Plant::IceZombies()
{
	uintptr_t func = 0x466420;
	_asm
	{
		mov edi, this
		call func
	}
}

void Plant::BurnRow(int theRow)
{
	uintptr_t func = 0x4664B0;
	_asm
	{
		mov edi, this
		push theRow
		call func
	}
}

void Plant::KillAllPlantsNearDoom()
{
	uintptr_t func = 0x466650;
	_asm
	{
		mov edi, this
		call func
	}
}

void Plant::ImitaterMorph()
{
	uintptr_t func = 0x466B80;
	_asm
	{
		mov esi, this
		call func
	}
}

void Plant::UpdateImitater()
{
	uintptr_t func = 0x466CA0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Plant::CobCannonFire(int theTargetX, int theTargetY)
{
	uintptr_t func = 0x466D50;
	_asm
	{
		mov eax, this
		push theTargetY
		push theTargetX
		call func
	}
}

int Plant::DistanceToClosestZombie()
{
	uintptr_t func = 0x4678B0;
	int result;
	_asm
	{
		push this
		call func
		mov result, eax
	}
	return result;
}

void Plant::PlayIdleAnim(float theRate)
{
	uintptr_t func = 0x468280;
	_asm
	{
		mov edi, this
		push theRate
		call func
	}
}

void Plant::SetSleeping(bool theIsAsleep)
{
	uintptr_t func = 0x45E860;
	_asm
	{
		movzx eax, theIsAsleep;
		push eax;
		mov eax, this;
		call func;
	}
}

void Plant::DoRowAreaDamage(unsigned int theDamageFlags)
{
	uintptr_t func = 0x45ED00;
	_asm
	{
		push theDamageFlags;
		push this;
		call func;
	}
}

bool Plant::MakeSun()
{
	uintptr_t func = 0x45F980;
	bool result;
	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

void Plant::DrawSeedType(Sexy::Graphics* g, SeedType theSeedType, SeedType theImitaterType, DrawVariation theDrawVariation, float thePosX, float thePosY)
{
	uintptr_t func = 0x4660B0;
	_asm
	{
		push thePosY;
		push thePosX;
		push theDrawVariation;
		push g;
		mov ecx, theImitaterType;
		mov edx, theSeedType;
		call func;
		add esp, 0x10;
	}
}

void Plant::MouseDown(int x, int y)
{
	uintptr_t func = 0x466390;
	_asm
	{
		push y;
		push x;
		mov esi, this;
		call func;
	}
}

void Plant::BlowAwayFliers()
{
	uintptr_t func = 0x4665B0;
	_asm
	{
		push this;
		call func;
	}
}

std_string_PVZ Plant::GetToolTip(SeedType theSeedType)
{
	uintptr_t func = 0x467DB0;
	std_string_PVZ result;
	std_string_PVZ* pResult = &result;
	_asm
	{
		push theSeedType;
		mov ecx, pResult;
		call func;
		add esp, 0x4;
	}
	return result;
}

int Plant::GetRefreshTime(SeedType theSeedType, SeedType theImitaterType)
{
	uintptr_t func = 0x467E30;
	int result;
	_asm
	{
		mov edx, theImitaterType;
		mov ecx, theSeedType;
		call func;
		mov result, eax;
	}
	return result;
}

bool Plant::IsNocturnal(SeedType theSeedType)
{
	uintptr_t func = 0x467E60;
	bool result;
	_asm
	{
		mov eax, theSeedType;
		call func;
		mov result, al;
	}
	return result;
}

bool Plant::IsAquatic(SeedType theSeedType)
{
	uintptr_t func = 0x467EA0;
	bool result;
	_asm
	{
		mov eax, theSeedType;
		call func;
		mov result, al;
	}
	return result;
}

bool Plant::IsUpgrade(SeedType theSeedType)
{
	uintptr_t func = 0x467EC0;
	bool result;
	_asm
	{
		mov eax, theSeedType;
		call func;
		mov result, al;
	}
	return result;
}

Sexy::Rect Plant::GetPlantAttackRect(PlantWeapon thePlantWeapon)
{
	uintptr_t func = 0x467F90;
	Sexy::Rect result;
	Sexy::Rect* pResult = &result;
	_asm
	{
		push thePlantWeapon;
		mov eax, pResult;
		mov ecx, this;
		call func;
	}
	return result;
}

void Plant::PreloadPlantResources(SeedType theSeedType)
{
	uintptr_t func = 0x4681E0;
	_asm
	{
		mov esi, theSeedType;
		call func;
	}
}

// 1051 inlines these helpers at their call sites.
Sexy::Image* Plant::GetImage(SeedType theSeedType)
{
	if (theSeedType < 0)
		return nullptr;
	Sexy::Image** aPlantImage = GetPlantDefinition(theSeedType).mPlantImage;
	return aPlantImage ? *aPlantImage : nullptr;
}

bool Plant::MakesSun()
{
	return MakeSun();
}

bool Plant::IsSpiky()
{
	return mSeedType == SeedType::SEED_SPIKEWEED || mSeedType == SeedType::SEED_SPIKEROCK;
}

void Plant::UpdateIceShroom()
{
	if (mIsAsleep || mState == PlantState::STATE_DOINGSPECIAL)
		return;

	mState = PlantState::STATE_DOINGSPECIAL;
	mDoSpecialCountdown = 100;
}

void Plant::UpdateFlowerPot()
{
	if (mState == PlantState::STATE_FLOWERPOT_INVULNERABLE && mStateCountdown == 0)
		mState = PlantState::STATE_NOTREADY;
}

void Plant::UpdateLilypad()
{
	if (mState == PlantState::STATE_LILYPAD_INVULNERABLE && mStateCountdown == 0)
		mState = PlantState::STATE_NOTREADY;
}

void Plant::MouseDown(int x, int y, int theClickCount)
{
	if (theClickCount >= 0)
		MouseDown(x, y);
}

void Plant::BlowAwayFliers(int /*theX*/, int /*theRow*/)
{
	// The original effect covers the entire board.
	BlowAwayFliers();
}

void Plant::DoRowAreaDamage(int theDamage, unsigned int theDamageFlags)
{
	// 0x45ED00 has no damage argument. The retail code uses 20 at 0x45EDEE.
	if (theDamage == 20)
	{
		DoRowAreaDamage(theDamageFlags);
		return;
	}

	const int aRange = GetDamageRangeFlags();
	const Sexy::Rect anAttackRect = GetPlantAttackRect();
	const int aRowRange = mSeedType == SeedType::SEED_GLOOMSHROOM ? 1 : 0;
	Zombie* aZombie = nullptr;
	while (mBoard->IterateZombies(aZombie))
	{
		if (aZombie->mZombieType != ZombieType::ZOMBIE_BOSS && abs(aZombie->mRow - mRow) > aRowRange)
			continue;
		if (aZombie->mOnHighGround != IsOnHighGround() || !aZombie->EffectedByDamage(aRange))
			continue;
		if (GetRectOverlap(anAttackRect, aZombie->GetZombieRect()) <= 0)
			continue;

		int aDamage = theDamage;
		if ((theDamageFlags & (1u << DamageFlags::DAMAGE_SPIKE)) &&
			(aZombie->mZombieType == ZombieType::ZOMBIE_ZAMBONI || aZombie->mZombieType == ZombieType::ZOMBIE_CATAPULT))
		{
			aDamage = 1800;
			if (mSeedType == SeedType::SEED_SPIKEROCK)
				SpikeRockTakeDamage();
			else
				Die();
		}
		aZombie->TakeDamage(aDamage, theDamageFlags);
		mApp->PlayFoley(FoleyType::FOLEY_SPLAT);
	}
}
