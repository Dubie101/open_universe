#pragma once

// Portable community scan-detail packs.
// A pack carries shareable higher-quality detail overlays (and matching base context)
// that others can authorize-merge onto their local foundation map.
// Not an online workshop, not multiplayer sync, and not GIS ground truth.
// Unreal-free so rules tests exercise the same format without the engine.

#include "OUScanLayers.h"

#include <string>
#include <vector>

namespace OUCommunityPack
{

struct Pack
{
    std::string Format = "ou_community_pack_v1";
    std::string PackId;
    std::string Title;
    std::string AuthorLabel;
    std::string CreatedAtUtc;
    std::string Notes;
    std::vector<OUScanLayers::LayerRecord> Layers;
};

struct MergeResult
{
    int BasesAdded = 0;
    int DetailsAdded = 0;
    int Skipped = 0;
    std::vector<std::string> Notes;
};

// Build a pack from session scan layers. Prefer including Detail overlays plus any Base
// records needed so a recipient can see foundation context for those tiles.
Pack BuildFromLayers(
    const std::vector<OUScanLayers::LayerRecord>& Layers,
    const std::string& PackId,
    const std::string& Title,
    const std::string& AuthorLabel,
    const std::string& CreatedAtUtc,
    const std::string& Notes = "");

std::string SerializePack(const Pack& Item);
bool ParsePack(const std::string& Json, Pack& Out, std::string& OutError);

// Merge pack layers into the local session layers.
// Detail overlays require a local (or pack-supplied) base and must not overwrite an existing detail.
// Pack base rows may fill missing local base tiles only — they never replace an existing base.
bool MergePack(
    const Pack& Item,
    std::vector<OUScanLayers::LayerRecord>& InOutLayers,
    MergeResult& OutResult,
    std::string& OutLimit);

std::string DescribePack(const Pack& Item);
std::string ClaimLimit();

} // namespace OUCommunityPack
