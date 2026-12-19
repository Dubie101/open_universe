#include "PartBuilder.h"

#include "Engine/StaticMesh.h"
#include "Logic/OUCadMesh.h"
#include "Materials/MaterialInterface.h"
#include "Misc/Paths.h"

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
	LastImport = FPartImportObservation();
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
	const bool bHasImported = Current.HasImportedTriangles();

	if (!bHasMesh && !bHasDensity && !bHasImported)
	{
		Report.Errors.Add(TEXT("No geometry. Provide a BaseMesh, a DensityVolume, or parsed STL/OBJ triangles."));
	}
	else
	{
		if (bHasMesh)
		{
			Report.Observations.Add(TEXT("BaseMesh soft reference is present."));
		}
		if (bHasImported)
		{
			Report.Observations.Add(FString::Printf(
				TEXT("Imported triangles: %d verts, %d indices. Not a cooked StaticMesh."),
				Current.ImportedVertices.Num(),
				Current.ImportedIndices.Num()));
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
		return false;
	}

	if (!Validate().bIsValid)
	{
		return false;
	}

	Current.Fingerprint = Token.PayloadFingerprint;
	CommittedParts.Add(Current.PartId, Current);
	OutCommitted = Current;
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
	Mix(FString::FromInt(Def.ImportedVertices.Num()));
	Mix(FString::FromInt(Def.ImportedIndices.Num()));
	Mix(Def.DensityResolution.ToString());
	Mix(Def.MeasurementNotes);

	return FString::Printf(TEXT("%08x"), Hash);
}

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

	return OutObservation.VertexCount > 0 || !Current.BaseMesh.IsNull();
}

bool UPartBuilder::ImportFromFile(const FString& FilePath, FName PartId, const FString& DisplayName, FPartImportObservation& OutObservation)
{
	OutObservation = FPartImportObservation();
	LastImport = FPartImportObservation();

	if (!FPaths::FileExists(FilePath))
	{
		OutObservation.Notes = FString::Printf(TEXT("File does not exist: %s"), *FilePath);
		LastImport = OutObservation;
		return false;
	}

	OUCadMesh::Mesh Parsed;
	std::string Error;
	if (!OUCadMesh::LoadMeshFile(TCHAR_TO_UTF8(*FilePath), Parsed, Error) || !Parsed.bValid)
	{
		OutObservation.SourcePath = FilePath;
		OutObservation.SourceFormat = FPaths::GetExtension(FilePath).ToUpper();
		OutObservation.Notes = FString(UTF8_TO_TCHAR(Error.c_str()));
		LastImport = OutObservation;
		return false;
	}

	BeginPart(PartId, DisplayName.IsEmpty() ? FPaths::GetBaseFilename(FilePath) : DisplayName);
	Current.ImportedVertices.Reset();
	Current.ImportedIndices.Reset();
	FBox Bounds(ForceInit);
	for (const OUCadMesh::Vec3& Vertex : Parsed.Vertices)
	{
		const FVector Point(Vertex.X, Vertex.Y, Vertex.Z);
		Current.ImportedVertices.Add(Point);
		Bounds += Point;
	}
	for (const int Index : Parsed.Indices)
	{
		Current.ImportedIndices.Add(Index);
	}

	OutObservation.SourcePath = FilePath;
	OutObservation.SourceFormat = FString(UTF8_TO_TCHAR(Parsed.Format.c_str()));
	OutObservation.VertexCount = Current.ImportedVertices.Num();
	OutObservation.TriangleCount = Current.ImportedIndices.Num() / 3;
	OutObservation.Bounds = Bounds;
	OutObservation.Notes = FString(UTF8_TO_TCHAR(Parsed.Notes.c_str()));
	LastImport = OutObservation;
	SetMeasurementNotes(FString::Printf(
		TEXT("Imported %s from %s | Verts %d | Tris %d. Not a cooked StaticMesh."),
		*OutObservation.SourceFormat,
		*FilePath,
		OutObservation.VertexCount,
		OutObservation.TriangleCount));
	return Current.HasImportedTriangles();
}
