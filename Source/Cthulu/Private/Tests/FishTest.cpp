// Copyright Cthulu. All Rights Reserved.

#include "Fish/Fish.h"
#include "Fish/FishMovementComponent.h"
#include "Materials/Material.h"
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

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFishOverlayWarningTest,
	"Cthulu.Fish.Fish.WarnsAboutOverlayMaterial",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

/**
 * The "smoke alarm" test for AFish::FindLookProblems: build a bare mesh, light the match
 * (put an overlay on it ourselves), check the alarm goes off. It never looks at BP_Fish;
 * the real BP_Fish gets checked by the same function every time a fish spawns.
 */
bool FFishOverlayWarningTest::RunTest(const FString& Parameters)
{
	// 1. The fake situation: a bare mesh component, no actor, no level.
	//    NewObject creates a UObject that isn't spawned into a world.
	UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>();

	// 2. Clean mesh -> the alarm must stay quiet. *Body turns the pointer into the
	//    object itself, because FindLookProblems takes a reference.
	TArray<FString> Problems = AFish::FindLookProblems(*Body);
	TestEqual(TEXT("A mesh with no overlay has no problems"), Problems.Num(), 0);

	// 3. Light the match: put an overlay on it ourselves.
	UMaterialInterface* Overlay = UMaterial::GetDefaultMaterial(MD_Surface);
	Body->SetOverlayMaterial(Overlay);

	// 4. The alarm must go off.
	Problems = AFish::FindLookProblems(*Body);
	TestEqual(TEXT("An overlay is reported as exactly one problem"), Problems.Num(), 1);

	// Only look inside the list if there's something in it. Problems[0] on an empty
	// array would crash the test run instead of just failing.
	if (!Problems.IsEmpty())
	{
		TestTrue(TEXT("The message names the overlay material, so you know what to clear"),
			Problems[0].Contains(Overlay->GetName()));
	}

	// 5. The newer per-slot overlay (UE 5.5+) must be caught too. A fresh mesh, so the
	//    whole-mesh overlay above doesn't muddle the count. Assigning the array directly
	//    is fine here because this component is never rendered.
	UStaticMeshComponent* SlotBody = NewObject<UStaticMeshComponent>();
	SlotBody->MaterialSlotsOverlayMaterial = { Overlay };
	Problems = AFish::FindLookProblems(*SlotBody);
	TestEqual(TEXT("A per-slot overlay is reported as exactly one problem"), Problems.Num(), 1);
	if (!Problems.IsEmpty())
	{
		TestTrue(TEXT("The per-slot message says which slot"), Problems[0].Contains(TEXT("slot 0")));
	}

	// 6. C++ itself must never set an overlay: the fish everyone is copied from is clean.
	const UStaticMeshComponent* const CdoMesh = GetDefault<AFish>()->GetMesh();
	if (TestNotNull(TEXT("AFish must create a Mesh component"), CdoMesh))
	{
		TestEqual(TEXT("AFish's own mesh has no overlay"), AFish::FindLookProblems(*CdoMesh).Num(), 0);
	}

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
