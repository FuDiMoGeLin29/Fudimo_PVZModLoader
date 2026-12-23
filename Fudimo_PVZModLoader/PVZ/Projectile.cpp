#include "Projectile.h"
#include <stdint.h>

ProjectileDefinition* gProjectileDefinition = (ProjectileDefinition*)0x69F1C0;

void Projectile::Die()
{
	uintptr_t func = 0x46EB20;

	_asm
	{
		mov eax, this;
		call func;
	}
}

void Projectile::DoImpact(Zombie* theZombie)
{
	uintptr_t func = 0x46E000;

	_asm
	{
		mov eax, theZombie;
		mov ecx, this;
		call func;
	}
}

ProjectileDefinition& Projectile::GetProjectileDef()
{
	return (*(ProjectileDefinition**)0x46D3AB)[mProjectileType];
}

Sexy::Rect Projectile::GetProjectileRect()
{
	uintptr_t func = 0x46EBC0;
	Sexy::Rect result;
	Sexy::Rect* pResult = &result;
	_asm
	{
		mov ecx, pResult;
		mov esi, this;
		call func;
	}
	return result;
}

Plant* Projectile::FindCollisionTargetPlant()
{
	uintptr_t func = 0x46CAA0;
	Plant* result;
	_asm
	{
		push this;
		call func;
		mov result, eax;
	}
	return result;
}

void Projectile::ConvertToFireball(int theGridX)
{
	uintptr_t func = 0x46ECB0;

	_asm
	{
		mov eax, theGridX;
		mov ecx, this;
		call func;
	}
}

void Projectile::ProjectileInitialize(int theX, int theY, int theRenderOrder, int theRow, ProjectileType theProjectileType)
{
	uintptr_t func = 0x46C730;
	_asm
	{
		mov eax, theRow
		push theProjectileType
		push theRenderOrder
		push theY
		push theX
		push this
		call func
	}
}

bool Projectile::PeaAboutToHitTorchwood()
{
	uintptr_t func = 0x46CC30;
	bool result;
	_asm
	{
		mov edi, this
		call func
		mov result, al
	}
	return result;
}

Zombie* Projectile::FindCollisionTarget()
{
	uintptr_t func = 0x46CD40;
	Zombie* result;
	_asm
	{
		push this
		call func
		mov result, eax
	}
	return result;
}

void Projectile::CheckForCollision()
{
	uintptr_t func = 0x46CE80;
	_asm
	{
		push this
		call func
	}
}

bool Projectile::CantHitHighGround()
{
	uintptr_t func = 0x46D090;
	bool result;
	_asm
	{
		mov ecx, this
		call func
		mov result, al
	}
	return result;
}

void Projectile::CheckForHighGround()
{
	uintptr_t func = 0x46D0D0;
	_asm
	{
		mov esi, this
		call func
	}
}

bool Projectile::IsSplashDamage(Zombie* theZombie)
{
	uintptr_t func = 0x46D1F0;
	bool result;
	_asm
	{
		mov ecx, theZombie
		mov eax, this
		call func
		mov result, al
	}
	return result;
}

unsigned int Projectile::GetDamageFlags(Zombie* theZombie)
{
	uintptr_t func = 0x46D230;
	unsigned int result;
	_asm
	{
		mov eax, theZombie
		mov edi, this
		call func
		mov result, eax
	}
	return result;
}

bool Projectile::IsZombieHitBySplash(Zombie* theZombie)
{
	uintptr_t func = 0x46D2B0;
	bool result;
	_asm
	{
		mov eax, theZombie
		push this
		call func
		mov result, al
	}
	return result;
}

void Projectile::DoSplashDamage(Zombie* theZombie)
{
	uintptr_t func = 0x46D390;
	_asm
	{
		mov eax, this
		push theZombie
		call func
	}
}

void Projectile::UpdateLobMotion()
{
	uintptr_t func = 0x46D490;
	_asm
	{
		push this
		call func
	}
}

void Projectile::UpdateNormalMotion()
{
	uintptr_t func = 0x46D890;
	_asm
	{
		push this
		call func
	}
}

void Projectile::UpdateMotion()
{
	uintptr_t func = 0x46DC70;
	_asm
	{
		mov esi, this
		call func
	}
}

void Projectile::PlayImpactSound(Zombie* theZombie)
{
	uintptr_t func = 0x46DD30;
	_asm
	{
		mov eax, this
		push theZombie
		call func
	}
}

void Projectile::Update()
{
	uintptr_t func = 0x46E460;
	_asm
	{
		mov eax, this
		call func
	}
}

void Projectile::Draw(Sexy::Graphics* g)
{
	uintptr_t func = 0x46E540;
	_asm
	{
		push g
		push this
		call func
	}
}

void Projectile::DrawShadow(Sexy::Graphics* g)
{
	uintptr_t func = 0x46E8C0;
	_asm
	{
		mov esi, this
		push g
		call func
	}
}

void Projectile::ConvertToPea(int theGridX)
{
	uintptr_t func = 0x46EE00;
	_asm
	{
		mov ebx, theGridX
		mov eax, this
		call func
	}
}
