// Complete definition of a modular part. Pure data.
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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Socket")
	FName CompatibleTag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Socket")
	FString Notes;
};

USTRUCT(BlueprintType)
struct OPEN_UNIVERSE_API FPartMaterialSlot
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material")
	int32 SlotIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Material")
	TSoftObjectPtr<UMaterialInterface> Material;
};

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry")
	TSoftObjectPtr<UStaticMesh> BaseMesh;

	/** Parsed STL/OBJ triangles. Not a cooked StaticMesh. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry")
	TArray<FVector> ImportedVertices;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry")
	TArray<int32> ImportedIndices;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry")
	TArray<FPartSocket> Sockets;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Geometry")
	TArray<FPartMaterialSlot> MaterialSlots;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
	TArray<float> DensityVolume;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voxel")
	FIntVector DensityResolution = FIntVector::ZeroValue;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Observation")
	FString MeasurementNotes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audit")
	FString Fingerprint;

	bool HasImportedTriangles() const
	{
		return ImportedVertices.Num() >= 3 && ImportedIndices.Num() >= 3 && (ImportedIndices.Num() % 3) == 0;
	}

	bool IsValid() const
	{
		return !PartId.IsNone() && (!BaseMesh.IsNull() || DensityVolume.Num() > 0 || HasImportedTriangles());
	}
};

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

USTRUCT(BlueprintType)
struct OPEN_UNIVERSE_API FPartImportObservation
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Import")
	FString SourcePath;

	UPROPERTY(BlueprintReadOnly, Category = "Import")
	FString SourceFormat;

	UPROPERTY(BlueprintReadOnly, Category = "Import")
	int32 VertexCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Import")
	int32 TriangleCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Import")
	FBox Bounds = FBox(ForceInit);

	UPROPERTY(BlueprintReadOnly, Category = "Import")
	FString Notes;
};
