#pragma once

// Portable SI physics kernel for the survey field.
// Gravity, ISA atmosphere, quadratic drag, contact impulse, human locomotion,
// craft hover/thrust, and the survey probe all use inspectable SI values.
// Unreal-free so tools/test_survey_session.cpp exercises the same math.
// This is a labeled simulation of standard physical models — not a laboratory
// measurement, not a certified ISA product, and not a physical experiment.

#include <string>

namespace OUPhysics
{

// Standard gravity (3rd CGPM, 1901). Unreal Z uses centimetres, so g = 980.665 cm/s^2.
constexpr float StandardGravityMetersPerSecond2 = 9.80665f;
constexpr float StandardGravityCmPerSecond2 = 980.665f;

// ICAO / ISO 2533 International Standard Atmosphere, sea-level troposphere.
constexpr float IsaSeaLevelTemperatureK = 288.15f;
constexpr float IsaSeaLevelPressurePa = 101325.f;
constexpr float IsaTroposphereLapseKPerM = 0.0065f;
constexpr float DryAirGasConstantJPerKgK = 287.05287f;
constexpr float IsaSeaLevelDensityKgPerM3 = 1.225f;
constexpr float IsaTropopauseMeters = 11000.f;
constexpr float IsaTropopauseTemperatureK = 216.65f;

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
constexpr float CompactedSoilStaticFriction = 0.60f;
constexpr float CompactedSoilKineticFriction = 0.45f;

// Small survey VTOL. Collision sphere matches the in-world craft pawn.
constexpr float CraftMassKg = 18.0f;
constexpr float CraftRadiusM = 0.90f;
constexpr float CraftDragCoefficient = 0.90f;
constexpr float CraftHoverThrustToWeight = 1.15f;
constexpr float CraftMaxThrustToWeight = 2.00f;
constexpr float CraftBoostThrustToWeight = 2.40f;

struct Vec3
{
    float X = 0.f;
    float Y = 0.f;
    float Z = 0.f;
};

struct AtmosphereSample
{
    float AltitudeMeters = 0.f;
    float TemperatureK = IsaSeaLevelTemperatureK;
    float PressurePa = IsaSeaLevelPressurePa;
    float DensityKgPerM3 = IsaSeaLevelDensityKgPerM3;
    float DensityRatio = 1.f;
};

struct RigidBody
{
    Vec3 PositionM;
    Vec3 VelocityMps;
    float MassKg = 1.f;
    float RadiusM = 0.1f;
    float DragCoefficient = 0.47f;
    float ReferenceAreaM2 = 0.0314159f;
};

struct ContactMaterial
{
    float Restitution = ProbeRestitution;
    float KineticFriction = CompactedSoilKineticFriction;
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
};

float MetersToCm(float Meters);
float CmToMeters(float Cm);
float JumpTakeoffSpeedMps();
float SphereReferenceAreaM2(float RadiusM);

AtmosphereSample SampleIsa(float AltitudeMeters);
float AtmosphereDensityRatio(float AltitudeMeters);

Vec3 GravityAcceleration();
Vec3 QuadraticDragForce(const Vec3& VelocityMps, float DensityKgPerM3, float DragCoefficient, float AreaM2);
float TerminalSpeedMps(float MassKg, float DensityKgPerM3, float DragCoefficient, float AreaM2);

// Semi-implicit Euler. ExtraForceN is thrust or other applied force. Density 0 disables drag.
void StepRigidBody(RigidBody& Body, float DeltaSeconds, const Vec3& ExtraForceN, float DensityKgPerM3);

// Resolve contact with a horizontal plane at SurfaceZMeters. Returns true if a contact was resolved.
bool ResolveHorizontalContact(RigidBody& Body, float SurfaceZMeters, const ContactMaterial& Material);
// Coulomb kinetic friction on horizontal speed: Δv = mu_k * g * dt.
void ApplyKineticFriction(Vec3& VelocityMps, float DeltaSeconds, float KineticFriction);

CraftBody MakeDefaultCraft();
RigidBody MakeDefaultProbe(float HeightMeters);

// Integrate one craft step: rotor thrust (density-scaled), ISA drag, Earth gravity, optional hover.
void StepCraft(CraftBody& Craft, const CraftCommand& Command, float AltitudeMeters, float DeltaSeconds);
// Rotor force budget after density and flameout. Used so propellant burn tracks actual thrust.
float CraftAvailableThrustN(const CraftCommand& Command, float DensityRatio);
// LastThrustNewtons / available thrust, clamped to [0, 1]. Full descend collective is near 0.
float CraftBurnFraction(const CraftBody& Craft, const CraftCommand& Command);

std::string FormatHudLine(const AtmosphereSample& Air, float CraftSpeedMps, bool bPiloting);
std::string FormatStatusText();
std::string ClaimLimit();

} // namespace OUPhysics
