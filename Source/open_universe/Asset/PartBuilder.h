// Source/open_universe/Asset/PartBuilder.h

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "PartDefinition.h"
#include "PartBuilder.generated.h"

UCLASS(BlueprintType, Blueprintable)
class OPEN_UNIVERSE_API UPartBuilder : public UObject
{
	GENERATED_BODY()

public:
	UPartBuilder();

	// ---------------------------------------------------------------------
	// Construction
	// ---------------------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void BeginPart(FName PartId, const FString& DisplayName);

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void SetBaseMesh(UStaticMesh* Mesh);

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void AddSocket(FName SocketName, const FTransform& RelativeTransform, FName CompatibleTag, const FString& Notes = TEXT(""));

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void SetMaterialSlot(int32 SlotIndex, UMaterialInterface* Material);

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void SetDensityVolume(const TArray<float>& Density, FIntVector Resolution);

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void SetMeasurementNotes(const FString& Notes);

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void Clear();

	// ---------------------------------------------------------------------
	// Observation
	// ---------------------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	FPartValidationReport Validate() const;

	UFUNCTION(BlueprintPure, Category = "Open Universe|PartBuilder")
	const FPartDefinition& GetCurrentDefinition() const;

	UFUNCTION(BlueprintPure, Category = "Open Universe|PartBuilder")
	bool HasPendingCommit() const;

	// ---------------------------------------------------------------------
	// Authorization
	// ---------------------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	bool RequestCommit(const FString& Reason, FPartCommitToken& OutToken);

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	bool AuthorizeAndCommit(const FPartCommitToken& Token, FPartDefinition& OutCommitted);

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void DenyCommit();

	// ---------------------------------------------------------------------
	// Registry
	// ---------------------------------------------------------------------
	UFUNCTION(BlueprintPure, Category = "Open Universe|PartBuilder")
	bool HasCommittedPart(FName PartId) const;

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	bool GetCommittedPart(FName PartId, FPartDefinition& OutDefinition) const;

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void GetAllCommittedPartIds(TArray<FName>& OutIds) const;

	// ---------------------------------------------------------------------
	// CAD / Mesh Import
	// ---------------------------------------------------------------------
	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder|Import")
	bool ImportFromStaticMesh(UStaticMesh* Mesh, FName PartId, const FString& DisplayName, FPartImportObservation& OutObservation);

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder|Import")
	bool ImportFromFile(const FString& FilePath, FName PartId, const FString& DisplayName, FPartImportObservation& OutObservation);

	UFUNCTION(BlueprintPure, Category = "Open Universe|PartBuilder|Import")
	const FPartImportObservation& GetLastImportObservation() const;

private:
	// ========== All private members go here ==========

	UPROPERTY()
	FPartDefinition Current;

	UPROPERTY()
	FPartCommitToken PendingToken;

	UPROPERTY()
	TMap<FName, FPartDefinition> CommittedParts;

	UPROPERTY()
	FPartImportObservation LastImport;

	int32 NextNonce = 1;

	// Non-UFUNCTION helpers
	FString ComputeFingerprint(const FPartDefinition& Def) const;

	UStaticMesh* CreateTempStaticMeshFromTriangles(
		const TArray<FVector>& Vertices,
		const TArray<int32>& Indices,
		const FString& MeshName) const;
};