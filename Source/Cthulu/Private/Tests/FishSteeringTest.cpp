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

// =======================================================================================
// Steering (slice 2). These simulate a fish frame by frame at 60 fps, the same way the
// movement component does, and check a promise on every single frame.
// =======================================================================================

namespace
{
	constexpr float Frame = 1.0f / 60.0f;

	FishSteering::FSteeringParams TestParams()
	{
		FishSteering::FSteeringParams Params;
		Params.MaxSpeed = 30.0f;
		Params.Acceleration = 60.0f;
		return Params;
	}
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSteeringArrivesTest,
	"Cthulu.Fish.Steering.ArrivesAndStopsOnTarget",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFishSteeringArrivesTest::RunTest(const FString& Parameters)
{
	const FVector Target(200.0f, 50.0f, -30.0f);
	FishSteering::FSteeringState State; // At the origin, standing still.

	// 200-odd cm at 30 cm/s is ~7 s of cruising plus easing. 20 s is a generous limit:
	// if it hasn't arrived by then, it never will.
	int32 Frames = 0;
	while (!FishSteering::HasArrived(State, Target) && Frames < 20 * 60)
	{
		State = FishSteering::Step(State, Target, TestParams(), Frame);
		++Frames;
	}

	TestTrue(TEXT("The fish reaches its target within 20 seconds"), FishSteering::HasArrived(State, Target));
	TestEqual(TEXT("It ends exactly on the target"), State.Position, Target);
	TestEqual(TEXT("It ends standing still"), State.Velocity, FVector::ZeroVector);

	// And stays put: stepping an arrived fish changes nothing.
	const FishSteering::FSteeringState After = FishSteering::Step(State, Target, TestParams(), Frame);
	TestEqual(TEXT("An arrived fish stays on its target"), After.Position, Target);

	return true;
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSteeringLimitsTest,
	"Cthulu.Fish.Steering.RespectsSpeedAndAcceleration",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/**
 * Starts the fish already moving fast in the WRONG direction, so it has to brake, turn and
 * come back — the hardest case for both limits.
 */
bool FFishSteeringLimitsTest::RunTest(const FString& Parameters)
{
	const FishSteering::FSteeringParams Params = TestParams();
	const FVector Target(150.0f, 0.0f, 0.0f);

	FishSteering::FSteeringState State;
	State.Velocity = FVector(-25.0f, 20.0f, 0.0f); // Speed 32 > MaxSpeed, pointing away.

	// A whisker of tolerance for floating-point rounding.
	const float Tolerance = 0.001f;

	for (int32 i = 0; i < 30 * 60 && !FishSteering::HasArrived(State, Target); ++i)
	{
		const FishSteering::FSteeringState Next = FishSteering::Step(State, Target, Params, Frame);

		if (Next.Velocity.Size() > Params.MaxSpeed + Tolerance)
		{
			AddError(FString::Printf(TEXT("Frame %d: speed %.3f is over MaxSpeed %.1f"), i, Next.Velocity.Size(), Params.MaxSpeed));
			break;
		}

		// The arrival frame snaps velocity to zero on purpose (that's a stop, not a
		// steer), so the acceleration limit is checked on every other frame. The first
		// frame is skipped too, since the starting speed was deliberately over the limit.
		const bool bArrivalFrame = FishSteering::HasArrived(Next, Target);
		const float Change = (Next.Velocity - State.Velocity).Size();
		if (i > 0 && !bArrivalFrame && Change > Params.Acceleration * Frame + Tolerance)
		{
			AddError(FString::Printf(TEXT("Frame %d: velocity changed by %.3f, limit is %.3f"), i, Change, Params.Acceleration * Frame));
			break;
		}

		State = Next;
	}

	TestTrue(TEXT("Even after starting the wrong way, the fish gets there"), FishSteering::HasArrived(State, Target));
	return true;
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSteeringNoOvershootTest,
	"Cthulu.Fish.Steering.NeverOvershoots",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFishSteeringNoOvershootTest::RunTest(const FString& Parameters)
{
	// A straight line along X: "overshoot" simply means X ever goes past the target's X.
	const FVector Target(100.0f, 0.0f, 0.0f);

	// Normal frames, and one horrible frame rate (a 0.5 s hitch per frame) — the guard in
	// Step has to catch the case where one frame's movement would jump past the target.
	for (const float Dt : { Frame, 0.5f })
	{
		FishSteering::FSteeringState State;
		for (int32 i = 0; i < 2000 && !FishSteering::HasArrived(State, Target); ++i)
		{
			State = FishSteering::Step(State, Target, TestParams(), Dt);
			if (State.Position.X > Target.X)
			{
				AddError(FString::Printf(TEXT("dt=%.3f, frame %d: X=%.4f went past the target"), Dt, i, State.Position.X));
				break;
			}
		}
		TestTrue(FString::Printf(TEXT("dt=%.3f: arrives"), Dt), FishSteering::HasArrived(State, Target));
	}

	return true;
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSteeringBadInputTest,
	"Cthulu.Fish.Steering.BadInputDoesNothing",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFishSteeringBadInputTest::RunTest(const FString& Parameters)
{
	FishSteering::FSteeringState State;
	State.Position = FVector(10.0f, 0.0f, 0.0f);
	State.Velocity = FVector(5.0f, 0.0f, 0.0f);
	const FVector Target(100.0f, 0.0f, 0.0f);

	// A paused game can tick with dt = 0; a broken species row could have zero speed.
	// Neither may teleport the fish or divide by zero.
	TestEqual(TEXT("Zero DeltaTime: no movement"),
		FishSteering::Step(State, Target, TestParams(), 0.0f).Position, State.Position);

	FishSteering::FSteeringParams Frozen = TestParams();
	Frozen.MaxSpeed = 0.0f;
	TestEqual(TEXT("Zero MaxSpeed: no movement"),
		FishSteering::Step(State, Target, Frozen, Frame).Position, State.Position);

	return true;
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSteeringStaysInTankTest,
	"Cthulu.Fish.Steering.NeverLeavesTheTank",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/**
 * The whole wander loop, exactly as the component runs it: random target → Step →
 * KeepInBox, many times over, with a snappy fish (high speed, low acceleration = wide
 * turns) in a thin tank — the setup most likely to swing into the glass.
 */
bool FFishSteeringStaysInTankTest::RunTest(const FString& Parameters)
{
	const FVector Extent(30.0f, 120.0f, 50.0f);
	const float Margin = 10.0f;
	const FVector Inner = FishSteering::ShrinkExtent(Extent, Margin);

	FishSteering::FSteeringParams Wild;
	Wild.MaxSpeed = 150.0f;
	Wild.Acceleration = 40.0f;

	FRandomStream Stream(2026);
	FishSteering::FSteeringState State;
	FVector Target = FishSteering::RandomPointInBox(Extent, Margin, Stream);
	int32 Arrivals = 0;

	for (int32 i = 0; i < 60 * 60 * 5; ++i) // Five simulated minutes.
	{
		State = FishSteering::Step(State, Target, Wild, Frame);
		State = FishSteering::KeepInBox(State, Extent, Margin);

		const FVector& P = State.Position;
		if (FMath::Abs(P.X) > Inner.X || FMath::Abs(P.Y) > Inner.Y || FMath::Abs(P.Z) > Inner.Z)
		{
			AddError(FString::Printf(TEXT("Frame %d: fish at %s is outside the tank"), i, *P.ToString()));
			break;
		}

		if (FishSteering::HasArrived(State, Target))
		{
			++Arrivals;
			Target = FishSteering::RandomPointInBox(Extent, Margin, Stream);
		}
	}

	// Guards against a test that "passes" because the fish was stuck the whole time.
	TestTrue(FString::Printf(TEXT("The fish actually swam around (reached %d targets)"), Arrivals), Arrivals > 10);
	return true;
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSteeringKeepInBoxTest,
	"Cthulu.Fish.Steering.KeepInBoxStopsOutwardMotionOnly",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFishSteeringKeepInBoxTest::RunTest(const FString& Parameters)
{
	// Inner box is 90 x 40 x 40. The fish has poked through the +Y wall while moving
	// outward (+Y) and also sliding along it (+X).
	FishSteering::FSteeringState State;
	State.Position = FVector(10.0f, 55.0f, 0.0f);
	State.Velocity = FVector(20.0f, 15.0f, 0.0f);

	const FishSteering::FSteeringState Result = FishSteering::KeepInBox(State, FVector(100.0f, 50.0f, 50.0f), 10.0f);

	TestEqual(TEXT("Pushed back onto the wall"), Result.Position, FVector(10.0f, 40.0f, 0.0f));
	TestEqual(TEXT("Outward velocity removed, sliding velocity kept"), Result.Velocity, FVector(20.0f, 0.0f, 0.0f));

	// Moving back INTO the tank while touching the wall must not be blocked.
	State.Velocity = FVector(0.0f, -15.0f, 0.0f);
	TestEqual(TEXT("Inward velocity is kept"),
		FishSteering::KeepInBox(State, FVector(100.0f, 50.0f, 50.0f), 10.0f).Velocity, FVector(0.0f, -15.0f, 0.0f));

	// Inside the tank: untouched.
	FishSteering::FSteeringState Inside;
	Inside.Position = FVector(5.0f, 5.0f, 5.0f);
	Inside.Velocity = FVector(1.0f, 2.0f, 3.0f);
	const FishSteering::FSteeringState Same = FishSteering::KeepInBox(Inside, FVector(100.0f, 50.0f, 50.0f), 10.0f);
	TestEqual(TEXT("Inside: position unchanged"), Same.Position, Inside.Position);
	TestEqual(TEXT("Inside: velocity unchanged"), Same.Velocity, Inside.Velocity);

	return true;
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSteeringFacingTest,
	"Cthulu.Fish.Steering.FacingHasADeadZone",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFishSteeringFacingTest::RunTest(const FString& Parameters)
{
	const float Threshold = 5.0f;

	TestTrue(TEXT("Clearly moving right -> face right"), FishSteering::UpdateFacing(false, 10.0f, Threshold));
	TestFalse(TEXT("Clearly moving left -> face left"), FishSteering::UpdateFacing(true, -10.0f, Threshold));

	// The point of the dead zone: tiny sideways wobbles never flip the card.
	TestTrue(TEXT("Slight left drift keeps facing right"), FishSteering::UpdateFacing(true, -4.0f, Threshold));
	TestFalse(TEXT("Slight right drift keeps facing left"), FishSteering::UpdateFacing(false, 4.0f, Threshold));
	TestTrue(TEXT("Standing still keeps the current facing"), FishSteering::UpdateFacing(true, 0.0f, Threshold));

	// Wobbling around zero, frame after frame, must produce zero flips.
	bool bFacing = true;
	int32 Flips = 0;
	for (int32 i = 0; i < 100; ++i)
	{
		const float Wobble = (i % 2 == 0) ? 3.0f : -3.0f;
		const bool bNext = FishSteering::UpdateFacing(bFacing, Wobble, Threshold);
		Flips += (bNext != bFacing) ? 1 : 0;
		bFacing = bNext;
	}
	TestEqual(TEXT("Wobbling inside the dead zone never flips"), Flips, 0);

	return true;
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSteeringScreenDirectionTest,
	"Cthulu.Fish.Steering.FishFaceTheWayTheySwim",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/**
 * The end-to-end promise of facing, as the player sees it: a fish drawn facing right
 * shows as drawn while swimming right, and turned half round while swimming left.
 * This would have caught the "coin flip" bug, where "sideways" was assumed to be the tank Y axis.
 */
bool FFishSteeringScreenDirectionTest::RunTest(const FString& Parameters)
{
	// "Right" comes from the card, not from a fixed tank axis. Case 1 is how MMain's main
	// tank is actually set up: the card's right edge points along the tank's +X.
	const FVector CardRightAlongX(1.0f, 0.0f, 0.0f);
	TestEqual(TEXT("Card right = tank +X: moving +X is moving right"),
		FishSteering::RightwardSpeed(FVector(10.0f, 0.0f, 0.0f), CardRightAlongX), 10.0f);
	TestEqual(TEXT("Card right = tank +X: moving toward the camera (Y) is not sideways"),
		FishSteering::RightwardSpeed(FVector(0.0f, 25.0f, 0.0f), CardRightAlongX), 0.0f);

	// Case 2: a tank rotated another way. Same rule, different axis, no code change.
	const FVector CardRightAlongMinusY(0.0f, -1.0f, 0.0f);
	TestEqual(TEXT("Card right = tank -Y: moving -Y is moving right"),
		FishSteering::RightwardSpeed(FVector(0.0f, -10.0f, 0.0f), CardRightAlongMinusY), 10.0f);
	TestEqual(TEXT("Vertical movement is never sideways"),
		FishSteering::RightwardSpeed(FVector(0.0f, 0.0f, 30.0f), CardRightAlongMinusY), 0.0f);

	// Only the card's direction matters, not its length (a scaled card must not change speeds).
	TestEqual(TEXT("A non-unit CardRight is normalised"),
		FishSteering::RightwardSpeed(FVector(10.0f, 0.0f, 0.0f), FVector(3.0f, 0.0f, 0.0f)), 10.0f);

	TestEqual(TEXT("Drawn facing right, facing right -> shown as drawn"), FishSteering::CardYaw(true, true), 0.0f);
	TestEqual(TEXT("Drawn facing right, facing left -> half a turn"), FishSteering::CardYaw(false, true), 180.0f);
	TestEqual(TEXT("Drawn facing left, facing left -> shown as drawn"), FishSteering::CardYaw(false, false), 0.0f);
	TestEqual(TEXT("Drawn facing left, facing right -> half a turn"), FishSteering::CardYaw(true, false), 180.0f);

	// The whole chain, in MMain's setup: swim right along tank +X, starting turned the wrong way.
	const bool bFacingRight = FishSteering::UpdateFacing(false, FishSteering::RightwardSpeed(FVector(30.0f, 0.0f, 0.0f), CardRightAlongX), 5.0f);
	TestEqual(TEXT("A right-drawn fish swimming right ends up shown as drawn"), FishSteering::CardYaw(bFacingRight, true), 0.0f);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
