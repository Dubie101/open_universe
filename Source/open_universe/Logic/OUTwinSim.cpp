#include "OUTwinSim.h"

#include <iomanip>
#include <sstream>

namespace OUTwinSim
{

std::string FingerprintHex(uint64_t Value)
{
    std::ostringstream Oss;
    Oss << std::hex << std::setw(16) << std::setfill('0') << Value;
    return Oss.str();
}

TaggedContact TagContact(
    const OUWorldTwin::ContactPrediction& Contact,
    int TileX,
    int TileY,
    bool bSoftGround,
    const OUSimCore::Telemetry& Tele)
{
    TaggedContact Tagged;
    Tagged.Contact = Contact;
    Tagged.TileX = TileX;
    Tagged.TileY = TileY;
    Tagged.bSoftGround = bSoftGround;
    Tagged.SimStep = Tele.StepIndex;
    Tagged.SimTimeSeconds = Tele.SimTimeSeconds;
    Tagged.SimFingerprint = Tele.Fingerprint;
    return Tagged;
}

std::string FormatAuditDetail(const TaggedContact& Tagged)
{
    std::ostringstream Oss;
    Oss << "Twin contact tile " << Tagged.TileX << "," << Tagged.TileY;
    if (Tagged.Contact.bValid)
    {
        Oss << " contactZ=" << Tagged.Contact.SimulatedContactZMeters << " m";
        if (Tagged.bSoftGround || Tagged.Contact.SoftGroundSettleMeters > 0.f)
        {
            Oss << " softSettle=" << Tagged.Contact.SoftGroundSettleMeters << " m";
        }
    }
    else
    {
        Oss << " (invalid / uncovered)";
    }
    Oss << " simStep=" << Tagged.SimStep
        << " simT=" << Tagged.SimTimeSeconds << "s"
        << " fp=" << FingerprintHex(Tagged.SimFingerprint)
        << ". " << ClaimLimit();
    return Oss.str();
}

std::string FormatProbeSettleLabel(float SettledZCm, const OUSimCore::Telemetry& Tele)
{
    std::ostringstream Oss;
    Oss << "Physics probe settled\n"
        << "Chaos Z " << static_cast<int>(SettledZCm) << " cm\n"
        << "sim step " << Tele.StepIndex
        << " fp " << FingerprintHex(Tele.Fingerprint)
        << "\nSimulated twin contact";
    return Oss.str();
}

std::string FormatHudLine(const TaggedContact& Tagged)
{
    std::ostringstream Oss;
    Oss << "TWIN sim#" << Tagged.SimStep;
    if (Tagged.Contact.bValid)
    {
        Oss << " Z=" << Tagged.Contact.SimulatedContactZMeters << "m";
        if (Tagged.bSoftGround)
        {
            Oss << " soft";
        }
    }
    else
    {
        Oss << " pending";
    }
    Oss << " fp=" << FingerprintHex(Tagged.SimFingerprint).substr(0, 8);
    return Oss.str();
}

std::string FormatStatusText(const TaggedContact& Tagged)
{
    std::ostringstream Oss;
    Oss << "TWIN SIM (STEP 2)\n"
        << "  " << FormatAuditDetail(Tagged) << "\n";
    if (!Tagged.Contact.ObservationText.empty())
    {
        Oss << "  Obs: " << Tagged.Contact.ObservationText << "\n";
    }
    if (!Tagged.Contact.SimulationText.empty())
    {
        Oss << "  Sim: " << Tagged.Contact.SimulationText << "\n";
    }
    if (!Tagged.Contact.LimitText.empty())
    {
        Oss << "  Limit: " << Tagged.Contact.LimitText << "\n";
    }
    return Oss.str();
}

std::string ClaimLimit()
{
    return "Twin sim claims: contact/settle labels keyed to sim-core step fingerprint. "
           "not Chaos validation, not soil science, not a physical experiment.";
}

} // namespace OUTwinSim
