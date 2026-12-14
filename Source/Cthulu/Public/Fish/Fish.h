// Copyright Cthulu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/DataTable.h"
#include "Fish/FishSpeciesRow.h"
#include "Fish.generated.h"

class AAquarium;
class UFishMovementComponent;
class UMeshComponent;
class UStaticMeshComponent;

/**
 * One living fish in a tank.
 *
 * AFish is the "hub": it knows WHICH species it is (a row in the species Data Table) and
 * WHICH tank it lives in. Each behaviour system attaches as its own component —
 * movement in slice 2, age and hunger later — so this class stays small.
 *
 * Abstract: the game spawns a Blueprint child (BP_Fish), never this class directly.
 * Fish are created by AAquarium::SpawnFish, not placed by hand in the level.
 */
UCLASS(Abstract, Blueprintable, BlueprintType)
class CTHULU_API AFish : public AActor
{
	GENERATED_BODY()

public:
	AFish();

	/**
	 * Called by the aquarium while spawning, BEFORE BeginPlay runs (see
	 * AAquarium::SpawnFish for why that order matters). Stores the species and applies
	 * its mesh and scale. By the time Blueprint's BeginPlay fires, the fish is complete.
	 */
	void InitializeFish(const FDataTableRowHandle& InSpecies, AAquarium* InAquarium);

	/**
	 * This fish's species row, or nullptr if it has none. C++ only — Blueprints can't hold
	 * a raw pointer to a struct, so they use GetSpeciesData below instead.
	 */
	const FFishSpeciesRow* GetSpecies() const;

	/** Copies this fish's species row into OutSpecies. Returns false if it has no valid species. */
	UFUNCTION(BlueprintPure, Category = "Fish", meta = (ReturnDisplayName = "Found"))
	bool GetSpeciesData(FFishSpeciesRow& OutSpecies) const;

	/** The species row name, e.g. "Goldfish". This is the species' permanent ID. */
	UFUNCTION(BlueprintPure, Category = "Fish")
	FName GetSpeciesId() const { return Species.RowName; }

	/** The tank this fish currently lives in. */
	UFUNCTION(BlueprintPure, Category = "Fish")
	AAquarium* GetAquarium() const { return Aquarium; }

	UStaticMeshComponent* GetMesh() const { return Mesh; }

	USceneComponent* GetPivot() const { return Pivot; }

	UFishMovementComponent* GetMovement() const { return Movement; }

	FName GetTextureParameterName() const { return TextureParameterName; }

	/**
	 * Everything set up on a fish body that would make it look wrong, as human-readable
	 * messages. Empty = fine. Checked when a fish spawns; each problem goes to the Output Log.
	 *
	 * Today it catches one trap: an Overlay Material. An overlay draws the whole mesh a
	 * second time on top, and that copy never receives the species texture, so you see the
	 * default fish painted over the real one (the "double texture" bug).
	 *
	 * Static and takes a mesh rather than a fish, so a test can check a bare mesh component
	 * without spawning anything. A reference, not a pointer: there must be a mesh to check.
	 */
	static TArray<FString> FindLookProblems(const UMeshComponent& Body);

protected:
	/**
	 * Name of the texture parameter in the body material (M_FishSprite) that receives the
	 * species' SwimTexture. Must match the parameter's name in the material exactly.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fish|Look")
	FName TextureParameterName = TEXT("FishTexture");

private:
	/** Gives the body its own copy of its material and plugs in the species texture. */
	void ApplySwimTexture(UTexture2D* Texture);

	/**
	 * Plain root the mesh hangs off. Why not make the mesh itself the root? Spawning
	 * stamps the spawn transform (including scale 1) onto the root, which would wipe the
	 * species' MeshScale. Scaling a child avoids that — and later the plastic-bag sprite
	 * can be a second child that's swapped in while dragging.
	 */
	UPROPERTY(VisibleAnywhere, Category = "Fish")
	TObjectPtr<USceneComponent> Root;

	/**
	 * Sits between Root and Mesh, and exists to be turned: the movement component spins
	 * it half a turn (yaw 180) to make the fish face the other way. Turning this rather
	 * than Mesh leaves the rotation and scale you set on the plane in BP_Fish untouched.
	 * Leave its transform at default in the Blueprint — the code owns it.
	 */
	UPROPERTY(VisibleAnywhere, Category = "Fish")
	TObjectPtr<USceneComponent> Pivot;

	/** Swimming. Tune it in BP_Fish by selecting "Movement" in the Components panel. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fish", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UFishMovementComponent> Movement;

	/**
	 * The fish's visible body. Set it up in BP_Fish: a plane mesh with M_FishSprite,
	 * rotated to face the actor's forward (+X). The species row supplies the texture and
	 * scale (and optionally a replacement mesh).
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Fish", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** "Table X, row Goldfish". Set once at spawn. VisibleInstanceOnly = readable in the Details panel while playing. */
	UPROPERTY(VisibleInstanceOnly, Category = "Fish")
	FDataTableRowHandle Species;

	/** Owning tank. A UPROPERTY so the garbage collector knows about this reference. */
	UPROPERTY(VisibleInstanceOnly, Category = "Fish")
	TObjectPtr<AAquarium> Aquarium;
};
