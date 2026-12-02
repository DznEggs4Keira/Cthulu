// Copyright Cthulu. All Rights Reserved.

#include "Fish/AquariumRules.h"

int32 AquariumRules::NumFishThatFit(int32 CurrentCount, int32 Capacity, int32 Requested)
{
	const int32 FreeSlots = Capacity - CurrentCount;
	return FMath::Clamp(FreeSlots, 0, FMath::Max(Requested, 0));
}
