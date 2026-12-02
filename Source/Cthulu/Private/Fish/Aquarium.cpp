// Copyright Cthulu. All Rights Reserved.

#include "Fish/Aquarium.h"
#include "CthuluLog.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Fish/AquariumRules.h"
#include "Fish/Fish.h"
#include "Fish/FishSpeciesRow.h"
#include "Fish/FishSteering.h"

AAquarium::AAquarium()
{
	PrimaryActorTick.bCanEverTick = false;

	WaterVolume = CreateDefaultSubobject<UBoxComponent>(TEXT("WaterVolume"));
	SetRootComponent(WaterVolume);
	WaterVolume->SetBoxExtent(FVector(100.0f, 50.0f, 50.0f));

	// The water is a logical region, not a solid. With collision on it would swallow
	// cursor clicks meant for the fish inside it.
	WaterVolume->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WaterVolume->SetGenerateOverlapEvents(false);
	WaterVolume->SetCanEverAffectNavigation(false);
	WaterVolume->ShapeColor = FColor(64, 160, 255); // Watery blue outline in the editor.
}

void AAquarium::BeginPlay()
{
	Super::BeginPlay();

	SpawnStream.GenerateNewSeed();

	int32 Requested = 0;
	for (const FFishSpawnEntry& Entry : StartingFish)
	{
		Requested += Entry.Count;
	}

	const int32 WillFit = AquariumRules::NumFishThatFit(Fish.Num(), Capacity, Requested);
	if (WillFit < Requested)
	{
		UE_LOG(LogCthulu, Warning, TEXT("%s: StartingFish asks for %d fish but Capacity is %d. Spawning %d."),
			*GetName(), Requested, Capacity, WillFit);
	}

	for (const FFishSpawnEntry& Entry : StartingFish)
	{
		for (int32 i = 0; i < Entry.Count; ++i)
		{
			// SpawnFish returns null when full or when this species is broken. Either way,
			// more attempts with this entry would just repeat the same warning.
			if (!SpawnFish(Entry.Species))
			{
				break;
			}
		}
	}
}

AFish* AAquarium::SpawnFish(const FDataTableRowHandle& Species)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	if (!FishClass)
	{
		UE_LOG(LogCthulu, Warning, TEXT("%s: FishClass is not set. Pick BP_Fish in the aquarium Blueprint's Class Defaults."), *GetName());
		return nullptr;
	}

	const FFishSpeciesRow* Row = Species.IsNull() ? nullptr : Species.GetRow<FFishSpeciesRow>(TEXT("AAquarium::SpawnFish"));
	if (!Row)
	{
		UE_LOG(LogCthulu, Warning, TEXT("%s: species %s not found. Check the table and row name."),
			*GetName(), *Species.ToDebugString());
		return nullptr;
	}

	const TArray<FString> Problems = Row->GetProblems();
	if (Problems.Num() > 0)
	{
		UE_LOG(LogCthulu, Warning, TEXT("%s: species '%s' can't be spawned: %s"),
			*GetName(), *Species.RowName.ToString(), *FString::Join(Problems, TEXT("; ")));
		return nullptr;
	}

	if (!HasRoom())
	{
		UE_LOG(LogCthulu, Log, TEXT("%s: full (%d/%d), not spawning '%s'."),
			*GetName(), Fish.Num(), Capacity, *Species.RowName.ToString());
		return nullptr;
	}

	// Pick a point in the box's local space, then convert to world space. Converting
	// through the component's transform means a rotated or moved tank just works.
	const FVector LocalPoint = FishSteering::RandomPointInBox(WaterVolume->GetUnscaledBoxExtent(), WallMargin, SpawnStream);
	const FVector WorldPoint = WaterVolume->GetComponentTransform().TransformPosition(LocalPoint);
	// Fish are flat 2D cards, and a card seen edge-on is invisible. So every fish spawns
	// facing the same way as its tank — whose forward (+X, the red arrow) points at the
	// camera. Turning left/right is handled by mirroring the card (slice 2), not rotating.
	const FRotator Facing = WaterVolume->GetComponentRotation();
	const FTransform SpawnTransform(Facing, WorldPoint);

	// "Deferred" spawning splits spawning into two steps: create the actor, then
	// FinishSpawning runs its construction script and BeginPlay. In between we hand it
	// its species — so by the time BeginPlay runs (in C++ or Blueprint), the fish is
	// already complete. A normal SpawnActor would run BeginPlay before we got the chance.
	AFish* NewFish = World->SpawnActorDeferred<AFish>(
		FishClass, SpawnTransform, /*Owner*/ this, /*Instigator*/ nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!NewFish)
	{
		return nullptr;
	}

	NewFish->InitializeFish(Species, this);
	NewFish->FinishSpawning(SpawnTransform);

	Fish.Add(NewFish);

	// AddDynamic subscribes our function to the fish's OnDestroyed event. The function
	// must be a UFUNCTION, because dynamic delegates find it by name through reflection.
	NewFish->OnDestroyed.AddDynamic(this, &AAquarium::HandleFishDestroyed);

	OnFishAdded.Broadcast(this, NewFish);
	return NewFish;
}

bool AAquarium::HasRoom() const
{
	return AquariumRules::NumFishThatFit(Fish.Num(), Capacity, 1) > 0;
}

void AAquarium::HandleFishDestroyed(AActor* DestroyedActor)
{
	AFish* const GoneFish = Cast<AFish>(DestroyedActor);
	if (GoneFish && Fish.Remove(GoneFish) > 0)
	{
		OnFishRemoved.Broadcast(this, GoneFish);
	}
}
