// Copyright Cthulu. All Rights Reserved.

#include "Fish/Aquarium.h"
#include "Components/BoxComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAquariumContractTest,
	"Cthulu.Fish.Aquarium.HonoursDesignDecisions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/**
 * Locks in AAquarium's setup decisions by inspecting its Class Default Object
 * (see FishTest.cpp for what a CDO is). The spawning maths itself is tested through
 * AquariumRules and FishSteering, which need no level at all.
 */
bool FAquariumContractTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("AAquarium must stay Abstract: levels place the BP_Aquarium child"),
		AAquarium::StaticClass()->HasAnyClassFlags(CLASS_Abstract));

	const AAquarium* const Cdo = GetDefault<AAquarium>();
	const UBoxComponent* const Water = Cdo->GetWaterVolume();
	if (!TestNotNull(TEXT("AAquarium must create a WaterVolume box"), Water))
	{
		return true;
	}

	TestTrue(TEXT("The water volume is the root, so the tank mesh is built around it"),
		Cdo->GetRootComponent() == Water);

	TestEqual(TEXT("The water volume must have no collision, or it would swallow clicks meant for fish"),
		Water->GetCollisionEnabled(), ECollisionEnabled::NoCollision);

	TestTrue(TEXT("A new aquarium has a usable box size"),
		Water->GetUnscaledBoxExtent().GetMin() > 0.0f);

	TestEqual(TEXT("New tanks default to the Main tank"), Cdo->GetTankType(), ETankType::Main);

	TestEqual(TEXT("The template holds no fish"), Cdo->GetFishCount(), 0);

	TestTrue(TEXT("An empty tank has room"), Cdo->HasRoom());

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
