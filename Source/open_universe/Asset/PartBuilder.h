#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "PartDefinition.h"
#include "PartBuilder.generated.h"

/**
 * UObject PartBuilder compiled into the open_universe module.
 * STL/OBJ import stores parsed triangles. It does not cook a StaticMesh.
 * The playable HUD loop remains portable OUPartBuilder.
 */
UCLASS(BlueprintType, Blueprintable)
class OPEN_UNIVERSE_API UPartBuilder : public UObject
{
	GENERATED_BODY()

public:
	UPartBuilder();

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

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	FPartValidationReport Validate() const;

	UFUNCTION(BlueprintPure, Category = "Open Universe|PartBuilder")
	const FPartDefinition& GetCurrentDefinition() const { return Current; }

	UFUNCTION(BlueprintPure, Category = "Open Universe|PartBuilder")
	bool HasPendingCommit() const { return PendingToken.bValid; }

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	bool RequestCommit(const FString& Reason, FPartCommitToken& OutToken);

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	bool AuthorizeAndCommit(const FPartCommitToken& Token, FPartDefinition& OutCommitted);

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void DenyCommit();

	UFUNCTION(BlueprintPure, Category = "Open Universe|PartBuilder")
	bool HasCommittedPart(FName PartId) const;

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	bool GetCommittedPart(FName PartId, FPartDefinition& OutDefinition) const;

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void GetAllCommittedPartIds(TArray<FName>& OutIds) const;

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder|Import")
	bool ImportFromStaticMesh(UStaticMesh* Mesh, FName PartId, const FString& DisplayName, FPartImportObservation& OutObservation);

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder|Import")
	bool ImportFromFile(const FString& FilePath, FName PartId, const FString& DisplayName, FPartImportObservation& OutObservation);

	UFUNCTION(BlueprintPure, Category = "Open Universe|PartBuilder|Import")
	const FPartImportObservation& GetLastImportObservation() const { return LastImport; }

private:
	UPROPERTY()
	FPartDefinition Current;

	UPROPERTY()
	FPartCommitToken PendingToken;

	UPROPERTY()
	TMap<FName, FPartDefinition> CommittedParts;

	UPROPERTY()
	FPartImportObservation LastImport;

	int32 NextNonce = 1;

	FString ComputeFingerprint(const FPartDefinition& Def) const;
};
