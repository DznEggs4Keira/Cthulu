// Copyright Cthulu. All Rights Reserved.

#include "Game/CthuluGameMode.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FCthuluGameModeContractTest,
	"Cthulu.Game.GameMode.HonoursDesignDecisions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FCthuluGameModeContractTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("ACthuluGameMode must stay Abstract: levels use the BP_GM_Facility child"),
		ACthuluGameMode::StaticClass()->HasAnyClassFlags(CLASS_Abstract));

	TestNull(TEXT("No pawn: the player watches through fixed cameras, there is no body to spawn"),
		GetDefault<ACthuluGameMode>()->DefaultPawnClass.Get());

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
