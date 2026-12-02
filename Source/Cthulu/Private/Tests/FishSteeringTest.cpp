// Copyright Cthulu. All Rights Reserved.

#include "Fish/FishSteering.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSteeringShrinkExtentTest,
	"Cthulu.Fish.Steering.ShrinkExtentNeverGoesNegative",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFishSteeringShrinkExtentTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("Margin is taken off every axis"),
		FishSteering::ShrinkExtent(FVector(100, 50, 30), 10.0f), FVector(90, 40, 20));

	TestEqual(TEXT("Zero margin changes nothing"),
		FishSteering::ShrinkExtent(FVector(100, 50, 30), 0.0f), FVector(100, 50, 30));

	// A margin bigger than one axis must flatten that axis, not flip it inside out.
	TestEqual(TEXT("An axis smaller than the margin clamps to zero"),
		FishSteering::ShrinkExtent(FVector(100, 5, 30), 10.0f), FVector(90, 0, 20));

	return true;
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSteeringRandomPointInsideTest,
	"Cthulu.Fish.Steering.RandomPointStaysInsideBox",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/**
 * The promise: no fish ever spawns in the glass. One random sample proves nothing, so we
 * take thousands. With a fixed seed the "random" points are identical every run — if this
 * ever fails, it fails the same way every time, which makes it debuggable.
 */
bool FFishSteeringRandomPointInsideTest::RunTest(const FString& Parameters)
{
	const FVector Extent(100.0f, 50.0f, 40.0f);
	const float Margin = 10.0f;
	const FVector Inner = FishSteering::ShrinkExtent(Extent, Margin);

	FRandomStream Stream(1234);
	for (int32 i = 0; i < 5000; ++i)
	{
		const FVector P = FishSteering::RandomPointInBox(Extent, Margin, Stream);
		const bool bInside =
			FMath::Abs(P.X) <= Inner.X &&
			FMath::Abs(P.Y) <= Inner.Y &&
			FMath::Abs(P.Z) <= Inner.Z;

		if (!bInside)
		{
			AddError(FString::Printf(TEXT("Sample %d landed outside the margin: %s"), i, *P.ToString()));
			break; // One clear failure beats 5000 copies of it.
		}
	}

	return true;
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSteeringTinyBoxTest,
	"Cthulu.Fish.Steering.MarginBiggerThanBoxGivesCentre",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFishSteeringTinyBoxTest::RunTest(const FString& Parameters)
{
	// A tank smaller than its own margin has no legal space except the very centre.
	FRandomStream Stream(42);
	TestEqual(TEXT("Every axis collapsed -> always the centre"),
		FishSteering::RandomPointInBox(FVector(5.0f), 10.0f, Stream), FVector::ZeroVector);

	return true;
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSteeringRepeatableTest,
	"Cthulu.Fish.Steering.SameSeedSamePoints",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFishSteeringRepeatableTest::RunTest(const FString& Parameters)
{
	FRandomStream A(777);
	FRandomStream B(777);

	for (int32 i = 0; i < 10; ++i)
	{
		const FVector FromA = FishSteering::RandomPointInBox(FVector(100.0f), 0.0f, A);
		const FVector FromB = FishSteering::RandomPointInBox(FVector(100.0f), 0.0f, B);
		TestEqual(FString::Printf(TEXT("Point %d matches between two streams with the same seed"), i), FromA, FromB);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
