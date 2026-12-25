//////////////////////////////////////////////////////////////////////
// LargeRand.cpp
#include "stdafx.h"
#include "LargeRand.h"
#include <random>

// Local change: the original generator (GS-N 0.99.60T 0x00522860) was seeded with the constant 0x1105, so it gave the same numbers
// after every start, and it was shared by all threads without a lock. The CRT rand() keeps one state per thread and only the main
// thread called srand, so the network and timer threads repeated their numbers too. Each thread now has its own generator, seeded
// from the system.
static std::mt19937 & ThreadRandom()
{
	static thread_local std::mt19937 Random = []()
	{
		std::random_device Device;
		std::seed_seq Seed{ Device(), Device(), Device(), Device(), Device(), Device(), Device(), Device() };
		return std::mt19937(Seed);
	}();

	return Random;
}

DWORD GetLargeRand()
{
	return ThreadRandom()();
}

int ServerRand()
{
	return (int)(ThreadRandom()() >> 17);	// 0..RAND_MAX (32767), as the CRT rand
}


//////////////////////////////////////////////////////////////////////
// iDev.Games - MuOnline S9EP2 IGC9.5 - TRONG.WIN - DAO VAN TRONG     
//////////////////////////////////////////////////////////////////////

