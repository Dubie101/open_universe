#include "OUFlight.h"

#include "OUPhysics.h"

#include <algorithm>
#include <cmath>
#include <sstream>

namespace OUFlight
{

namespace
{

void ClampPropellant(CraftState& State)
{
    if (State.MaxPropellant < 1.f)
    {
        State.MaxPropellant = DefaultMaxPropellant;
    }
    State.Propellant = std::clamp(State.Propellant, 0.f, State.MaxPropellant);
}

} // namespace

const char* ToString(Mode Value)
{
    switch (Value)
    {
    case Mode::Docked:
        return "Docked";
    case Mode::Ascent:
        return "Ascent";
    case Mode::Transit:
        return "Transit";
    case Mode::SurveyOrbit:
        return "SurveyOrbit";
    case Mode::Descent:
        return "Descent";
    }
    return "Docked";
}

const char* ToString(Band Value)
{
    switch (Value)
    {
    case Band::Surface:
        return "Surface";
    case Band::Ascent:
        return "Ascent";
    case Band::Transit:
        return "Transit";
    case Band::SurveyOrbit:
        return "SurveyOrbit";
    }
    return "Surface";
}

CraftState MakeDefault()
{
    return CraftState{};
}

float AtmosphereDensityRatio(float AltitudeMeters)
{
    return std::clamp(OUPhysics::AtmosphereDensityRatio(AltitudeMeters), MinAtmosphereDensityRatio, 1.f);
}

float ThrustEffectivenessFromDensity(float DensityRatio)
{
    return std::clamp(DensityRatio, MinThrustEffectiveness, 1.f);
}

Band ClassifyBand(float AltitudeMeters)
{
    if (AltitudeMeters >= TransitBandMeters)
    {
        return Band::SurveyOrbit;
    }
    if (AltitudeMeters >= AscentBandMeters)
    {
        return Band::Transit;
    }
    if (AltitudeMeters >= SurfaceBandMeters)
    {
        return Band::Ascent;
    }
    return Band::Surface;
}

Mode DeriveMode(bool bPiloting, Band AltitudeBand, float VerticalVelocityMetersPerSecond)
{
    if (!bPiloting)
    {
        return Mode::Docked;
    }
    if (AltitudeBand == Band::SurveyOrbit)
    {
        return Mode::SurveyOrbit;
    }
    if (VerticalVelocityMetersPerSecond < -2.f && AltitudeBand != Band::Surface)
    {
        return Mode::Descent;
    }
    if (AltitudeBand == Band::Transit)
    {
        return Mode::Transit;
    }
    if (AltitudeBand == Band::Ascent || VerticalVelocityMetersPerSecond > 1.f)
    {
        return Mode::Ascent;
    }
    return Mode::Ascent;
}

bool TickFlight(
    CraftState& State,
    float DeltaSeconds,
    float AltitudeMeters,
    float ThrustInput,
    bool bBoosting,
    float VerticalVelocityMetersPerSecond,
    std::string& OutMessage)
{
    OutMessage.clear();
    if (DeltaSeconds <= 0.f)
    {
        return false;
    }

    const Mode PreviousMode = State.CurrentMode;
    const Band PreviousBand = State.AltitudeBand;
    const float PreviousProp = State.Propellant;

    State.AltitudeMeters = std::max(0.f, AltitudeMeters);
    State.ThrustInput = std::clamp(ThrustInput, 0.f, 1.f);
    State.bBoosting = bBoosting && State.bPiloting;
    State.AltitudeBand = ClassifyBand(State.AltitudeMeters);
    State.CurrentMode = DeriveMode(State.bPiloting, State.AltitudeBand, VerticalVelocityMetersPerSecond);
    State.AtmosphereDensityRatio = AtmosphereDensityRatio(State.AltitudeMeters);
    State.ThrustEffectiveness = State.bPiloting
        ? ThrustEffectivenessFromDensity(State.AtmosphereDensityRatio)
        : 1.f;

    if (!State.bPiloting)
    {
        const bool bWasEmpty = PreviousProp <= 0.f;
        State.Propellant = std::min(State.MaxPropellant, State.Propellant + DockRegenPerSecond * DeltaSeconds);
        ClampPropellant(State);
        if (PreviousMode != State.CurrentMode)
        {
            OutMessage = "Survey craft docked at the field pad. Propellant regenerates.";
            State.LastEvent = OutMessage;
            return true;
        }
        if (bWasEmpty && State.Propellant > 0.f)
        {
            OutMessage = "Pad regenerators restored propellant budget (label only, not chemistry).";
            State.LastEvent = OutMessage;
            return true;
        }
        if (PreviousProp < State.MaxPropellant && State.Propellant >= State.MaxPropellant)
        {
            OutMessage = "Propellant budget full at the pad.";
            State.LastEvent = OutMessage;
            return true;
        }
        return false;
    }

    // Atmospheric VTOL-style label: thin air reduces thrust effectiveness and raises burn cost for the same command.
    const float EffectiveThrust = State.ThrustInput * (State.bBoosting ? BoostBurnMultiplier : 1.f);
    const float DensityBurnDivisor = std::max(0.35f, State.AtmosphereDensityRatio);
    if (EffectiveThrust >= MinThrustForBurn && State.Propellant > 0.f)
    {
        const float Burn = ThrustBurnPerSecond * EffectiveThrust * (1.f / DensityBurnDivisor) * DeltaSeconds;
        State.Propellant = std::max(0.f, State.Propellant - Burn);
    }
    // Piloted flameout stays empty until the craft docks. Surface coast regen
    // would re-enable hover and chatter the tank.
    ClampPropellant(State);

    if (State.AltitudeBand == Band::SurveyOrbit && PreviousBand != Band::SurveyOrbit)
    {
        ++State.OrbitPassCount;
        std::ostringstream Stream;
        Stream << "Entered survey-orbit skim band (pass " << State.OrbitPassCount
               << "). Density ~" << static_cast<int>(std::lround(State.AtmosphereDensityRatio * 100.f))
               << "% sea-level label. Altitude-band only — circular speed is ~"
               << static_cast<int>(std::lround(OUPhysics::SampleOrbit(State.AltitudeMeters, 0.f).CircularSpeedMps))
               << " m/s; this craft is not in orbit.";
        OutMessage = Stream.str();
        State.LastEvent = OutMessage;
        return true;
    }

    if (PreviousMode != State.CurrentMode || PreviousBand != State.AltitudeBand)
    {
        std::ostringstream Stream;
        Stream << "Flight mode " << ToString(State.CurrentMode)
               << " / band " << ToString(State.AltitudeBand)
               << " at " << static_cast<int>(std::lround(State.AltitudeMeters)) << " m.";
        OutMessage = Stream.str();
        State.LastEvent = OutMessage;
        return true;
    }

    if (PreviousProp > 0.f && State.Propellant <= 0.f)
    {
        OutMessage = "Propellant spent. Coasting on residual velocity — not a fuel chemistry model.";
        State.LastEvent = OutMessage;
        return true;
    }

    return false;
}

bool Board(CraftState& State, std::string& OutMessage)
{
    if (State.bPiloting)
    {
        OutMessage = "Already piloting the survey craft.";
        return false;
    }
    State.bPiloting = true;
    State.CurrentMode = Mode::Ascent;
    State.AltitudeBand = Band::Surface;
    State.AltitudeMeters = 0.f;
    State.ThrustInput = 0.f;
    State.bBoosting = false;
    ++State.BoardCount;
    OutMessage = "Boarded survey craft. WASD thrust, Space/Ctrl vertical, Shift boost, L to disembark near surface. "
                 "Transit bands are survey labels, not a space sim.";
    State.LastEvent = OutMessage;
    return true;
}

bool Disembark(CraftState& State, std::string& OutMessage)
{
    if (!State.bPiloting)
    {
        OutMessage = "Not piloting the survey craft.";
        return false;
    }
    if (State.AltitudeMeters > DisembarkMaxAltitudeMeters)
    {
        std::ostringstream Stream;
        Stream << "Too high to disembark (" << static_cast<int>(std::lround(State.AltitudeMeters))
               << " m). Descend below " << static_cast<int>(DisembarkMaxAltitudeMeters)
               << " m surface band first.";
        OutMessage = Stream.str();
        return false;
    }
    State.bPiloting = false;
    State.CurrentMode = Mode::Docked;
    State.AltitudeBand = Band::Surface;
    State.ThrustInput = 0.f;
    State.bBoosting = false;
    OutMessage = "Disembarked survey craft onto the field. Flight record stays separate from tile observations.";
    State.LastEvent = OutMessage;
    return true;
}

std::string FormatHudLine(const CraftState& State)
{
    std::ostringstream Stream;
    Stream << "FLIGHT " << ToString(State.CurrentMode)
           << "  " << ToString(State.AltitudeBand)
           << "  " << static_cast<int>(std::lround(State.AltitudeMeters)) << "m"
           << "  PROP " << static_cast<int>(std::lround(State.Propellant)) << "/"
           << static_cast<int>(std::lround(State.MaxPropellant))
           << "  ATM " << static_cast<int>(std::lround(State.AtmosphereDensityRatio * 100.f)) << "%";
    if (State.bBoosting)
    {
        Stream << "  BOOST";
    }
    return Stream.str();
}

std::string FormatStatusText(const CraftState& State)
{
    std::ostringstream Stream;
    Stream << "SURVEY FLIGHT\n"
           << "Mode: " << ToString(State.CurrentMode)
           << "  Band: " << ToString(State.AltitudeBand) << "\n"
           << "Altitude: " << static_cast<int>(std::lround(State.AltitudeMeters)) << " m\n"
           << "Atmosphere density: " << static_cast<int>(std::lround(State.AtmosphereDensityRatio * 100.f))
           << "% sea-level label\n"
           << "Thrust effectiveness: " << static_cast<int>(std::lround(State.ThrustEffectiveness * 100.f)) << "%\n"
           << "Propellant: " << static_cast<int>(std::lround(State.Propellant)) << " / "
           << static_cast<int>(std::lround(State.MaxPropellant)) << "\n"
           << "Thrust: " << static_cast<int>(std::lround(State.ThrustInput * 100.f)) << "%"
           << (State.bBoosting ? " (boost)" : "") << "\n"
           << "Boards: " << State.BoardCount
           << "  Orbit passes: " << State.OrbitPassCount << "\n"
           << "Local g: " << OUPhysics::LocalGravityMps2(State.AltitudeMeters, 0.f) << " m/s^2\n"
           << "Circular speed: " << OUPhysics::SampleOrbit(State.AltitudeMeters, 0.f).CircularSpeedMps
           << " m/s (survey craft remains well below orbital speed)\n";
    if (!State.LastEvent.empty())
    {
        Stream << "Last: " << State.LastEvent << "\n";
    }
    Stream << ClaimLimit() << "\n" << AtmosphereClaimLimit();
    return Stream.str();
}

std::string ClaimLimit()
{
    return "Survey flight is a thin playable transit slice for field observation. "
           "Altitude bands are labels, not orbital mechanics. The SI kernel reports circular speed "
           "and reentry heating; the 18 kg VTOL cannot reach orbital velocity. Propellant is a budget, "
           "not chemistry. This is not a space sim and not a physical experiment.";
}

std::string AtmosphereClaimLimit()
{
    return "Atmosphere density follows the ISA troposphere/stratosphere equations and scales rotor thrust "
           "and burn cost. It is not a certified ISA product, not weather science, and not a physical experiment.";
}

} // namespace OUFlight
