#include "Board.h"
#include "Zombie.h"
#include "LawnCommon.h"
#include <stdint.h>
#include "../../ModInterface/Internal/IAsmFunc.h"
void Zombie::ZombieInitialize(int theRow, ZombieType theType, bool theVariant, Zombie* theParentZombie, int theFromWave)

{
	uintptr_t func = 0x522580;

	_asm
	{
		push theFromWave;
		push theParentZombie;
		push theVariant;
		push theType;
		mov eax, theRow;
		push this;
		call func;
	}
}

void Zombie::DieNoLoot()
{
	uintptr_t func = 0x530510;

	_asm
	{
		mov ecx, this;
		call func;
	}
}

void Zombie::DieWithLoot()
{
	uintptr_t func = 0x5302F0;

	_asm
	{
		mov ecx, this;
		call func;
	}
}

void Zombie::TakeDamage(int theDamage, unsigned int theDamageFlags)
{
	uintptr_t func = 0x5317C0;
	_asm
	{
		mov eax, theDamageFlags;
		push theDamage;
		mov esi, this;
		call func;
	}
}

float Zombie::GetPosYBasedOnRow(int theRow)
{
	uintptr_t func = 0x531880;
	float result;

	_asm
	{
		push theRow;
		mov eax, this;
		call func;
		fstp result;
	}
	return result;
}

bool Zombie::EffectedByDamage(unsigned int theDamageRangeFlags)
{
	uintptr_t func = 0x531A80;
	bool result;

	_asm
	{
		push theDamageRangeFlags;
		mov esi, this;
		call func;
		mov result, al;
	}
	return result;
}

void Zombie::PickRandomSpeed()
{
	uintptr_t func = 0x524A70;

	_asm
	{
		mov eax, this;
		call func;
	}
}

void Zombie::GetDrawPos(ZombieDrawPosition& theDrawPos)
{
	uintptr_t func = 0x52D9E0;

	_asm
	{
		mov esi, theDrawPos;
		mov ecx, this;
		call func;
	}
}

bool Zombie::IsOnHighGround()
{
	uintptr_t func = 0x52F9C0;
	bool result;

	_asm
	{
		push this;
		call func;
		mov result, al;
	}
	return result;
}

void Zombie::StartZombieSound()
{
	uintptr_t func = 0x530770;

	_asm
	{
		mov esi, this;
		call func;
	}
}

void Zombie::StopZombieSound()
{
	uintptr_t func = 0x530850;

	_asm
	{
		push this;
		call func;
	}
}

Sexy::Rect Zombie::GetZombieRect()
{
	uintptr_t func = 0x5320B0;
	Sexy::Rect result;
	Sexy::Rect* pResult = &result;
	_asm
	{
		mov edi, pResult;
		mov ebx, this;
		call func;
	}
	return result;
}

void Zombie::OverrideParticleScale(TodParticleSystem* aParticle)
{
	uintptr_t func = 0x5297F0;

	_asm
	{
		mov edx, aParticle;
		mov eax, this;
		call func;
	}
}

void Zombie::PoolSplash(bool theInToPoolSound)
{
	uintptr_t func = 0x52F6D0;
	_asm
	{
		push theInToPoolSound;
		mov eax, this;
		call func;
	}
}

void Zombie::HitIceTrap()
{
	uintptr_t func = 0x5323C0;

	_asm
	{
		mov eax, this;
		call func;
	}
}

void Zombie::StartEating()
{
	uintptr_t func = 0x52F250;
	_asm
	{
		mov eax, this;
		call func;
	}
}

void Zombie::StopEating()
{
	uintptr_t func = 0x52F440;

	_asm
	{
		mov edi, this;
		call func;
	}
}

void Zombie::UpdateAnimSpeed()
{
	uintptr_t func = 0x52F050;

	_asm
	{
		mov esi, this;
		call func;
	}
}

void Zombie::ReanimShowPrefix(const char* theTrackPrefix, int theRenderGroup)
{
	uintptr_t func = 0x5331C0;

	_asm
	{
		push theRenderGroup;
		push theTrackPrefix;
		mov eax, this;
		call func;
	}
}

void Zombie::GetTrackPosition(const char* theTrackName, float& thePosX, float& thePosY)
{
	uintptr_t func = 0x5345F0;

	IFXSAVE_Area fxsave_area = IAsm_Fxsave();
	_asm
	{
		mov edi, thePosY;
		push thePosX;
		push theTrackName;
		mov esi, this;
		call func;
	}
	IAsm_Fxrstor(fxsave_area);
}

void Zombie::StartMindControlled()
{
	uintptr_t func = 0x52FA60;

	_asm
	{
		mov esi, this;
		call func;
	}
}

bool Zombie::IsFlying()
{
	uintptr_t func = 0x534680;
	bool result;

	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

void Zombie::ApplyBurn()
{
	uintptr_t func = 0x532B70;

	_asm
	{
		mov ecx, this;
		call func;
	}
}

void Zombie::PlayZombieReanim(const char* theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate)
{
	uintptr_t func = 0x528B00;

	_asm
	{
		push theAnimRate;
		push theBlendTime;
		push theLoopType;
		push theTrackName;
		mov edi, this;
		call func;
	}
}

void Zombie::StartWalkAnim(int theBlendTime)
{
	uintptr_t func = 0x52F2E0;

	_asm
	{
		mov esi, theBlendTime;
		mov eax, this;
		call func;
	}
}

Reanimation* Zombie::AddAttachedReanim(int thePosX, int thePosY, ReanimationType theReanimType)
{
	uintptr_t func = 0x5322C0;
	Reanimation* result = nullptr;

	_asm
	{
		push thePosY;
		push thePosX;
		mov edx, theReanimType;
		mov esi, this;
		call func;
		mov result, eax;
	}
	return result;
}

void Zombie::DragUnder()
{
	mZombieHeight = ZombieHeight::HEIGHT_DRAGGED_UNDER;
	StopEating();
	ReanimReenableClipping();
}

bool Zombie::IsOnBoard()
{
	uintptr_t func = 0x52AE40;
	bool result;

	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

void Zombie::ApplyButter()
{
	uintptr_t func = 0x5326D0;

	_asm
	{
		mov eax, this;
		call func;
	}
}

float Zombie::ZombieTargetLeadX(float theTime)
{
	uintptr_t func = 0x52A580;
	float result;
	_asm
	{
		push theTime;
		mov eax, this;
		call func;
		fstp result;
	}
	return result;
}

int Zombie::GetBobsledPosition()
{
	uintptr_t func = 0x5346A0;
	int result;
	_asm
	{
		mov ecx, this;
		call func;
		mov result, eax;
	}
	return result;
}

bool Zombie::IsBobsledTeamWithSled()
{
	return GetBobsledPosition() != -1;
}

bool Zombie::CanBeFrozen()
{
	uintptr_t func = 0x531A10;
	bool result;
	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

void Zombie::SetAnimRate(float theAnimRate)
{
	uintptr_t func = 0x52EFD0;

	_asm
	{
		push theAnimRate;
		mov eax, this;
		call func;
	}
}

bool Zombie::IsDeadOrDying()
{
	uintptr_t func = 0x534700;
	bool result;
	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

void Zombie::ReanimReenableClipping()
{
	uintptr_t func = 0x524310;

	_asm
	{
		mov eax, this
		call func;
	}
}

void Zombie::BossDestroyIceballInRow(int theRow)
{
	uintptr_t func = 0x535630;
	if (mFireballRow != theRow)
	{
		return;
	}

	_asm
	{
		mov eax, this;
		call func
	}
}

void Zombie::RemoveColdEffects()
{
	uintptr_t func = 0x532B40;

	_asm
	{
		mov eax, this;
		call func;
	}
}

bool Zombie::IsTangleKelpTarget()
{

	if (!mBoard)
	{
		return false;
	}

	uintptr_t func = 0x5324B0;
	bool result;
	_asm
	{
		mov edi, this;
		call func;
		mov result, al;
	}
	return result;
}

void Zombie::RemoveButter()
{
	uintptr_t func = 0x532570;

	_asm
	{
		mov eax, this;
		call func;
	}
}

void Zombie::BalloonPropellerHatSpin(bool theSpinning)
{
	uintptr_t func = 0x532510;

	_asm
	{
		push theSpinning;
		mov eax, this;
		call func;
	}
}

bool Zombie::IsImmobilized()
{
	uintptr_t func = 0x52EEF0;
	bool result;
	_asm
	{
		mov eax, this;
		call func;
		mov result, al;
	}
	return result;
}

bool Zombie::IsZombotany(ZombieType theZombieType)
{
	return
		theZombieType == ZombieType::ZOMBIE_PEA_HEAD ||
		theZombieType == ZombieType::ZOMBIE_WALLNUT_HEAD ||
		theZombieType == ZombieType::ZOMBIE_TALLNUT_HEAD ||
		theZombieType == ZombieType::ZOMBIE_JALAPENO_HEAD ||
		theZombieType == ZombieType::ZOMBIE_GATLING_HEAD ||
		theZombieType == ZombieType::ZOMBIE_SQUASH_HEAD;
}

bool Zombie::IsOntheGridX(int theGridX, int theGridXExWidth)
{
	/*if (theGridX<0 || theGridX>MAX_GRID_SIZE_X)
	{
		return false;
	}*/
	if (this->mZombieType == ZOMBIE_BUNGEE)
	{
		return this->mTargetCol >= theGridX && this->mTargetCol <= theGridX + theGridXExWidth;
	}
	Sexy::Rect GridXRect(mBoard->GridToPixelX(theGridX, mRow), 0, theGridXExWidth * LAWN_GRIDXWIDTH + LAWN_GRIDXWIDTH, 0);
	Sexy::Rect ZombieRect = this->GetZombieRect();
	return (GetRectOverlap(GridXRect, ZombieRect) > 0);
}

ZombieDefinition& GetZombieDefinition(ZombieType theZombieType)
{
	// TODO: 在此处插入 return 语句
	return (*(ZombieDefinition**)0x5227B1)[theZombieType];
}

void Zombie::LoadPlainZombieReanim()
{
	uintptr_t func = 0x524370;
	_asm
	{
		mov edi, this
		call func
	}
}

Reanimation* Zombie::LoadReanim(ReanimationType theReanimationType)
{
	uintptr_t func = 0x524470;
	Reanimation* result;
	_asm
	{
		mov eax, this
		push theReanimationType
		call func
		mov result, eax
	}
	return result;
}

int Zombie::CountBungeesTargetingSunFlowers()
{
	uintptr_t func = 0x524590;
	int result;
	_asm
	{
		push this
		call func
		mov result, eax
	}
	return result;
}

void Zombie::PickBungeeZombieTarget(int theColumn)
{
	uintptr_t func = 0x5246A0;
	_asm
	{
		push theColumn
		push this
		call func
	}
}

void Zombie::BungeeDropZombie(Zombie* theDroppedZombie, int theGridX, int theGridY)
{
	uintptr_t func = 0x524970;
	_asm
	{
		mov eax, theGridY
		mov ecx, theGridX
		mov ebx, this
		push theDroppedZombie
		call func
	}
}

void Zombie::BungeeStealTarget()
{
	uintptr_t func = 0x524C70;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::BungeeLiftTarget()
{
	uintptr_t func = 0x524D70;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::BungeeLanding()
{
	uintptr_t func = 0x524EF0;
	_asm
	{
		push this
		call func
	}
}

void Zombie::UpdateZombieBungee()
{
	uintptr_t func = 0x525180;
	_asm
	{
		mov edi, this
		call func
	}
}

void Zombie::PogoBreak(unsigned int theDamageFlags)
{
	uintptr_t func = 0x525350;
	_asm
	{
		push theDamageFlags
		push this
		call func
	}
}

bool Zombie::IsBouncingPogo()
{
	uintptr_t func = 0x525460;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

void Zombie::UpdateZombiePogo()
{
	uintptr_t func = 0x525480;
	_asm
	{
		mov edi, this
		call func
	}
}

void Zombie::ZombieCatapultFire(Plant* thePlant)
{
	uintptr_t func = 0x525730;
	_asm
	{
		mov eax, thePlant
		mov ecx, this
		call func
	}
}

Plant* Zombie::FindCatapultTarget()
{
	uintptr_t func = 0x525890;
	Plant* result;
	_asm
	{
		push this
		call func
		mov result, eax
	}
	return result;
}

void Zombie::UpdateZombieCatapult()
{
	uintptr_t func = 0x5259D0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::LandFlyer(unsigned int theDamageFlags)
{
	uintptr_t func = 0x525B60;
	_asm
	{
		mov eax, this
		push theDamageFlags
		call func
	}
}

void Zombie::UpdateZombieFlyer()
{
	uintptr_t func = 0x525BE0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Zombie::UpdateZombieNewspaper()
{
	uintptr_t func = 0x525CE0;
	_asm
	{
		push this
		call func
	}
}

void Zombie::UpdateZombiePolevaulter()
{
	uintptr_t func = 0x525DC0;
	_asm
	{
		push this
		call func
	}
}

bool Zombie::IsTanglekelpTarget()
{
	uintptr_t func = 0x526190;
	bool result;
	_asm
	{
		mov edi, this
		call func
		mov result, al
	}
	return result;
}

void Zombie::UpdateZombieDolphinRider()
{
	uintptr_t func = 0x5261E0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateZombieSnorkel()
{
	uintptr_t func = 0x526720;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateZombieJackInTheBox()
{
	uintptr_t func = 0x526AE0;
	_asm
	{
		push this
		call func
	}
}

void Zombie::UpdateZombieGargantuar()
{
	uintptr_t func = 0x526D10;
	_asm
	{
		push this
		call func
	}
}

void Zombie::UpdateZombieImp()
{
	uintptr_t func = 0x5272E0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateZombiePeaHead()
{
	uintptr_t func = 0x5273D0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateZombieJalapenoHead()
{
	uintptr_t func = 0x5275C0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Zombie::UpdateZombieGatlingHead()
{
	uintptr_t func = 0x527750;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateZombieSquashHead()
{
	uintptr_t func = 0x527AA0;
	_asm
	{
		push this
		call func
	}
}

void Zombie::BobsledCrash()
{
	uintptr_t func = 0x527F20;
	_asm
	{
		mov ebx, this
		call func
	}
}

void Zombie::UpdateZombieBobsled()
{
	uintptr_t func = 0x528050;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::DiggerLoseAxe()
{
	uintptr_t func = 0x528240;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateZombieDigger()
{
	uintptr_t func = 0x528310;
	_asm
	{
		mov eax, this
		call func
	}
}

ZombieID Zombie::SummonBackupDancer(int theRow, int thePosX)
{
	uintptr_t func = 0x528760;
	ZombieID result;
	_asm
	{
		mov eax, this
		push thePosX
		push theRow
		call func
		mov result, eax
	}
	return result;
}

void Zombie::SummonBackupDancers()
{
	uintptr_t func = 0x528970;
	_asm
	{
		mov esi, this
		call func
	}
}

bool Zombie::NeedsMoreBackupDancers()
{
	uintptr_t func = 0x528A50;
	bool result;
	_asm
	{
		mov edi, this
		call func
		mov result, al
	}
	return result;
}

void Zombie::UpdateZombieBackupDancer()
{
	uintptr_t func = 0x528B80;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateZombieDancer()
{
	uintptr_t func = 0x528CA0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateZombieRiseFromGrave()
{
	uintptr_t func = 0x528EC0;
	_asm
	{
		mov esi, this
		call func
	}
}

bool Zombie::ZombiquariumFindClosestBrain()
{
	uintptr_t func = 0x528F70;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

void Zombie::UpdateZombiquarium()
{
	uintptr_t func = 0x5291E0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateZombiePool()
{
	uintptr_t func = 0x5295F0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Zombie::UpdateZombieHighGround()
{
	uintptr_t func = 0x5296E0;
	_asm
	{
		mov ecx, this
		call func
	}
}

void Zombie::UpdateZombieFalling()
{
	uintptr_t func = 0x529770;
	_asm
	{
		mov esi, this
		call func
	}
}

void Zombie::OverrideParticleColor(TodParticleSystem* aParticle)
{
	uintptr_t func = 0x529810;
	_asm
	{
		mov ecx, aParticle
		mov eax, this
		call func
	}
}

void Zombie::DropFlag()
{
	uintptr_t func = 0x529870;
	_asm
	{
		mov ebx, this
		call func
	}
}

void Zombie::DropPole()
{
	uintptr_t func = 0x529970;
	_asm
	{
		mov esi, this
		call func
	}
}

void Zombie::DropHead(unsigned int theDamageFlags)
{
	uintptr_t func = 0x529A30;
	_asm
	{
		push theDamageFlags
		push this
		call func
	}
}

void Zombie::DropArm(unsigned int theDamageFlags)
{
	uintptr_t func = 0x529EF0;
	_asm
	{
		mov ebx, this
		push theDamageFlags
		call func
	}
}

void Zombie::UpdateDamageStates(unsigned int theDamageFlags)
{
	uintptr_t func = 0x52A470;
	_asm
	{
		mov edi, theDamageFlags
		mov eax, this
		call func
	}
}

bool Zombie::ZombieNotWalking()
{
	uintptr_t func = 0x52A610;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

void Zombie::UpdateZamboni()
{
	uintptr_t func = 0x52A7B0;
	_asm
	{
		mov esi, this
		call func
	}
}

void Zombie::UpdateYeti()
{
	uintptr_t func = 0x52A8E0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateLadder()
{
	uintptr_t func = 0x52A930;
	_asm
	{
		mov ebx, this
		call func
	}
}

void Zombie::UpdateZombieWalking()
{
	uintptr_t func = 0x52AA40;
	_asm
	{
		mov esi, this
		call func
	}
}

void Zombie::UpdateZombiePosition()
{
	uintptr_t func = 0x52AD30;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::Update()
{
	uintptr_t func = 0x52AE60;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateClimbingLadder()
{
	uintptr_t func = 0x52B010;
	_asm
	{
		mov esi, this
		call func
	}
}

void Zombie::UpdateActions()
{
	uintptr_t func = 0x52B110;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::CheckForBoardEdge()
{
	uintptr_t func = 0x52B280;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdatePlaying()
{
	uintptr_t func = 0x52B340;
	_asm
	{
		mov edi, this
		call func
	}
}

bool Zombie::HasYuckyFaceImage()
{
	uintptr_t func = 0x52B560;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

void Zombie::UpdateYuckyFace()
{
	uintptr_t func = 0x52B6A0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::AnimateChewSound()
{
	uintptr_t func = 0x52B940;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::AnimateChewEffect()
{
	uintptr_t func = 0x52BB40;
	_asm
	{
		mov edi, this
		call func
	}
}

void Zombie::Animate()
{
	uintptr_t func = 0x52BCA0;
	_asm
	{
		mov eax, this
		call func
	}
}

bool Zombie::IsWalkingBackwards()
{
	uintptr_t func = 0x52BEE0;
	bool result;
	_asm
	{
		mov ecx, this
		call func
		mov result, al
	}
	return result;
}

void Zombie::UpdateReanim()
{
	uintptr_t func = 0x52C310;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::DrawBungeeTarget(Sexy::Graphics* g)
{
	uintptr_t func = 0x52CCA0;
	_asm
	{
		mov edi, this
		push g
		call func
	}
}

void Zombie::DrawReanim(Sexy::Graphics* g, const ZombieDrawPosition& theDrawPos, int theBaseRenderGroup)
{
	uintptr_t func = 0x52D020;
	_asm
	{
		mov ecx, this
		push theBaseRenderGroup
		push theDrawPos
		push g
		call func
	}
}

int Zombie::GetHelmDamageIndex()
{
	uintptr_t func = 0x52D6D0;
	int result;
	_asm
	{
		mov eax, this
		call func
		mov result, eax
	}
	return result;
}

int Zombie::GetBodyDamageIndex()
{
	uintptr_t func = 0x52D710;
	int result;
	_asm
	{
		mov eax, this
		call func
		mov result, eax
	}
	return result;
}

int Zombie::GetShieldDamageIndex()
{
	uintptr_t func = 0x52D780;
	int result;
	_asm
	{
		mov eax, this
		call func
		mov result, eax
	}
	return result;
}

int Zombie::GetDancerFrame()
{
	uintptr_t func = 0x52DF90;
	int result;
	_asm
	{
		mov eax, this
		call func
		mov result, eax
	}
	return result;
}

void Zombie::DrawButter(Sexy::Graphics* g, const ZombieDrawPosition& theDrawPos)
{
	uintptr_t func = 0x52E150;
	_asm
	{
		mov eax, theDrawPos
		mov ecx, this
		push g
		call func
	}
}

void Zombie::Draw(Sexy::Graphics* g)
{
	uintptr_t func = 0x52E2E0;
	_asm
	{
		mov ebx, this
		push g
		call func
	}
}

bool Zombie::CanTargetPlant(Plant* thePlant, ZombieAttackType theAttackType)
{
	uintptr_t func = 0x52E4C0;
	bool result;
	_asm
	{
		mov ecx, this
		push theAttackType
		push thePlant
		call func
		mov result, al
	}
	return result;
}

Plant* Zombie::FindPlantTarget(ZombieAttackType theAttackType)
{
	uintptr_t func = 0x52E780;
	Plant* result;
	_asm
	{
		push theAttackType
		push this
		call func
		mov result, eax
	}
	return result;
}

Zombie* Zombie::FindZombieTarget()
{
	uintptr_t func = 0x52E840;
	Zombie* result;
	_asm
	{
		push this
		call func
		mov result, eax
	}
	return result;
}

void Zombie::ZamboniDeath(unsigned int theDamageFlags)
{
	uintptr_t func = 0x52E9A0;
	_asm
	{
		mov eax, this
		push theDamageFlags
		call func
	}
}

void Zombie::CatapultDeath(unsigned int theDamageFlags)
{
	uintptr_t func = 0x52EC00;
	_asm
	{
		mov eax, this
		push theDamageFlags
		call func
	}
}

bool Zombie::IsMovingAtChilledSpeed()
{
	uintptr_t func = 0x52EF10;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

void Zombie::ApplyAnimRate(float theAnimRate)
{
	uintptr_t func = 0x52EFF0;
	_asm
	{
		mov eax, this
		push theAnimRate
		call func
	}
}

void Zombie::CheckIfPreyCaught()
{
	uintptr_t func = 0x52F4C0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::CheckForPool()
{
	uintptr_t func = 0x52F870;
	_asm
	{
		push this
		call func
	}
}

void Zombie::CheckForHighGround()
{
	uintptr_t func = 0x52FA20;
	_asm
	{
		mov esi, this
		call func
	}
}

void Zombie::EatPlant(Plant* thePlant)
{
	uintptr_t func = 0x52FB40;
	_asm
	{
		mov ecx, thePlant
		push this
		call func
	}
}

void Zombie::EatZombie(Zombie* theZombie)
{
	uintptr_t func = 0x52FE10;
	_asm
	{
		mov eax, theZombie
		mov edi, this
		call func
	}
}

bool Zombie::TrySpawnLevelAward()
{
	uintptr_t func = 0x52FE50;
	bool result;
	_asm
	{
		push this
		call func
		mov result, al
	}
	return result;
}

void Zombie::DropLoot()
{
	uintptr_t func = 0x530170;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::BobsledDie()
{
	uintptr_t func = 0x530310;
	_asm
	{
		mov edi, this
		call func
	}
}

void Zombie::BobsledBurn()
{
	uintptr_t func = 0x5303A0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Zombie::BungeeDropPlant()
{
	uintptr_t func = 0x530410;
	_asm
	{
		mov esi, this
		call func
	}
}

void Zombie::BungeeDie()
{
	uintptr_t func = 0x530480;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::PlayZombieAppearSound()
{
	uintptr_t func = 0x530640;
	_asm
	{
		mov ecx, this
		call func
	}
}

void Zombie::DropShield(unsigned int theDamageFlags)
{
	uintptr_t func = 0x530A00;
	_asm
	{
		push theDamageFlags
		push this
		call func
	}
}

int Zombie::TakeShieldDamage(int theDamage, unsigned int theDamageFlags)
{
	uintptr_t func = 0x530BC0;
	int result;
	_asm
	{
		mov eax, this
		push theDamageFlags
		push theDamage
		call func
		mov result, eax
	}
	return result;
}

void Zombie::DropHelm(unsigned int theDamageFlags)
{
	uintptr_t func = 0x530E30;
	_asm
	{
		mov eax, this
		push theDamageFlags
		call func
	}
}

int Zombie::TakeHelmDamage(int theDamage, unsigned int theDamageFlags)
{
	uintptr_t func = 0x530FE0;
	int result;
	_asm
	{
		mov ebx, theDamageFlags
		mov eax, theDamage
		push this
		call func
		mov result, eax
	}
	return result;
}

void Zombie::TakeBodyDamage(int theDamage, unsigned int theDamageFlags)
{
	uintptr_t func = 0x5312D0;
	_asm
	{
		push theDamageFlags
		push theDamage
		push this
		call func
	}
}

bool Zombie::CanBeChilled()
{
	uintptr_t func = 0x531990;
	bool result;
	_asm
	{
		mov esi, this
		call func
		mov result, al
	}
	return result;
}

void Zombie::RiseFromGrave(int theCol, int theRow)
{
	uintptr_t func = 0x531C90;
	_asm
	{
		mov eax, theCol
		mov ebx, this
		push theRow
		call func
	}
}

TodParticleSystem* Zombie::AddAttachedParticle(int thePosX, int thePosY, ParticleEffect theEffect)
{
	uintptr_t func = 0x5321F0;
	TodParticleSystem* result;
	_asm
	{
		mov eax, this
		push theEffect
		push thePosY
		push thePosX
		call func
		mov result, eax
	}
	return result;
}

void Zombie::RemoveIceTrap()
{
	uintptr_t func = 0x532350;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::MowDown()
{
	uintptr_t func = 0x5327E0;
	_asm
	{
		mov edi, this
		call func
	}
}

void Zombie::AttachShield()
{
	uintptr_t func = 0x533000;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::DetachShield()
{
	uintptr_t func = 0x5330E0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::PlayDeathAnim(unsigned int theDamageFlags)
{
	uintptr_t func = 0x533240;
	_asm
	{
		mov eax, this
		push theDamageFlags
		call func
	}
}

void Zombie::DoDaisies()
{
	uintptr_t func = 0x5335A0;
	_asm
	{
		mov esi, this
		call func
	}
}

void Zombie::UpdateDeath()
{
	uintptr_t func = 0x5336B0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateMowered()
{
	uintptr_t func = 0x533F10;
	_asm
	{
		mov eax, this
		call func
	}
}

bool Zombie::HasShadow()
{
	uintptr_t func = 0x533F70;
	bool result;
	_asm
	{
		mov ecx, this
		call func
		mov result, al
	}
	return result;
}

bool Zombie::SetupDrawZombieWon(Sexy::Graphics* g)
{
	uintptr_t func = 0x534040;
	bool result;
	_asm
	{
		mov eax, g
		mov ecx, this
		call func
		mov result, al
	}
	return result;
}

void Zombie::DrawShadow(Sexy::Graphics* g)
{
	uintptr_t func = 0x5340C0;
	_asm
	{
		mov edi, this
		push g
		call func
	}
}

void Zombie::UpdateZombieChimney()
{
	uintptr_t func = 0x534730;
	_asm
	{
		mov esi, this
		call func
	}
}

void Zombie::WalkIntoHouse()
{
	uintptr_t func = 0x534780;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::DrawBossBackArm(Sexy::Graphics* g, const ZombieDrawPosition& theDrawPos)
{
	uintptr_t func = 0x5349E0;
	_asm
	{
		mov ecx, this
		push theDrawPos
		push g
		call func
	}
}

void Zombie::BossRVAttack()
{
	uintptr_t func = 0x534AC0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::BossRVLanding()
{
	uintptr_t func = 0x534B90;
	_asm
	{
		mov edi, this
		call func
	}
}

void Zombie::BossSpawnAttack()
{
	uintptr_t func = 0x534C70;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::BossSpawnContact()
{
	uintptr_t func = 0x534DC0;
	_asm
	{
		mov esi, this
		call func
	}
}

void Zombie::BossStompAttack()
{
	uintptr_t func = 0x534E30;
	_asm
	{
		mov eax, this
		call func
	}
}

bool Zombie::BossCanStompRow(int theRow)
{
	uintptr_t func = 0x534F60;
	bool result;
	_asm
	{
		mov edi, theRow
		push this
		call func
		mov result, al
	}
	return result;
}

void Zombie::BossStompContact()
{
	uintptr_t func = 0x534FF0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::BossBungeeAttack()
{
	uintptr_t func = 0x5350C0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::BossBungeeSpawn()
{
	uintptr_t func = 0x5351F0;
	_asm
	{
		push this
		call func
	}
}

void Zombie::BossBungeeLeave()
{
	uintptr_t func = 0x5352B0;
	_asm
	{
		mov eax, this
		call func
	}
}

bool Zombie::BossAreBungeesDone()
{
	uintptr_t func = 0x535340;
	bool result;
	_asm
	{
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

void Zombie::BossHeadAttack()
{
	uintptr_t func = 0x5353A0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::BossHeadSpit()
{
	uintptr_t func = 0x535440;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::BossDestroyFireball()
{
	uintptr_t func = 0x5356D0;
	_asm
	{
		push this
		call func
	}
}

void Zombie::BossHeadSpitEffect()
{
	uintptr_t func = 0x535870;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::BossHeadSpitContact()
{
	uintptr_t func = 0x535A70;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::UpdateBossFireball()
{
	uintptr_t func = 0x535C60;
	_asm
	{
		mov ebx, this
		call func
	}
}

void Zombie::UpdateBoss()
{
	uintptr_t func = 0x536080;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::BossDie()
{
	uintptr_t func = 0x5366D0;
	_asm
	{
		mov ecx, this
		call func
	}
}

void Zombie::BossSetupReanim()
{
	uintptr_t func = 0x5367F0;
	_asm
	{
		mov eax, this
		call func
	}
}

void Zombie::DrawBossPart(Sexy::Graphics* g, BossPart theBossPart)
{
	uintptr_t func = 0x536940;
	_asm
	{
		mov ebx, g
		mov edi, this
		push theBossPart
		call func
	}
}

void Zombie::SetupWaterTrack(const char* theTrackName)
{
	uintptr_t func = 0x536EA0;
	_asm
	{
		mov eax, this
		push theTrackName
		call func
	}
}
