// Copyright Cthulu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/DataTable.h"
#include "Math/RandomStream.h"
#include "Fish/TankType.h"
#include "Aquarium.generated.h"

class AFish;
class AAquarium;
class UBoxComponent;

/** One line of an aquarium's starting fish list: "3 x Goldfish". */
USTRUCT(BlueprintType)
struct CTHULU_API FFishSpawnEntry
{
	GENERATED_BODY()

	/** Which species. RowType limits the picker to tables built from FFishSpeciesRow. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fish", meta = (RowType = "/Script/Cthulu.FishSpeciesRow"))
	FDataTableRowHandle Species;

	/** How many of this species to spawn. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Fish", meta = (ClampMin = "1"))
	int32 Count = 1;
};

/**
 * A delegate is Unreal's "event you can subscribe to". This line declares the SHAPE of
 * the event — it passes along which aquarium and which fish. DYNAMIC means Blueprints
 * can bind to it; MULTICAST means any number of listeners can.
 */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnAquariumFishChanged, AAquarium*, Aquarium, AFish*, Fish);

/**
 * A fish tank: the water volume, and the fish living in it.
 *
 * Owns: where the water is (a box), how many fish fit, spawning, and the list of fish
 * currently inside. It does NOT own selection (that's the player's) or how a fish moves
 * (that's the fish's movement component, slice 2).
 *
 * Blueprint child (BP_Aquarium) adds the tank mesh/glass as children of WaterVolume and
 * picks FishClass. Place one per tank in the level and set its TankType.
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class CTHULU_API AAquarium : public AActor
{
	GENERATED_BODY()

public:
	AAquarium();

	/**
	 * Spawns one fish of Species at a random spot in the water.
	 * Returns the new fish, or nullptr if the tank is full or the species is missing/broken
	 * (the reason is written to the Output Log under LogCthulu).
	 */
	UFUNCTION(BlueprintCallable, Category = "Aquarium")
	AFish* SpawnFish(const FDataTableRowHandle& Species);

	UFUNCTION(BlueprintPure, Category = "Aquarium")
	int32 GetFishCount() const { return Fish.Num(); }

	/** True if at least one more fish fits. */
	UFUNCTION(BlueprintPure, Category = "Aquarium")
	bool HasRoom() const;

	UFUNCTION(BlueprintPure, Category = "Aquarium")
	ETankType GetTankType() const { return TankType; }

	UBoxComponent* GetWaterVolume() const { return WaterVolume; }

	/** How far fish stay from the glass. Spawning and swimming both respect it. */
	float GetWallMargin() const { return WallMargin; }

	/** Fired after a fish is spawned into (or, later, moved into) this tank. */
	UPROPERTY(BlueprintAssignable, Category = "Aquarium|Events")
	FOnAquariumFishChanged OnFishAdded;

	/** Fired after a fish leaves this tank (destroyed now; moved or sold later). */
	UPROPERTY(BlueprintAssignable, Category = "Aquarium|Events")
	FOnAquariumFishChanged OnFishRemoved;

protected:
	virtual void BeginPlay() override;

	/**
	 * Which tank this is. EditAnywhere (not EditDefaultsOnly) on purpose: one BP_Aquarium
	 * Blueprint is placed three times in the level, and each placed copy picks its type.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aquarium")
	ETankType TankType = ETankType::Main;

	/** Which fish Blueprint to spawn (BP_Fish). TSubclassOf limits the picker to AFish children. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Aquarium|Fish")
	TSubclassOf<AFish> FishClass;

	/** Most fish this tank can hold. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aquarium|Fish", meta = (ClampMin = "1"))
	int32 Capacity = 20;

	/** How far from the glass fish are kept, in the water volume's own (unscaled) units. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aquarium|Fish", meta = (ClampMin = "0", Units = "cm"))
	float WallMargin = 10.0f;

	/** Fish spawned when play starts. Usually filled on the Main tank only. Trimmed to Capacity. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aquarium|Fish")
	TArray<FFishSpawnEntry> StartingFish;

private:
	/**
	 * The water: an invisible box. Fish live inside it. It's the root, so the tank mesh
	 * you add in the Blueprint sits around it. Size it with Box Extent rather than scale.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aquarium", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UBoxComponent> WaterVolume;

	/**
	 * Fish currently in the tank. Transient = never saved with the level; it's rebuilt
	 * each play session. UPROPERTY so the garbage collector sees these references.
	 */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Aquarium", meta = (AllowPrivateAccess = "true"))
	TArray<TObjectPtr<AFish>> Fish;

	/** Source of random spawn positions. Seeded fresh each play. */
	FRandomStream SpawnStream;

	/** Keeps the Fish list honest if a fish is destroyed by anything else. UFUNCTION so it can bind to a dynamic delegate. */
	UFUNCTION()
	void HandleFishDestroyed(AActor* DestroyedActor);
};
