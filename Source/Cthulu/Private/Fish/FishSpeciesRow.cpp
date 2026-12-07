// Copyright Cthulu. All Rights Reserved.

#include "Fish/FishSpeciesRow.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"

UTexture2D* FFishSpeciesRow::GetSwimTexture() const
{
	// A fallback keeps the common case to one texture per species, while still letting a
	// species use a different picture in the tank than in the info panel later.
	return SwimTexture ? SwimTexture.Get() : InfoPortrait.Get();
}

TArray<FString> FFishSpeciesRow::GetProblems() const
{
	TArray<FString> Problems;

	if (DisplayName.IsEmptyOrWhitespace())
	{
		Problems.Add(TEXT("DisplayName is empty"));
	}

	// A 2D fish needs a texture for its card; a 3D fish needs a mesh. Neither = invisible.
	if (!GetSwimTexture() && !Mesh)
	{
		Problems.Add(TEXT("No SwimTexture, InfoPortrait or Mesh is set, so the fish would be invisible"));
	}

	// ClampMin stops this in the editor, but a CSV import bypasses the editor's clamps.
	if (MeshScale <= 0.0f)
	{
		Problems.Add(FString::Printf(TEXT("MeshScale must be above zero (is %.2f)"), MeshScale));
	}

	// A fish that can't move or can't change speed would sit frozen forever.
	if (SwimSpeed <= 0.0f)
	{
		Problems.Add(FString::Printf(TEXT("SwimSpeed must be above zero (is %.2f)"), SwimSpeed));
	}
	if (Acceleration <= 0.0f)
	{
		Problems.Add(FString::Printf(TEXT("Acceleration must be above zero (is %.2f)"), Acceleration));
	}

	// ClampMin can't express "Min <= Max" between two columns, so it's checked here.
	if (MinRestTime < 0.0f || MaxRestTime < MinRestTime)
	{
		Problems.Add(FString::Printf(TEXT("Rest times must satisfy 0 <= MinRestTime <= MaxRestTime (are %.2f and %.2f)"), MinRestTime, MaxRestTime));
	}

	return Problems;
}
