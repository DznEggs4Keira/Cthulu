// Copyright Cthulu. All Rights Reserved.

#include "Fish/Fish.h"
#include "Components/StaticMeshComponent.h"
#include "CthuluLog.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Fish/FishMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

AFish::AFish()
{
	// Nothing on the fish itself needs a per-frame update. Movement is a component with
	// its own tick, so only the systems that need ticking pay for it.
	PrimaryActorTick.bCanEverTick = false;

	// CreateDefaultSubobject is how an actor builds its components in the constructor.
	// The TEXT name is the component's identity: Blueprints and saved levels find it by
	// that name, so don't rename it casually.
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Pivot = CreateDefaultSubobject<USceneComponent>(TEXT("Pivot"));
	Pivot->SetupAttachment(Root);

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(Pivot);

	// An ActorComponent (not a SceneComponent): it has no position of its own, so it
	// isn't attached to anything — it just lives on the actor and runs logic.
	Movement = CreateDefaultSubobject<UFishMovementComponent>(TEXT("Movement"));

	// Fish never physically bump into anything — movement keeps them inside the tank
	// with maths, not physics. QueryOnly + ignore everything for now; slice 3 opens up a
	// custom "Interactable" trace channel so the cursor can find them through the glass.
	Mesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Mesh->SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh->SetGenerateOverlapEvents(false);
	Mesh->SetCanEverAffectNavigation(false);
}

void AFish::InitializeFish(const FDataTableRowHandle& InSpecies, AAquarium* InAquarium)
{
	Species = InSpecies;
	Aquarium = InAquarium;

	const FFishSpeciesRow* Row = GetSpecies();
	if (!Row)
	{
		return;
	}

	// Only replace BP_Fish's body mesh if this species asks for it; 2D fish keep the plane.
	if (Row->Mesh)
	{
		Mesh->SetStaticMesh(Row->Mesh);
	}

	// Checked after the species mesh is swapped in, since a mesh asset can carry an overlay
	// too. Warn rather than clear it: hiding a setup mistake just moves the confusion, and a
	// deliberate overlay added later (e.g. a selection highlight) is set after spawning anyway.
	for (const FString& Problem : FindLookProblems(*Mesh))
	{
		UE_LOG(LogCthulu, Warning, TEXT("%s: %s"), *GetName(), *Problem);
	}

	// Multiply rather than overwrite, so a size/rotation set up on the mesh in BP_Fish
	// (e.g. to make the plane face forward) is kept.
	Mesh->SetRelativeScale3D(Mesh->GetRelativeScale3D() * Row->MeshScale);

	ApplySwimTexture(Row->GetSwimTexture());
}

void AFish::ApplySwimTexture(UTexture2D* Texture)
{
	if (!Texture)
	{
		return;
	}

	// A material asset is shared by every mesh that uses it — changing it would change
	// every fish at once. A Dynamic Material Instance (MID) is this fish's private copy,
	// created at runtime, whose parameters can be set freely. CreateAndSetMaterialInstanceDynamic
	// makes the copy from whatever material is in slot 0 and puts it on the mesh.
	UMaterialInstanceDynamic* const Material = Mesh->CreateAndSetMaterialInstanceDynamic(0);
	if (!Material)
	{
		UE_LOG(LogCthulu, Warning, TEXT("%s: body mesh has no material to put the fish texture on."), *GetName());
		return;
	}

	// Setting a parameter that doesn't exist silently does nothing — the classic
	// "why is my fish grey?" bug. So check, and say exactly what's wrong.
	UTexture* Existing = nullptr;
	if (!Material->GetTextureParameterValue(FMaterialParameterInfo(TextureParameterName), Existing))
	{
		UE_LOG(LogCthulu, Warning, TEXT("%s: material '%s' has no texture parameter named '%s'. Rename the parameter in the material, or change Texture Parameter Name in BP_Fish."),
			*GetName(), *GetNameSafe(Material->Parent), *TextureParameterName.ToString());
		return;
	}

	Material->SetTextureParameterValue(TextureParameterName, Texture);
}

TArray<FString> AFish::FindLookProblems(const UMeshComponent& Body)
{
	TArray<FString> Problems;

	// Overlay Material lives under Details -> Rendering, hidden behind the "advanced" arrow,
	// which is why it's so easy to set by accident and so hard to spot afterwards.
	// GetOverlayMaterial also returns an overlay set on the mesh ASSET, not just on BP_Fish.
	if (const UMaterialInterface* const Overlay = Body.GetOverlayMaterial())
	{
		Problems.Add(FString::Printf(
			TEXT("'%s' has Overlay Material '%s'. An overlay draws the whole fish a second time on top, without the species texture (the \"double texture\" look). Clear it: BP_Fish -> select Mesh -> Details -> Rendering (expand the advanced arrow) -> Overlay Material. If it's empty there, it's set on the mesh asset itself."),
			*Body.GetName(), *Overlay->GetName()));
	}

	// Since UE 5.5 an overlay can also be set per material slot. Same effect, different field.
	// This is an "out" parameter: we hand over an empty array and the engine fills it in.
	TArray<TObjectPtr<UMaterialInterface>> SlotOverlays;
	Body.GetMaterialSlotsOverlayMaterial(SlotOverlays);
	for (int32 Slot = 0; Slot < SlotOverlays.Num(); ++Slot)
	{
		if (const UMaterialInterface* const Overlay = SlotOverlays[Slot])
		{
			Problems.Add(FString::Printf(
				TEXT("'%s' has '%s' as the overlay for material slot %d, which draws that part of the fish twice (the \"double texture\" look). Clear it: BP_Fish -> select Mesh -> Details -> Rendering (advanced) -> Material Slots Overlay Material."),
				*Body.GetName(), *Overlay->GetName(), Slot));
		}
	}

	return Problems;
}

const FFishSpeciesRow* AFish::GetSpecies() const
{
	// IsNull() = no table or no row name. Checking first avoids a log warning for fish
	// that were never given a species.
	if (Species.IsNull())
	{
		return nullptr;
	}

	// The context string is only used in the warning Unreal logs if the row is missing,
	// so it says who was asking.
	return Species.GetRow<FFishSpeciesRow>(TEXT("AFish::GetSpecies"));
}

bool AFish::GetSpeciesData(FFishSpeciesRow& OutSpecies) const
{
	if (const FFishSpeciesRow* Row = GetSpecies())
	{
		OutSpecies = *Row;
		return true;
	}
	return false;
}
