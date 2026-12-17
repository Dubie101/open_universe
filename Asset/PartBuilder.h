// Source/open_universe/Asset/PartBuilder.h

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "PartDefinition.h"
#include "PartBuilder.generated.h"

/**
 * Functional foundation for modular asset / part creation.
 * Linked to the rest of Open Universe via:
 *  - Authorization tokens (mirrors OULogic)
 *  - Audit fingerprints
 *  - Soft references (no forced loads)
 *  - Clear separation of observation vs mutation
 *
 * Intended to be owned by a GameMode, Subsystem, or Blueprint.
 */
UCLASS(BlueprintType, Blueprintable)
class OPEN_UNIVERSE_API UPartBuilder : public UObject
{
	GENERATED_BODY()

public:
	UPartBuilder();

	// ---------------------------------------------------------------------
	// Construction (mutates the in-progress definition only)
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
	// Observation only — never mutates
	// ---------------------------------------------------------------------

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	FPartValidationReport Validate() const;

	UFUNCTION(BlueprintPure, Category = "Open Universe|PartBuilder")
	const FPartDefinition& GetCurrentDefinition() const { return Current; }

	UFUNCTION(BlueprintPure, Category = "Open Universe|PartBuilder")
	bool HasPendingCommit() const { return PendingToken.bValid; }

	// ---------------------------------------------------------------------
	// Authorization gate (consequential write requires explicit token)
	// ---------------------------------------------------------------------

	/** Produces a token. Does not write anything. */
	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	bool RequestCommit(const FString& Reason, FPartCommitToken& OutToken);

	/** Only this function may actually commit the part. */
	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	bool AuthorizeAndCommit(const FPartCommitToken& Token, FPartDefinition& OutCommitted);

	/** Discard a pending token without writing. */
	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void DenyCommit();

	// ---------------------------------------------------------------------
	// Registry query (read-only)
	// ---------------------------------------------------------------------

	UFUNCTION(BlueprintPure, Category = "Open Universe|PartBuilder")
	bool HasCommittedPart(FName PartId) const;

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	bool GetCommittedPart(FName PartId, FPartDefinition& OutDefinition) const;

	UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder")
	void GetAllCommittedPartIds(TArray<FName>& OutIds) const;

protected:
	UPROPERTY()
	FPartDefinition Current;

	UPROPERTY()
	FPartCommitToken PendingToken;

	/** Simple in-memory registry for the foundation. Later this can become a DataAsset or save-game. */
	UPROPERTY()
	TMap<FName, FPartDefinition> CommittedParts;

	int32 NextNonce = 1;

	FString ComputeFingerprint(const FPartDefinition& Def) const;
};

// --- CAD / Mesh Import (observation + population of Current) ---

/** Import from an already-loaded StaticMesh (editor or runtime). */
UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder|Import")
bool ImportFromStaticMesh(UStaticMesh* Mesh, FName PartId, const FString& DisplayName, FPartImportObservation& OutObservation);

/**
 * Import from a file on disk.
 * Currently supports STL (binary/ASCII) and OBJ.
 * For true CAD (STEP etc.) convert offline first, then point at the mesh file.
 * Returns false + fills Errors if the file cannot be read as geometry.
 */
UFUNCTION(BlueprintCallable, Category = "Open Universe|PartBuilder|Import")
bool ImportFromFile(const FString& FilePath, FName PartId, const FString& DisplayName, FPartImportObservation& OutObservation);

/** Last import observation (read-only). */
UFUNCTION(BlueprintPure, Category = "Open Universe|PartBuilder|Import")
const FPartImportObservation& GetLastImportObservation() const { return LastImport; }