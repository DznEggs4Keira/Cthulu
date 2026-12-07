// Copyright Cthulu. All Rights Reserved.

#include "Fish/FishSpeciesRow.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"

#if WITH_DEV_AUTOMATION_TESTS

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSpeciesRowIsTableRowTest,
	"Cthulu.Fish.SpeciesRow.IsADataTableRow",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFishSpeciesRowIsTableRowTest::RunTest(const FString& Parameters)
{
	// StaticStruct() is the reflection description of a USTRUCT — the struct version of
	// StaticClass(). If it stopped deriving from FTableRowBase, the editor would no longer
	// offer it when creating a Data Table.
	TestTrue(TEXT("FFishSpeciesRow must derive from FTableRowBase to be usable as a Data Table row"),
		FFishSpeciesRow::StaticStruct()->IsChildOf(FTableRowBase::StaticStruct()));

	return true;
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSpeciesRowProblemsTest,
	"Cthulu.Fish.SpeciesRow.ReportsProblems",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFishSpeciesRowProblemsTest::RunTest(const FString& Parameters)
{
	// A brand-new empty row: no name, no mesh. Both must be reported.
	const FFishSpeciesRow Empty;
	TestEqual(TEXT("An empty row reports a missing name and that it would be invisible"), Empty.GetProblems().Num(), 2);

	// The normal case: a 2D fish with only a texture (BP_Fish supplies the plane mesh).
	FFishSpeciesRow TextureOnly;
	TextureOnly.DisplayName = FText::FromString(TEXT("Test Guppy"));
	TextureOnly.InfoPortrait = NewObject<UTexture2D>(GetTransientPackage());
	TestEqual(TEXT("A 2D fish with just a portrait texture and no mesh is valid"), TextureOnly.GetProblems().Num(), 0);

	// A filled-in row. NewObject in the "transient package" makes a throwaway in-memory
	// mesh: never saved, cleaned up by the garbage collector. It has no geometry, but
	// the row only cares that one is set.
	FFishSpeciesRow Good;
	Good.DisplayName = FText::FromString(TEXT("Test Goldfish"));
	Good.Mesh = NewObject<UStaticMesh>(GetTransientPackage());
	TestEqual(TEXT("A filled-in row has no problems"), Good.GetProblems().Num(), 0);

	FFishSpeciesRow ZeroScale = Good;
	ZeroScale.MeshScale = 0.0f;
	TestEqual(TEXT("A zero scale (e.g. from a CSV import) is reported"), ZeroScale.GetProblems().Num(), 1);

	FFishSpeciesRow BlankName = Good;
	BlankName.DisplayName = FText::FromString(TEXT("   "));
	TestEqual(TEXT("A name of only spaces counts as empty"), BlankName.GetProblems().Num(), 1);

	// Swimming columns. Each broken value must be caught, because a fish with zero speed
	// or zero acceleration would spawn and then sit frozen forever with no clue why.
	FFishSpeciesRow NoSpeed = Good;
	NoSpeed.SwimSpeed = 0.0f;
	TestEqual(TEXT("Zero SwimSpeed is reported"), NoSpeed.GetProblems().Num(), 1);

	FFishSpeciesRow NoAcceleration = Good;
	NoAcceleration.Acceleration = -5.0f;
	TestEqual(TEXT("Negative Acceleration is reported"), NoAcceleration.GetProblems().Num(), 1);

	FFishSpeciesRow BackwardsRest = Good;
	BackwardsRest.MinRestTime = 3.0f;
	BackwardsRest.MaxRestTime = 1.0f;
	TestEqual(TEXT("MinRestTime above MaxRestTime is reported"), BackwardsRest.GetProblems().Num(), 1);

	FFishSpeciesRow FixedRest = Good;
	FixedRest.MinRestTime = 1.0f;
	FixedRest.MaxRestTime = 1.0f;
	TestEqual(TEXT("Equal Min and Max rest time (always the same pause) is fine"), FixedRest.GetProblems().Num(), 0);

	FFishSpeciesRow NoRest = Good;
	NoRest.MinRestTime = 0.0f;
	NoRest.MaxRestTime = 0.0f;
	TestEqual(TEXT("Zero rest (a fish that never stops) is fine"), NoRest.GetProblems().Num(), 0);

	return true;
}

// ---------------------------------------------------------------------------------------
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishSpeciesRowSwimTextureTest,
	"Cthulu.Fish.SpeciesRow.SwimTextureFallsBackToPortrait",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFishSpeciesRowSwimTextureTest::RunTest(const FString& Parameters)
{
	UTexture2D* const Portrait = NewObject<UTexture2D>(GetTransientPackage());
	UTexture2D* const Swim = NewObject<UTexture2D>(GetTransientPackage());

	FFishSpeciesRow Row;
	TestNull(TEXT("No textures at all -> no swim texture"), Row.GetSwimTexture());

	Row.InfoPortrait = Portrait;
	TestTrue(TEXT("Only a portrait -> the portrait is used in the tank too"), Row.GetSwimTexture() == Portrait);

	Row.SwimTexture = Swim;
	TestTrue(TEXT("A SwimTexture, when set, wins over the portrait"), Row.GetSwimTexture() == Swim);

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
