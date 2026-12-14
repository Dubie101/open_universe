#include "VoxelDensityField.h"

#include "Algo/Reverse.h"
#include "Algo/Sort.h"
#include "VoxelDataPacket.h"

namespace
{
    int32 InferGridSize(const UVoxelDataPacket* Packet)
    {
        if (!Packet)
        {
            return 0;
        }

        const int32 Count = Packet->HeightData.Num() > 0 ? Packet->HeightData.Num() : Packet->RawData.Num();
        if (Count < 4)
        {
            return 0;
        }

        const int32 Size = FMath::RoundToInt(FMath::Sqrt(static_cast<double>(Count)));
        return Size * Size == Count ? Size : 0;
    }

    float SampleHeight(const UVoxelDataPacket* Packet, int32 Index)
    {
        if (Packet->HeightData.IsValidIndex(Index))
        {
            return Packet->HeightData[Index];
        }
        if (Packet->RawData.IsValidIndex(Index))
        {
            return static_cast<float>(Packet->RawData[Index]);
        }
        return 0.0f;
    }

    float ZeroCrossingAlpha(float ValueA, float ValueB)
    {
        const float Denominator = ValueA - ValueB;
        if (FMath::IsNearlyZero(Denominator))
        {
            return 0.5f;
        }
        return FMath::Clamp(ValueA / Denominator, 0.0f, 1.0f);
    }

    FVector SampleGradient(const FVoxelDensityVolume& Volume, int32 X, int32 Y, int32 Z)
    {
        const int32 X0 = FMath::Max(0, X - 1);
        const int32 X1 = FMath::Min(Volume.SizeX - 1, X + 1);
        const int32 Y0 = FMath::Max(0, Y - 1);
        const int32 Y1 = FMath::Min(Volume.SizeY - 1, Y + 1);
        const int32 Z0 = FMath::Max(0, Z - 1);
        const int32 Z1 = FMath::Min(Volume.SizeZ - 1, Z + 1);

        const float Dx = (Volume.At(X1, Y, Z) - Volume.At(X0, Y, Z)) / FMath::Max(KINDA_SMALL_NUMBER, (X1 - X0) * Volume.Spacing.X);
        const float Dy = (Volume.At(X, Y1, Z) - Volume.At(X, Y0, Z)) / FMath::Max(KINDA_SMALL_NUMBER, (Y1 - Y0) * Volume.Spacing.Y);
        const float Dz = (Volume.At(X, Y, Z1) - Volume.At(X, Y, Z0)) / FMath::Max(KINDA_SMALL_NUMBER, (Z1 - Z0) * Volume.Spacing.Z);
        const FVector Gradient(Dx, Dy, Dz);
        return Gradient.IsNearlyZero() ? FVector(0.0f, 0.0f, -1.0f) : Gradient;
    }

    bool SolveSymmetric3(double Matrix[3][3], double RightHand[3], FVector& OutSolution)
    {
        for (int32 Column = 0; Column < 3; ++Column)
        {
            int32 Pivot = Column;
            double Best = FMath::Abs(Matrix[Column][Column]);
            for (int32 Row = Column + 1; Row < 3; ++Row)
            {
                const double Candidate = FMath::Abs(Matrix[Row][Column]);
                if (Candidate > Best)
                {
                    Best = Candidate;
                    Pivot = Row;
                }
            }

            if (Best < 1.0e-8)
            {
                return false;
            }

            if (Pivot != Column)
            {
                for (int32 Index = 0; Index < 3; ++Index)
                {
                    Swap(Matrix[Column][Index], Matrix[Pivot][Index]);
                }
                Swap(RightHand[Column], RightHand[Pivot]);
            }

            const double Divisor = Matrix[Column][Column];
            for (int32 Index = Column; Index < 3; ++Index)
            {
                Matrix[Column][Index] /= Divisor;
            }
            RightHand[Column] /= Divisor;

            for (int32 Row = 0; Row < 3; ++Row)
            {
                if (Row == Column)
                {
                    continue;
                }
                const double Factor = Matrix[Row][Column];
                for (int32 Index = Column; Index < 3; ++Index)
                {
                    Matrix[Row][Index] -= Factor * Matrix[Column][Index];
                }
                RightHand[Row] -= Factor * RightHand[Column];
            }
        }

        OutSolution = FVector(RightHand[0], RightHand[1], RightHand[2]);
        return OutSolution.ContainsNaN() == false;
    }

    FVector SolveQef(const TArray<FVector>& Points, const TArray<FVector>& Normals, const FVector& MassPoint, const FVector& CellMin, const FVector& CellMax)
    {
        double Matrix[3][3] = {};
        double RightHand[3] = {};
        const int32 Count = FMath::Min(Points.Num(), Normals.Num());
        for (int32 Index = 0; Index < Count; ++Index)
        {
            const FVector Normal = Normals[Index].GetSafeNormal();
            if (Normal.IsNearlyZero())
            {
                continue;
            }
            const double Components[3] = { Normal.X, Normal.Y, Normal.Z };
            const double Projection = FVector::DotProduct(Normal, Points[Index]);
            for (int32 Row = 0; Row < 3; ++Row)
            {
                RightHand[Row] += Components[Row] * Projection;
                for (int32 Column = 0; Column < 3; ++Column)
                {
                    Matrix[Row][Column] += Components[Row] * Components[Column];
                }
            }
        }

        FVector Solved = MassPoint;
        if (!SolveSymmetric3(Matrix, RightHand, Solved) || Solved.ContainsNaN())
        {
            return MassPoint;
        }

        const FVector Padding = (CellMax - CellMin) * 0.05f;
        const FVector ClampedMin = CellMin - Padding;
        const FVector ClampedMax = CellMax + Padding;
        if (Solved.X < ClampedMin.X || Solved.Y < ClampedMin.Y || Solved.Z < ClampedMin.Z
            || Solved.X > ClampedMax.X || Solved.Y > ClampedMax.Y || Solved.Z > ClampedMax.Z)
        {
            return MassPoint;
        }
        return Solved;
    }

    int32 CellIndex(const FVoxelDensityVolume& Volume, int32 X, int32 Y, int32 Z)
    {
        return X + (Volume.SizeX - 1) * (Y + (Volume.SizeY - 1) * Z);
    }

    void AddEdgeCrossing(
        const FVoxelDensityVolume& Volume,
        int32 X0, int32 Y0, int32 Z0,
        int32 X1, int32 Y1, int32 Z1,
        TArray<FVector>& Points,
        TArray<FVector>& OutsideNormals)
    {
        const float Value0 = Volume.At(X0, Y0, Z0);
        const float Value1 = Volume.At(X1, Y1, Z1);
        if ((Value0 > 0.0f) == (Value1 > 0.0f))
        {
            return;
        }

        const float Alpha = ZeroCrossingAlpha(Value0, Value1);
        const FVector Point = FMath::Lerp(Volume.Corner(X0, Y0, Z0), Volume.Corner(X1, Y1, Z1), Alpha);
        const FVector Gradient = FMath::Lerp(SampleGradient(Volume, X0, Y0, Z0), SampleGradient(Volume, X1, Y1, Z1), Alpha);
        FVector OutsideNormal = -Gradient.GetSafeNormal();
        if (OutsideNormal.IsNearlyZero())
        {
            OutsideNormal = FVector::UpVector;
        }

        Points.Add(Point);
        OutsideNormals.Add(OutsideNormal);
    }
}

bool VoxelDensity::BuildFromPacket(const UVoxelDataPacket* Packet, FVoxelDensityVolume& OutVolume)
{
    OutVolume = FVoxelDensityVolume();
    const int32 GridSize = InferGridSize(Packet);
    if (GridSize < 2)
    {
        return false;
    }

    float MinHeight = TNumericLimits<float>::Max();
    float MaxHeight = TNumericLimits<float>::Lowest();
    for (int32 Index = 0; Index < GridSize * GridSize; ++Index)
    {
        const float Height = SampleHeight(Packet, Index);
        MinHeight = FMath::Min(MinHeight, Height);
        MaxHeight = FMath::Max(MaxHeight, Height);
    }

    const FVector BoundsSize = Packet->Bounds.IsValid ? Packet->Bounds.GetSize() : FVector::ZeroVector;
    const float FallbackStep = FMath::Max(Packet->Resolution, 1.0f);
    const float StepX = BoundsSize.X > KINDA_SMALL_NUMBER ? BoundsSize.X / static_cast<float>(GridSize - 1) : FallbackStep;
    const float StepY = BoundsSize.Y > KINDA_SMALL_NUMBER ? BoundsSize.Y / static_cast<float>(GridSize - 1) : FallbackStep;
    const float HeightRange = FMath::Max(MaxHeight - MinHeight, FallbackStep);
    const int32 SizeZ = FMath::Clamp(FMath::RoundToInt(HeightRange / FMath::Max(StepX, FallbackStep)) + 2, 4, 16);
    const float StepZ = (HeightRange + (2.0f * FallbackStep)) / static_cast<float>(SizeZ - 1);

    OutVolume.SizeX = GridSize;
    OutVolume.SizeY = GridSize;
    OutVolume.SizeZ = SizeZ;
    OutVolume.Spacing = FVector(StepX, StepY, StepZ);
    OutVolume.Origin = FVector(
        Packet->Bounds.IsValid ? Packet->Bounds.Min.X : 0.0f,
        Packet->Bounds.IsValid ? Packet->Bounds.Min.Y : 0.0f,
        MinHeight - FallbackStep);
    OutVolume.Values.SetNumUninitialized(GridSize * GridSize * SizeZ);

    for (int32 Z = 0; Z < SizeZ; ++Z)
    {
        const float WorldZ = OutVolume.Origin.Z + (Z * StepZ);
        for (int32 Y = 0; Y < GridSize; ++Y)
        {
            for (int32 X = 0; X < GridSize; ++X)
            {
                const float Height = SampleHeight(Packet, Y * GridSize + X);
                OutVolume.Values[OutVolume.Index(X, Y, Z)] = Height - WorldZ;
            }
        }
    }

    return OutVolume.IsValid();
}

void VoxelDensity::BuildCellVertices(const FVoxelDensityVolume& Volume, bool bSolveQef, TArray<FVoxelDualVertex>& OutVertices)
{
    const int32 CellCountX = Volume.SizeX - 1;
    const int32 CellCountY = Volume.SizeY - 1;
    const int32 CellCountZ = Volume.SizeZ - 1;
    OutVertices.SetNum(CellCountX * CellCountY * CellCountZ);

    for (int32 Z = 0; Z < CellCountZ; ++Z)
    {
        for (int32 Y = 0; Y < CellCountY; ++Y)
        {
            for (int32 X = 0; X < CellCountX; ++X)
            {
                TArray<FVector> Points;
                TArray<FVector> Normals;
                Points.Reserve(12);
                Normals.Reserve(12);

                AddEdgeCrossing(Volume, X, Y, Z, X + 1, Y, Z, Points, Normals);
                AddEdgeCrossing(Volume, X, Y + 1, Z, X + 1, Y + 1, Z, Points, Normals);
                AddEdgeCrossing(Volume, X, Y, Z + 1, X + 1, Y, Z + 1, Points, Normals);
                AddEdgeCrossing(Volume, X, Y + 1, Z + 1, X + 1, Y + 1, Z + 1, Points, Normals);
                AddEdgeCrossing(Volume, X, Y, Z, X, Y + 1, Z, Points, Normals);
                AddEdgeCrossing(Volume, X + 1, Y, Z, X + 1, Y + 1, Z, Points, Normals);
                AddEdgeCrossing(Volume, X, Y, Z + 1, X, Y + 1, Z + 1, Points, Normals);
                AddEdgeCrossing(Volume, X + 1, Y, Z + 1, X + 1, Y + 1, Z + 1, Points, Normals);
                AddEdgeCrossing(Volume, X, Y, Z, X, Y, Z + 1, Points, Normals);
                AddEdgeCrossing(Volume, X + 1, Y, Z, X + 1, Y, Z + 1, Points, Normals);
                AddEdgeCrossing(Volume, X, Y + 1, Z, X, Y + 1, Z + 1, Points, Normals);
                AddEdgeCrossing(Volume, X + 1, Y + 1, Z, X + 1, Y + 1, Z + 1, Points, Normals);

                FVoxelDualVertex& Vertex = OutVertices[CellIndex(Volume, X, Y, Z)];
                if (Points.Num() == 0)
                {
                    continue;
                }

                FVector MassPoint = FVector::ZeroVector;
                FVector NormalSum = FVector::ZeroVector;
                for (int32 Index = 0; Index < Points.Num(); ++Index)
                {
                    MassPoint += Points[Index];
                    NormalSum += Normals[Index];
                }
                MassPoint /= static_cast<float>(Points.Num());

                const FVector CellMin = Volume.Corner(X, Y, Z);
                const FVector CellMax = Volume.Corner(X + 1, Y + 1, Z + 1);
                Vertex.bActive = true;
                Vertex.Position = bSolveQef ? SolveQef(Points, Normals, MassPoint, CellMin, CellMax) : MassPoint;
                Vertex.Normal = NormalSum.GetSafeNormal();
                if (Vertex.Normal.IsNearlyZero())
                {
                    Vertex.Normal = FVector::UpVector;
                }
            }
        }
    }
}

void VoxelDensity::EmitSurface(
    const FVoxelDensityVolume& Volume,
    const TArray<FVoxelDualVertex>& CellVertices,
    const FString& GeneratorName,
    FVoxelExtractedMesh& OutMesh)
{
    OutMesh = FVoxelExtractedMesh();
    OutMesh.GeneratorName = GeneratorName;
    if (!Volume.IsValid())
    {
        return;
    }

    TArray<int32> PackedIndex;
    PackedIndex.Init(-1, CellVertices.Num());
    for (int32 Index = 0; Index < CellVertices.Num(); ++Index)
    {
        if (!CellVertices[Index].bActive)
        {
            continue;
        }

        const int32 VertexIndex = OutMesh.Vertices.Add(CellVertices[Index].Position);
        OutMesh.Normals.Add(CellVertices[Index].Normal);
        PackedIndex[Index] = VertexIndex;

        const float SpanX = FMath::Max(KINDA_SMALL_NUMBER, Volume.Spacing.X * (Volume.SizeX - 1));
        const float SpanY = FMath::Max(KINDA_SMALL_NUMBER, Volume.Spacing.Y * (Volume.SizeY - 1));
        const float SpanZ = FMath::Max(KINDA_SMALL_NUMBER, Volume.Spacing.Z * (Volume.SizeZ - 1));
        OutMesh.UVs.Add(FVector2D(
            (CellVertices[Index].Position.X - Volume.Origin.X) / SpanX,
            (CellVertices[Index].Position.Y - Volume.Origin.Y) / SpanY));
        const float NormalizedZ = FMath::Clamp((CellVertices[Index].Position.Z - Volume.Origin.Z) / SpanZ, 0.0f, 1.0f);
        OutMesh.VertexColors.Add(FLinearColor(NormalizedZ, NormalizedZ, NormalizedZ, 1.0f));
    }

    auto EmitCrossing = [&Volume, &CellVertices, &PackedIndex, &OutMesh](int32 X, int32 Y, int32 Z, int32 Axis)
    {
        int32 End[3] = { X, Y, Z };
        End[Axis] += 1;
        if (End[0] >= Volume.SizeX || End[1] >= Volume.SizeY || End[2] >= Volume.SizeZ)
        {
            return;
        }
        if ((Volume.At(X, Y, Z) > 0.0f) == (Volume.At(End[0], End[1], End[2]) > 0.0f))
        {
            return;
        }

        const int32 Point[3] = { X, Y, Z };
        const int32 Tangent0 = (Axis + 1) % 3;
        const int32 Tangent1 = (Axis + 2) % 3;
        TArray<int32, TInlineAllocator<4>> FaceVertices;
        for (int32 Offset0 = 0; Offset0 < 2; ++Offset0)
        {
            for (int32 Offset1 = 0; Offset1 < 2; ++Offset1)
            {
                int32 Cell[3] = { Point[0], Point[1], Point[2] };
                Cell[Axis] = Point[Axis];
                Cell[Tangent0] = Point[Tangent0] - Offset0;
                Cell[Tangent1] = Point[Tangent1] - Offset1;
                if (Cell[0] < 0 || Cell[1] < 0 || Cell[2] < 0
                    || Cell[0] >= Volume.SizeX - 1 || Cell[1] >= Volume.SizeY - 1 || Cell[2] >= Volume.SizeZ - 1)
                {
                    continue;
                }

                const int32 Packed = PackedIndex[CellIndex(Volume, Cell[0], Cell[1], Cell[2])];
                if (Packed != INDEX_NONE)
                {
                    FaceVertices.AddUnique(Packed);
                }
            }
        }

        if (FaceVertices.Num() < 3)
        {
            return;
        }

        FVector Center = FVector::ZeroVector;
        FVector DesiredNormal = FVector::ZeroVector;
        for (const int32 VertexIndex : FaceVertices)
        {
            Center += OutMesh.Vertices[VertexIndex];
            DesiredNormal += OutMesh.Normals[VertexIndex];
        }
        Center /= static_cast<float>(FaceVertices.Num());
        if (DesiredNormal.IsNearlyZero())
        {
            DesiredNormal = FVector::UpVector;
        }

        const FVector AxisDirection(Axis == 0 ? 1.0f : 0.0f, Axis == 1 ? 1.0f : 0.0f, Axis == 2 ? 1.0f : 0.0f);
        FVector Reference = FVector::CrossProduct(AxisDirection, FVector::UpVector);
        if (Reference.SizeSquared() < KINDA_SMALL_NUMBER)
        {
            Reference = FVector::CrossProduct(AxisDirection, FVector::ForwardVector);
        }
        Reference.Normalize();
        const FVector Bitangent = FVector::CrossProduct(AxisDirection, Reference).GetSafeNormal();

        Algo::Sort(FaceVertices, [&OutMesh, Center, Reference, Bitangent](int32 Left, int32 Right)
        {
            const FVector LeftOffset = OutMesh.Vertices[Left] - Center;
            const FVector RightOffset = OutMesh.Vertices[Right] - Center;
            const float LeftAngle = FMath::Atan2(FVector::DotProduct(LeftOffset, Bitangent), FVector::DotProduct(LeftOffset, Reference));
            const float RightAngle = FMath::Atan2(FVector::DotProduct(RightOffset, Bitangent), FVector::DotProduct(RightOffset, Reference));
            return LeftAngle < RightAngle;
        });

        const FVector FaceNormal = FVector::CrossProduct(
            OutMesh.Vertices[FaceVertices[1]] - OutMesh.Vertices[FaceVertices[0]],
            OutMesh.Vertices[FaceVertices[2]] - OutMesh.Vertices[FaceVertices[0]]);
        if (FVector::DotProduct(FaceNormal, DesiredNormal) < 0.0f)
        {
            Algo::Reverse(FaceVertices);
        }

        OutMesh.Triangles.Add(FaceVertices[0]);
        OutMesh.Triangles.Add(FaceVertices[1]);
        OutMesh.Triangles.Add(FaceVertices[2]);
        if (FaceVertices.Num() >= 4)
        {
            OutMesh.Triangles.Add(FaceVertices[0]);
            OutMesh.Triangles.Add(FaceVertices[2]);
            OutMesh.Triangles.Add(FaceVertices[3]);
        }
    };

    for (int32 Z = 0; Z < Volume.SizeZ; ++Z)
    {
        for (int32 Y = 0; Y < Volume.SizeY; ++Y)
        {
            for (int32 X = 0; X < Volume.SizeX; ++X)
            {
                EmitCrossing(X, Y, Z, 0);
                EmitCrossing(X, Y, Z, 1);
                EmitCrossing(X, Y, Z, 2);
            }
        }
    }
}
