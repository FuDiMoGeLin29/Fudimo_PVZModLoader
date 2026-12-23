#pragma once

class LawnMower;

class LawnMowerHook
{
public:
	static void InitHooks();
	static void Initialize(LawnMower* theLawnMower);
};
