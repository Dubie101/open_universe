#include "OUPhysics.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iomanip>
#include <sstream>
#include <unordered_map>
#include <utility>
#include <vector>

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

AtmosphereSample SampleSurveyAtmosphere(float AltitudeMeters, const LocalWeatherSample* FileSample)
{
    AtmosphereSample Out = SampleIsa(AltitudeMeters);
    if (FileSample == nullptr || !FileSample->bValid)
    {
        return Out;
    }
    const AtmosphereSample SeaIsa = SampleIsa(0.f);
    const float FileDensity = FileSample->DensityKgPerM3 > 0.f
        ? FileSample->DensityKgPerM3
        : FileSample->PressurePa / (DryAirGasConstantJPerKgK * std::max(1.f, FileSample->TemperatureK));
    const float Scale = SeaIsa.DensityKgPerM3 > 1.0e-6f ? (Out.DensityKgPerM3 / SeaIsa.DensityKgPerM3) : 1.f;
    Out.TemperatureK = FileSample->TemperatureK + (Out.TemperatureK - SeaIsa.TemperatureK);
    Out.PressurePa = FileSample->PressurePa * (Out.PressurePa / std::max(1.f, SeaIsa.PressurePa));
    Out.DensityKgPerM3 = FileDensity * Scale;
    Out.DensityRatio = IsaSeaLevelDensityKgPerM3 > 1.0e-6f ? (Out.DensityKgPerM3 / IsaSeaLevelDensityKgPerM3) : 1.f;
    Out.SpeedOfSoundMps = SpeedOfSoundMps(Out.TemperatureK);
    return Out;
}

const char* AtmosphereSourceLabel(bool bHasFileSample)
{
    return bHasFileSample
        ? "local weather CSV sample, not GRIB and not a certified ISA product"
        : "ICAO ISA formula, not a certified ISA product";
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
    // Sutton-Graves Earth k = 1.7415e-4 with SI inputs yields W/m^2 (NASA TFAWS).
    constexpr float SuttonGravesEarthK = 1.7415e-4f;
    return SuttonGravesEarthK * std::sqrt(Rho / Rn) * V * V * V;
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

SoilProfile SoilProfileFromFileOrLabels(
    bool bHasFileSample,
    float YoungsPa,
    float Poisson,
    float BulkDensity,
    float Moisture,
    float LabelMoisture,
    float LabelCompliance)
{
    if (!bHasFileSample || !(YoungsPa > 0.f) || !(BulkDensity > 0.f))
    {
        return SoilProfileFromLabels(LabelMoisture, LabelCompliance);
    }
    SoilProfile Out;
    Out.YoungsModulusPa = YoungsPa;
    Out.PoissonRatio = Clamp(Poisson, 0.05f, 0.49f);
    Out.BulkDensityKgPerM3 = BulkDensity;
    Out.Moisture = Clamp(Moisture, 0.f, 1.f);
    Out.Compliance = Clamp(Moisture, 0.f, 1.f);
    return Out;
}

const char* SoilSourceLabel(bool bHasFileSample)
{
    return bHasFileSample
        ? "local soil CSV sample, not a laboratory core"
        : "fixture moduli, not laboratory soil cores";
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

namespace
{

struct SparseCsr
{
    std::vector<int> RowPtr;
    std::vector<int> Col;
    std::vector<float> Val;
};

int SoilNodeId(int I, int J, int K)
{
    return I + (SoilMeshNx + 1) * (J + (SoilMeshNy + 1) * K);
}

void HexShape(float Xi, float Eta, float Zeta, float N[8], float Dxi[8], float Deta[8], float Dzeta[8])
{
    static const float Sxi[8] = {-1.f, 1.f, 1.f, -1.f, -1.f, 1.f, 1.f, -1.f};
    static const float Seta[8] = {-1.f, -1.f, 1.f, 1.f, -1.f, -1.f, 1.f, 1.f};
    static const float Sze[8] = {-1.f, -1.f, -1.f, -1.f, 1.f, 1.f, 1.f, 1.f};
    for (int I = 0; I < 8; ++I)
    {
        const float A = 1.f + Sxi[I] * Xi;
        const float B = 1.f + Seta[I] * Eta;
        const float C = 1.f + Sze[I] * Zeta;
        N[I] = 0.125f * A * B * C;
        Dxi[I] = 0.125f * Sxi[I] * B * C;
        Deta[I] = 0.125f * Seta[I] * A * C;
        Dzeta[I] = 0.125f * Sze[I] * A * B;
    }
}

bool Invert3(const float J[3][3], float Inv[3][3], float& Det)
{
    Det = J[0][0] * (J[1][1] * J[2][2] - J[1][2] * J[2][1])
        - J[0][1] * (J[1][0] * J[2][2] - J[1][2] * J[2][0])
        + J[0][2] * (J[1][0] * J[2][1] - J[1][1] * J[2][0]);
    if (std::fabs(Det) < 1.0e-18f)
    {
        return false;
    }
    const float InvDet = 1.f / Det;
    Inv[0][0] = (J[1][1] * J[2][2] - J[1][2] * J[2][1]) * InvDet;
    Inv[0][1] = (J[0][2] * J[2][1] - J[0][1] * J[2][2]) * InvDet;
    Inv[0][2] = (J[0][1] * J[1][2] - J[0][2] * J[1][1]) * InvDet;
    Inv[1][0] = (J[1][2] * J[2][0] - J[1][0] * J[2][2]) * InvDet;
    Inv[1][1] = (J[0][0] * J[2][2] - J[0][2] * J[2][0]) * InvDet;
    Inv[1][2] = (J[0][2] * J[1][0] - J[0][0] * J[1][2]) * InvDet;
    Inv[2][0] = (J[1][0] * J[2][1] - J[1][1] * J[2][0]) * InvDet;
    Inv[2][1] = (J[0][1] * J[2][0] - J[0][0] * J[2][1]) * InvDet;
    Inv[2][2] = (J[0][0] * J[1][1] - J[0][1] * J[1][0]) * InvDet;
    return true;
}

void FillIsotropicD(float YoungsPa, float Poisson, float D[6][6])
{
    const float Nu = Clamp(Poisson, 0.f, 0.49f);
    const float E = std::max(1.0e3f, YoungsPa);
    const float Lam = E * Nu / ((1.f + Nu) * (1.f - 2.f * Nu));
    const float Mu = E / (2.f * (1.f + Nu));
    for (int I = 0; I < 6; ++I)
    {
        for (int J = 0; J < 6; ++J)
        {
            D[I][J] = 0.f;
        }
    }
    D[0][0] = D[1][1] = D[2][2] = Lam + 2.f * Mu;
    D[0][1] = D[0][2] = D[1][0] = D[1][2] = D[2][0] = D[2][1] = Lam;
    D[3][3] = D[4][4] = D[5][5] = Mu;
}

void ElementStiffnessHex8(const float Xyz[8][3], float YoungsPa, float Poisson, float Ke[24][24])
{
    for (int I = 0; I < 24; ++I)
    {
        for (int J = 0; J < 24; ++J)
        {
            Ke[I][J] = 0.f;
        }
    }
    float D[6][6];
    FillIsotropicD(YoungsPa, Poisson, D);
    const float Gp = 0.57735026919f;
    const float Gauss[2] = {-Gp, Gp};
    for (int A = 0; A < 2; ++A)
    {
        for (int B = 0; B < 2; ++B)
        {
            for (int C = 0; C < 2; ++C)
            {
                float N[8];
                float Dxi[8];
                float Deta[8];
                float Dzeta[8];
                HexShape(Gauss[A], Gauss[B], Gauss[C], N, Dxi, Deta, Dzeta);
                float Jac[3][3] = {};
                for (int I = 0; I < 8; ++I)
                {
                    Jac[0][0] += Dxi[I] * Xyz[I][0];
                    Jac[0][1] += Dxi[I] * Xyz[I][1];
                    Jac[0][2] += Dxi[I] * Xyz[I][2];
                    Jac[1][0] += Deta[I] * Xyz[I][0];
                    Jac[1][1] += Deta[I] * Xyz[I][1];
                    Jac[1][2] += Deta[I] * Xyz[I][2];
                    Jac[2][0] += Dzeta[I] * Xyz[I][0];
                    Jac[2][1] += Dzeta[I] * Xyz[I][1];
                    Jac[2][2] += Dzeta[I] * Xyz[I][2];
                }
                float Inv[3][3];
                float Det = 0.f;
                if (!Invert3(Jac, Inv, Det) || Det <= 0.f)
                {
                    continue;
                }
                float Dndx[8];
                float Dndy[8];
                float Dndz[8];
                for (int I = 0; I < 8; ++I)
                {
                    Dndx[I] = Inv[0][0] * Dxi[I] + Inv[0][1] * Deta[I] + Inv[0][2] * Dzeta[I];
                    Dndy[I] = Inv[1][0] * Dxi[I] + Inv[1][1] * Deta[I] + Inv[1][2] * Dzeta[I];
                    Dndz[I] = Inv[2][0] * Dxi[I] + Inv[2][1] * Deta[I] + Inv[2][2] * Dzeta[I];
                }
                float Bm[6][24] = {};
                for (int I = 0; I < 8; ++I)
                {
                    const int C0 = 3 * I;
                    Bm[0][C0] = Dndx[I];
                    Bm[1][C0 + 1] = Dndy[I];
                    Bm[2][C0 + 2] = Dndz[I];
                    Bm[3][C0] = Dndy[I];
                    Bm[3][C0 + 1] = Dndx[I];
                    Bm[4][C0 + 1] = Dndz[I];
                    Bm[4][C0 + 2] = Dndy[I];
                    Bm[5][C0] = Dndz[I];
                    Bm[5][C0 + 2] = Dndx[I];
                }
                float Db[6][24] = {};
                for (int R = 0; R < 6; ++R)
                {
                    for (int Col = 0; Col < 24; ++Col)
                    {
                        float Sum = 0.f;
                        for (int K = 0; K < 6; ++K)
                        {
                            Sum += D[R][K] * Bm[K][Col];
                        }
                        Db[R][Col] = Sum;
                    }
                }
                const float Weight = Det;
                for (int R = 0; R < 24; ++R)
                {
                    for (int Col = 0; Col < 24; ++Col)
                    {
                        float Sum = 0.f;
                        for (int K = 0; K < 6; ++K)
                        {
                            Sum += Bm[K][R] * Db[K][Col];
                        }
                        Ke[R][Col] += Sum * Weight;
                    }
                }
            }
        }
    }
}

void AssembleCsr(int Dof, const std::unordered_map<std::uint64_t, float>& Entries, SparseCsr& Out)
{
    std::vector<std::vector<std::pair<int, float>>> Rows(static_cast<size_t>(Dof));
    for (const auto& Entry : Entries)
    {
        const int Row = static_cast<int>(Entry.first >> 32);
        const int Col = static_cast<int>(Entry.first & 0xffffffffu);
        if (Row >= 0 && Row < Dof && Col >= 0 && Col < Dof)
        {
            Rows[static_cast<size_t>(Row)].push_back({Col, Entry.second});
        }
    }
    Out.RowPtr.assign(static_cast<size_t>(Dof) + 1, 0);
    Out.Col.clear();
    Out.Val.clear();
    for (int R = 0; R < Dof; ++R)
    {
        auto& Row = Rows[static_cast<size_t>(R)];
        std::sort(Row.begin(), Row.end(), [](const std::pair<int, float>& A, const std::pair<int, float>& B) {
            return A.first < B.first;
        });
        int LastCol = -1;
        for (const auto& Item : Row)
        {
            if (Item.first == LastCol && !Out.Col.empty())
            {
                Out.Val.back() += Item.second;
            }
            else
            {
                Out.Col.push_back(Item.first);
                Out.Val.push_back(Item.second);
                LastCol = Item.first;
            }
        }
        Out.RowPtr[static_cast<size_t>(R) + 1] = static_cast<int>(Out.Col.size());
    }
}

void MatVec(const SparseCsr& K, const std::vector<float>& X, std::vector<float>& Y)
{
    const int Dof = static_cast<int>(X.size());
    Y.assign(static_cast<size_t>(Dof), 0.f);
    for (int R = 0; R < Dof; ++R)
    {
        float Sum = 0.f;
        for (int P = K.RowPtr[static_cast<size_t>(R)]; P < K.RowPtr[static_cast<size_t>(R) + 1]; ++P)
        {
            Sum += K.Val[static_cast<size_t>(P)] * X[static_cast<size_t>(K.Col[static_cast<size_t>(P)])];
        }
        Y[static_cast<size_t>(R)] = Sum;
    }
}

float Dot(const std::vector<float>& A, const std::vector<float>& B)
{
    float Sum = 0.f;
    const int N = static_cast<int>(A.size());
    for (int I = 0; I < N; ++I)
    {
        Sum += A[static_cast<size_t>(I)] * B[static_cast<size_t>(I)];
    }
    return Sum;
}

} // namespace

SoilFe3dResult SolveSoilContinuum3d(const SoilProfile& Soil, float LoadN, float ContactAreaM2)
{
    SoilFe3dResult Out;
    const float Area = std::max(1.0e-4f, ContactAreaM2);
    Out.ContactAreaM2 = Area;
    Out.LoadN = std::max(0.f, LoadN);
    Out.BearingPressurePa = Out.LoadN / Area;
    Out.ElementCount = SoilMeshNx * SoilMeshNy * SoilMeshNz;
    const SoilFeResult Column = SolveSoilColumn(Soil, Out.LoadN, Area);
    Out.ColumnSettlementM = Column.SettlementM;

    const int Nx = SoilMeshNx;
    const int Ny = SoilMeshNy;
    const int Nz = SoilMeshNz;
    const int NodeCount = (Nx + 1) * (Ny + 1) * (Nz + 1);
    const int Dof = NodeCount * 3;
    Out.DofCount = Dof;

    const float Width = SoilPatchWidthM;
    const float Depth = std::max(0.05f, Soil.ColumnDepthM);
    const float Dx = Width / static_cast<float>(Nx);
    const float Dy = Width / static_cast<float>(Ny);
    const float Dz = Depth / static_cast<float>(Nz);
    const float Origin = -0.5f * Width;
    const float ContactRadius = std::sqrt(Area / 3.14159265358979323846f);

    std::vector<float> NodeX(static_cast<size_t>(NodeCount));
    std::vector<float> NodeY(static_cast<size_t>(NodeCount));
    std::vector<float> NodeZ(static_cast<size_t>(NodeCount));
    for (int K = 0; K <= Nz; ++K)
    {
        for (int J = 0; J <= Ny; ++J)
        {
            for (int I = 0; I <= Nx; ++I)
            {
                const int Id = SoilNodeId(I, J, K);
                NodeX[static_cast<size_t>(Id)] = Origin + static_cast<float>(I) * Dx;
                NodeY[static_cast<size_t>(Id)] = Origin + static_cast<float>(J) * Dy;
                NodeZ[static_cast<size_t>(Id)] = static_cast<float>(K) * Dz;
            }
        }
    }

    std::unordered_map<std::uint64_t, float> Entries;
    Entries.reserve(static_cast<size_t>(Dof) * 40u);
    auto AddEntry = [&Entries](int Row, int Col, float Value) {
        const std::uint64_t Key = (static_cast<std::uint64_t>(static_cast<std::uint32_t>(Row)) << 32)
            | static_cast<std::uint32_t>(Col);
        Entries[Key] += Value;
    };

    for (int Ez = 0; Ez < Nz; ++Ez)
    {
        // Depth-stiffened E uses the same surface-origin z as the 1-D column.
        const float ZmidFromSurface = Depth - (static_cast<float>(Ez) + 0.5f) * Dz;
        const float Emod = Soil.YoungsModulusPa * (1.f + Soil.DepthStiffeningPerM * ZmidFromSurface);
        for (int Ey = 0; Ey < Ny; ++Ey)
        {
            for (int Ex = 0; Ex < Nx; ++Ex)
            {
                const int Conn[8] = {
                    SoilNodeId(Ex, Ey, Ez),
                    SoilNodeId(Ex + 1, Ey, Ez),
                    SoilNodeId(Ex + 1, Ey + 1, Ez),
                    SoilNodeId(Ex, Ey + 1, Ez),
                    SoilNodeId(Ex, Ey, Ez + 1),
                    SoilNodeId(Ex + 1, Ey, Ez + 1),
                    SoilNodeId(Ex + 1, Ey + 1, Ez + 1),
                    SoilNodeId(Ex, Ey + 1, Ez + 1)};
                float Xyz[8][3];
                for (int N = 0; N < 8; ++N)
                {
                    Xyz[N][0] = NodeX[static_cast<size_t>(Conn[N])];
                    Xyz[N][1] = NodeY[static_cast<size_t>(Conn[N])];
                    Xyz[N][2] = NodeZ[static_cast<size_t>(Conn[N])];
                }
                float Ke[24][24];
                ElementStiffnessHex8(Xyz, Emod, Soil.PoissonRatio, Ke);
                for (int A = 0; A < 8; ++A)
                {
                    for (int B = 0; B < 8; ++B)
                    {
                        for (int Ia = 0; Ia < 3; ++Ia)
                        {
                            for (int Ib = 0; Ib < 3; ++Ib)
                            {
                                AddEntry(Conn[A] * 3 + Ia, Conn[B] * 3 + Ib, Ke[A * 3 + Ia][B * 3 + Ib]);
                            }
                        }
                    }
                }
            }
        }
    }

    std::vector<char> Fixed(static_cast<size_t>(Dof), 0);
    for (int J = 0; J <= Ny; ++J)
    {
        for (int I = 0; I <= Nx; ++I)
        {
            const int Id = SoilNodeId(I, J, 0);
            Fixed[static_cast<size_t>(Id * 3)] = 1;
            Fixed[static_cast<size_t>(Id * 3 + 1)] = 1;
            Fixed[static_cast<size_t>(Id * 3 + 2)] = 1;
        }
    }

    // Drop assembled entries that touch a fixed DOF, then put 1 on the diagonal.
    std::unordered_map<std::uint64_t, float> Constrained;
    Constrained.reserve(Entries.size());
    for (const auto& Entry : Entries)
    {
        const int Row = static_cast<int>(Entry.first >> 32);
        const int Col = static_cast<int>(Entry.first & 0xffffffffu);
        if (Fixed[static_cast<size_t>(Row)] || Fixed[static_cast<size_t>(Col)])
        {
            continue;
        }
        Constrained[Entry.first] = Entry.second;
    }
    for (int I = 0; I < Dof; ++I)
    {
        if (Fixed[static_cast<size_t>(I)])
        {
            const std::uint64_t Key = (static_cast<std::uint64_t>(static_cast<std::uint32_t>(I)) << 32)
                | static_cast<std::uint32_t>(I);
            Constrained[Key] = 1.f;
        }
    }

    SparseCsr K;
    AssembleCsr(Dof, Constrained, K);

    std::vector<float> Rhs(static_cast<size_t>(Dof), 0.f);
    const float LoadRadius = ContactRadius + 0.51f * std::max(Dx, Dy);
    std::vector<int> LoadedNodes;
    for (int J = 0; J <= Ny; ++J)
    {
        for (int I = 0; I <= Nx; ++I)
        {
            const int Id = SoilNodeId(I, J, Nz);
            const float Rad = std::sqrt(
                NodeX[static_cast<size_t>(Id)] * NodeX[static_cast<size_t>(Id)]
                + NodeY[static_cast<size_t>(Id)] * NodeY[static_cast<size_t>(Id)]);
            if (Rad <= LoadRadius)
            {
                LoadedNodes.push_back(Id);
            }
        }
    }
    if (LoadedNodes.empty())
    {
        LoadedNodes.push_back(SoilNodeId(Nx / 2, Ny / 2, Nz));
    }
    const float Share = -Out.LoadN / static_cast<float>(LoadedNodes.size());
    for (int Id : LoadedNodes)
    {
        if (!Fixed[static_cast<size_t>(Id * 3 + 2)])
        {
            Rhs[static_cast<size_t>(Id * 3 + 2)] += Share;
        }
    }

    std::vector<float> U(static_cast<size_t>(Dof), 0.f);
    std::vector<float> Residual(static_cast<size_t>(Dof), 0.f);
    std::vector<float> Z(static_cast<size_t>(Dof), 0.f);
    std::vector<float> P(static_cast<size_t>(Dof), 0.f);
    std::vector<float> Ap(static_cast<size_t>(Dof), 0.f);
    std::vector<float> Diag(static_cast<size_t>(Dof), 1.f);
    for (int I = 0; I < Dof; ++I)
    {
        for (int Pidx = K.RowPtr[static_cast<size_t>(I)]; Pidx < K.RowPtr[static_cast<size_t>(I) + 1]; ++Pidx)
        {
            if (K.Col[static_cast<size_t>(Pidx)] == I)
            {
                Diag[static_cast<size_t>(I)] = std::max(1.0e-12f, std::fabs(K.Val[static_cast<size_t>(Pidx)]));
                break;
            }
        }
    }

    Residual = Rhs;
    const float RhsNorm = std::sqrt(std::max(1.0e-20f, Dot(Rhs, Rhs)));
    for (int I = 0; I < Dof; ++I)
    {
        Z[static_cast<size_t>(I)] = Residual[static_cast<size_t>(I)] / Diag[static_cast<size_t>(I)];
    }
    P = Z;
    float Rho = Dot(Residual, Z);
    int Iter = 0;
    float Rel = 1.f;
    for (; Iter < SoilCgMaxIterations; ++Iter)
    {
        MatVec(K, P, Ap);
        const float Pap = Dot(P, Ap);
        if (std::fabs(Pap) < 1.0e-20f)
        {
            break;
        }
        const float Alpha = Rho / Pap;
        for (int I = 0; I < Dof; ++I)
        {
            U[static_cast<size_t>(I)] += Alpha * P[static_cast<size_t>(I)];
            Residual[static_cast<size_t>(I)] -= Alpha * Ap[static_cast<size_t>(I)];
        }
        Rel = std::sqrt(std::max(0.f, Dot(Residual, Residual))) / RhsNorm;
        if (Rel <= SoilCgRelativeTolerance)
        {
            ++Iter;
            break;
        }
        for (int I = 0; I < Dof; ++I)
        {
            Z[static_cast<size_t>(I)] = Residual[static_cast<size_t>(I)] / Diag[static_cast<size_t>(I)];
        }
        const float RhoNext = Dot(Residual, Z);
        const float Beta = Rho > 1.0e-30f ? (RhoNext / Rho) : 0.f;
        for (int I = 0; I < Dof; ++I)
        {
            P[static_cast<size_t>(I)] = Z[static_cast<size_t>(I)] + Beta * P[static_cast<size_t>(I)];
        }
        Rho = RhoNext;
    }
    Out.CgIterations = Iter;
    Out.ResidualRel = Rel;
    Out.bConverged = Rel <= SoilCgRelativeTolerance && std::isfinite(Rel);

    float MaxSink = 0.f;
    for (int Id : LoadedNodes)
    {
        MaxSink = std::max(MaxSink, -U[static_cast<size_t>(Id * 3 + 2)]);
    }
    if (!Out.bConverged || !std::isfinite(MaxSink) || MaxSink < 0.f)
    {
        Out.bUsedColumnFallback = true;
        Out.SettlementM = Column.SettlementM;
    }
    else
    {
        Out.SettlementM = MaxSink;
    }
    Out.EquivalentStiffnessNPerM = Out.SettlementM > 1.0e-12f ? (Out.LoadN / Out.SettlementM) : 0.f;
    return Out;
}

SoilFe3dResult SolveSoilContact(const SoilProfile& Soil, float LoadN, float ContactAreaM2)
{
    return SolveSoilContinuum3d(Soil, LoadN, ContactAreaM2);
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
    const SoilFe3dResult Fe = SolveSoilContact(Soil, WeightN, Area);
    const float ContactZ = SurfaceZMeters + Radius - Fe.SettlementM;
    if (Body.PositionM.Z > ContactZ)
    {
        return false;
    }

    // Impulse contact on the FE-settled plane. Do not also inject a Winkler
    // spring Δv from rigid-plane penetration; that double-counts the bounce.
    Body.PositionM.Z = ContactZ;
    if (Body.VelocityMps.Z < 0.f)
    {
        const float Restitution = Clamp(Soil.Restitution, 0.f, 1.f);
        Body.VelocityMps.Z = -Body.VelocityMps.Z * Restitution;
        if (Body.VelocityMps.Z < 0.05f)
        {
            Body.VelocityMps.Z = 0.f;
        }
    }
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

void StepCraft(CraftBody& Craft, const CraftCommand& Command, float AltitudeMeters, float DeltaSeconds, const LocalWeatherSample* FileWeather)
{
    if (DeltaSeconds <= 0.f)
    {
        return;
    }

    const AtmosphereSample Air = SampleSurveyAtmosphere(AltitudeMeters, FileWeather);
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

ThirdBodySample SampleThirdBodyGravity(float AltitudeMeters, float MoonDistanceM, float SunDistanceM)
{
    ThirdBodySample Out;
    Out.AltitudeMeters = std::max(0.f, AltitudeMeters);
    Out.MoonDistanceM = std::max(1.0e6f, MoonDistanceM);
    Out.SunDistanceM = std::max(1.0e9f, SunDistanceM);
    const float Radius = EarthMeanRadiusM + Out.AltitudeMeters;
    Out.MoonAccelMps2 = MoonGravitationalParameterM3PerS2 / (Out.MoonDistanceM * Out.MoonDistanceM);
    Out.SunAccelMps2 = SunGravitationalParameterM3PerS2 / (Out.SunDistanceM * Out.SunDistanceM);
    const float MoonD3 = Out.MoonDistanceM * Out.MoonDistanceM * Out.MoonDistanceM;
    const float SunD3 = Out.SunDistanceM * Out.SunDistanceM * Out.SunDistanceM;
    Out.MoonTideMps2 = 2.f * MoonGravitationalParameterM3PerS2 * Radius / MoonD3;
    Out.SunTideMps2 = 2.f * SunGravitationalParameterM3PerS2 * Radius / SunD3;
    return Out;
}

ReentryFlight FlyReentryDiagnostic(
    float StartAltitudeM,
    float StartSpeedMps,
    float FlightPathDeg,
    float NoseRadiusM,
    float MassKg,
    float DragCoefficient,
    float AreaM2)
{
    ReentryFlight Out;
    Out.StartAltitudeM = std::max(0.f, StartAltitudeM);
    Out.StartSpeedMps = std::max(0.f, StartSpeedMps);
    Out.FlightPathDeg = FlightPathDeg;
    const float Mass = std::max(0.001f, MassKg);
    const float Area = std::max(1.0e-4f, AreaM2);
    const float Cd = std::max(0.f, DragCoefficient);
    const float Rn = std::max(0.01f, NoseRadiusM);
    const float Gamma = FlightPathDeg * (3.14159265358979323846f / 180.f);
    float Altitude = Out.StartAltitudeM;
    float Downrange = 0.f;
    float Vx = Out.StartSpeedMps * std::cos(Gamma);
    float Vz = Out.StartSpeedMps * std::sin(Gamma);
    const float Dt = ReentryDiagnosticDtSeconds;
    const int MaxSteps = static_cast<int>(ReentryDiagnosticMaxTimeS / Dt);

    while (Out.StepCount < MaxSteps && Altitude > 0.f)
    {
        const float Speed = std::sqrt(Vx * Vx + Vz * Vz);
        const AtmosphereSample Air = SampleIsa(Altitude);
        const float Radius = EarthMeanRadiusM + Altitude;
        const float Gravity = EarthGravitationalParameterM3PerS2 / (Radius * Radius);
        float Ax = 0.f;
        float Az = -Gravity;
        float DragAccel = 0.f;
        if (Speed > 1.0e-4f && Air.DensityKgPerM3 > 0.f && Cd > 0.f)
        {
            const float DragN = 0.5f * Air.DensityKgPerM3 * Cd * Area * Speed * Speed;
            DragAccel = DragN / Mass;
            Ax -= DragAccel * (Vx / Speed);
            Az -= DragAccel * (Vz / Speed);
        }
        const float Heat = SuttonGravesHeatFluxWPerM2(Air.DensityKgPerM3, Speed, Rn);
        const float Mach = Air.SpeedOfSoundMps > 1.f ? (Speed / Air.SpeedOfSoundMps) : 0.f;
        if (Heat > Out.PeakHeatFluxWPerM2)
        {
            Out.PeakHeatFluxWPerM2 = Heat;
            Out.PeakHeatAltitudeM = Altitude;
        }
        Out.PeakDecelerationMps2 = std::max(Out.PeakDecelerationMps2, DragAccel);
        Out.PeakMach = std::max(Out.PeakMach, Mach);
        Out.HeatLoadJPerM2 += Heat * Dt;

        Vx += Ax * Dt;
        Vz += Az * Dt;
        Downrange += Vx * Dt;
        Altitude += Vz * Dt;
        Out.TimeS += Dt;
        ++Out.StepCount;
        if (Altitude <= 0.f)
        {
            Altitude = 0.f;
            Out.bReachedSurface = true;
            break;
        }
    }

    Out.EndAltitudeM = std::max(0.f, Altitude);
    Out.EndSpeedMps = std::sqrt(Vx * Vx + Vz * Vz);
    Out.DownrangeM = Downrange;
    return Out;
}

ReentryFlight FlyDefaultProbeReentry()
{
    return FlyReentryDiagnostic(
        DefaultReentryAltitudeM,
        DefaultReentrySpeedMps,
        DefaultReentryFlightPathDeg,
        ProbeRadiusM,
        ProbeMassKg,
        ProbeDragCoefficient,
        SphereReferenceAreaM2(ProbeRadiusM));
}

float FallImpactSpeedMps(float DropHeightM)
{
    const float Height = std::max(0.f, DropHeightM);
    return std::sqrt(2.f * StandardGravityMetersPerSecond2 * Height);
}

float FallKineticEnergyJ(float MassKg, float SpeedMps)
{
    const float Speed = std::max(0.f, SpeedMps);
    return 0.5f * std::max(0.f, MassKg) * Speed * Speed;
}

float FallReadinessDamage(float KineticEnergyJ)
{
    const float ReferenceJ = FallKineticEnergyJ(ExplorerMassKg, FallImpactSpeedMps(SurveyFallHeightM));
    if (ReferenceJ <= 1.0e-6f)
    {
        return 0.f;
    }
    // 20 m survey-field drop maps to the existing 35 readiness cost. Hop-scale KE stays below 1.
    const float Scaled = 35.f * std::max(0.f, KineticEnergyJ) / ReferenceJ;
    return Clamp(Scaled, 0.f, 100.f);
}

FallHazardSample SampleFallHazard(float DropHeightM, float ImpactSpeedMps)
{
    FallHazardSample Out;
    Out.DropHeightM = std::max(0.f, DropHeightM);
    Out.ImpactSpeedMps = ImpactSpeedMps >= 0.f ? ImpactSpeedMps : FallImpactSpeedMps(Out.DropHeightM);
    Out.KineticEnergyJ = FallKineticEnergyJ(ExplorerMassKg, Out.ImpactSpeedMps);
    Out.ReadinessDamage = FallReadinessDamage(Out.KineticEnergyJ);
    return Out;
}

int ConsumePawnFixedSteps(float& AccumulatorSeconds, float FrameDtSeconds, int MaxSubsteps)
{
    if (!(FrameDtSeconds > 0.f) || !std::isfinite(FrameDtSeconds))
    {
        return 0;
    }
    AccumulatorSeconds += FrameDtSeconds;
    const int Cap = std::max(1, MaxSubsteps);
    int Steps = 0;
    while (AccumulatorSeconds + 1.0e-8f >= PawnFixedDtSeconds && Steps < Cap)
    {
        AccumulatorSeconds -= PawnFixedDtSeconds;
        ++Steps;
    }
    if (Steps >= Cap && AccumulatorSeconds > PawnFixedDtSeconds)
    {
        AccumulatorSeconds = 0.f;
    }
    return Steps;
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
    const float ProbeArea = SphereReferenceAreaM2(ProbeRadiusM);
    const float ProbeLoadN = ProbeMassKg * StandardGravityMetersPerSecond2;
    const SoilFeResult Compacted = SolveSoilColumn(CompactedSoilProfile(), ProbeLoadN, ProbeArea);
    const SoilFeResult Soft = SolveSoilColumn(SoftSoilProfile(0.72f, 0.58f), ProbeLoadN, ProbeArea);
    const SoilFe3dResult Compacted3d = SolveSoilContact(CompactedSoilProfile(), ProbeLoadN, ProbeArea);
    const SoilFe3dResult Soft3d = SolveSoilContact(SoftSoilProfile(0.72f, 0.58f), ProbeLoadN, ProbeArea);
    const ReentrySample Re = SampleReentry(80000.f, 7500.f, ProbeRadiusM);
    const ReentryFlight Flown = FlyDefaultProbeReentry();
    const ThirdBodySample Tide = SampleThirdBodyGravity(0.f);
    const FallHazardSample Fall = SampleFallHazard(SurveyFallHeightM);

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
           << "Third-body diagnostic: Moon tide " << FormatFixed(Tide.MoonTideMps2, 8)
           << " m/s^2  Sun tide " << FormatFixed(Tide.SunTideMps2, 8)
           << " m/s^2  (VTOL still uses Earth local g)\n"
           << "Reentry diagnostic 80 km / 7.5 km/s: q=" << FormatFixed(Re.HeatFluxWPerM2, 0)
           << " W/m^2  corridor=" << (Re.bInCorridor ? "yes" : "no") << "\n"
           << "Flown probe reentry: t=" << FormatFixed(Flown.TimeS, 1)
           << " s  peak q=" << FormatFixed(Flown.PeakHeatFluxWPerM2, 0)
           << " W/m^2 at " << FormatFixed(Flown.PeakHeatAltitudeM / 1000.f, 1)
           << " km  peak decel=" << FormatFixed(Flown.PeakDecelerationMps2, 1)
           << " m/s^2  surface=" << (Flown.bReachedSurface ? "yes" : "no") << "\n"
           << "Explorer: mass " << FormatFixed(ExplorerMassKg, 1)
           << " kg  walk " << FormatFixed(PreferredWalkSpeedMps, 2)
           << " m/s  jog " << FormatFixed(RecreationalJogSpeedMps, 2)
           << " m/s  jump " << FormatFixed(RecreationalJumpHeightM, 2) << " m\n"
           << "Fall hazard 20 m: v=" << FormatFixed(Fall.ImpactSpeedMps, 2)
           << " m/s  KE=" << FormatFixed(Fall.KineticEnergyJ, 0)
           << " J  readiness=" << FormatFixed(Fall.ReadinessDamage, 1) << "\n"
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
           << "  Iyaw=" << FormatFixed(CraftI.Izz, 3) << " kg m^2"
           << "  pawn dt=" << FormatFixed(PawnFixedDtSeconds, 5) << " s\n"
           << "Contact: compacted-soil mu_s=" << FormatFixed(CompactedSoilStaticFriction, 2)
           << "  mu_k=" << FormatFixed(CompactedSoilKineticFriction, 2) << "\n"
           << "FE soil 2.00 m / 8-element column: compacted settle "
           << FormatFixed(Compacted.SettlementM * 1000.f, 4) << " mm  soft settle "
           << FormatFixed(Soft.SettlementM * 1000.f, 4) << " mm under probe weight\n"
           << "3-D continuum " << SoilMeshNx << "x" << SoilMeshNy << "x" << SoilMeshNz
           << " hex8: compacted settle " << FormatFixed(Compacted3d.SettlementM * 1000.f, 4)
           << " mm  soft settle " << FormatFixed(Soft3d.SettlementM * 1000.f, 4)
           << " mm  CG " << Compacted3d.CgIterations
           << "  fallback=" << (Compacted3d.bUsedColumnFallback ? "1-D" : "no") << "\n"
           << ClaimLimit();
    return Stream.str();
}

std::string ClaimLimit()
{
    return "SI physics uses standard gravity, inverse-square local g, ISA layers, quadratic drag, "
           "Coulomb contact, a 1-D finite-element soil column, a 3-D hex8 continuum soil patch with "
           "1-D fallback, orbital diagnostics, Moon/Sun third-body diagnostics, a flown Sutton-Graves "
           "reentry trajectory, rigid-body inertia tensors, fall kinetic energy, and a 60 Hz craft "
           "integrator. Values are inspectable simulation parameters, not a laboratory measurement, "
           "not a certified ISA product, not laboratory soil cores, not an ephemeris, and not a physical experiment. "
           "The 18 kg survey VTOL cannot fly the reentry or third-body paths.";
}

} // namespace OUPhysics
