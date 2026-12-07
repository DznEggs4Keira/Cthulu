// Copyright Cthulu. All Rights Reserved.

#include "Fish/FishMovementComponent.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Fish/Aquarium.h"
#include "Fish/Fish.h"
#include "Fish/FishSpeciesRow.h"

UFishMovementComponent::UFishMovementComponent()
{
	// Components tick separately from their actor. AFish itself never ticks; only this
	// component does, so only fish that move pay the per-frame cost.
	PrimaryComponentTick.bCanEverTick = true;
}

void UFishMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	// A fresh random seed per fish, so two goldfish don't follow identical paths.
	Stream.GenerateNewSeed();

	// The aquarium uses deferred spawning, so by the time BeginPlay runs the fish
	// already knows its species. Copy the numbers we need once, here — Tick then never
	// has to look anything up in the Data Table.
	if (const AFish* Fish = GetFish())
	{
		if (const FFishSpeciesRow* Row = Fish->GetSpecies())
		{
			Params.MaxSpeed = Row->SwimSpeed;
			Params.Acceleration = Row->Acceleration;
			MinRestTime = Row->MinRestTime;
			MaxRestTime = Row->MaxRestTime;
		}

		// Which way is "right on screen"? The card's own X axis, as laid out in BP_Fish.
		// We use the Mesh's RELATIVE rotation (its rotation within the fish, ignoring the
		// Pivot, which the code turns) and carry it out to the world and into the tank's
		// local space, where all the swimming maths happens. "NoScale" because we only
		// want a direction; the species' MeshScale shouldn't stretch it.
		const AAquarium* const Tank = Fish->GetAquarium();
		if (Fish->GetMesh() && Tank && Tank->GetWaterVolume())
		{
			const FVector RightInFish = Fish->GetMesh()->GetRelativeRotation().RotateVector(FVector::XAxisVector);
			const FVector RightInWorld = Fish->GetActorTransform().TransformVectorNoScale(RightInFish);
			LocalCardRight = Tank->GetWaterVolume()->GetComponentTransform().InverseTransformVectorNoScale(RightInWorld);
		}
	}

	// Start with a short random rest so a freshly filled tank doesn't set off in unison.
	StartResting(0.0f, MaxStartDelay);

	// Start facing the way the texture is drawn, so the card begins at yaw 0 with no
	// turn on spawn. (UpdateTurn with 0 time just applies the current yaw.)
	bFacingRight = bTextureFacesRight;
	CurrentYaw = FishSteering::CardYaw(bFacingRight, bTextureFacesRight);
	UpdateTurn(0.0f);
}

void UFishMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const AFish* const Fish = GetFish();
	const AAquarium* const Tank = Fish ? Fish->GetAquarium() : nullptr;

	if (Tank && Tank->GetWaterVolume())
	{
		switch (SwimState)
		{
		case EFishSwimState::Resting:
			RestTimeLeft -= DeltaTime;
			if (RestTimeLeft <= 0.0f)
			{
				StartSwimming(Tank->GetWaterVolume()->GetUnscaledBoxExtent(), Tank->GetWallMargin());
			}
			break;

		case EFishSwimState::Swimming:
			TickSwimming(DeltaTime, *Tank);
			break;

		case EFishSwimState::Paused:
			break;
		}
	}

	// Always runs, so a turn that started before a rest or pause still finishes.
	UpdateTurn(DeltaTime);
}

void UFishMovementComponent::TickSwimming(float DeltaTime, const AAquarium& Tank)
{
	AFish* const Fish = GetFish();
	const UBoxComponent* const Water = Tank.GetWaterVolume();
	const FTransform TankTransform = Water->GetComponentTransform();

	// Position is read from the actor every frame rather than remembered, so anything
	// else that moves the fish (dragging, a transfer) is respected automatically.
	FishSteering::FSteeringState State;
	State.Position = TankTransform.InverseTransformPosition(Fish->GetActorLocation());
	State.Velocity = LocalVelocity;

	State = FishSteering::Step(State, LocalTarget, Params, DeltaTime);
	State = FishSteering::KeepInBox(State, Water->GetUnscaledBoxExtent(), Tank.GetWallMargin());

	LocalVelocity = State.Velocity;
	Fish->SetActorLocation(TankTransform.TransformPosition(State.Position));

	bFacingRight = FishSteering::UpdateFacing(bFacingRight, FishSteering::RightwardSpeed(LocalVelocity, LocalCardRight), FacingThreshold);

	if (FishSteering::HasArrived(State, LocalTarget))
	{
		StartResting(MinRestTime, MaxRestTime);
	}
}

void UFishMovementComponent::StartSwimming(const FVector& TankExtent, float Margin)
{
	LocalTarget = FishSteering::RandomPointInBox(TankExtent, Margin, Stream);
	SwimState = EFishSwimState::Swimming;
}

void UFishMovementComponent::StartResting(float MinTime, float MaxTime)
{
	LocalVelocity = FVector::ZeroVector;
	RestTimeLeft = Stream.FRandRange(MinTime, FMath::Max(MinTime, MaxTime));
	SwimState = EFishSwimState::Resting;
}

void UFishMovementComponent::SetMovementPaused(bool bPaused)
{
	if (bPaused)
	{
		LocalVelocity = FVector::ZeroVector;
		SwimState = EFishSwimState::Paused;
	}
	else if (SwimState == EFishSwimState::Paused)
	{
		// Don't resume the old target: the fish may have been carried somewhere else.
		// A short rest, then it picks a fresh spot from wherever it is now.
		StartResting(MinRestTime, MaxRestTime);
	}
}

void UFishMovementComponent::UpdateTurn(float DeltaTime)
{
	AFish* const Fish = GetFish();
	USceneComponent* const Pivot = Fish ? Fish->GetPivot() : nullptr;
	if (!Pivot)
	{
		return;
	}

	const float TargetYaw = FishSteering::CardYaw(bFacingRight, bTextureFacesRight);

	// The turn: spin the pivot around its vertical axis from 0 to 180 degrees (or back).
	// Halfway, the card is edge-on to the camera; at 180 the camera sees the card's back,
	// which the Two Sided material draws as the same picture mirrored.
	//
	// Why rotate rather than scale the pivot by -1? We tried that first. Unreal stores a
	// transform as separate location / rotation / scale, and a negative scale on a parent
	// whose child is rotated (the plane is pitched to face the camera) can't always be
	// combined exactly — Unreal re-expresses it as a different rotation, and the card
	// tumbled like a coin instead of mirroring. Rotation has no such trap.
	//
	// FInterpConstantTo moves at a constant rate (180 degrees per TurnDuration) and stops
	// exactly on the target.
	const float NewYaw = (TurnDuration <= 0.0f)
		? TargetYaw
		: FMath::FInterpConstantTo(CurrentYaw, TargetYaw, DeltaTime, 180.0f / TurnDuration);

	// Only touch the transform when it changes: moving a component isn't free (it
	// updates bounds, rendering and attached children), and most frames nothing changes.
	if (NewYaw != CurrentYaw || DeltaTime == 0.0f)
	{
		CurrentYaw = NewYaw;
		Pivot->SetRelativeRotation(FRotator(0.0f, CurrentYaw, 0.0f)); // (Pitch, Yaw, Roll)
	}
}

FVector UFishMovementComponent::GetVelocity() const
{
	const AFish* const Fish = GetFish();
	const AAquarium* const Tank = Fish ? Fish->GetAquarium() : nullptr;
	if (Tank && Tank->GetWaterVolume())
	{
		return Tank->GetWaterVolume()->GetComponentTransform().TransformVector(LocalVelocity);
	}
	return LocalVelocity;
}

AFish* UFishMovementComponent::GetFish() const
{
	// Cast returns null if the owner isn't a fish (e.g. someone added this component
	// to a different actor), so every caller must handle null.
	return Cast<AFish>(GetOwner());
}
