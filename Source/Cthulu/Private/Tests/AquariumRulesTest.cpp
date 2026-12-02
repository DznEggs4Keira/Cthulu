// Copyright Cthulu. All Rights Reserved.

#include "Fish/AquariumRules.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FAquariumRulesCapacityTest,
	"Cthulu.Fish.AquariumRules.NumFishThatFit",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/**
 * A "table-driven" test: each row is one situation and the answer we expect. Adding a
 * new edge case is one more line, and the failure message says which row broke.
 */
bool FAquariumRulesCapacityTest::RunTest(const FString& Parameters)
{
	struct FCase
	{
		const TCHAR* Name;
		int32 Current;
		int32 Capacity;
		int32 Requested;
		int32 Expected;
	};

	const FCase Cases[] =
	{
		{ TEXT("Empty tank, plenty of room"),          0, 10,  3, 3 },
		{ TEXT("Only part of the request fits"),       8, 10,  5, 2 },
		{ TEXT("Exactly full"),                       10, 10,  1, 0 },
		{ TEXT("Over-full (capacity lowered) -> 0"),  12, 10,  1, 0 },
		{ TEXT("Asking for nothing"),                  0, 10,  0, 0 },
		{ TEXT("Negative request is treated as 0"),    0, 10, -4, 0 },
		{ TEXT("Fills to the last slot"),              9, 10,  1, 1 },
	};

	for (const FCase& Case : Cases)
	{
		TestEqual(Case.Name,
			AquariumRules::NumFishThatFit(Case.Current, Case.Capacity, Case.Requested),
			Case.Expected);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
