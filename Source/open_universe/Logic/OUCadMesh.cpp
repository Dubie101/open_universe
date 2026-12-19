#include "OUCadMesh.h"

#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <sstream>
#include <unordered_map>

namespace OUCadMesh
{
namespace
{

std::string ToLower(std::string Text)
{
    for (char& C : Text)
    {
        C = static_cast<char>(std::tolower(static_cast<unsigned char>(C)));
    }
    return Text;
}

std::string Trim(const std::string& Text)
{
    std::size_t Begin = 0;
    while (Begin < Text.size() && std::isspace(static_cast<unsigned char>(Text[Begin])))
    {
        ++Begin;
    }
    std::size_t End = Text.size();
    while (End > Begin && std::isspace(static_cast<unsigned char>(Text[End - 1])))
    {
        --End;
    }
    return Text.substr(Begin, End - Begin);
}

bool ReadAllBytes(const std::string& Path, std::vector<unsigned char>& Out)
{
    std::ifstream In(Path, std::ios::binary);
    if (!In)
    {
        return false;
    }
    In.seekg(0, std::ios::end);
    const std::streamoff Size = In.tellg();
    if (Size < 0)
    {
        return false;
    }
    In.seekg(0, std::ios::beg);
    Out.resize(static_cast<std::size_t>(Size));
    if (Size > 0)
    {
        In.read(reinterpret_cast<char*>(Out.data()), Size);
    }
    return static_cast<bool>(In) || Size == 0;
}

uint32_t ReadU32LE(const std::vector<unsigned char>& Bytes, std::size_t Offset)
{
    return static_cast<uint32_t>(Bytes[Offset] | (Bytes[Offset + 1] << 8) | (Bytes[Offset + 2] << 16) | (Bytes[Offset + 3] << 24));
}

float ReadF32LE(const std::vector<unsigned char>& Bytes, std::size_t Offset)
{
    const uint32_t Bits = ReadU32LE(Bytes, Offset);
    float Value = 0.f;
    std::memcpy(&Value, &Bits, 4);
    return Value;
}

bool LooksLikeBinaryStl(const std::vector<unsigned char>& Bytes)
{
    if (Bytes.size() < 84)
    {
        return false;
    }
    const uint32_t TriCount = ReadU32LE(Bytes, 80);
    const std::size_t Expected = 84 + static_cast<std::size_t>(TriCount) * 50;
    if (Expected == Bytes.size())
    {
        return true;
    }
    // ASCII STL starts with "solid" and is not an exact binary size match.
    const std::string Head(reinterpret_cast<const char*>(Bytes.data()), std::min<std::size_t>(Bytes.size(), 5));
    return ToLower(Head) != "solid";
}

bool ParseAsciiStl(const std::string& Text, Mesh& Out, std::string& Error)
{
    std::istringstream Stream(Text);
    std::string Token;
    std::vector<Vec3> Facet;
    while (Stream >> Token)
    {
        const std::string Lower = ToLower(Token);
        if (Lower == "vertex")
        {
            Vec3 V;
            if (!(Stream >> V.X >> V.Y >> V.Z))
            {
                Error = "ASCII STL vertex is incomplete.";
                return false;
            }
            Facet.push_back(V);
            if (Facet.size() == 3)
            {
                const int Base = static_cast<int>(Out.Vertices.size());
                Out.Vertices.push_back(Facet[0]);
                Out.Vertices.push_back(Facet[1]);
                Out.Vertices.push_back(Facet[2]);
                Out.Indices.push_back(Base);
                Out.Indices.push_back(Base + 1);
                Out.Indices.push_back(Base + 2);
                Facet.clear();
            }
        }
    }
    if (Out.Indices.size() < 3)
    {
        Error = "ASCII STL contained no triangles.";
        return false;
    }
    Out.Format = "STL-ASCII";
    Out.Notes = "Parsed ASCII STL triangles. Not a cooked StaticMesh and not a CAD kernel.";
    Out.bValid = true;
    return true;
}

bool ParseBinaryStl(const std::vector<unsigned char>& Bytes, Mesh& Out, std::string& Error)
{
    if (Bytes.size() < 84)
    {
        Error = "Binary STL is too small.";
        return false;
    }
    const uint32_t TriCount = ReadU32LE(Bytes, 80);
    const std::size_t Expected = 84 + static_cast<std::size_t>(TriCount) * 50;
    if (Expected > Bytes.size() || TriCount == 0)
    {
        Error = "Binary STL triangle count does not match file size.";
        return false;
    }
    Out.Vertices.reserve(static_cast<std::size_t>(TriCount) * 3);
    Out.Indices.reserve(static_cast<std::size_t>(TriCount) * 3);
    for (uint32_t Tri = 0; Tri < TriCount; ++Tri)
    {
        const std::size_t Base = 84 + static_cast<std::size_t>(Tri) * 50 + 12;
        const int Index = static_cast<int>(Out.Vertices.size());
        for (int Corner = 0; Corner < 3; ++Corner)
        {
            Vec3 V;
            V.X = ReadF32LE(Bytes, Base + static_cast<std::size_t>(Corner) * 12);
            V.Y = ReadF32LE(Bytes, Base + static_cast<std::size_t>(Corner) * 12 + 4);
            V.Z = ReadF32LE(Bytes, Base + static_cast<std::size_t>(Corner) * 12 + 8);
            Out.Vertices.push_back(V);
        }
        Out.Indices.push_back(Index);
        Out.Indices.push_back(Index + 1);
        Out.Indices.push_back(Index + 2);
    }
    Out.Format = "STL-binary";
    Out.Notes = "Parsed binary STL triangles. Not a cooked StaticMesh and not a CAD kernel.";
    Out.bValid = true;
    return true;
}

int ParseObjIndex(const std::string& Token, int VertexCount)
{
    const std::size_t Slash = Token.find('/');
    const std::string Number = Slash == std::string::npos ? Token : Token.substr(0, Slash);
    if (Number.empty())
    {
        return -1;
    }
    const int Raw = std::stoi(Number);
    if (Raw > 0)
    {
        return Raw - 1;
    }
    if (Raw < 0)
    {
        return VertexCount + Raw;
    }
    return -1;
}

} // namespace

bool ParseStlBytes(const std::vector<unsigned char>& Bytes, Mesh& Out, std::string& Error)
{
    Out = Mesh{};
    Error.clear();
    if (Bytes.empty())
    {
        Error = "STL file is empty.";
        return false;
    }
    if (LooksLikeBinaryStl(Bytes))
    {
        return ParseBinaryStl(Bytes, Out, Error);
    }
    const std::string Text(reinterpret_cast<const char*>(Bytes.data()), Bytes.size());
    return ParseAsciiStl(Text, Out, Error);
}

bool ParseObjText(const std::string& Text, Mesh& Out, std::string& Error)
{
    Out = Mesh{};
    Error.clear();
    std::istringstream Stream(Text);
    std::string Line;
    std::vector<Vec3> Positions;
    while (std::getline(Stream, Line))
    {
        const std::string Trimmed = Trim(Line);
        if (Trimmed.empty() || Trimmed[0] == '#')
        {
            continue;
        }
        std::istringstream LineStream(Trimmed);
        std::string Tag;
        LineStream >> Tag;
        if (Tag == "v")
        {
            Vec3 V;
            if (!(LineStream >> V.X >> V.Y >> V.Z))
            {
                Error = "OBJ vertex is incomplete.";
                return false;
            }
            Positions.push_back(V);
        }
        else if (Tag == "f")
        {
            std::vector<int> Face;
            std::string Token;
            while (LineStream >> Token)
            {
                try
                {
                    const int Index = ParseObjIndex(Token, static_cast<int>(Positions.size()));
                    if (Index < 0 || Index >= static_cast<int>(Positions.size()))
                    {
                        Error = "OBJ face index is out of range.";
                        return false;
                    }
                    Face.push_back(Index);
                }
                catch (...)
                {
                    Error = "OBJ face index is not an integer.";
                    return false;
                }
            }
            if (Face.size() < 3)
            {
                Error = "OBJ face has fewer than 3 vertices.";
                return false;
            }
            for (std::size_t Corner = 1; Corner + 1 < Face.size(); ++Corner)
            {
                Out.Indices.push_back(Face[0]);
                Out.Indices.push_back(Face[Corner]);
                Out.Indices.push_back(Face[Corner + 1]);
            }
        }
    }
    if (Positions.empty() || Out.Indices.size() < 3)
    {
        Error = "OBJ contained no triangles.";
        return false;
    }
    Out.Vertices = std::move(Positions);
    Out.Format = "OBJ";
    Out.Notes = "Parsed OBJ triangles. Not a cooked StaticMesh and not a CAD kernel.";
    Out.bValid = true;
    return true;
}

bool LoadMeshFile(const std::string& Path, Mesh& Out, std::string& Error)
{
    Out = Mesh{};
    Error.clear();
    std::vector<unsigned char> Bytes;
    if (!ReadAllBytes(Path, Bytes))
    {
        Error = "Mesh file does not exist or cannot be read: " + Path;
        return false;
    }
    const std::string Lower = ToLower(Path);
    if (Lower.size() >= 4 && Lower.substr(Lower.size() - 4) == ".stl")
    {
        return ParseStlBytes(Bytes, Out, Error);
    }
    if (Lower.size() >= 4 && Lower.substr(Lower.size() - 4) == ".obj")
    {
        const std::string Text(reinterpret_cast<const char*>(Bytes.data()), Bytes.size());
        return ParseObjText(Text, Out, Error);
    }
    Error = "Unsupported mesh format. STL and OBJ are decoded here. STEP/IGES are not.";
    return false;
}

std::string ClaimLimit()
{
    return "CAD import parses STL and OBJ triangles from local files. "
           "It does not cook a StaticMesh, does not load STEP/IGES, and is not a physical experiment.";
}

} // namespace OUCadMesh
