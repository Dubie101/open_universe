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

AtmosphereSample SampleIsa(float AltitudeMeters)
{
    AtmosphereSample Out;
    const float H = std::max(0.f, AltitudeMeters);
    Out.AltitudeMeters = H;

    const float Rho0 = IsaSeaLevelDensityFromEquation();
    if (H <= IsaTropopauseMeters)
    {
        Out.TemperatureK = IsaSeaLevelTemperatureK - IsaTroposphereLapseKPerM * H;
        const float Exponent = StandardGravityMetersPerSecond2
            / (DryAirGasConstantJPerKgK * IsaTroposphereLapseKPerM);
        const float TempRatio = Out.TemperatureK / IsaSeaLevelTemperatureK;
        Out.PressurePa = IsaSeaLevelPressurePa * std::pow(TempRatio, Exponent);
    }
    else
    {
        const float TropopauseTemp = IsaSeaLevelTemperatureK - IsaTroposphereLapseKPerM * IsaTropopauseMeters;
        const float Exponent = StandardGravityMetersPerSecond2
            / (DryAirGasConstantJPerKgK * IsaTroposphereLapseKPerM);
        const float TropopausePressure = IsaSeaLevelPressurePa
            * std::pow(TropopauseTemp / IsaSeaLevelTemperatureK, Exponent);
        Out.TemperatureK = IsaTropopauseTemperatureK;
        const float DeltaH = H - IsaTropopauseMeters;
        Out.PressurePa = TropopausePressure
            * std::exp(-StandardGravityMetersPerSecond2 * DeltaH
                / (DryAirGasConstantJPerKgK * IsaTropopauseTemperatureK));
    }

    Out.DensityKgPerM3 = Out.PressurePa / (DryAirGasConstantJPerKgK * Out.TemperatureK);
    Out.DensityRatio = Rho0 > 0.f ? (Out.DensityKgPerM3 / Rho0) : 1.f;
    Out.DensityRatio = Clamp(Out.DensityRatio, 0.f, 1.f);
    return Out;
}

float AtmosphereDensityRatio(float AltitudeMeters)
{
    return SampleIsa(AltitudeMeters).DensityRatio;
}

Vec3 GravityAcceleration()
{
    return Vec3{0.f, 0.f, -StandardGravityMetersPerSecond2};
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

void StepRigidBody(RigidBody& Body, float DeltaSeconds, const Vec3& ExtraForceN, float DensityKgPerM3)
{
    if (DeltaSeconds <= 0.f)
    {
        return;
    }
    const float Mass = std::max(0.001f, Body.MassKg);
    const Vec3 GravityForce = Scale(GravityAcceleration(), Mass);
    const Vec3 Drag = QuadraticDragForce(
        Body.VelocityMps, DensityKgPerM3, Body.DragCoefficient, Body.ReferenceAreaM2);
    const Vec3 Accel = Scale(Add(Add(GravityForce, Drag), ExtraForceN), 1.f / Mass);
    Body.VelocityMps = Add(Body.VelocityMps, Scale(Accel, DeltaSeconds));
    Body.PositionM = Add(Body.PositionM, Scale(Body.VelocityMps, DeltaSeconds));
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

    const float WeightN = Craft.Body.MassKg * StandardGravityMetersPerSecond2;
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

    StepRigidBody(Craft.Body, DeltaSeconds, Thrust, Air.DensityKgPerM3);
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
    std::ostringstream Stream;
    Stream << "PHYS g=" << FormatFixed(StandardGravityMetersPerSecond2, 5)
           << "  rho=" << FormatFixed(Air.DensityKgPerM3, 3)
           << "  walk=" << FormatFixed(PreferredWalkSpeedMps, 2) << "m/s";
    if (bPiloting)
    {
        Stream << "  craft=" << FormatFixed(CraftSpeedMps, 1) << "m/s";
    }
    return Stream.str();
}

std::string FormatStatusText()
{
    const AtmosphereSample Sea = SampleIsa(0.f);
    const AtmosphereSample Survey = SampleIsa(1500.f);
    std::ostringstream Stream;
    Stream << "SI PHYSICS KERNEL\n"
           << "Standard gravity: " << FormatFixed(StandardGravityMetersPerSecond2, 5) << " m/s^2\n"
           << "ISA sea level: T=" << FormatFixed(Sea.TemperatureK, 2)
           << " K  p=" << FormatFixed(Sea.PressurePa, 0)
           << " Pa  rho=" << FormatFixed(Sea.DensityKgPerM3, 4) << " kg/m^3\n"
           << "ISA 1500 m: T=" << FormatFixed(Survey.TemperatureK, 2)
           << " K  p=" << FormatFixed(Survey.PressurePa, 0)
           << " Pa  rho=" << FormatFixed(Survey.DensityKgPerM3, 4)
           << " kg/m^3  ratio=" << FormatFixed(Survey.DensityRatio, 3) << "\n"
           << "Explorer: mass " << FormatFixed(ExplorerMassKg, 1)
           << " kg  walk " << FormatFixed(PreferredWalkSpeedMps, 2)
           << " m/s  jog " << FormatFixed(RecreationalJogSpeedMps, 2)
           << " m/s  jump " << FormatFixed(RecreationalJumpHeightM, 2) << " m\n"
           << "Probe: " << FormatFixed(ProbeMassKg, 2) << " kg  r="
           << FormatFixed(ProbeRadiusM, 2) << " m  Cd="
           << FormatFixed(ProbeDragCoefficient, 2)
           << "  e=" << FormatFixed(ProbeRestitution, 2) << "\n"
           << "Craft: " << FormatFixed(CraftMassKg, 1) << " kg  T/W "
           << FormatFixed(CraftMaxThrustToWeight, 2)
           << "  hover command T/W 1.00  hover reserve T/W "
           << FormatFixed(CraftHoverThrustToWeight, 2) << "\n"
           << "Contact: compacted-soil mu_s=" << FormatFixed(CompactedSoilStaticFriction, 2)
           << "  mu_k=" << FormatFixed(CompactedSoilKineticFriction, 2) << "\n"
           << ClaimLimit();
    return Stream.str();
}

std::string ClaimLimit()
{
    return "SI physics uses standard gravity, ISA troposphere/stratosphere density, quadratic drag, "
           "and Coulomb contact. Values are inspectable simulation parameters, not a laboratory "
           "measurement, not a certified ISA product, and not a physical experiment.";
}

} // namespace OUPhysics
