// Copyright Cthulu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Fish/FishSteering.h"
#include "Math/RandomStream.h"
#include "FishMovementComponent.generated.h"

class AAquarium;
class AFish;

/** What a fish is doing right now. BlueprintType so Blueprints can read it (e.g. to animate). */
UENUM(BlueprintType)
enum class EFishSwimState : uint8
{
	/** Floating in place, waiting before picking the next spot. */
	Resting,
	/** Heading for a spot in the tank. */
	Swimming,
	/** Frozen by SetMovementPaused — e.g. while the player is dragging the fish. */
	Paused,
};

/**
 * Makes a fish wander around its tank: pick a random spot → swim there, easing in →
 * rest a moment → repeat. Also turns the fish's card to face the way it's swimming.
 *
 * This component is the "brain" that remembers state between frames (resting or
 * swimming, current target, velocity). The actual maths — how far to move this frame —
 * lives in FishSteering, so it can be tested without a game running.
 *
 * Everything is worked out in the TANK'S local space (a box centred on 0,0,0), then
 * converted to world space at the end. That makes "stay inside the tank" a simple
 * per-axis check, and a rotated or moved tank just works. Speeds are in the water
 * volume's unscaled units — size tanks with Box Extent, not scale.
 *
 * Speeds and rest times come from the fish's species row (read once, in BeginPlay).
 * Settings that are the same for every fish (turning look, facing) are on this
 * component; edit them on BP_Fish → Movement in the Details panel.
 *
 * Not Abstract, unlike our actor bases: AFish builds it with CreateDefaultSubobject,
 * which needs a concrete class. Designers tune it through BP_Fish instead.
 */
UCLASS(ClassGroup = (Fish), meta = (BlueprintSpawnableComponent))
class CTHULU_API UFishMovementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFishMovementComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/**
	 * Freezes (true) or resumes (false) swimming. While paused the fish can be moved by
	 * anything else — slice 4's drag-and-drop — and on resume it rests briefly, then
	 * swims on from wherever it was left.
	 */
	UFUNCTION(BlueprintCallable, Category = "Fish|Movement")
	void SetMovementPaused(bool bPaused);

	UFUNCTION(BlueprintPure, Category = "Fish|Movement")
	EFishSwimState GetSwimState() const { return SwimState; }

	/** Current velocity in WORLD space, cm/s. */
	UFUNCTION(BlueprintPure, Category = "Fish|Movement")
	FVector GetVelocity() const;

	/** True if the fish is facing right as seen from the tank's camera (or turning to). */
	UFUNCTION(BlueprintPure, Category = "Fish|Movement")
	bool IsFacingRight() const { return bFacingRight; }

	float GetFacingThreshold() const { return FacingThreshold; }
	float GetTurnDuration() const { return TurnDuration; }
	bool GetTextureFacesRight() const { return bTextureFacesRight; }

protected:
	virtual void BeginPlay() override;

	/**
	 * The fish only turns around once it moves sideways faster than this (cm/s). Stops
	 * fish that swim mostly up or down from flipping back and forth.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fish|Movement", meta = (ClampMin = "0", Units = "cm/s"))
	float FacingThreshold = 5.0f;

	/**
	 * Seconds a turn takes. The card spins half a turn around its vertical axis, which
	 * reads as the fish turning around. 0 = turn instantly.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fish|Movement", meta = (ClampMin = "0", Units = "s"))
	float TurnDuration = 0.25f;

	/**
	 * Which way the fish points in its texture, as you see it on the card through the tank
	 * camera. On = the fish is drawn facing right. If every fish swims backwards, flip this.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fish|Movement")
	bool bTextureFacesRight = true;

	/** Longest the first rest can be, so a freshly spawned tank doesn't all set off in sync. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Fish|Movement", meta = (ClampMin = "0", Units = "s"))
	float MaxStartDelay = 1.5f;

private:
	/** Picks the next spot to swim to and switches to Swimming. */
	void StartSwimming(const FVector& TankExtent, float Margin);

	/** Stops and switches to Resting for a random time between MinTime and MaxTime. */
	void StartResting(float MinTime, float MaxTime);

	/** One frame of Swimming: steer, stay in the tank, move the actor, update facing. */
	void TickSwimming(float DeltaTime, const AAquarium& Tank);

	/** Rotates the pivot toward the yaw for the current facing (the turn animation). */
	void UpdateTurn(float DeltaTime);

	AFish* GetFish() const;

	EFishSwimState SwimState = EFishSwimState::Resting;

	/** Velocity in tank-local space (position is read fresh from the actor every frame). */
	FVector LocalVelocity = FVector::ZeroVector;

	/** Where we're swimming to, tank-local. */
	FVector LocalTarget = FVector::ZeroVector;

	float RestTimeLeft = 0.0f;

	/** Facing as seen from the camera. Starts matching the texture, so spawning shows no turn. */
	bool bFacingRight = true;

	/** The pivot's current yaw in degrees, animating between 0 and 180 during a turn. */
	float CurrentYaw = 0.0f;

	/**
	 * "Right on screen", in tank-local space: the direction of the card's right-hand edge
	 * (the Mesh's X axis) as set up in BP_Fish. Worked out once in BeginPlay.
	 */
	FVector LocalCardRight = FVector::XAxisVector;

	/** Copied from the species row in BeginPlay, so Tick never touches the Data Table. */
	FishSteering::FSteeringParams Params;
	float MinRestTime = 0.5f;
	float MaxRestTime = 2.0f;

	/** Each fish gets its own random sequence, so fish don't all pick the same spots. */
	FRandomStream Stream;
};
