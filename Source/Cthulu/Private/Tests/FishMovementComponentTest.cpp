// Copyright Cthulu. All Rights Reserved.

#include "Fish/FishMovementComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishMovementComponentContractTest,
	"Cthulu.Fish.Movement.HonoursDesignDecisions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/**
 * The swimming behaviour itself is tested in FishSteeringTest (the maths). This locks in
 * how the component is set up — checked on its Class Default Object, so no level needed.
 */
bool FFishMovementComponentContractTest::RunTest(const FString& Parameters)
{
	const UFishMovementComponent* const Cdo = GetDefault<UFishMovementComponent>();

	TestTrue(TEXT("The movement component must be able to tick — it moves the fish every frame"),
		Cdo->PrimaryComponentTick.bCanEverTick);

	TestFalse(TEXT("Must NOT be Abstract: AFish creates it with CreateDefaultSubobject, which needs a concrete class"),
		UFishMovementComponent::StaticClass()->HasAnyClassFlags(CLASS_Abstract));

	TestEqual(TEXT("A fish starts out resting (with a random delay), not swimming in sync"),
		Cdo->GetSwimState(), EFishSwimState::Resting);

	TestTrue(TEXT("Facing needs a dead zone above zero, or fish swimming vertically would flicker"),
		Cdo->GetFacingThreshold() > 0.0f);

	TestTrue(TEXT("Turn duration can't be negative"), Cdo->GetTurnDuration() >= 0.0f);

	TestTrue(TEXT("Fish art is drawn facing right by default (the project's texture convention)"),
		Cdo->GetTextureFacesRight());

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
