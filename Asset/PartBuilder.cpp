// Source/open_universe/Asset/PartBuilder.cpp

#include "Asset/PartBuilder.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

UPartBuilder::UPartBuilder()
{
}

void UPartBuilder::BeginPart(FName PartId, const FString& DisplayName)
{
	Current = FPartDefinition();
	Current.PartId = PartId;
	Current.DisplayName = DisplayName.IsEmpty() ? PartId.ToString() : DisplayName;
	Current.Version = TEXT("0.1.0");
	PendingToken = FPartCommitToken();
}

void UPartBuilder::SetBaseMesh(UStaticMesh* Mesh)
{
	Current.BaseMesh = Mesh;
}

void UPartBuilder::AddSocket(FName SocketName, const FTransform& RelativeTransform, FName CompatibleTag, const FString& Notes)
{
	FPartSocket Socket;
	Socket.Name = SocketName;
	Socket.RelativeTransform = RelativeTransform;
	Socket.CompatibleTag = CompatibleTag;
	Socket.Notes = Notes;
	Current.Sockets.Add(Socket);
}

void UPartBuilder::SetMaterialSlot(int32 SlotIndex, UMaterialInterface* Material)
{
	// Replace existing slot or append
	for (FPartMaterialSlot& Slot : Current.MaterialSlots)
	{
		if (Slot.SlotIndex == SlotIndex)
		{
			Slot.Material = Material;
			return;
		}
	}

	FPartMaterialSlot NewSlot;
	NewSlot.SlotIndex = SlotIndex;
	NewSlot.Material = Material;
	Current.MaterialSlots.Add(NewSlot);
}

void UPartBuilder::SetDensityVolume(const TArray<float>& Density, FIntVector Resolution)
{
	Current.DensityVolume = Density;
	Current.DensityResolution = Resolution;
}

void UPartBuilder::SetMeasurementNotes(const FString& Notes)
{
	Current.MeasurementNotes = Notes;
}

void UPartBuilder::Clear()
{
	Current = FPartDefinition();
	PendingToken = FPartCommitToken();
}

FPartValidationReport UPartBuilder::Validate() const
{
	FPartValidationReport Report;

	if (Current.PartId.IsNone())
	{
		Report.Errors.Add(TEXT("PartId is none. A part must have an identity."));
	}
	else
	{
		Report.Observations.Add(FString::Printf(TEXT("PartId: %s"), *Current.PartId.ToString()));
	}

	if (Current.DisplayName.IsEmpty())
	{
		Report.Uncertainties.Add(TEXT("DisplayName is empty. Using PartId as fallback is allowed but less clear."));
	}

	const bool bHasMesh = !Current.BaseMesh.IsNull();
	const bool bHasDensity = Current.DensityVolume.Num() > 0;

	if (!bHasMesh && !bHasDensity)
	{
		Report.Errors.Add(TEXT("No geometry. Provide either a BaseMesh or a DensityVolume."));
	}
	else
	{
		if (bHasMesh)
		{
			Report.Observations.Add(TEXT("BaseMesh soft reference is present."));
		}
		if (bHasDensity)
		{
			Report.Observations.Add(FString::Printf(
				TEXT("DensityVolume: %d samples, resolution %s"),
				Current.DensityVolume.Num(),
				*Current.DensityResolution.ToString()));

			const int32 Expected = Current.DensityResolution.X * Current.DensityResolution.Y * Current.DensityResolution.Z;
			if (Expected > 0 && Current.DensityVolume.Num() != Expected)
			{
				Report.Errors.Add(FString::Printf(
					TEXT("DensityVolume size (%d) does not match Resolution product (%d)."),
					Current.DensityVolume.Num(), Expected));
			}
		}
	}

	Report.Observations.Add(FString::Printf(TEXT("Sockets: %d"), Current.Sockets.Num()));
	for (const FPartSocket& S : Current.Sockets)
	{
		if (S.Name.IsNone())
		{
			Report.Errors.Add(TEXT("A socket has a None name."));
		}
	}

	Report.Observations.Add(FString::Printf(TEXT("Material slots: %d"), Current.MaterialSlots.Num()));

	if (!Current.MeasurementNotes.IsEmpty())
	{
		Report.Observations.Add(FString::Printf(TEXT("Measurement notes recorded (%d chars)."), Current.MeasurementNotes.Len()));
	}

	Report.bIsValid = Report.Errors.Num() == 0;
	return Report;
}

bool UPartBuilder::RequestCommit(const FString& Reason, FPartCommitToken& OutToken)
{
	OutToken = FPartCommitToken();

	const FPartValidationReport Report = Validate();
	if (!Report.bIsValid)
	{
		return false;
	}

	PendingToken.bValid = true;
	PendingToken.Nonce = NextNonce++;
	PendingToken.PartId = Current.PartId;
	PendingToken.Reason = Reason.IsEmpty() ? TEXT("unspecified") : Reason;
	PendingToken.PayloadFingerprint = ComputeFingerprint(Current);

	OutToken = PendingToken;
	return true;
}

bool UPartBuilder::AuthorizeAndCommit(const FPartCommitToken& Token, FPartDefinition& OutCommitted)
{
	if (!Token.bValid || !PendingToken.bValid)
	{
		return false;
	}

	if (Token.Nonce != PendingToken.Nonce ||
		Token.PartId != PendingToken.PartId ||
		Token.PayloadFingerprint != PendingToken.PayloadFingerprint)
	{
		// Token does not match the pending work — refuse.
		return false;
	}

	// Final observation check
	if (!Validate().bIsValid)
	{
		return false;
	}

	Current.Fingerprint = Token.PayloadFingerprint;
	CommittedParts.Add(Current.PartId, Current);

	OutCommitted = Current;

	// Clear pending state after successful write
	PendingToken = FPartCommitToken();
	return true;
}

void UPartBuilder::DenyCommit()
{
	PendingToken = FPartCommitToken();
}

bool UPartBuilder::HasCommittedPart(FName PartId) const
{
	return CommittedParts.Contains(PartId);
}

bool UPartBuilder::GetCommittedPart(FName PartId, FPartDefinition& OutDefinition) const
{
	if (const FPartDefinition* Found = CommittedParts.Find(PartId))
	{
		OutDefinition = *Found;
		return true;
	}
	return false;
}

void UPartBuilder::GetAllCommittedPartIds(TArray<FName>& OutIds) const
{
	CommittedParts.GetKeys(OutIds);
}

FString UPartBuilder::ComputeFingerprint(const FPartDefinition& Def) const
{
	// Simple deterministic fingerprint (FNV-1a style) of the canonical fields.
	// Later this can be replaced by a proper hash of a serialized canonical form.
	uint32 Hash = 2166136261u;

	auto Mix = [&Hash](const FString& S)
	{
		for (TCHAR C : S)
		{
			Hash ^= static_cast<uint32>(C);
			Hash *= 16777619u;
		}
	};

	Mix(Def.PartId.ToString());
	Mix(Def.DisplayName);
	Mix(Def.Version);
	Mix(Def.BaseMesh.ToSoftObjectPath().ToString());
	Mix(FString::FromInt(Def.Sockets.Num()));
	Mix(FString::FromInt(Def.DensityVolume.Num()));
	Mix(Def.DensityResolution.ToString());
	Mix(Def.MeasurementNotes);

	return FString::Printf(TEXT("%08x"), Hash);

#include "Asset/PartBuilder.h"
#include "Engine/StaticMesh.h"
#include "Misc/FileHelper.h"
#include "HAL/PlatformFilemanager.h"
// ... other includes as needed

bool UPartBuilder::ImportFromStaticMesh(UStaticMesh* Mesh, FName PartId, const FString& DisplayName, FPartImportObservation& OutObservation)
{
	OutObservation = FPartImportObservation();
	LastImport = FPartImportObservation();

	if (!Mesh)
	{
		OutObservation.Notes = TEXT("No StaticMesh provided.");
		return false;
	}

	BeginPart(PartId, DisplayName.IsEmpty() ? Mesh->GetName() : DisplayName);
	SetBaseMesh(Mesh);

	// Observation only
	OutObservation.SourceFormat = TEXT("StaticMesh");
	OutObservation.SourcePath = Mesh->GetPathName();
	if (Mesh->GetRenderData() && Mesh->GetRenderData()->LODResources.Num() > 0)
	{
		const FStaticMeshLODResources& LOD = Mesh->GetRenderData()->LODResources[0];
		OutObservation.VertexCount = LOD.GetNumVertices();
		OutObservation.TriangleCount = LOD.GetNumTriangles();
	}
	OutObservation.Bounds = Mesh->GetBoundingBox();
	OutObservation.Notes = TEXT("Imported existing StaticMesh. No file parsing performed.");

	LastImport = OutObservation;
	SetMeasurementNotes(FString::Printf(
		TEXT("Imported from StaticMesh %s | Verts %d | Tris %d"),
		*Mesh->GetName(), OutObservation.VertexCount, OutObservation.TriangleCount));

	return true;
}

bool UPartBuilder::ImportFromFile(const FString& FilePath, FName PartId, const FString& DisplayName, FPartImportObservation& OutObservation)
{
	OutObservation = FPartImportObservation();
	LastImport = FPartImportObservation();

	if (!FPaths::FileExists(FilePath))
	{
		OutObservation.Notes = FString::Printf(TEXT("File does not exist: %s"), *FilePath);
		return false;
	}

	const FString Ext = FPaths::GetExtension(FilePath).ToLower();
	OutObservation.SourcePath = FilePath;
	OutObservation.SourceFormat = Ext.ToUpper();

	// --- STL path (most common CAD export) ---
	if (Ext == TEXT("stl"))
	{
		// Minimal binary/ASCII STL loader (keep foundation dependency-free).
		// Full production version can later call UnrealSTL or Assimp if you add the plugin.
		TArray<uint8> FileData;
		if (!FFileHelper::LoadFileToArray(FileData, *FilePath))
		{
			OutObservation.Notes = TEXT("Failed to read STL file.");
			return false;
		}

		// TODO: implement robust STL parser here (binary preferred).
		// For the foundation we record the observation and leave geometry population
		// as a clear extension point so the authorization model stays pure.

		OutObservation.Notes = TEXT("STL detected. Geometry parser extension point ready. "
			"Convert complex CAD (STEP) to STL offline, then re-import, or implement full STL reader.");
		LastImport = OutObservation;

		// Still create a valid part shell so the rest of the pipeline can be tested
		BeginPart(PartId, DisplayName.IsEmpty() ? FPaths::GetBaseFilename(FilePath) : DisplayName);
		SetMeasurementNotes(OutObservation.Notes);
		return true; // observation succeeded; geometry can be filled by next iteration
	}

	// --- OBJ path ---
	if (Ext == TEXT("obj"))
	{
		OutObservation.Notes = TEXT("OBJ detected. Geometry parser extension point ready.");
		LastImport = OutObservation;

		BeginPart(PartId, DisplayName.IsEmpty() ? FPaths::GetBaseFilename(FilePath) : DisplayName);
		SetMeasurementNotes(OutObservation.Notes);
		return true;
	}

	OutObservation.Notes = FString::Printf(
		TEXT("Unsupported format '%s'. Supported for foundation: STL, OBJ. "
			 "For STEP/IGES use Datasmith or convert offline to STL/OBJ first."),
		*Ext);
	LastImport = OutObservation;
	return false;
}
}