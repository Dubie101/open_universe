#pragma once

// Portable SI physics kernel for the survey field.
// Gravity, ISA atmosphere, quadratic drag, contact impulse, human locomotion,
// craft hover/thrust, 1-D finite-element soil contact, inverse-square local
// gravity, orbital diagnostics, reentry heating, and rigid-body inertia all
// use inspectable SI values. Unreal-free so tools/test_survey_session.cpp
// exercises the same math. This is a labeled simulation of standard physical
// models — not a laboratory measurement, not a certified ISA product, and not
// a physical experiment.

#include <string>

namespace OUPhysics
{

// Standard gravity (3rd CGPM, 1901). Unreal Z uses centimetres, so g = 980.665 cm/s^2.
constexpr float StandardGravityMetersPerSecond2 = 9.80665f;
constexpr float StandardGravityCmPerSecond2 = 980.665f;

// WGS84 / IERS Earth constants used for inverse-square gravity and orbital diagnostics.
constexpr float EarthMeanRadiusM = 6371000.f;
constexpr float EarthGravitationalParameterM3PerS2 = 3.986004418e14f;
constexpr float NewtonianG = 6.67430e-11f;
constexpr float CrustDensityKgPerM3 = 2670.f;
constexpr float FreeAirGradientPerM = 3.086e-6f;
constexpr float KarmanLineMeters = 100000.f;

// ICAO / ISO 2533 International Standard Atmosphere.
constexpr float IsaSeaLevelTemperatureK = 288.15f;
constexpr float IsaSeaLevelPressurePa = 101325.f;
constexpr float IsaTroposphereLapseKPerM = 0.0065f;
constexpr float DryAirGasConstantJPerKgK = 287.05287f;
constexpr float IsaSeaLevelDensityKgPerM3 = 1.225f;
constexpr float IsaTropopauseMeters = 11000.f;
constexpr float IsaTropopauseTemperatureK = 216.65f;
constexpr float IsaCeilingMeters = 86000.f;
constexpr float AirGamma = 1.4f;

// Adult field explorer with kit. Preferred walk ~1.40 m/s; recreational jog ~3.20 m/s.
constexpr float ExplorerMassKg = 80.f;
constexpr float PreferredWalkSpeedMps = 1.40f;
constexpr float RecreationalJogSpeedMps = 3.20f;
constexpr float BuilderWalkSpeedMps = 1.30f;
constexpr float WalkAccelMps2 = 2.00f;
constexpr float WalkBrakeMps2 = 3.00f;
// Recreational vertical hop; takeoff speed is sqrt(2 g h).
constexpr float RecreationalJumpHeightM = 0.40f;
// Little mid-air steering once the feet leave the ground.
constexpr float WalkAirControl = 0.12f;

// Instrumented aluminium survey sphere dropped onto the twin mesh.
constexpr float ProbeMassKg = 2.50f;
constexpr float ProbeRadiusM = 0.10f;
constexpr float ProbeDragCoefficient = 0.47f;
constexpr float ProbeRestitution = 0.22f;
constexpr float AluminiumDensityKgPerM3 = 2700.f;
constexpr float CompactedSoilStaticFriction = 0.60f;
constexpr float CompactedSoilKineticFriction = 0.45f;

// Small survey VTOL. Collision sphere matches the in-world craft pawn.
constexpr float CraftMassKg = 18.0f;
constexpr float CraftRadiusM = 0.90f;
constexpr float CraftLengthM = 1.20f;
constexpr float CraftDiameterM = 0.70f;
constexpr float CraftDragCoefficient = 0.90f;
constexpr float CraftHoverThrustToWeight = 1.15f;
constexpr float CraftMaxThrustToWeight = 2.00f;
constexpr float CraftBoostThrustToWeight = 2.40f;

// 1-D finite-element soil column. Mechanical values are inspectable fixtures
// drawn from published compacted-fill / soft-clay ranges, not laboratory cores.
constexpr int SoilElementCount = 8;
constexpr float SoilColumnDepthM = 2.00f;
constexpr float CompactedSoilYoungsPa = 80.0e6f;
constexpr float CompactedSoilPoisson = 0.30f;
constexpr float CompactedSoilBulkDensityKgPerM3 = 1900.f;
constexpr float SoftSoilYoungsPa = 8.0e6f;
constexpr float SoftSoilPoisson = 0.35f;
constexpr float SoftSoilBulkDensityKgPerM3 = 1650.f;
constexpr float SoilDepthStiffeningPerM = 0.35f;

struct Vec3
{
    float X = 0.f;
    float Y = 0.f;
    float Z = 0.f;
};

struct InertiaTensor
{
    float Ixx = 0.f;
    float Iyy = 0.f;
    float Izz = 0.f;
};

struct AtmosphereSample
{
    float AltitudeMeters = 0.f;
    float TemperatureK = IsaSeaLevelTemperatureK;
    float PressurePa = IsaSeaLevelPressurePa;
    float DensityKgPerM3 = IsaSeaLevelDensityKgPerM3;
    float DensityRatio = 1.f;
    float SpeedOfSoundMps = 340.3f;
};

struct RigidBody
{
    Vec3 PositionM;
    Vec3 VelocityMps;
    Vec3 AngularVelocityRadps;
    float MassKg = 1.f;
    float RadiusM = 0.1f;
    float DragCoefficient = 0.47f;
    float ReferenceAreaM2 = 0.0314159f;
    float TerrainHeightM = 0.f;
    InertiaTensor Inertia;
};

struct ContactMaterial
{
    float Restitution = ProbeRestitution;
    float KineticFriction = CompactedSoilKineticFriction;
};

struct SoilProfile
{
    float YoungsModulusPa = CompactedSoilYoungsPa;
    float PoissonRatio = CompactedSoilPoisson;
    float BulkDensityKgPerM3 = CompactedSoilBulkDensityKgPerM3;
    float Moisture = 0.18f;
    float Compliance = 0.12f;
    float StaticFriction = CompactedSoilStaticFriction;
    float KineticFriction = CompactedSoilKineticFriction;
    float Restitution = ProbeRestitution;
    float ColumnDepthM = SoilColumnDepthM;
    float DepthStiffeningPerM = SoilDepthStiffeningPerM;
    int ElementCount = SoilElementCount;
};

struct SoilFeResult
{
    float SettlementM = 0.f;
    float EquivalentStiffnessNPerM = 0.f;
    float BearingPressurePa = 0.f;
    float OedometricModulusPa = 0.f;
    float ContactAreaM2 = 0.f;
    float LoadN = 0.f;
    int ElementCount = SoilElementCount;
};

struct GravitySample
{
    float AltitudeMeters = 0.f;
    float TerrainHeightM = 0.f;
    float InverseSquareMps2 = StandardGravityMetersPerSecond2;
    float FreeAirMps2 = 0.f;
    float BouguerMps2 = 0.f;
    float LocalMps2 = StandardGravityMetersPerSecond2;
};

struct OrbitalState
{
    float RadiusM = EarthMeanRadiusM;
    float SpeedMps = 0.f;
    float CircularSpeedMps = 0.f;
    float EscapeSpeedMps = 0.f;
    float SpecificEnergyJPerKg = 0.f;
    bool bBound = true;
    bool bOrbital = false;
};

struct ReentrySample
{
    float AltitudeMeters = 0.f;
    float SpeedMps = 0.f;
    float Mach = 0.f;
    float DensityKgPerM3 = 0.f;
    float HeatFluxWPerM2 = 0.f;
    float NoseRadiusM = ProbeRadiusM;
    bool bInCorridor = false;
};

struct CraftCommand
{
    float Forward = 0.f;
    float Right = 0.f;
    float Vertical = 0.f;
    bool bBoost = false;
    bool bAltitudeHold = true;
    bool bPropellantAvailable = true;
    float YawDegrees = 0.f;
    // Accepted for API completeness; survey VTOL translation ignores camera pitch.
    float PitchDegrees = 0.f;
};

struct CraftBody
{
    RigidBody Body;
    float LastThrustNewtons = 0.f;
    float LastDensityRatio = 1.f;
    float LastSpeedMps = 0.f;
    float LastLocalGravityMps2 = StandardGravityMetersPerSecond2;
};

float MetersToCm(float Meters);
float CmToMeters(float Cm);
float JumpTakeoffSpeedMps();
float SphereReferenceAreaM2(float RadiusM);

AtmosphereSample SampleIsa(float AltitudeMeters);
float AtmosphereDensityRatio(float AltitudeMeters);
float SpeedOfSoundMps(float TemperatureK);

GravitySample SampleLocalGravity(float AltitudeMeters, float TerrainHeightM = 0.f);
float LocalGravityMps2(float AltitudeMeters, float TerrainHeightM = 0.f);
Vec3 GravityAcceleration();
Vec3 LocalGravityAcceleration(float AltitudeMeters, float TerrainHeightM = 0.f);

OrbitalState SampleOrbit(float AltitudeMeters, float SpeedMps);
ReentrySample SampleReentry(float AltitudeMeters, float SpeedMps, float NoseRadiusM);
float SuttonGravesHeatFluxWPerM2(float DensityKgPerM3, float SpeedMps, float NoseRadiusM);

Vec3 QuadraticDragForce(const Vec3& VelocityMps, float DensityKgPerM3, float DragCoefficient, float AreaM2);
float TerminalSpeedMps(float MassKg, float DensityKgPerM3, float DragCoefficient, float AreaM2);

InertiaTensor SolidSphereInertia(float MassKg, float RadiusM);
InertiaTensor ThickSphericalShellInertia(float MassKg, float OuterRadiusM, float InnerRadiusM);
InertiaTensor ProbeInertia();
float ProbeInnerRadiusM();
InertiaTensor CraftInertia();

SoilProfile CompactedSoilProfile();
SoilProfile SoftSoilProfile(float Moisture, float Compliance);
SoilProfile SoilProfileFromLabels(float Moisture, float Compliance);
float ConstrainedModulusPa(float YoungsModulusPa, float PoissonRatio);
SoilFeResult SolveSoilColumn(const SoilProfile& Soil, float LoadN, float ContactAreaM2);
ContactMaterial ContactFromSoil(const SoilProfile& Soil);

// Semi-implicit Euler. ExtraForceN is thrust or other applied force. Density 0 disables drag.
// Gravity is inverse-square local g at the body altitude, plus a Bouguer plate from terrain height.
void StepRigidBody(RigidBody& Body, float DeltaSeconds, const Vec3& ExtraForceN, float DensityKgPerM3);
void StepAngular(RigidBody& Body, const Vec3& TorqueNm, float DeltaSeconds);

// Resolve contact with a horizontal plane at SurfaceZMeters. Returns true if a contact was resolved.
bool ResolveHorizontalContact(RigidBody& Body, float SurfaceZMeters, const ContactMaterial& Material);
// FE soil contact: spring from the 1-D column, Coulomb friction, soil restitution.
bool ResolveSoilContact(RigidBody& Body, float SurfaceZMeters, const SoilProfile& Soil, float DeltaSeconds);
// Coulomb kinetic friction on horizontal speed: Δv = mu_k * g * dt.
void ApplyKineticFriction(Vec3& VelocityMps, float DeltaSeconds, float KineticFriction);

CraftBody MakeDefaultCraft();
RigidBody MakeDefaultProbe(float HeightMeters);

// Integrate one craft step: rotor thrust (density-scaled), ISA drag, local gravity, optional hover.
void StepCraft(CraftBody& Craft, const CraftCommand& Command, float AltitudeMeters, float DeltaSeconds);
// Rotor force budget after density and flameout. Used so propellant burn tracks actual thrust.
float CraftAvailableThrustN(const CraftCommand& Command, float DensityRatio);
// LastThrustNewtons / available thrust, clamped to [0, 1]. Full descend collective is near 0.
float CraftBurnFraction(const CraftBody& Craft, const CraftCommand& Command);

std::string FormatHudLine(const AtmosphereSample& Air, float CraftSpeedMps, bool bPiloting);
std::string FormatStatusText();
std::string ClaimLimit();

} // namespace OUPhysics
