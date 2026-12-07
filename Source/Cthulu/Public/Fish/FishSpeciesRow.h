// Copyright Cthulu. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "FishSpeciesRow.generated.h"

class UStaticMesh;
class UTexture2D;

/**
 * One row of the fish species Data Table — i.e. the *columns* of the fish spreadsheet.
 *
 * Inheriting from FTableRowBase is what lets the editor offer this struct when you create
 * a Data Table (Content Browser -> Miscellaneous -> Data Table -> pick "FishSpeciesRow").
 * Each row is one species; the row *name* (e.g. "Goldfish") is its permanent ID.
 *
 * Rows describe what a species IS. Anything that differs between two goldfish (age,
 * hunger, nickname) belongs on AFish instead.
 *
 * Adding a column later = adding a UPROPERTY here and rebuilding. Existing rows keep
 * their data and get the default value for the new column.
 *
 * Note: properties in a struct are public by convention — a struct is a bag of data,
 * not an object with rules. EditAnywhere is the standard specifier for table columns.
 */
USTRUCT(BlueprintType)
struct CTHULU_API FFishSpeciesRow : public FTableRowBase
{
	GENERATED_BODY()

	/** Name shown to the player, e.g. "Common Goldfish". FText (not FString) so it can be translated later. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	FText DisplayName;

	/** Flavour text for the info panel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info", meta = (MultiLine = true))
	FText Description;

	/** Picture of this species for the info panel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Info")
	TObjectPtr<UTexture2D> InfoPortrait = nullptr;

	/**
	 * Picture on the fish's flat body in the tank. Leave empty to reuse InfoPortrait.
	 * Use the same canvas size for every species (e.g. 512x512, transparent padding) so
	 * every fish keeps its proportions on the square card.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UTexture2D> SwimTexture = nullptr;

	/**
	 * Optional. Replaces BP_Fish's body mesh (normally a flat plane) for this species —
	 * e.g. if one species should ever be a real 3D model. Leave empty for 2D fish.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look")
	TObjectPtr<UStaticMesh> Mesh = nullptr;

	/** Uniform size multiplier on the fish's body, so small and large species can share one card. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look", meta = (ClampMin = "0.01", UIMin = "0.1", UIMax = "5.0"))
	float MeshScale = 1.0f;

	/** Top cruising speed in the tank, in cm per second. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Swimming", meta = (ClampMin = "0.1", UIMin = "5", UIMax = "200", Units = "cm/s"))
	float SwimSpeed = 30.0f;

	/**
	 * How quickly the fish speeds up, slows down and turns, in cm/s². Low = slow, floaty,
	 * wide turns. High = darting, snappy turns. Around 2x SwimSpeed is a calm fish.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Swimming", meta = (ClampMin = "0.1", UIMin = "5", UIMax = "500"))
	float Acceleration = 60.0f;

	/** Shortest pause (seconds) between reaching one spot and heading for the next. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Swimming", meta = (ClampMin = "0", Units = "s"))
	float MinRestTime = 0.5f;

	/** Longest pause (seconds) between swims. Each pause is a random time between Min and Max. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Swimming", meta = (ClampMin = "0", Units = "s"))
	float MaxRestTime = 2.0f;

	/** The texture to put on the fish's body: SwimTexture if set, otherwise InfoPortrait. May be null. */
	UTexture2D* GetSwimTexture() const;

	/**
	 * Everything wrong with this row, as human-readable messages. Empty = usable.
	 * The aquarium refuses to spawn a broken species and logs these instead, so a
	 * half-filled row shows up as a clear warning rather than an invisible fish.
	 */
	TArray<FString> GetProblems() const;
};
