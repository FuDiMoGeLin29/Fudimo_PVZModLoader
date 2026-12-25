#include "Board.h"
#include "Zombie.h"
#include "LawnCommon.h"
#include "LawnApp.h"
#include "Challenge.h"
#include "Resources.h"
#include <stdint.h>
#include "../../ModInterface/Internal/IAsmFunc.h"
void Zombie::ZombieInitialize(int theRow, ZombieType theType, bool theVariant, Zombie* theParentZombie, int theFromWave)

{
	uintptr_t func = 0x522580;

	_asm
	{
		push theFromWave;
		push theParentZombie;
		movzx eax, theVariant;
		push eax;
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
		movzx eax, theInToPoolSound;
		push eax;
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
	if (mFireballRow == theRow)
	{
		BossDestroyIceball();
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
		movzx eax, theSpinning;
		push eax;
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

Zombie::Zombie()
{
	uintptr_t func = 0x522510;
	_asm
	{
		mov eax, this;
		call func;
	}
}

void Zombie::SetupDoorArms(Reanimation* aReanim, bool theShow)
{
	uintptr_t func = 0x524040;
	_asm
	{
		movzx eax, theShow;
		push eax;
		mov ebx, aReanim;
		call func;
		add esp, 0x4;
	}
}

void Zombie::SetupReanimLayers(Reanimation* aReanim, ZombieType theZombieType)
{
	uintptr_t func = 0x5240B0;
	_asm
	{
		mov esi, theZombieType;
		mov eax, aReanim;
		call func;
	}
}

void Zombie::ShowDoorArms(bool theShow)
{
	uintptr_t func = 0x524210;
	_asm
	{
		movzx eax, theShow;
		push eax;
		mov esi, this;
		call func;
	}
}

void Zombie::ReanimIgnoreClipRect(const char* theTrackName, bool theIgnoreClipRect)
{
	uintptr_t func = 0x524280;
	_asm
	{
		movzx eax, theIgnoreClipRect;
		push eax;
		push theTrackName;
		mov ecx, this;
		call func;
	}
}

void Zombie::PlayZombieReanimation(const char* theTrackName, ReanimLoopType theLoopType, int theBlendTime, float theAnimRate)
{
	PlayZombieReanim(theTrackName, theLoopType, theBlendTime, theAnimRate);
}

void Zombie::ShowYuckyFace(bool isShow)
{
	uintptr_t func = 0x52B5B0;
	_asm
	{
		movzx eax, isShow;
		push eax;
		mov eax, this;
		call func;
	}
}

void Zombie::DrawZombie(Sexy::Graphics* g, const ZombieDrawPosition& theDrawPos)
{
	// The retail sprite path at 0x52BE80 still uses a missing image.
	DrawReanim(g, theDrawPos, RENDER_GROUP_NORMAL);
}

void Zombie::DrawZombiePart(Sexy::Graphics* g, int theFrame, const ZombieDrawPosition& theDrawPos)
{
	// 0x52BF60 passes a null image to GetCelWidth. Use a frame of the live
	// animation for the old signature; the image overload handles sprite sheets.
	Reanimation* aBody = mApp->ReanimationTryToGet(mBodyReanimID);
	if (!aBody || theFrame < 0 || theFrame >= aBody->mFrameCount)
		return;

	const bool aFullLastFrame = aBody->mLoopType == REANIM_LOOP_FULL_LAST_FRAME ||
		aBody->mLoopType == REANIM_PLAY_ONCE_FULL_LAST_FRAME ||
		aBody->mLoopType == REANIM_PLAY_ONCE_FULL_LAST_FRAME_AND_HOLD;
	const int aSpan = aBody->mFrameCount - (aFullLastFrame ? 0 : 1);
	const float anOldTime = aBody->mAnimTime;
	aBody->mAnimTime = aSpan ? (float)theFrame / aSpan : 0.0f;
	DrawZombie(g, theDrawPos);
	aBody->mAnimTime = anOldTime;
}

void Zombie::DrawBobsledReanim(Sexy::Graphics* g, const ZombieDrawPosition& theDrawPos, bool theBeforeZombieDrawn)
{
	uintptr_t func = 0x52C6D0;
	_asm
	{
		push theDrawPos;
		push g;
		mov al, theBeforeZombieDrawn;
		mov esi, this;
		call func;
	}
}

void Zombie::DrawBungeeReanim(Sexy::Graphics* g)
{
	uintptr_t func = 0x52CA90;
	_asm
	{
		push g;
		mov ecx, this;
		call func;
	}
}

void Zombie::DrawDancerReanim(Sexy::Graphics* g)
{
	uintptr_t func = 0x52CDF0;
	_asm
	{
		push g;
		mov edi, this;
		call func;
	}
}

void Zombie::DrawBungeeCord(Sexy::Graphics* g, int theOffsetX)
{
	uintptr_t func = 0x52D7C0;
	_asm
	{
		push theOffsetX;
		push this;
		mov ebx, g;
		call func;
	}
}

ZombiePhase Zombie::GetDancerPhase()
{
	uintptr_t func = 0x52DFE0;
	ZombiePhase result;
	_asm
	{
		mov eax, this;
		call func;
		mov result, eax;
	}
	return result;
}

void Zombie::DrawIceTrap(Sexy::Graphics* g, const ZombieDrawPosition& theDrawPos, bool theFront)
{
	uintptr_t func = 0x52E020;
	_asm
	{
		movzx eax, theFront;
		push eax;
		mov edx, theDrawPos;
		mov ecx, g;
		mov eax, this;
		call func;
	}
}

void Zombie::SquishAllInSquare(int theGridX, int theGridY, ZombieAttackType theAttackType)
{
	uintptr_t func = 0x52E920;
	_asm
	{
		push theAttackType;
		push theGridY;
		push theGridX;
		mov edi, this;
		call func;
	}
}

void Zombie::CheckSquish()
{
	uintptr_t func = 0x52EDB0;
	_asm
	{
		push this;
		call func;
	}
}

void Zombie::ApplyChill(bool theIsIceTrap)
{
	uintptr_t func = 0x530950;
	_asm
	{
		movzx eax, theIsIceTrap;
		push eax;
		mov eax, this;
		call func;
	}
}

Zombie::~Zombie()
{
	uintptr_t func = 0x531930;
	_asm
	{
		mov esi, this;
		call func;
	}
}

bool Zombie::ZombieTypeCanGoInPool(ZombieType theZombieType)
{
	// Caller 0x40DB7D passes the type in EAX. Both exits use a plain RET.
	uintptr_t func = 0x532060;
	bool result;
	_asm
	{
		mov eax, theZombieType;
		call func;
		mov result, al;
	}
	return result;
}

Sexy::Rect Zombie::GetZombieAttackRect()
{
	uintptr_t func = 0x532140;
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

void Zombie::ReanimShowTrack(const char* theTrackName)
{
	uintptr_t func = 0x533200;
	_asm
	{
		push theTrackName;
		mov ecx, this;
		call func;
	}
}

void Zombie::BossPlayIdle()
{
	uintptr_t func = 0x534920;
	_asm
	{
		mov eax, this;
		call func;
	}
}

void Zombie::DrawBossFireBall(Sexy::Graphics* g)
{
	uintptr_t func = 0x534960;
	_asm
	{
		mov esi, g;
		mov eax, this;
		call func;
	}
}

void Zombie::BossDestroyIceball()
{
	uintptr_t func = 0x535630;
	_asm
	{
		mov eax, this;
		call func;
	}
}

void Zombie::BossStartDeath()
{
	uintptr_t func = 0x535FB0;
	_asm
	{
		mov eax, this;
		call func;
	}
}

void Zombie::PreloadZombieResources(ZombieType theZombieType)
{
	uintptr_t func = 0x5369E0;
	_asm
	{
		mov eax, theZombieType;
		call func;
	}
}

void Zombie::ApplyBossSmokeParticles(bool theEnable)
{
	uintptr_t func = 0x536B00;
	_asm
	{
		movzx eax, theEnable;
		push eax;
		mov eax, this;
		call func;
	}
}

void Zombie::EnableMustache(bool theEnableMustache)
{
	uintptr_t func = 0x536C90;
	_asm
	{
		movzx eax, theEnableMustache;
		push eax;
		mov eax, this;
		call func;
	}
}

void Zombie::EnableFuture(bool theEnableFuture)
{
	uintptr_t func = 0x536D90;
	_asm
	{
		movzx eax, theEnableFuture;
		push eax;
		mov esi, this;
		call func;
	}
}

void Zombie::SetRow(int theRow)
{
	mRow = theRow;
	mRenderOrder = Board::MakeRenderOrder(RenderLayer::RENDER_LAYER_ZOMBIE, mRow, ZombieRenderLayerOffset::ZOMBIE_LAYER_OFFSET_NORMAL);
}

bool Zombie::IsImmobilizied()
{
	return IsImmobilized();
}

Plant* Zombie::IsStandingOnSpikeweed()
{
	if (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT)
		return nullptr;

	const Sexy::Rect aZombieRect = GetZombieRect();
	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		if (aPlant->mRow != mRow || !aPlant->IsSpiky() || aPlant->NotOnGround())
			continue;
		if (mOnHighGround && !aPlant->IsOnHighGround())
			continue;
		if (GetRectOverlap(aPlant->GetPlantAttackRect(), aZombieRect) > 0)
			return aPlant;
	}
	return nullptr;
}

void Zombie::CheckForZombieStep()
{
	if (!mFlatTires && (mZombieType == ZombieType::ZOMBIE_ZAMBONI || mZombieType == ZombieType::ZOMBIE_CATAPULT))
		CheckSquish();
}

void Zombie::CheckSquish(ZombieAttackType theAttackType)
{
	// 1051 specializes CheckSquish for vehicle attacks.
	if (theAttackType == ZombieAttackType::ATTACKTYPE_DRIVE_OVER)
	{
		CheckSquish();
		return;
	}

	const Sexy::Rect anAttackRect = GetZombieAttackRect();
	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		if (aPlant->mRow != mRow || GetRectOverlap(anAttackRect, aPlant->GetPlantRect()) < 20)
			continue;
		if (!CanTargetPlant(aPlant, theAttackType) || aPlant->IsSpiky())
			continue;
		SquishAllInSquare(aPlant->mPlantCol, mRow, theAttackType);
		break;
	}

	if (mApp->IsIZombieLevel())
	{
		GridItem* aBrain = mBoard->mChallenge->IZombieGetBrainTarget(this);
		if (aBrain)
			mBoard->mChallenge->IZombieSquishBrain(aBrain);
	}
}

void Zombie::ConvertToNormalZombie()
{
	StopZombieSound();
	mPosY = GetPosYBasedOnRow(mRow);
	mX = (int)mPosX;
	mY = (int)mPosY;
	mZombieType = ZombieType::ZOMBIE_NORMAL;
	mZombiePhase = ZombiePhase::PHASE_ZOMBIE_NORMAL;
	mZombieAttackRect = Sexy::Rect(50, 0, 20, 115);
	mAnimFrames = 12;
	mAnimTicksPerFrame = 12;
	mPhaseCounter = 0;
	PickRandomSpeed();
}

int Zombie::TakeFlyingDamage(int theDamage, unsigned int theDamageFlags)
{
	if (!(theDamageFlags & (1u << DamageFlags::DAMAGE_DOESNT_CAUSE_FLASH)))
		mJustGotShotCounter = 25;

	const int aDamage = theDamage < mFlyingHealth ? theDamage : mFlyingHealth;
	mFlyingHealth -= aDamage;
	if (mFlyingHealth == 0)
		LandFlyer(theDamageFlags);
	return theDamage - aDamage;
}

void Zombie::UpdateBurn()
{
	if (--mPhaseCounter == 0)
		DieWithLoot();
}

bool Zombie::CanLoseBodyParts()
{
	switch (mZombieType)
	{
	case ZombieType::ZOMBIE_ZAMBONI:
	case ZombieType::ZOMBIE_BUNGEE:
	case ZombieType::ZOMBIE_CATAPULT:
	case ZombieType::ZOMBIE_GARGANTUAR:
	case ZombieType::ZOMBIE_REDEYE_GARGANTUAR:
	case ZombieType::ZOMBIE_BOSS:
		return false;
	default:
		return mZombieHeight != ZombieHeight::HEIGHT_ZOMBIQUARIUM && !IsFlying() && !IsBobsledTeamWithSled();
	}
}

bool Zombie::IsFireResistant()
{
	return mZombieType == ZombieType::ZOMBIE_CATAPULT || mZombieType == ZombieType::ZOMBIE_ZAMBONI ||
		mShieldType == ShieldType::SHIELDTYPE_DOOR || mShieldType == ShieldType::SHIELDTYPE_LADDER;
}

bool Zombie::ZombieTypeCanGoOnHighGround(ZombieType theZombieType)
{
	return theZombieType != ZombieType::ZOMBIE_ZAMBONI && theZombieType != ZombieType::ZOMBIE_BOBSLED;
}

bool Zombie::IsSquashTarget(Plant* theExcept)
{
	const ZombieID anID = mBoard->ZombieGetID(this);
	Plant* aPlant = nullptr;
	while (mBoard->IteratePlants(aPlant))
	{
		if (aPlant != theExcept && aPlant->mSeedType == SeedType::SEED_SQUASH && aPlant->mTargetZombieID == anID)
			return true;
	}
	return false;
}

void Zombie::EnableDance(bool /*theEnableDance*/)
{
	// StartWalkAnim reads the dance setting from the app.
	if (!IsOnBoard() || ZombieNotWalking() || IsDeadOrDying())
		return;
	if (mZombieType == ZombieType::ZOMBIE_NORMAL || mZombieType == ZombieType::ZOMBIE_TRAFFIC_CONE || mZombieType == ZombieType::ZOMBIE_PAIL)
		StartWalkAnim(0);
}

void Zombie::ReanimShowTrack(const char* theTrackName, int theRenderGroup)
{
	if (theRenderGroup == RENDER_GROUP_HIDDEN)
	{
		ReanimShowTrack(theTrackName);
		return;
	}

	Reanimation* aBody = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBody)
		aBody->AssignRenderGroupToTrack(theTrackName, theRenderGroup);
}

void Zombie::SetupReanimForLostHead()
{
	ReanimShowPrefix("anim_head", RENDER_GROUP_HIDDEN);
	ReanimShowPrefix("anim_hair", RENDER_GROUP_HIDDEN);
	ReanimShowPrefix("anim_tongue", RENDER_GROUP_HIDDEN);
}

void Zombie::BurnRow(int theRow)
{
	Zombie* aZombie = nullptr;
	while (mBoard->IterateZombies(aZombie))
	{
		if ((aZombie->mRow == theRow || aZombie->mZombieType == ZombieType::ZOMBIE_BOSS) && aZombie->EffectedByDamage(127))
		{
			aZombie->RemoveColdEffects();
			aZombie->ApplyBurn();
		}
	}

	GridItem* anItem = nullptr;
	while (mBoard->IterateGridItems(anItem))
	{
		if (anItem->mGridY == theRow && anItem->mGridItemType == GridItemType::GRIDITEM_LADDER)
			anItem->GridItemDie();
	}

	Zombie* aBoss = mBoard->GetBossZombie();
	if (aBoss)
		aBoss->BossDestroyIceballInRow(theRow);
}

void Zombie::DrawBungeeCord(Sexy::Graphics* g, int theOffsetX, int /*theOffsetY*/)
{
	DrawBungeeCord(g, theOffsetX);
}

void Zombie::DrawDancerReanim(Sexy::Graphics* g, const ZombieDrawPosition& /*theDrawPos*/)
{
	DrawDancerReanim(g);
}

void Zombie::DrawBossFireBall(Sexy::Graphics* g, const ZombieDrawPosition& /*theDrawPos*/)
{
	DrawBossFireBall(g);
}

void Zombie::DrawBungeeReanim(Sexy::Graphics* g, const ZombieDrawPosition& /*theDrawPos*/)
{
	// The Y offset only went to DrawBungeeCord, which does not use it in 1051.
	DrawBungeeReanim(g);
}

void Zombie::SetupReanimForLostArm(unsigned int theDamageFlags)
{
	using namespace Sexy;

	// DropArm checks equipment and changes mHasArm before this part of the effect.
	// Keep the animation setup usable on its own, without changing the combat state.
	struct ArmImages
	{
		ZombieType mType;
		const char* mTrack;
		ResourceId mUpper;
		ResourceId mHand;
	};
	static const ArmImages aVariants[] =
	{
		{ ZOMBIE_FOOTBALL, "zombie_football_leftarm_upper", IMAGE_REANIM_ZOMBIE_FOOTBALL_LEFTARM_UPPER2_ID, IMAGE_REANIM_ZOMBIE_FOOTBALL_LEFTARM_HAND_ID },
		{ ZOMBIE_NEWSPAPER, "Zombie_paper_leftarm_upper", IMAGE_REANIM_ZOMBIE_PAPER_LEFTARM_UPPER2_ID, IMAGE_REANIM_ZOMBIE_PAPER_LEFTARM_LOWER_ID },
		{ ZOMBIE_POLEVAULTER, "Zombie_polevaulter_outerarm_upper", IMAGE_REANIM_ZOMBIE_POLEVAULTER_OUTERARM_UPPER2_ID, IMAGE_REANIM_ZOMBIE_OUTERARM_HAND_ID },
		{ ZOMBIE_BALLOON, "Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_BALLOON_OUTERARM_UPPER2_ID, IMAGE_REANIM_ZOMBIE_OUTERARM_HAND_ID },
		{ ZOMBIE_IMP, "Zombie_imp_outerarm_upper", IMAGE_REANIM_ZOMBIE_IMP_ARM1_BONE_ID, IMAGE_REANIM_ZOMBIE_IMP_ARM2_ID },
		{ ZOMBIE_DIGGER, "Zombie_digger_outerarm_upper", IMAGE_REANIM_ZOMBIE_DIGGER_OUTERARM_UPPER2_ID, IMAGE_ZOMBIEDIGGERARM_ID },
		{ ZOMBIE_BOBSLED, "Zombie_dolphinrider_outerarm_upper", IMAGE_REANIM_ZOMBIE_BOBSLED_OUTERARM_UPPER2_ID, IMAGE_REANIM_ZOMBIE_BOBSLED_OUTERARM_HAND_ID },
		{ ZOMBIE_JACK_IN_THE_BOX, "Zombie_jackbox_outerarm_lower", IMAGE_REANIM_ZOMBIE_JACKBOX_OUTERARM_LOWER2_ID, IMAGE_ZOMBIEJACKBOXARM_ID },
		{ ZOMBIE_SNORKEL, "Zombie_snorkle_outerarm_upper", IMAGE_REANIM_ZOMBIE_SNORKLE_OUTERARM_UPPER2_ID, RESOURCE_ID_MAX },
		{ ZOMBIE_DOLPHIN_RIDER, "Zombie_dolphinrider_outerarm_upper", IMAGE_REANIM_ZOMBIE_DOLPHINRIDER_OUTERARM_UPPER2_ID, IMAGE_REANIM_ZOMBIE_OUTERARM_HAND_ID },
		{ ZOMBIE_POGO, "Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_POGO_OUTERARM_UPPER2_ID, IMAGE_REANIM_ZOMBIE_OUTERARM_HAND_ID },
		{ ZOMBIE_DANCER, "Zombie_Jackson_outerarm_upper", IMAGE_REANIM_ZOMBIE_JACKSON_OUTERARM_UPPER2_ID, IMAGE_REANIM_ZOMBIE_JACKSON_OUTERARM_HAND_ID },
		{ ZOMBIE_BACKUP_DANCER, nullptr, RESOURCE_ID_MAX, IMAGE_REANIM_ZOMBIE_DANCER_INNERARM_HAND_ID },
		{ ZOMBIE_LADDER, "Zombie_ladder_outerarm_upper", IMAGE_REANIM_ZOMBIE_LADDER_OUTERARM_UPPER2_ID, IMAGE_REANIM_ZOMBIE_OUTERARM_HAND_ID },
		{ ZOMBIE_YETI, "Zombie_yeti_outerarm_upper", IMAGE_REANIM_ZOMBIE_YETI_OUTERARM_UPPER2_ID, IMAGE_REANIM_ZOMBIE_YETI_OUTERARM_HAND_ID }
	};
	const ArmImages aDefault = { ZOMBIE_NORMAL, "Zombie_outerarm_upper", IMAGE_REANIM_ZOMBIE_OUTERARM_UPPER2_ID, RESOURCE_ID_MAX };
	const ArmImages* anArm = &aDefault;
	for (const ArmImages& aVariant : aVariants)
	{
		if (aVariant.mType == mZombieType)
		{
			anArm = &aVariant;
			break;
		}
	}

	const char* aHandTrack = "Zombie_outerarm_lower";
	switch (mZombieType)
	{
	case ZOMBIE_FOOTBALL:
		ReanimShowPrefix("Zombie_football_leftarm_lower", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("Zombie_football_leftarm_hand", RENDER_GROUP_HIDDEN);
		aHandTrack = "zombie_football_leftarm_hand";
		break;
	case ZOMBIE_NEWSPAPER:
		ReanimShowTrack("Zombie_paper_hands");
		ReanimShowTrack("Zombie_paper_leftarm_lower");
		aHandTrack = "Zombie_paper_leftarm_lower";
		break;
	case ZOMBIE_POLEVAULTER:
		ReanimShowTrack("Zombie_polevaulter_outerarm_lower");
		ReanimShowTrack("Zombie_outerarm_hand");
		aHandTrack = "Zombie_polevaulter_outerarm_lower";
		break;
	default:
		ReanimShowPrefix("Zombie_outerarm_lower", RENDER_GROUP_HIDDEN);
		ReanimShowPrefix("Zombie_outerarm_hand", RENDER_GROUP_HIDDEN);
		if (mZombieType == ZOMBIE_LADDER || mZombieType == ZOMBIE_YETI)
			aHandTrack = "Zombie_outerarm_hand";
		else if (mZombieType == ZOMBIE_JACK_IN_THE_BOX)
			aHandTrack = "Zombie_jackbox_outerarm_lower";
		break;
	}

	ZombieDrawPosition aDrawPos;
	GetDrawPos(aDrawPos);
	float aPosX = mPosX + aDrawPos.mImageOffsetX + (IsWalkingBackwards() ? 81.0f : 45.0f);
	float aPosY = mPosY + aDrawPos.mImageOffsetY + aDrawPos.mBodyY + 78.0f;
	Reanimation* aBody = mApp->ReanimationTryToGet(mBodyReanimID);
	if (aBody)
	{
		GetTrackPosition(aHandTrack, aPosX, aPosY);
		if (anArm->mTrack)
			aBody->SetImageOverride(anArm->mTrack, GetImageById(anArm->mUpper));
		if (mZombieType == ZOMBIE_POGO)
		{
			aBody->SetImageOverride("Zombie_pogo_stickhands", GetImageById(IMAGE_REANIM_ZOMBIE_POGO_STICKHANDS2_ID));
			aBody->SetImageOverride("Zombie_pogo_stick", GetImageById(IMAGE_REANIM_ZOMBIE_POGO_STICKDAMAGE2_ID));
			aBody->SetImageOverride("Zombie_pogo_stick2", GetImageById(IMAGE_REANIM_ZOMBIE_POGO_STICK2DAMAGE2_ID));
		}
		else if (mZombieType == ZOMBIE_FLAG)
		{
			Reanimation* aHead = mApp->ReanimationTryToGet(mSpecialHeadReanimID);
			if (aHead)
				aHead->SetImageOverride("Zombie_flag", GetImageById(IMAGE_REANIM_ZOMBIE_FLAG3_ID));
		}
	}

	if (mInPool || (theDamageFlags & (1u << DAMAGE_DOESNT_LEAVE_BODY)))
		return;
	const ParticleEffect anEffect = mZombiePhase == PHASE_ZOMBIE_MOWERED ? PARTICLE_MOWERED_ZOMBIE_ARM : PARTICLE_ZOMBIE_ARM;
	TodParticleSystem* aParticle = mApp->AddTodParticle(aPosX, aPosY, mRenderOrder + 1, anEffect);
	if (aParticle)
	{
		OverrideParticleColor(aParticle);
		OverrideParticleScale(aParticle);
		if (anArm->mHand != RESOURCE_ID_MAX)
			aParticle->OverrideImage(nullptr, GetImageById(anArm->mHand));
	}
}

void Zombie::DrawZombiePart(Sexy::Graphics* g, Sexy::Image* theImage, int theFrame, int theRow, const ZombieDrawPosition& theDrawPos)
{
	using namespace Sexy;
	if (!theImage || theFrame < 0 || theFrame >= theImage->mNumCols || theRow < 0 || theRow >= theImage->mNumRows)
		return;

	const int aWidth = theImage->GetCelWidth();
	const int aHeight = theImage->GetCelHeight();
	int aDrawHeight = aHeight;
	if (theDrawPos.mClipHeight > 0.0f)
		aDrawHeight = (int)(aHeight - theDrawPos.mClipHeight);
	if (aDrawHeight <= 0)
		return;

	float x = theDrawPos.mImageOffsetX;
	float y = theDrawPos.mImageOffsetY + theDrawPos.mBodyY;
	if (mZombiePhase == PHASE_POLEVAULTER_IN_VAULT)
	{
		x -= 120.0f;
		y -= 120.0f;
	}
	if (mZombiePhase == PHASE_DIGGER_TUNNELING)
		y += 50.0f;
	if (mZombieType == ZOMBIE_ZAMBONI)
		y -= 19.0f;

	bool aMirror = false;
	if (!mIsEating && (mZombiePhase == PHASE_DANCER_DANCING_IN || mZombiePhase == PHASE_DANCER_DANCING_LEFT))
	{
		const int aFrame = GetDancerFrame();
		aMirror = (aFrame >= 12 && aFrame <= 14) || (aFrame >= 18 && aFrame <= 20);
		if (aMirror)
			x = 30.0f - x;
	}

	const Rect aSource(theFrame * aWidth, theRow * aHeight, aWidth, aDrawHeight);
	const Rect aDest((int)x, (int)y, aWidth, aDrawHeight);
	const int anAlpha = mZombieFade < 0 || mZombieFade >= 10 ? 255 : mZombieFade * 255 / 10;
	const bool aBurned = mZombiePhase == PHASE_ZOMBIE_BURNED;
	const bool aCold = mChilledCounter > 0 || mIceTrapCounter > 0;
	aMirror = aMirror || mMindControlled;

	GraphicsAutoState aState(g);
	g->SetColorizeImages(true);
	if (aBurned)
		g->SetColor(Color(0, 0, 0, anAlpha));
	else if (mMindControlled)
		g->SetColor(Color(128, 0, 192, anAlpha));
	else if (aCold)
		g->SetColor(Color(75, 75, 255, anAlpha));
	else
		g->SetColor(Color(255, 255, 255, anAlpha));
	g->DrawImageMirror(theImage, aDest, aSource, aMirror);

	if (!aBurned && (mMindControlled || aCold))
	{
		g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
		g->DrawImageMirror(theImage, aDest, aSource, aMirror);
	}
	if (mJustGotShotCounter > 0)
	{
		const int aGray = mJustGotShotCounter * 10;
		g->SetDrawMode(Graphics::DRAWMODE_ADDITIVE);
		g->SetColor(Color(aGray, aGray, aGray, 255));
		g->DrawImageMirror(theImage, aDest, aSource, aMirror);
	}
}
