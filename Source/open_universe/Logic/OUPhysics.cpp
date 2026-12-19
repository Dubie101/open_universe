#include "OUPhysics.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace OUPhysics
{
namespace
{

constexpr float Pi = 3.14159265358979323846f;

float Clamp(float Value, float Lo, float Hi)
{
    return std::max(Lo, std::min(Hi, Value));
}

float Length(const Vec3& V)
{
    return std::sqrt(V.X * V.X + V.Y * V.Y + V.Z * V.Z);
}

Vec3 Add(const Vec3& A, const Vec3& B)
{
    return Vec3{A.X + B.X, A.Y + B.Y, A.Z + B.Z};
}

Vec3 Scale(const Vec3& V, float S)
{
    return Vec3{V.X * S, V.Y * S, V.Z * S};
}

std::string FormatFixed(double Value, int Precision)
{
    std::ostringstream Stream;
    Stream << std::fixed << std::setprecision(Precision) << Value;
    return Stream.str();
}

float IsaSeaLevelDensityFromEquation()
{
    return IsaSeaLevelPressurePa / (DryAirGasConstantJPerKgK * IsaSeaLevelTemperatureK);
}

// ICAO ISA layers through 86 km: base altitude, base temperature, lapse (K/m, positive = cooling).
struct IsaLayer
{
    float BaseH;
    float BaseT;
    float LapseKPerM;
};

const IsaLayer kIsaLayers[] = {
    {0.f, 288.15f, 0.0065f},
    {11000.f, 216.65f, 0.f},
    {20000.f, 216.65f, -0.0010f},
    {32000.f, 228.65f, -0.0028f},
    {47000.f, 270.65f, 0.f},
    {51000.f, 270.65f, 0.0028f},
    {71000.f, 214.65f, 0.0020f},
};

float LayerBasePressurePa(int Index)
{
    float Pressure = IsaSeaLevelPressurePa;
    for (int I = 0; I < Index; ++I)
    {
        const IsaLayer& Layer = kIsaLayers[I];
        const float NextH = kIsaLayers[I + 1].BaseH;
        const float DeltaH = NextH - Layer.BaseH;
        if (std::fabs(Layer.LapseKPerM) < 1.0e-8f)
        {
            Pressure *= std::exp(-StandardGravityMetersPerSecond2 * DeltaH
                / (DryAirGasConstantJPerKgK * Layer.BaseT));
        }
        else
        {
            const float TempTop = Layer.BaseT - Layer.LapseKPerM * DeltaH;
            const float Exponent = StandardGravityMetersPerSecond2
                / (DryAirGasConstantJPerKgK * Layer.LapseKPerM);
            Pressure *= std::pow(TempTop / Layer.BaseT, Exponent);
        }
    }
    return Pressure;
}

void SampleIsaLayers(float AltitudeMeters, AtmosphereSample& Out)
{
    const float H = Clamp(AltitudeMeters, 0.f, IsaCeilingMeters);
    int Index = 0;
    const int Last = static_cast<int>(sizeof(kIsaLayers) / sizeof(kIsaLayers[0])) - 1;
    for (int I = 0; I <= Last; ++I)
    {
        if (H >= kIsaLayers[I].BaseH)
        {
            Index = I;
        }
    }
    const IsaLayer& Layer = kIsaLayers[Index];
    const float DeltaH = H - Layer.BaseH;
    Out.TemperatureK = Layer.BaseT - Layer.LapseKPerM * DeltaH;
    const float BaseP = LayerBasePressurePa(Index);
    if (std::fabs(Layer.LapseKPerM) < 1.0e-8f)
    {
        Out.PressurePa = BaseP * std::exp(-StandardGravityMetersPerSecond2 * DeltaH
            / (DryAirGasConstantJPerKgK * Layer.BaseT));
    }
    else
    {
        const float Exponent = StandardGravityMetersPerSecond2
            / (DryAirGasConstantJPerKgK * Layer.LapseKPerM);
        Out.PressurePa = BaseP * std::pow(Out.TemperatureK / Layer.BaseT, Exponent);
    }
}

} // namespace

float MetersToCm(float Meters)
{
    return Meters * 100.f;
}

float CmToMeters(float Cm)
{
    return Cm * 0.01f;
}

float JumpTakeoffSpeedMps()
{
    return std::sqrt(2.f * StandardGravityMetersPerSecond2 * RecreationalJumpHeightM);
}

float SphereReferenceAreaM2(float RadiusM)
{
    const float R = std::max(0.f, RadiusM);
    return Pi * R * R;
}

float SpeedOfSoundMps(float TemperatureK)
{
    const float T = std::max(1.f, TemperatureK);
    return std::sqrt(AirGamma * DryAirGasConstantJPerKgK * T);
}

AtmosphereSample SampleIsa(float AltitudeMeters)
{
    AtmosphereSample Out;
    const float H = std::max(0.f, AltitudeMeters);
    Out.AltitudeMeters = H;
    const float Rho0 = IsaSeaLevelDensityFromEquation();

    if (H <= IsaCeilingMeters)
    {
        SampleIsaLayers(H, Out);
        Out.DensityKgPerM3 = Out.PressurePa / (DryAirGasConstantJPerKgK * std::max(1.f, Out.TemperatureK));
    }
    else
    {
        // Above 86 km the ICAO ISA ends. A labeled exponential uses the 86 km state
        // and a 6.0 km scale height. Not a certified US76 product.
        SampleIsaLayers(IsaCeilingMeters, Out);
        const float Rho86 = Out.PressurePa / (DryAirGasConstantJPerKgK * std::max(1.f, Out.TemperatureK));
        constexpr float ScaleHeightM = 6000.f;
        Out.TemperatureK = 186.87f;
        Out.DensityKgPerM3 = Rho86 * std::exp(-(H - IsaCeilingMeters) / ScaleHeightM);
        Out.PressurePa = Out.DensityKgPerM3 * DryAirGasConstantJPerKgK * Out.TemperatureK;
    }

    Out.DensityRatio = Rho0 > 0.f ? (Out.DensityKgPerM3 / Rho0) : 1.f;
    Out.DensityRatio = Clamp(Out.DensityRatio, 0.f, 1.f);
    Out.SpeedOfSoundMps = SpeedOfSoundMps(Out.TemperatureK);
    return Out;
}

float AtmosphereDensityRatio(float AltitudeMeters)
{
    return SampleIsa(AltitudeMeters).DensityRatio;
}

GravitySample SampleLocalGravity(float AltitudeMeters, float TerrainHeightM)
{
    GravitySample Out;
    Out.AltitudeMeters = std::max(0.f, AltitudeMeters);
    Out.TerrainHeightM = TerrainHeightM;
    const float Radius = EarthMeanRadiusM + Out.AltitudeMeters;
    const float Ratio = EarthMeanRadiusM / std::max(1.f, Radius);
    Out.InverseSquareMps2 = StandardGravityMetersPerSecond2 * Ratio * Ratio;
    Out.FreeAirMps2 = -FreeAirGradientPerM * Out.AltitudeMeters;
    Out.BouguerMps2 = 2.f * Pi * NewtonianG * CrustDensityKgPerM3 * Out.TerrainHeightM;
    Out.LocalMps2 = Out.InverseSquareMps2 + Out.BouguerMps2;
    return Out;
}

float LocalGravityMps2(float AltitudeMeters, float TerrainHeightM)
{
    return SampleLocalGravity(AltitudeMeters, TerrainHeightM).LocalMps2;
}

Vec3 GravityAcceleration()
{
    return Vec3{0.f, 0.f, -StandardGravityMetersPerSecond2};
}

Vec3 LocalGravityAcceleration(float AltitudeMeters, float TerrainHeightM)
{
    return Vec3{0.f, 0.f, -LocalGravityMps2(AltitudeMeters, TerrainHeightM)};
}

OrbitalState SampleOrbit(float AltitudeMeters, float SpeedMps)
{
    OrbitalState Out;
    Out.RadiusM = EarthMeanRadiusM + std::max(0.f, AltitudeMeters);
    Out.SpeedMps = std::max(0.f, SpeedMps);
    const float Mu = EarthGravitationalParameterM3PerS2;
    Out.CircularSpeedMps = std::sqrt(Mu / Out.RadiusM);
    Out.EscapeSpeedMps = std::sqrt(2.f * Mu / Out.RadiusM);
    Out.SpecificEnergyJPerKg = 0.5f * Out.SpeedMps * Out.SpeedMps - Mu / Out.RadiusM;
    Out.bBound = Out.SpecificEnergyJPerKg < 0.f;
    // Bound and within 5% of circular speed counts as a closed orbit. Survey VTOL speeds do not qualify.
    Out.bOrbital = Out.bBound && Out.SpeedMps > 0.95f * Out.CircularSpeedMps
        && Out.SpeedMps < Out.EscapeSpeedMps;
    return Out;
}

float SuttonGravesHeatFluxWPerM2(float DensityKgPerM3, float SpeedMps, float NoseRadiusM)
{
    const float Rho = std::max(0.f, DensityKgPerM3);
    const float Rn = std::max(0.01f, NoseRadiusM);
    const float V = std::max(0.f, SpeedMps);
    // Sutton-Graves Earth constant 1.7415e-4 yields W/cm^2; multiply by 1e4 for W/m^2.
    return 1.7415f * std::sqrt(Rho / Rn) * V * V * V;
}

ReentrySample SampleReentry(float AltitudeMeters, float SpeedMps, float NoseRadiusM)
{
    ReentrySample Out;
    Out.AltitudeMeters = std::max(0.f, AltitudeMeters);
    Out.SpeedMps = std::max(0.f, SpeedMps);
    Out.NoseRadiusM = std::max(0.01f, NoseRadiusM);
    const AtmosphereSample Air = SampleIsa(Out.AltitudeMeters);
    Out.DensityKgPerM3 = Air.DensityKgPerM3;
    Out.Mach = Air.SpeedOfSoundMps > 1.f ? (Out.SpeedMps / Air.SpeedOfSoundMps) : 0.f;
    Out.HeatFluxWPerM2 = SuttonGravesHeatFluxWPerM2(Out.DensityKgPerM3, Out.SpeedMps, Out.NoseRadiusM);
    Out.bInCorridor = Out.AltitudeMeters >= 40000.f && Out.AltitudeMeters <= 120000.f
        && Out.SpeedMps >= 2000.f;
    return Out;
}

Vec3 QuadraticDragForce(const Vec3& VelocityMps, float DensityKgPerM3, float DragCoefficient, float AreaM2)
{
    const float Speed = Length(VelocityMps);
    if (Speed <= 1.0e-6f || DensityKgPerM3 <= 0.f || DragCoefficient <= 0.f || AreaM2 <= 0.f)
    {
        return Vec3{};
    }
    const float Mag = 0.5f * DensityKgPerM3 * DragCoefficient * AreaM2 * Speed * Speed;
    return Scale(VelocityMps, -Mag / Speed);
}

float TerminalSpeedMps(float MassKg, float DensityKgPerM3, float DragCoefficient, float AreaM2)
{
    const float Mass = std::max(0.001f, MassKg);
    const float Denom = DensityKgPerM3 * DragCoefficient * AreaM2;
    if (Denom <= 1.0e-8f)
    {
        return 0.f;
    }
    return std::sqrt((2.f * Mass * StandardGravityMetersPerSecond2) / Denom);
}

InertiaTensor SolidSphereInertia(float MassKg, float RadiusM)
{
    const float I = 0.4f * std::max(0.f, MassKg) * RadiusM * RadiusM;
    return InertiaTensor{I, I, I};
}

InertiaTensor ThickSphericalShellInertia(float MassKg, float OuterRadiusM, float InnerRadiusM)
{
    const float R = std::max(0.f, OuterRadiusM);
    const float Ri = Clamp(InnerRadiusM, 0.f, R);
    const float Num = std::pow(R, 5.f) - std::pow(Ri, 5.f);
    const float Den = std::pow(R, 3.f) - std::pow(Ri, 3.f);
    if (Den <= 1.0e-12f)
    {
        return SolidSphereInertia(MassKg, R);
    }
    const float I = 0.4f * std::max(0.f, MassKg) * (Num / Den);
    return InertiaTensor{I, I, I};
}

float ProbeInnerRadiusM()
{
    const float Volume = ProbeMassKg / AluminiumDensityKgPerM3;
    const float Outer3 = ProbeRadiusM * ProbeRadiusM * ProbeRadiusM;
    const float Inner3 = Outer3 - (3.f * Volume) / (4.f * Pi);
    if (Inner3 <= 0.f)
    {
        return 0.f;
    }
    return std::cbrt(Inner3);
}

InertiaTensor ProbeInertia()
{
    return ThickSphericalShellInertia(ProbeMassKg, ProbeRadiusM, ProbeInnerRadiusM());
}

InertiaTensor CraftInertia()
{
    const float R = 0.5f * CraftDiameterM;
    const float H = CraftLengthM;
    const float Iyaw = 0.5f * CraftMassKg * R * R;
    const float Ipitch = CraftMassKg * (3.f * R * R + H * H) / 12.f;
    return InertiaTensor{Ipitch, Ipitch, Iyaw};
}

SoilProfile CompactedSoilProfile()
{
    return SoilProfile{};
}

SoilProfile SoftSoilProfile(float Moisture, float Compliance)
{
    SoilProfile Out;
    Out.Moisture = Clamp(Moisture, 0.f, 1.f);
    Out.Compliance = Clamp(Compliance, 0.f, 1.f);
    const float T = Clamp((Out.Compliance - 0.12f) / 0.46f, 0.f, 1.f);
    Out.YoungsModulusPa = CompactedSoilYoungsPa + (SoftSoilYoungsPa - CompactedSoilYoungsPa) * T;
    Out.PoissonRatio = CompactedSoilPoisson + (SoftSoilPoisson - CompactedSoilPoisson) * T;
    Out.BulkDensityKgPerM3 = CompactedSoilBulkDensityKgPerM3
        + (SoftSoilBulkDensityKgPerM3 - CompactedSoilBulkDensityKgPerM3) * T;
    Out.StaticFriction = CompactedSoilStaticFriction - 0.15f * T;
    Out.KineticFriction = CompactedSoilKineticFriction - 0.13f * T;
    Out.Restitution = ProbeRestitution - 0.14f * T;
    return Out;
}

SoilProfile SoilProfileFromLabels(float Moisture, float Compliance)
{
    if (Compliance <= 0.20f && Moisture <= 0.30f)
    {
        return CompactedSoilProfile();
    }
    return SoftSoilProfile(Moisture, Compliance);
}

float ConstrainedModulusPa(float YoungsModulusPa, float PoissonRatio)
{
    const float Nu = Clamp(PoissonRatio, 0.f, 0.49f);
    const float Den = (1.f + Nu) * (1.f - 2.f * Nu);
    if (Den <= 1.0e-6f)
    {
        return YoungsModulusPa;
    }
    return YoungsModulusPa * (1.f - Nu) / Den;
}

SoilFeResult SolveSoilColumn(const SoilProfile& Soil, float LoadN, float ContactAreaM2)
{
    SoilFeResult Out;
    const int N = std::max(2, Soil.ElementCount);
    const float H = std::max(0.05f, Soil.ColumnDepthM);
    const float Dz = H / static_cast<float>(N);
    const float Area = std::max(1.0e-4f, ContactAreaM2);
    Out.ElementCount = N;
    Out.ContactAreaM2 = Area;
    Out.LoadN = std::max(0.f, LoadN);
    Out.BearingPressurePa = Out.LoadN / Area;
    Out.OedometricModulusPa = ConstrainedModulusPa(Soil.YoungsModulusPa, Soil.PoissonRatio);

    // 1-D linear elements, depth-stiffened E(z). Bottom node is fixed.
    // Free nodes 0..N-1; Thomas algorithm solves K u = F with F only on the surface node.
    float Diag[16];
    float Off[16];
    float Rhs[16];
    float Cprime[16];
    float Dprime[16];
    const int Free = std::min(N, 16);
    for (int I = 0; I < Free; ++I)
    {
        Diag[I] = 0.f;
        Off[I] = 0.f;
        Rhs[I] = 0.f;
    }
    Rhs[0] = Out.LoadN;

    for (int E = 0; E < Free; ++E)
    {
        const float Zmid = (static_cast<float>(E) + 0.5f) * Dz;
        const float Emod = Soil.YoungsModulusPa * (1.f + Soil.DepthStiffeningPerM * Zmid);
        const float Moed = ConstrainedModulusPa(Emod, Soil.PoissonRatio);
        const float K = Moed * Area / Dz;
        Diag[E] += K;
        if (E + 1 < Free)
        {
            Diag[E + 1] += K;
            Off[E] = -K;
        }
    }

    Cprime[0] = Off[0] / Diag[0];
    Dprime[0] = Rhs[0] / Diag[0];
    for (int I = 1; I < Free; ++I)
    {
        const float Denom = Diag[I] - Off[I - 1] * Cprime[I - 1];
        Cprime[I] = (I + 1 < Free) ? (Off[I] / Denom) : 0.f;
        Dprime[I] = (Rhs[I] - Off[I - 1] * Dprime[I - 1]) / Denom;
    }
    float Node = Dprime[Free - 1];
    for (int I = Free - 2; I >= 0; --I)
    {
        Node = Dprime[I] - Cprime[I] * Node;
    }
    Out.SettlementM = std::max(0.f, Node);
    Out.EquivalentStiffnessNPerM = Out.SettlementM > 1.0e-9f ? (Out.LoadN / Out.SettlementM) : 0.f;
    return Out;
}

ContactMaterial ContactFromSoil(const SoilProfile& Soil)
{
    ContactMaterial Out;
    Out.Restitution = Soil.Restitution;
    Out.KineticFriction = Soil.KineticFriction;
    return Out;
}

void StepRigidBody(RigidBody& Body, float DeltaSeconds, const Vec3& ExtraForceN, float DensityKgPerM3)
{
    if (DeltaSeconds <= 0.f)
    {
        return;
    }
    const float Mass = std::max(0.001f, Body.MassKg);
    const float AltitudeM = std::max(0.f, Body.PositionM.Z);
    const Vec3 GravityForce = Scale(LocalGravityAcceleration(AltitudeM, Body.TerrainHeightM), Mass);
    const Vec3 Drag = QuadraticDragForce(
        Body.VelocityMps, DensityKgPerM3, Body.DragCoefficient, Body.ReferenceAreaM2);
    const Vec3 Accel = Scale(Add(Add(GravityForce, Drag), ExtraForceN), 1.f / Mass);
    Body.VelocityMps = Add(Body.VelocityMps, Scale(Accel, DeltaSeconds));
    Body.PositionM = Add(Body.PositionM, Scale(Body.VelocityMps, DeltaSeconds));
}

void StepAngular(RigidBody& Body, const Vec3& TorqueNm, float DeltaSeconds)
{
    if (DeltaSeconds <= 0.f)
    {
        return;
    }
    const float Ixx = std::max(1.0e-6f, Body.Inertia.Ixx);
    const float Iyy = std::max(1.0e-6f, Body.Inertia.Iyy);
    const float Izz = std::max(1.0e-6f, Body.Inertia.Izz);
    Body.AngularVelocityRadps.X += (TorqueNm.X / Ixx) * DeltaSeconds;
    Body.AngularVelocityRadps.Y += (TorqueNm.Y / Iyy) * DeltaSeconds;
    Body.AngularVelocityRadps.Z += (TorqueNm.Z / Izz) * DeltaSeconds;
}

bool ResolveHorizontalContact(RigidBody& Body, float SurfaceZMeters, const ContactMaterial& Material)
{
    const float ContactZ = SurfaceZMeters + std::max(0.f, Body.RadiusM);
    if (Body.PositionM.Z > ContactZ)
    {
        return false;
    }
    Body.PositionM.Z = ContactZ;
    if (Body.VelocityMps.Z < 0.f)
    {
        const float Restitution = Clamp(Material.Restitution, 0.f, 1.f);
        Body.VelocityMps.Z = -Body.VelocityMps.Z * Restitution;
        if (Body.VelocityMps.Z < 0.05f)
        {
            Body.VelocityMps.Z = 0.f;
        }
    }
    const float Mu = std::max(0.f, Material.KineticFriction);
    const float NormalAccel = StandardGravityMetersPerSecond2;
    const float DtGuess = 1.f / 60.f;
    const float MaxDeltaV = Mu * NormalAccel * DtGuess;
    const float Horiz = std::sqrt(Body.VelocityMps.X * Body.VelocityMps.X + Body.VelocityMps.Y * Body.VelocityMps.Y);
    if (Horiz > 1.0e-5f)
    {
        const float NewHoriz = std::max(0.f, Horiz - MaxDeltaV);
        const float ScaleH = NewHoriz / Horiz;
        Body.VelocityMps.X *= ScaleH;
        Body.VelocityMps.Y *= ScaleH;
    }
    return true;
}

bool ResolveSoilContact(RigidBody& Body, float SurfaceZMeters, const SoilProfile& Soil, float DeltaSeconds)
{
    const float Radius = std::max(0.f, Body.RadiusM);
    const float Area = SphereReferenceAreaM2(Radius);
    const float WeightN = Body.MassKg * LocalGravityMps2(std::max(0.f, Body.PositionM.Z), Body.TerrainHeightM);
    const SoilFeResult Fe = SolveSoilColumn(Soil, WeightN, Area);
    const float ContactZ = SurfaceZMeters + Radius - Fe.SettlementM;
    if (Body.PositionM.Z > ContactZ + 1.0e-5f && Body.VelocityMps.Z > 0.f)
    {
        return false;
    }
    if (Body.PositionM.Z > SurfaceZMeters + Radius)
    {
        return false;
    }

    const float Penetration = std::max(0.f, (SurfaceZMeters + Radius) - Body.PositionM.Z);
    Body.PositionM.Z = std::min(Body.PositionM.Z, SurfaceZMeters + Radius);
    if (Penetration > 0.f && Fe.EquivalentStiffnessNPerM > 0.f && DeltaSeconds > 0.f)
    {
        const float SpringN = Fe.EquivalentStiffnessNPerM * Penetration;
        const float Accel = SpringN / std::max(0.001f, Body.MassKg);
        Body.VelocityMps.Z += Accel * DeltaSeconds;
    }
    if (Body.VelocityMps.Z < 0.f)
    {
        const float Restitution = Clamp(Soil.Restitution, 0.f, 1.f);
        Body.VelocityMps.Z = -Body.VelocityMps.Z * Restitution;
        if (Body.VelocityMps.Z < 0.05f)
        {
            Body.VelocityMps.Z = 0.f;
        }
    }
    Body.PositionM.Z = std::max(Body.PositionM.Z, ContactZ);
    ApplyKineticFriction(Body.VelocityMps, std::max(DeltaSeconds, 1.f / 60.f), Soil.KineticFriction);
    return true;
}

void ApplyKineticFriction(Vec3& VelocityMps, float DeltaSeconds, float KineticFriction)
{
    if (DeltaSeconds <= 0.f)
    {
        return;
    }
    const float Horiz = std::sqrt(VelocityMps.X * VelocityMps.X + VelocityMps.Y * VelocityMps.Y);
    if (Horiz <= 1.0e-5f)
    {
        return;
    }
    const float MaxDeltaV = std::max(0.f, KineticFriction) * StandardGravityMetersPerSecond2 * DeltaSeconds;
    const float NewHoriz = std::max(0.f, Horiz - MaxDeltaV);
    const float ScaleH = NewHoriz / Horiz;
    VelocityMps.X *= ScaleH;
    VelocityMps.Y *= ScaleH;
}

CraftBody MakeDefaultCraft()
{
    CraftBody Craft;
    Craft.Body.MassKg = CraftMassKg;
    Craft.Body.RadiusM = CraftRadiusM;
    Craft.Body.DragCoefficient = CraftDragCoefficient;
    Craft.Body.ReferenceAreaM2 = SphereReferenceAreaM2(CraftRadiusM);
    Craft.Body.PositionM = Vec3{};
    Craft.Body.VelocityMps = Vec3{};
    Craft.Body.Inertia = CraftInertia();
    return Craft;
}

RigidBody MakeDefaultProbe(float HeightMeters)
{
    RigidBody Probe;
    Probe.MassKg = ProbeMassKg;
    Probe.RadiusM = ProbeRadiusM;
    Probe.DragCoefficient = ProbeDragCoefficient;
    Probe.ReferenceAreaM2 = SphereReferenceAreaM2(ProbeRadiusM);
    Probe.PositionM = Vec3{0.f, 0.f, HeightMeters};
    Probe.VelocityMps = Vec3{};
    Probe.Inertia = ProbeInertia();
    return Probe;
}

void StepCraft(CraftBody& Craft, const CraftCommand& Command, float AltitudeMeters, float DeltaSeconds)
{
    if (DeltaSeconds <= 0.f)
    {
        return;
    }

    const AtmosphereSample Air = SampleIsa(AltitudeMeters);
    Craft.LastDensityRatio = Air.DensityRatio;
    const float LocalG = LocalGravityMps2(AltitudeMeters, Craft.Body.TerrainHeightM);
    Craft.LastLocalGravityMps2 = LocalG;

    const float WeightN = Craft.Body.MassKg * LocalG;
    const float ThrustToWeight = Command.bBoost ? CraftBoostThrustToWeight : CraftMaxThrustToWeight;
    float MaxThrustN = WeightN * ThrustToWeight * std::max(0.05f, Air.DensityRatio);
    if (!Command.bPropellantAvailable)
    {
        MaxThrustN = 0.f;
    }

    const float Yaw = Command.YawDegrees * (Pi / 180.f);
    // Survey VTOL translates in the yaw plane. Camera pitch is look-only and must
    // not steal collective from altitude-hold.
    const Vec3 Forward{std::cos(Yaw), std::sin(Yaw), 0.f};
    const Vec3 Right{-std::sin(Yaw), std::cos(Yaw), 0.f};

    Vec3 Thrust{};
    const float Vertical = Clamp(Command.Vertical, -1.f, 1.f);
    float HorizBudgetN = MaxThrustN;
    if (Vertical > 0.05f)
    {
        Thrust.Z += Vertical * MaxThrustN;
        HorizBudgetN = 0.f;
    }
    else if (Vertical < -0.05f && Command.bPropellantAvailable && MaxThrustN > 0.f)
    {
        // Descend by reducing collective below weight. Rotors do not reverse into the ground.
        Thrust.Z += WeightN * std::max(0.f, 1.f + Vertical);
        HorizBudgetN = 0.f;
    }
    else if (Command.bAltitudeHold && Command.bPropellantAvailable && MaxThrustN > 0.f)
    {
        // Cancel weight and damp vertical speed so hands-off flight holds altitude.
        // Hover reserve (CraftHoverThrustToWeight) caps recovery if the craft is sinking.
        constexpr float VerticalDampPerSecond = 3.0f;
        const float DampN = Craft.Body.MassKg * VerticalDampPerSecond * Craft.Body.VelocityMps.Z;
        const float HoverCapN = std::min(MaxThrustN, WeightN * CraftHoverThrustToWeight);
        Thrust.Z += std::min(HoverCapN, std::max(0.f, WeightN - DampN));
        const float RemainSq = MaxThrustN * MaxThrustN - Thrust.Z * Thrust.Z;
        HorizBudgetN = RemainSq > 0.f ? std::sqrt(RemainSq) : 0.f;
    }

    Vec3 Horizontal = Add(
        Scale(Forward, Clamp(Command.Forward, -1.f, 1.f) * HorizBudgetN),
        Scale(Right, Clamp(Command.Right, -1.f, 1.f) * HorizBudgetN * 0.70f));
    const float HorizMag = Length(Horizontal);
    if (HorizMag > HorizBudgetN && HorizMag > 1.0e-4f)
    {
        Horizontal = Scale(Horizontal, HorizBudgetN / HorizMag);
    }
    Thrust = Add(Thrust, Horizontal);

    const float ThrustMag = Length(Thrust);
    if (ThrustMag > MaxThrustN && ThrustMag > 1.0e-4f)
    {
        Thrust = Scale(Thrust, MaxThrustN / ThrustMag);
    }
    Craft.LastThrustNewtons = Length(Thrust);

    // Inverse-square g uses survey altitude, not the pawn's display-lift Z.
    RigidBody Integrated = Craft.Body;
    Integrated.PositionM.Z = std::max(0.f, AltitudeMeters);
    const float WorldZ = Craft.Body.PositionM.Z;
    StepRigidBody(Integrated, DeltaSeconds, Thrust, Air.DensityKgPerM3);
    Craft.Body.VelocityMps = Integrated.VelocityMps;
    Craft.Body.PositionM.X = Integrated.PositionM.X;
    Craft.Body.PositionM.Y = Integrated.PositionM.Y;
    Craft.Body.PositionM.Z = WorldZ + Integrated.VelocityMps.Z * DeltaSeconds;
    Craft.Body.AngularVelocityRadps = Integrated.AngularVelocityRadps;
    Craft.LastSpeedMps = Length(Craft.Body.VelocityMps);
}

float CraftAvailableThrustN(const CraftCommand& Command, float DensityRatio)
{
    if (!Command.bPropellantAvailable)
    {
        return 0.f;
    }
    const float WeightN = CraftMassKg * StandardGravityMetersPerSecond2;
    const float ThrustToWeight = Command.bBoost ? CraftBoostThrustToWeight : CraftMaxThrustToWeight;
    return WeightN * ThrustToWeight * std::max(0.05f, DensityRatio);
}

float CraftBurnFraction(const CraftBody& Craft, const CraftCommand& Command)
{
    const float MaxN = CraftAvailableThrustN(Command, Craft.LastDensityRatio);
    if (MaxN <= 1.0e-4f)
    {
        return 0.f;
    }
    return Clamp(Craft.LastThrustNewtons / MaxN, 0.f, 1.f);
}

std::string FormatHudLine(const AtmosphereSample& Air, float CraftSpeedMps, bool bPiloting)
{
    const GravitySample G = SampleLocalGravity(Air.AltitudeMeters, 0.f);
    const OrbitalState Orbit = SampleOrbit(Air.AltitudeMeters, CraftSpeedMps);
    std::ostringstream Stream;
    Stream << "PHYS g=" << FormatFixed(G.LocalMps2, 5)
           << "  rho=" << FormatFixed(Air.DensityKgPerM3, 3)
           << "  walk=" << FormatFixed(PreferredWalkSpeedMps, 2) << "m/s";
    if (bPiloting)
    {
        Stream << "  craft=" << FormatFixed(CraftSpeedMps, 1) << "m/s"
               << "  vc=" << FormatFixed(Orbit.CircularSpeedMps, 0) << "m/s";
    }
    return Stream.str();
}

std::string FormatStatusText()
{
    const AtmosphereSample Sea = SampleIsa(0.f);
    const AtmosphereSample Survey = SampleIsa(1500.f);
    const GravitySample G0 = SampleLocalGravity(0.f, 0.f);
    const GravitySample Gsurvey = SampleLocalGravity(1500.f, 0.f);
    const OrbitalState Orbit = SampleOrbit(1500.f, 20.f);
    const InertiaTensor ProbeI = ProbeInertia();
    const InertiaTensor CraftI = CraftInertia();
    const SoilFeResult Compacted = SolveSoilColumn(
        CompactedSoilProfile(), ProbeMassKg * StandardGravityMetersPerSecond2, SphereReferenceAreaM2(ProbeRadiusM));
    const SoilFeResult Soft = SolveSoilColumn(
        SoftSoilProfile(0.72f, 0.58f), ProbeMassKg * StandardGravityMetersPerSecond2, SphereReferenceAreaM2(ProbeRadiusM));
    const ReentrySample Re = SampleReentry(80000.f, 7500.f, ProbeRadiusM);

    std::ostringstream Stream;
    Stream << "SI PHYSICS KERNEL\n"
           << "Standard gravity: " << FormatFixed(StandardGravityMetersPerSecond2, 5) << " m/s^2\n"
           << "Local g at pad: " << FormatFixed(G0.LocalMps2, 5)
           << " m/s^2  at 1500 m: " << FormatFixed(Gsurvey.LocalMps2, 5) << " m/s^2\n"
           << "ISA sea level: T=" << FormatFixed(Sea.TemperatureK, 2)
           << " K  p=" << FormatFixed(Sea.PressurePa, 0)
           << " Pa  rho=" << FormatFixed(Sea.DensityKgPerM3, 4) << " kg/m^3\n"
           << "ISA 1500 m: T=" << FormatFixed(Survey.TemperatureK, 2)
           << " K  p=" << FormatFixed(Survey.PressurePa, 0)
           << " Pa  rho=" << FormatFixed(Survey.DensityKgPerM3, 4)
           << " kg/m^3  ratio=" << FormatFixed(Survey.DensityRatio, 3) << "\n"
           << "Orbit diagnostic at 1500 m / 20 m/s: vc=" << FormatFixed(Orbit.CircularSpeedMps, 1)
           << " m/s  orbital=" << (Orbit.bOrbital ? "yes" : "no") << "\n"
           << "Reentry diagnostic 80 km / 7.5 km/s: q=" << FormatFixed(Re.HeatFluxWPerM2, 0)
           << " W/m^2  corridor=" << (Re.bInCorridor ? "yes" : "no") << "\n"
           << "Explorer: mass " << FormatFixed(ExplorerMassKg, 1)
           << " kg  walk " << FormatFixed(PreferredWalkSpeedMps, 2)
           << " m/s  jog " << FormatFixed(RecreationalJogSpeedMps, 2)
           << " m/s  jump " << FormatFixed(RecreationalJumpHeightM, 2) << " m\n"
           << "Probe: " << FormatFixed(ProbeMassKg, 2) << " kg  r="
           << FormatFixed(ProbeRadiusM, 2) << " m  Cd="
           << FormatFixed(ProbeDragCoefficient, 2)
           << "  e=" << FormatFixed(ProbeRestitution, 2)
           << "  I=" << FormatFixed(ProbeI.Ixx, 5) << " kg m^2"
           << "  shell ri=" << FormatFixed(ProbeInnerRadiusM(), 4) << " m\n"
           << "Craft: " << FormatFixed(CraftMassKg, 1) << " kg  T/W "
           << FormatFixed(CraftMaxThrustToWeight, 2)
           << "  hover command T/W 1.00  hover reserve T/W "
           << FormatFixed(CraftHoverThrustToWeight, 2)
           << "  Ipitch=" << FormatFixed(CraftI.Ixx, 3)
           << "  Iyaw=" << FormatFixed(CraftI.Izz, 3) << " kg m^2\n"
           << "Contact: compacted-soil mu_s=" << FormatFixed(CompactedSoilStaticFriction, 2)
           << "  mu_k=" << FormatFixed(CompactedSoilKineticFriction, 2) << "\n"
           << "FE soil 2.00 m / 8 elements: compacted settle "
           << FormatFixed(Compacted.SettlementM * 1000.f, 4) << " mm  soft settle "
           << FormatFixed(Soft.SettlementM * 1000.f, 4) << " mm under probe weight\n"
           << ClaimLimit();
    return Stream.str();
}

std::string ClaimLimit()
{
    return "SI physics uses standard gravity, inverse-square local g, ISA layers, quadratic drag, "
           "Coulomb contact, a 1-D finite-element soil column, orbital diagnostics, Sutton-Graves "
           "reentry heating, and rigid-body inertia tensors. Values are inspectable simulation "
           "parameters, not a laboratory measurement, not a certified ISA product, not laboratory "
           "soil cores, and not a physical experiment.";
}

} // namespace OUPhysics
