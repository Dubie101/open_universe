#include "OULocalIngest.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <sstream>

namespace OULocalIngest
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

std::string ExtensionOf(const std::string& Path)
{
    const std::size_t Slash = Path.find_last_of("/\\");
    const std::size_t Dot = Path.find_last_of('.');
    if (Dot == std::string::npos || (Slash != std::string::npos && Dot < Slash))
    {
        return {};
    }
    return ToLower(Path.substr(Dot + 1));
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

bool ReadAllText(const std::string& Path, std::string& Out)
{
    std::ifstream In(Path);
    if (!In)
    {
        return false;
    }
    std::ostringstream Stream;
    Stream << In.rdbuf();
    Out = Stream.str();
    return true;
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

std::vector<std::string> SplitCsvLine(const std::string& Line)
{
    std::vector<std::string> Parts;
    std::string Current;
    for (char C : Line)
    {
        if (C == ',' || C == ';' || C == '\t')
        {
            Parts.push_back(Trim(Current));
            Current.clear();
        }
        else
        {
            Current.push_back(C);
        }
    }
    Parts.push_back(Trim(Current));
    return Parts;
}

bool ParseFloat(const std::string& Text, float& Out)
{
    if (Text.empty())
    {
        return false;
    }
    try
    {
        std::size_t Idx = 0;
        Out = std::stof(Text, &Idx);
        return Idx > 0 && std::isfinite(Out);
    }
    catch (...)
    {
        return false;
    }
}

bool LooksLikeNumber(const std::string& Text)
{
    float Value = 0.f;
    return ParseFloat(Text, Value);
}

uint16_t ReadU16(const std::vector<unsigned char>& Bytes, std::size_t Offset, bool bLittle)
{
    if (Offset + 1 >= Bytes.size())
    {
        return 0;
    }
    if (bLittle)
    {
        return static_cast<uint16_t>(Bytes[Offset] | (Bytes[Offset + 1] << 8));
    }
    return static_cast<uint16_t>((Bytes[Offset] << 8) | Bytes[Offset + 1]);
}

uint32_t ReadU32(const std::vector<unsigned char>& Bytes, std::size_t Offset, bool bLittle)
{
    if (Offset + 3 >= Bytes.size())
    {
        return 0;
    }
    if (bLittle)
    {
        return static_cast<uint32_t>(Bytes[Offset] | (Bytes[Offset + 1] << 8) | (Bytes[Offset + 2] << 16) | (Bytes[Offset + 3] << 24));
    }
    return static_cast<uint32_t>((Bytes[Offset] << 24) | (Bytes[Offset + 1] << 16) | (Bytes[Offset + 2] << 8) | Bytes[Offset + 3]);
}

int32_t ReadI32(const std::vector<unsigned char>& Bytes, std::size_t Offset, bool bLittle)
{
    return static_cast<int32_t>(ReadU32(Bytes, Offset, bLittle));
}

float ReadF32(const std::vector<unsigned char>& Bytes, std::size_t Offset, bool bLittle)
{
    const uint32_t Bits = ReadU32(Bytes, Offset, bLittle);
    float Value = 0.f;
    static_assert(sizeof(float) == 4, "float must be 32-bit");
    std::memcpy(&Value, &Bits, 4);
    return Value;
}

struct TiffTag
{
    uint16_t Id = 0;
    uint16_t Type = 0;
    uint32_t Count = 0;
    uint32_t ValueOrOffset = 0;
};

uint32_t TiffTypeSize(uint16_t Type)
{
    switch (Type)
    {
    case 1:
    case 2:
    case 6:
    case 7:
        return 1;
    case 3:
    case 8:
        return 2;
    case 4:
    case 9:
    case 11:
        return 4;
    case 5:
    case 10:
    case 12:
        return 8;
    default:
        return 0;
    }
}

bool ReadTiffArrayU32(const std::vector<unsigned char>& Bytes, bool bLittle, const TiffTag& Tag, std::vector<uint32_t>& Out)
{
    Out.clear();
    const uint32_t TypeSize = TiffTypeSize(Tag.Type);
    if (TypeSize == 0 || Tag.Count == 0)
    {
        return false;
    }
    const uint32_t BytesNeeded = TypeSize * Tag.Count;
    std::size_t Offset = Tag.ValueOrOffset;
    if (BytesNeeded <= 4)
    {
        // Value is stored inline in the 4-byte field. Re-read from a synthetic path:
        unsigned char Inline[4] = {
            static_cast<unsigned char>(Tag.ValueOrOffset & 0xff),
            static_cast<unsigned char>((Tag.ValueOrOffset >> 8) & 0xff),
            static_cast<unsigned char>((Tag.ValueOrOffset >> 16) & 0xff),
            static_cast<unsigned char>((Tag.ValueOrOffset >> 24) & 0xff)};
        if (!bLittle)
        {
            Inline[0] = static_cast<unsigned char>((Tag.ValueOrOffset >> 24) & 0xff);
            Inline[1] = static_cast<unsigned char>((Tag.ValueOrOffset >> 16) & 0xff);
            Inline[2] = static_cast<unsigned char>((Tag.ValueOrOffset >> 8) & 0xff);
            Inline[3] = static_cast<unsigned char>(Tag.ValueOrOffset & 0xff);
        }
        std::vector<unsigned char> Packed(Inline, Inline + 4);
        for (uint32_t Index = 0; Index < Tag.Count; ++Index)
        {
            if (Tag.Type == 3)
            {
                Out.push_back(ReadU16(Packed, Index * 2, bLittle));
            }
            else if (Tag.Type == 4)
            {
                Out.push_back(ReadU32(Packed, Index * 4, bLittle));
            }
            else if (Tag.Type == 1)
            {
                Out.push_back(Packed[Index]);
            }
            else
            {
                return false;
            }
        }
        return true;
    }
    if (Offset + BytesNeeded > Bytes.size())
    {
        return false;
    }
    for (uint32_t Index = 0; Index < Tag.Count; ++Index)
    {
        if (Tag.Type == 3)
        {
            Out.push_back(ReadU16(Bytes, Offset + Index * 2, bLittle));
        }
        else if (Tag.Type == 4)
        {
            Out.push_back(ReadU32(Bytes, Offset + Index * 4, bLittle));
        }
        else if (Tag.Type == 1)
        {
            Out.push_back(Bytes[Offset + Index]);
        }
        else
        {
            return false;
        }
    }
    return true;
}

bool ParseAsciiGridText(const std::string& Text, RasterGrid& Out, std::string& Error)
{
    Out = RasterGrid{};
    std::istringstream Stream(Text);
    std::string Line;
    int Cols = 0;
    int Rows = 0;
    float NoData = -9999.f;
    bool bHasNoData = false;
    bool bHaveCols = false;
    bool bHaveRows = false;
    std::vector<float> Values;

    while (std::getline(Stream, Line))
    {
        const std::string Trimmed = Trim(Line);
        if (Trimmed.empty() || Trimmed[0] == '#')
        {
            continue;
        }
        std::istringstream LineStream(Trimmed);
        std::string Key;
        LineStream >> Key;
        const std::string KeyLower = ToLower(Key);
        if (KeyLower == "ncols")
        {
            LineStream >> Cols;
            bHaveCols = Cols > 0;
            continue;
        }
        if (KeyLower == "nrows")
        {
            LineStream >> Rows;
            bHaveRows = Rows > 0;
            continue;
        }
        if (KeyLower == "xllcorner" || KeyLower == "yllcorner" || KeyLower == "xllcenter" || KeyLower == "yllcenter" || KeyLower == "cellsize")
        {
            continue;
        }
        if (KeyLower == "nodata_value")
        {
            LineStream >> NoData;
            bHasNoData = true;
            continue;
        }
        if (!bHaveCols || !bHaveRows)
        {
            Error = "ASCII grid is missing ncols/nrows before sample rows.";
            return false;
        }
        std::istringstream SampleStream(Trimmed);
        float Sample = 0.f;
        while (SampleStream >> Sample)
        {
            Values.push_back(Sample);
        }
    }

    if (!bHaveCols || !bHaveRows)
    {
        Error = "ASCII grid needs ncols and nrows.";
        return false;
    }
    if (static_cast<int>(Values.size()) != Cols * Rows)
    {
        Error = "ASCII grid sample count does not match ncols*nrows.";
        return false;
    }
    Out.Cols = Cols;
    Out.Rows = Rows;
    Out.Values = std::move(Values);
    Out.NoData = NoData;
    Out.bHasNoData = bHasNoData;
    Out.FormatName = "ESRI ASCII Grid";
    Out.Notes = "Local ESRI ASCII Grid samples. Not a validated DEM product.";
    Out.bValid = true;
    return true;
}

bool ParseCsvRasterText(const std::string& Text, RasterGrid& Out, std::string& Error)
{
    Out = RasterGrid{};
    std::istringstream Stream(Text);
    std::string Line;
    std::vector<std::vector<float>> Rows;
    int DeclaredCols = 0;
    int DeclaredRows = 0;
    bool bHeaderDims = false;

    while (std::getline(Stream, Line))
    {
        const std::string Trimmed = Trim(Line);
        if (Trimmed.empty() || Trimmed[0] == '#')
        {
            continue;
        }
        const std::vector<std::string> Parts = SplitCsvLine(Trimmed);
        if (Parts.empty())
        {
            continue;
        }
        if (!bHeaderDims && Parts.size() == 2 && LooksLikeNumber(Parts[0]) && LooksLikeNumber(Parts[1]) && Rows.empty())
        {
            float ColsF = 0.f;
            float RowsF = 0.f;
            ParseFloat(Parts[0], ColsF);
            ParseFloat(Parts[1], RowsF);
            if (ColsF >= 2.f && RowsF >= 2.f && ColsF == std::floor(ColsF) && RowsF == std::floor(RowsF))
            {
                DeclaredCols = static_cast<int>(ColsF);
                DeclaredRows = static_cast<int>(RowsF);
                bHeaderDims = true;
                continue;
            }
        }
        if (!LooksLikeNumber(Parts[0]))
        {
            // Skip a textual header row.
            continue;
        }
        std::vector<float> Row;
        for (const std::string& Part : Parts)
        {
            float Value = 0.f;
            if (!ParseFloat(Part, Value))
            {
                Error = "CSV raster contains a non-numeric sample.";
                return false;
            }
            Row.push_back(Value);
        }
        if (!Rows.empty() && Row.size() != Rows.front().size())
        {
            Error = "CSV raster rows have unequal lengths.";
            return false;
        }
        Rows.push_back(std::move(Row));
    }

    if (Rows.size() < 2 || Rows.front().size() < 2)
    {
        Error = "CSV raster needs at least a 2x2 numeric grid.";
        return false;
    }
    const int Cols = static_cast<int>(Rows.front().size());
    const int RowCount = static_cast<int>(Rows.size());
    if (bHeaderDims && (DeclaredCols != Cols || DeclaredRows != RowCount))
    {
        Error = "CSV raster header dimensions do not match the numeric grid.";
        return false;
    }
    Out.Cols = Cols;
    Out.Rows = RowCount;
    Out.Values.reserve(static_cast<std::size_t>(Cols * RowCount));
    for (const std::vector<float>& Row : Rows)
    {
        Out.Values.insert(Out.Values.end(), Row.begin(), Row.end());
    }
    Out.FormatName = "CSV raster";
    Out.Notes = "Local CSV raster samples. Not a validated DEM product.";
    Out.bValid = true;
    return true;
}

bool ParseUncompressedTiff(const std::vector<unsigned char>& Bytes, RasterGrid& Out, std::string& Error)
{
    Out = RasterGrid{};
    if (Bytes.size() < 8)
    {
        Error = "TIFF file is too small.";
        return false;
    }
    const bool bLittle = Bytes[0] == 'I' && Bytes[1] == 'I';
    const bool bBig = Bytes[0] == 'M' && Bytes[1] == 'M';
    if (!bLittle && !bBig)
    {
        Error = "File is not a TIFF (missing II/MM header).";
        return false;
    }
    if (ReadU16(Bytes, 2, bLittle) != 42)
    {
        Error = "TIFF magic 42 is missing.";
        return false;
    }
    const uint32_t IfdOffset = ReadU32(Bytes, 4, bLittle);
    if (IfdOffset + 2 > Bytes.size())
    {
        Error = "TIFF IFD offset is outside the file.";
        return false;
    }
    const uint16_t EntryCount = ReadU16(Bytes, IfdOffset, bLittle);
    std::vector<TiffTag> Tags;
    Tags.reserve(EntryCount);
    for (uint16_t Index = 0; Index < EntryCount; ++Index)
    {
        const std::size_t Entry = IfdOffset + 2 + static_cast<std::size_t>(Index) * 12;
        if (Entry + 12 > Bytes.size())
        {
            Error = "TIFF IFD entry is truncated.";
            return false;
        }
        TiffTag Tag;
        Tag.Id = ReadU16(Bytes, Entry, bLittle);
        Tag.Type = ReadU16(Bytes, Entry + 2, bLittle);
        Tag.Count = ReadU32(Bytes, Entry + 4, bLittle);
        Tag.ValueOrOffset = ReadU32(Bytes, Entry + 8, bLittle);
        Tags.push_back(Tag);
    }

    auto Find = [&Tags](uint16_t Id) -> const TiffTag*
    {
        for (const TiffTag& Tag : Tags)
        {
            if (Tag.Id == Id)
            {
                return &Tag;
            }
        }
        return nullptr;
    };

    const TiffTag* WidthTag = Find(256);
    const TiffTag* HeightTag = Find(257);
    const TiffTag* BitsTag = Find(258);
    const TiffTag* CompressionTag = Find(259);
    const TiffTag* StripOffsetsTag = Find(273);
    const TiffTag* SamplesTag = Find(277);
    const TiffTag* RowsPerStripTag = Find(278);
    const TiffTag* StripBytesTag = Find(279);
    const TiffTag* SampleFormatTag = Find(339);
    if (!WidthTag || !HeightTag || !StripOffsetsTag)
    {
        Error = "TIFF is missing width, height, or strip offsets.";
        return false;
    }

    std::vector<uint32_t> WidthVals, HeightVals, BitsVals, CompVals, SampleVals, RowsPerStripVals, StripOffsets, StripBytes, SampleFormatVals;
    if (!ReadTiffArrayU32(Bytes, bLittle, *WidthTag, WidthVals) || !ReadTiffArrayU32(Bytes, bLittle, *HeightTag, HeightVals))
    {
        Error = "TIFF width/height could not be read.";
        return false;
    }
    const uint32_t Width = WidthVals[0];
    const uint32_t Height = HeightVals[0];
    uint32_t Bits = 8;
    if (BitsTag && ReadTiffArrayU32(Bytes, bLittle, *BitsTag, BitsVals) && !BitsVals.empty())
    {
        Bits = BitsVals[0];
    }
    uint32_t Compression = 1;
    if (CompressionTag && ReadTiffArrayU32(Bytes, bLittle, *CompressionTag, CompVals) && !CompVals.empty())
    {
        Compression = CompVals[0];
    }
    if (Compression != 1)
    {
        Error = "Compressed TIFF/GeoTIFF is not decoded here (GDAL is not linked). Convert to uncompressed TIFF, ASCII Grid, or CSV.";
        return false;
    }
    uint32_t SamplesPerPixel = 1;
    if (SamplesTag && ReadTiffArrayU32(Bytes, bLittle, *SamplesTag, SampleVals) && !SampleVals.empty())
    {
        SamplesPerPixel = SampleVals[0];
    }
    if (SamplesPerPixel != 1)
    {
        Error = "Only single-band grayscale TIFF rasters are decoded here.";
        return false;
    }
    uint32_t RowsPerStrip = Height;
    if (RowsPerStripTag && ReadTiffArrayU32(Bytes, bLittle, *RowsPerStripTag, RowsPerStripVals) && !RowsPerStripVals.empty())
    {
        RowsPerStrip = std::max(1u, RowsPerStripVals[0]);
    }
    if (!ReadTiffArrayU32(Bytes, bLittle, *StripOffsetsTag, StripOffsets) || StripOffsets.empty())
    {
        Error = "TIFF strip offsets could not be read.";
        return false;
    }
    if (StripBytesTag)
    {
        ReadTiffArrayU32(Bytes, bLittle, *StripBytesTag, StripBytes);
    }
    uint32_t SampleFormat = 1;
    if (SampleFormatTag && ReadTiffArrayU32(Bytes, bLittle, *SampleFormatTag, SampleFormatVals) && !SampleFormatVals.empty())
    {
        SampleFormat = SampleFormatVals[0];
    }
    if (Bits != 8 && Bits != 16 && Bits != 32)
    {
        Error = "TIFF bits-per-sample must be 8, 16, or 32.";
        return false;
    }

    Out.Cols = static_cast<int>(Width);
    Out.Rows = static_cast<int>(Height);
    Out.Values.assign(static_cast<std::size_t>(Width * Height), 0.f);
    const uint32_t BytesPerSample = Bits / 8;
    uint32_t Row = 0;
    for (std::size_t Strip = 0; Strip < StripOffsets.size() && Row < Height; ++Strip)
    {
        const uint32_t Offset = StripOffsets[Strip];
        const uint32_t RowsThisStrip = std::min(RowsPerStrip, Height - Row);
        const uint32_t Need = RowsThisStrip * Width * BytesPerSample;
        if (Offset + Need > Bytes.size())
        {
            Error = "TIFF strip data is truncated.";
            return false;
        }
        for (uint32_t LocalRow = 0; LocalRow < RowsThisStrip; ++LocalRow)
        {
            for (uint32_t Col = 0; Col < Width; ++Col)
            {
                const std::size_t SampleOffset = Offset + (static_cast<std::size_t>(LocalRow) * Width + Col) * BytesPerSample;
                float Value = 0.f;
                if (Bits == 8)
                {
                    Value = static_cast<float>(Bytes[SampleOffset]);
                }
                else if (Bits == 16)
                {
                    const uint16_t Raw = ReadU16(Bytes, SampleOffset, bLittle);
                    Value = (SampleFormat == 2) ? static_cast<float>(static_cast<int16_t>(Raw)) : static_cast<float>(Raw);
                }
                else if (SampleFormat == 3)
                {
                    Value = ReadF32(Bytes, SampleOffset, bLittle);
                }
                else
                {
                    const int32_t Raw = ReadI32(Bytes, SampleOffset, bLittle);
                    Value = static_cast<float>(Raw);
                }
                Out.Values[static_cast<std::size_t>((Row + LocalRow) * Width + Col)] = Value;
            }
        }
        Row += RowsThisStrip;
    }

    Out.FormatName = "uncompressed TIFF/GeoTIFF";
    Out.Notes = "Uncompressed single-band TIFF/GeoTIFF samples. No GDAL reprojection. Not a validated DEM product.";
    Out.bValid = Width >= 2 && Height >= 2;
    if (!Out.bValid)
    {
        Error = "TIFF raster is smaller than 2x2.";
        return false;
    }
    return true;
}

bool ParseKeyValueTable(const std::string& Text, std::vector<std::string>& Header, std::vector<std::string>& Values)
{
    Header.clear();
    Values.clear();
    std::istringstream Stream(Text);
    std::string Line;
    while (std::getline(Stream, Line))
    {
        const std::string Trimmed = Trim(Line);
        if (Trimmed.empty() || Trimmed[0] == '#')
        {
            continue;
        }
        const std::vector<std::string> Parts = SplitCsvLine(Trimmed);
        if (Header.empty())
        {
            Header = Parts;
            continue;
        }
        Values = Parts;
        return true;
    }
    return false;
}

int FindHeader(const std::vector<std::string>& Header, const std::vector<std::string>& Names)
{
    for (std::size_t Index = 0; Index < Header.size(); ++Index)
    {
        const std::string Key = ToLower(Header[Index]);
        for (const std::string& Name : Names)
        {
            if (Key == Name)
            {
                return static_cast<int>(Index);
            }
        }
    }
    return -1;
}

} // namespace

bool IsProceduralUri(const std::string& Path)
{
    return Path.rfind("procedural://", 0) == 0;
}

bool FileExists(const std::string& Path)
{
    std::ifstream In(Path);
    return static_cast<bool>(In);
}

Kind DetectKind(const std::string& Path)
{
    if (Path.empty())
    {
        return Kind::Unknown;
    }
    if (IsProceduralUri(Path))
    {
        return Kind::ProceduralUri;
    }
    const std::string Ext = ExtensionOf(Path);
    if (Ext == "asc")
    {
        return Kind::AsciiGrid;
    }
    if (Ext == "tif" || Ext == "tiff")
    {
        return Kind::UncompressedTiff;
    }
    if (Ext == "csv")
    {
        const std::string Lower = ToLower(Path);
        if (Lower.find("soil") != std::string::npos)
        {
            return Kind::SoilCsv;
        }
        if (Lower.find("weather") != std::string::npos)
        {
            return Kind::WeatherCsv;
        }
        return Kind::CsvRaster;
    }
    if (Ext == "nc" || Ext == "grib" || Ext == "grib2" || Ext == "grb" || Ext == "grb2" || Ext == "hdf" || Ext == "h5" || Ext == "bag" || Ext == "img" || Ext == "bil")
    {
        return Kind::Unsupported;
    }
    return Kind::Unknown;
}

const char* ToString(Kind Value)
{
    switch (Value)
    {
    case Kind::ProceduralUri:
        return "procedural URI";
    case Kind::AsciiGrid:
        return "ESRI ASCII Grid";
    case Kind::CsvRaster:
        return "CSV raster";
    case Kind::UncompressedTiff:
        return "uncompressed TIFF/GeoTIFF";
    case Kind::SoilCsv:
        return "soil CSV";
    case Kind::WeatherCsv:
        return "weather CSV";
    case Kind::Unsupported:
        return "unsupported licensed/complex format";
    case Kind::Unknown:
    default:
        return "unknown";
    }
}

bool LoadRasterFile(const std::string& Path, RasterGrid& Out, std::string& Error)
{
    Out = RasterGrid{};
    Error.clear();
    if (!FileExists(Path))
    {
        Error = "Raster file does not exist: " + Path;
        return false;
    }
    const Kind Detected = DetectKind(Path);
    if (Detected == Kind::Unsupported)
    {
        Error = std::string("This loader does not decode ") + ToString(Detected) + " (" + Path + "). GDAL/NetCDF/GRIB/HDF5 are not linked.";
        return false;
    }
    if (Detected == Kind::UncompressedTiff)
    {
        std::vector<unsigned char> Bytes;
        if (!ReadAllBytes(Path, Bytes))
        {
            Error = "Failed to read TIFF bytes.";
            return false;
        }
        return ParseUncompressedTiff(Bytes, Out, Error);
    }

    std::string Text;
    if (!ReadAllText(Path, Text))
    {
        Error = "Failed to read raster text.";
        return false;
    }
    if (Detected == Kind::AsciiGrid || Text.find("ncols") != std::string::npos || Text.find("NCOLS") != std::string::npos)
    {
        return ParseAsciiGridText(Text, Out, Error);
    }
    return ParseCsvRasterText(Text, Out, Error);
}

bool LoadSoilFile(const std::string& Path, SoilSample& Out, std::string& Error)
{
    Out = SoilSample{};
    Error.clear();
    std::string Text;
    if (!ReadAllText(Path, Text))
    {
        Error = "Soil sample file does not exist or cannot be read: " + Path;
        return false;
    }
    std::vector<std::string> Header;
    std::vector<std::string> Values;
    if (!ParseKeyValueTable(Text, Header, Values) || Values.size() < Header.size())
    {
        Error = "Soil CSV needs a header row and one sample row.";
        return false;
    }
    const int Youngs = FindHeader(Header, {"youngs_pa", "youngsmoduluspa", "e_pa", "youngs"});
    const int Poisson = FindHeader(Header, {"poisson", "poissonratio", "nu"});
    const int Density = FindHeader(Header, {"bulk_density_kg_m3", "bulkdensity", "density"});
    const int Moisture = FindHeader(Header, {"moisture", "water_content"});
    if (Youngs < 0 || Poisson < 0 || Density < 0)
    {
        Error = "Soil CSV needs youngs_pa, poisson, and bulk_density_kg_m3 columns.";
        return false;
    }
    if (!ParseFloat(Values[static_cast<std::size_t>(Youngs)], Out.YoungsModulusPa)
        || !ParseFloat(Values[static_cast<std::size_t>(Poisson)], Out.PoissonRatio)
        || !ParseFloat(Values[static_cast<std::size_t>(Density)], Out.BulkDensityKgPerM3))
    {
        Error = "Soil CSV sample values are not numeric.";
        return false;
    }
    if (Moisture >= 0)
    {
        ParseFloat(Values[static_cast<std::size_t>(Moisture)], Out.Moisture);
    }
    Out.bValid = Out.YoungsModulusPa > 0.f && Out.BulkDensityKgPerM3 > 0.f;
    Out.SourcePath = Path;
    Out.Notes = "Local soil CSV sample. Not a laboratory core and not a certified soil product.";
    if (!Out.bValid)
    {
        Error = "Soil CSV sample is incomplete.";
        return false;
    }
    return true;
}

bool LoadWeatherFile(const std::string& Path, WeatherSample& Out, std::string& Error)
{
    Out = WeatherSample{};
    Error.clear();
    std::string Text;
    if (!ReadAllText(Path, Text))
    {
        Error = "Weather sample file does not exist or cannot be read: " + Path;
        return false;
    }
    std::vector<std::string> Header;
    std::vector<std::string> Values;
    if (!ParseKeyValueTable(Text, Header, Values) || Values.size() < Header.size())
    {
        Error = "Weather CSV needs a header row and one sample row.";
        return false;
    }
    const int Temp = FindHeader(Header, {"temperature_k", "temp_k", "temperature"});
    const int Pressure = FindHeader(Header, {"pressure_pa", "pressure"});
    const int Density = FindHeader(Header, {"density_kg_m3", "density"});
    const int Wind = FindHeader(Header, {"wind_mps", "wind"});
    const int Label = FindHeader(Header, {"label", "weather"});
    if (Temp < 0 || Pressure < 0)
    {
        Error = "Weather CSV needs temperature_k and pressure_pa columns.";
        return false;
    }
    if (!ParseFloat(Values[static_cast<std::size_t>(Temp)], Out.TemperatureK)
        || !ParseFloat(Values[static_cast<std::size_t>(Pressure)], Out.PressurePa))
    {
        Error = "Weather CSV sample values are not numeric.";
        return false;
    }
    if (Density >= 0 && ParseFloat(Values[static_cast<std::size_t>(Density)], Out.DensityKgPerM3))
    {
        Out.bHasDensity = Out.DensityKgPerM3 > 0.f;
    }
    if (Wind >= 0 && ParseFloat(Values[static_cast<std::size_t>(Wind)], Out.WindMps))
    {
        Out.bHasWind = true;
    }
    if (Label >= 0)
    {
        Out.Label = Values[static_cast<std::size_t>(Label)];
    }
    Out.bValid = Out.TemperatureK > 0.f && Out.PressurePa > 0.f;
    Out.SourcePath = Path;
    Out.Notes = "Local weather CSV sample. Not GRIB, not a forecast, and not a certified atmosphere product.";
    if (!Out.bValid)
    {
        Error = "Weather CSV sample is incomplete.";
        return false;
    }
    return true;
}

bool ResampleToSquare(const RasterGrid& Grid, int Resolution, std::vector<float>& OutHeights)
{
    OutHeights.clear();
    if (!Grid.bValid || Grid.Cols < 2 || Grid.Rows < 2 || Resolution < 2)
    {
        return false;
    }
    OutHeights.resize(static_cast<std::size_t>(Resolution * Resolution), 0.f);
    for (int Y = 0; Y < Resolution; ++Y)
    {
        const float V = static_cast<float>(Y) / static_cast<float>(Resolution - 1);
        const float SrcY = V * static_cast<float>(Grid.Rows - 1);
        const int Y0 = std::max(0, std::min(Grid.Rows - 1, static_cast<int>(std::floor(SrcY))));
        const int Y1 = std::min(Grid.Rows - 1, Y0 + 1);
        const float Ty = SrcY - static_cast<float>(Y0);
        for (int X = 0; X < Resolution; ++X)
        {
            const float U = static_cast<float>(X) / static_cast<float>(Resolution - 1);
            const float SrcX = U * static_cast<float>(Grid.Cols - 1);
            const int X0 = std::max(0, std::min(Grid.Cols - 1, static_cast<int>(std::floor(SrcX))));
            const int X1 = std::min(Grid.Cols - 1, X0 + 1);
            const float Tx = SrcX - static_cast<float>(X0);
            auto At = [&Grid](int SampleX, int SampleY) -> float
            {
                return Grid.Values[static_cast<std::size_t>(SampleY * Grid.Cols + SampleX)];
            };
            const float A = At(X0, Y0);
            const float B = At(X1, Y0);
            const float C = At(X0, Y1);
            const float D = At(X1, Y1);
            OutHeights[static_cast<std::size_t>(Y * Resolution + X)] = (A * (1.f - Tx) + B * Tx) * (1.f - Ty) + (C * (1.f - Tx) + D * Tx) * Ty;
        }
    }
    return true;
}

std::string FirstExisting(const std::vector<std::string>& Candidates)
{
    for (const std::string& Path : Candidates)
    {
        if (FileExists(Path))
        {
            return Path;
        }
    }
    return {};
}

std::string ClaimLimit()
{
    return "Local ingest reads ESRI ASCII Grid, CSV rasters, uncompressed single-band TIFF/GeoTIFF, "
           "soil CSV, and weather CSV. It does not link GDAL, NetCDF, GRIB2, or HDF5. "
           "Decoded samples are local files, not a validated sensor product, not laboratory cores, "
           "not a certified weather product, and not a physical experiment.";
}

} // namespace OULocalIngest
