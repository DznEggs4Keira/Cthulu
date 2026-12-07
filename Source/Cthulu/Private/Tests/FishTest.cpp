// Copyright Cthulu. All Rights Reserved.

#include "Fish/Fish.h"
#include "Fish/FishMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishContractTest,
	"Cthulu.Fish.Fish.HonoursDesignDecisions",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/**
 * Locks in the decisions behind AFish's setup, so they can't be undone by accident.
 *
 * GetDefault<AFish>() returns the Class Default Object (CDO): the one template instance
 * Unreal builds from the constructor, which every spawned fish is copied from. It exists
 * even for Abstract classes, so we can inspect "what a fish starts as" without a level.
 */
bool FFishContractTest::RunTest(const FString& Parameters)
{
	TestTrue(TEXT("AFish must stay Abstract: the game spawns the BP_Fish child"),
		AFish::StaticClass()->HasAnyClassFlags(CLASS_Abstract));

	const AFish* const Cdo = GetDefault<AFish>();
	const UStaticMeshComponent* const Mesh = Cdo->GetMesh();
	if (!TestNotNull(TEXT("AFish must create a Mesh component"), Mesh))
	{
		return true;
	}

	TestTrue(TEXT("The mesh must NOT be the root, or spawning would wipe the species' MeshScale"),
		Cdo->GetRootComponent() != Mesh);

	// Root -> Pivot -> Mesh. Turning rotates the Pivot, so the rotation/scale designers
	// put on the Mesh in BP_Fish is never overwritten.
	const USceneComponent* const Pivot = Cdo->GetPivot();
	if (!TestNotNull(TEXT("AFish must create a Pivot component"), Pivot))
	{
		return true;
	}
	TestTrue(TEXT("The pivot must hang off the root"),
		Pivot->GetAttachParent() == Cdo->GetRootComponent());
	TestTrue(TEXT("The mesh must hang off the pivot, so turning the pivot turns the body"),
		Mesh->GetAttachParent() == Pivot);

	TestNotNull(TEXT("Every fish must have a movement component"), Cdo->GetMovement());

	TestEqual(TEXT("Fish must not physically collide (movement is maths, not physics)"),
		Mesh->GetCollisionResponseToChannel(ECC_WorldDynamic), ECR_Ignore);

	TestFalse(TEXT("AFish itself doesn't tick; systems that need it tick as components"),
		Cdo->PrimaryActorTick.bCanEverTick);

	TestEqual(TEXT("A fish with no species reports no species ID"),
		Cdo->GetSpeciesId(), FName(NAME_None));

	TestNull(TEXT("A fish with no species returns no species row"),
		Cdo->GetSpecies());

	TestEqual(TEXT("Default texture parameter name must match the one M_FishSprite is documented to use"),
		Cdo->GetTextureParameterName(), FName(TEXT("FishTexture")));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
