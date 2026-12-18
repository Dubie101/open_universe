#include "OUFlight.h"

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

    const float EffectiveThrust = State.ThrustInput * (State.bBoosting ? BoostBurnMultiplier : 1.f);
    if (EffectiveThrust >= MinThrustForBurn && State.Propellant > 0.f)
    {
        State.Propellant = std::max(0.f, State.Propellant - ThrustBurnPerSecond * EffectiveThrust * DeltaSeconds);
    }
    else if (State.AltitudeBand == Band::Surface && State.ThrustInput < MinThrustForBurn)
    {
        State.Propellant = std::min(State.MaxPropellant, State.Propellant + CoastRegenPerSecond * DeltaSeconds);
    }
    ClampPropellant(State);

    if (State.AltitudeBand == Band::SurveyOrbit && PreviousBand != Band::SurveyOrbit)
    {
        ++State.OrbitPassCount;
        std::ostringstream Stream;
        Stream << "Entered survey-orbit skim band (pass " << State.OrbitPassCount
               << "). Altitude-band label only — not orbital mechanics.";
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
           << static_cast<int>(std::lround(State.MaxPropellant));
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
           << "Propellant: " << static_cast<int>(std::lround(State.Propellant)) << " / "
           << static_cast<int>(std::lround(State.MaxPropellant)) << "\n"
           << "Thrust: " << static_cast<int>(std::lround(State.ThrustInput * 100.f)) << "%"
           << (State.bBoosting ? " (boost)" : "") << "\n"
           << "Boards: " << State.BoardCount
           << "  Orbit passes: " << State.OrbitPassCount << "\n";
    if (!State.LastEvent.empty())
    {
        Stream << "Last: " << State.LastEvent << "\n";
    }
    Stream << ClaimLimit();
    return Stream.str();
}

std::string ClaimLimit()
{
    return "Survey flight is a thin playable transit slice for field observation. "
           "Altitude bands are labels, not orbital mechanics. Propellant is a budget, not chemistry. "
           "This is not a space sim and not a physical experiment.";
}

} // namespace OUFlight
