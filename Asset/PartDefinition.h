// Source/open_universe/Asset/PartDefinition.h
// Pure data description of a modular part.
// Observations stay separate from interpretations.
// Commit requires explicit human authorization (mirrors OULogic).

#pragma once

#include "CoreMinimal.h"
#include "PartDefinition.generated.h"

/** Socket attachment point. */
USTRUCT(BlueprintType)
struct OPEN_UNIVERSE_API FPartSocket
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Socket")
	FName Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Socket")
	FTransform RelativeTransform = FTransform::Identity;

	/** Tag that must match on the connecting socket. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Socket")
	FName CompatibleTag;

	/** Observation only — never an interpretation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Socket")
	FString Notes;
};

/** Material assignment for a mesh slot. */
USTRUCT(BlueprintType)
struct OPEN_UNIVERSE_API FPartMaterialSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material")
	int32 SlotIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material")
	TSoftObjectPtr<UMaterialInterface> Material;
};

/**
 * Complete definition of a part. Pure data.
 * Can be serialized, versioned, and rebuilt independently of any builder instance.
 */
USTRUCT(BlueprintType)
struct OPEN_UNIVERSE_API FPartDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Identity")
	FName PartId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Identity")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Identity")
	FString Version = TEXT("0.1.0");

	/** Soft reference — do not force-load at definition time. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry")
	TSoftObjectPtr<UStaticMesh> BaseMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry")
	TArray<FPartSocket> Sockets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry")
	TArray<FPartMaterialSlot> MaterialSlots;

	/** Optional density volume for voxel-native parts (empty = mesh-only). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
	TArray<float> DensityVolume;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
	FIntVector DensityResolution = FIntVector::ZeroValue;

	/** Free-form observation notes recorded at creation time. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Observation")
	FString MeasurementNotes;

	/** Filled only on successful authorized commit. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audit")
	FString Fingerprint;

	bool IsValid() const
	{
		return !PartId.IsNone() && (!BaseMesh.IsNull() || DensityVolume.Num() > 0);
	}
};

/** Pure observation report. Validate() never mutates state. */
USTRUCT(BlueprintType)
struct OPEN_UNIVERSE_API FPartValidationReport
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Validation")
	bool bIsValid = false;

	UPROPERTY(BlueprintReadOnly, Category = "Validation")
	TArray<FString> Observations;

	UPROPERTY(BlueprintReadOnly, Category = "Validation")
	TArray<FString> Uncertainties;

	UPROPERTY(BlueprintReadOnly, Category = "Validation")
	TArray<FString> Errors;
};

/**
 * Token produced by RequestCommit.
 * Only AuthorizeAndCommit may consume it (same pattern as OULogic::ActionToken).
 */
USTRUCT(BlueprintType)
struct OPEN_UNIVERSE_API FPartCommitToken
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Token")
	bool bValid = false;

	UPROPERTY(BlueprintReadOnly, Category = "Token")
	int32 Nonce = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Token")
	FName PartId;

	UPROPERTY(BlueprintReadOnly, Category = "Token")
	FString Reason;

	UPROPERTY(BlueprintReadOnly, Category = "Token")
	FString PayloadFingerprint;
};

/** Observation-only summary of a CAD / mesh import. */
USTRUCT(BlueprintType)
struct OPEN_UNIVERSE_API FPartImportObservation
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Import")
	FString SourcePath;

	UPROPERTY(BlueprintReadOnly, Category = "Import")
	FString SourceFormat;          // "STL", "OBJ", "StaticMesh", etc.

	UPROPERTY(BlueprintReadOnly, Category = "Import")
	int32 VertexCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Import")
	int32 TriangleCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Import")
	FBox Bounds = FBox(ForceInit);

	UPROPERTY(BlueprintReadOnly, Category = "Import")
	FString Notes;                 // pure observation
};