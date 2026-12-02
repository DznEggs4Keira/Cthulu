// Copyright Cthulu. All Rights Reserved.

#include "Fish/FishSteering.h"

FVector FishSteering::ShrinkExtent(const FVector& Extent, float Margin)
{
	// ComponentMax clamps each axis separately, so a thin tank whose depth is smaller
	// than the margin collapses to a flat plane on that axis instead of going negative.
	return (Extent - FVector(Margin)).ComponentMax(FVector::ZeroVector);
}

FVector FishSteering::RandomPointInBox(const FVector& Extent, float Margin, FRandomStream& Stream)
{
	const FVector Inner = ShrinkExtent(Extent, Margin);

	return FVector(
		Stream.FRandRange(-Inner.X, Inner.X),
		Stream.FRandRange(-Inner.Y, Inner.Y),
		Stream.FRandRange(-Inner.Z, Inner.Z));
}
