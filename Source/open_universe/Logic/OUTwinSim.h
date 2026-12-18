#pragma once

// STEP 2 — deterministic twin integration helpers.
// Tags world-twin contact predictions with OUSimCore step / fingerprint so soft-ground
// settle labels and probe settle notes are keyed to sim time, not wall time.
// Unreal-free. This is labeled twin+scheduler integration — not Chaos validation,
// not soil science, and not a physical experiment.

#include "OUSimCore.h"
#include "OUWorldTwin.h"

#include <cstdint>
#include <string>

namespace OUTwinSim
{

struct TaggedContact
{
    OUWorldTwin::ContactPrediction Contact;
    int TileX = 0;
    int TileY = 0;
    bool bSoftGround = false;
    uint64_t SimStep = 0;
    double SimTimeSeconds = 0.0;
    uint64_t SimFingerprint = 0;
};

std::string FingerprintHex(uint64_t Value);

TaggedContact TagContact(
    const OUWorldTwin::ContactPrediction& Contact,
    int TileX,
    int TileY,
    bool bSoftGround,
    const OUSimCore::Telemetry& Tele);

// Compact audit / HUD detail for a sim-tagged twin contact (simulation observation).
std::string FormatAuditDetail(const TaggedContact& Tagged);

// Probe settle label: Chaos Z is a UE observation; step/fp are sim-core labels.
std::string FormatProbeSettleLabel(float SettledZCm, const OUSimCore::Telemetry& Tele);

std::string FormatHudLine(const TaggedContact& Tagged);
std::string FormatStatusText(const TaggedContact& Tagged);

std::string ClaimLimit();

} // namespace OUTwinSim
