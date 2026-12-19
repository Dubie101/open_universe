#pragma once

// Portable STL (ASCII + binary) and Wavefront OBJ triangle parsers.
// Unreal-free so tools/test_survey_session.cpp can prove import success
// requires real triangles. Not a CAD kernel, not a cooked StaticMesh,
// and not a physical experiment.

#include <string>
#include <vector>

namespace OUCadMesh
{

struct Vec3
{
    float X = 0.f;
    float Y = 0.f;
    float Z = 0.f;
};

struct Mesh
{
    std::vector<Vec3> Vertices;
    std::vector<int> Indices;
    std::string Format;
    std::string Notes;
    bool bValid = false;
};

bool ParseStlBytes(const std::vector<unsigned char>& Bytes, Mesh& Out, std::string& Error);
bool ParseObjText(const std::string& Text, Mesh& Out, std::string& Error);
bool LoadMeshFile(const std::string& Path, Mesh& Out, std::string& Error);

std::string ClaimLimit();

} // namespace OUCadMesh
