#pragma once

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <vector>

namespace iso9660
{

struct IsoFileEntry
{
    std::string relPath; // e.g. "LEVELS/MAPE.RAR" or "SCES_508.88"
    uint32_t lba = 0;
    uint32_t size = 0;
    bool isDir = false;
};

struct IsoValidationResult
{
    bool ok = false;
    bool isPmw2Pal = false;
    std::string bootId;     // e.g. "SCES_508.88"
    std::string volumeId;   // e.g. "PACMANWORLD2"
    std::string error;
    uint32_t sectorSize = 2048;
    uint32_t userDataOffset = 0;
    uint32_t fileCount = 0;
    uint64_t totalBytes = 0;
};

inline uint32_t readLe32(const uint8_t *p)
{
    return static_cast<uint32_t>(p[0]) |
           (static_cast<uint32_t>(p[1]) << 8) |
           (static_cast<uint32_t>(p[2]) << 16) |
           (static_cast<uint32_t>(p[3]) << 24);
}

inline std::string trimRight(std::string s)
{
    while (!s.empty() && (s.back() == ' ' || s.back() == '\0' || s.back() == '\r' || s.back() == '\n'))
        s.pop_back();
    return s;
}

inline std::string stripIsoVersion(const std::string &name)
{
    const size_t semi = name.find(';');
    std::string out = (semi != std::string::npos) ? name.substr(0, semi) : name;
    while (!out.empty() && out.back() == '.')
        out.pop_back();
    return out;
}

inline bool readSector(std::ifstream &in, uint32_t lba, uint32_t sectorSize, uint32_t userDataOffset, uint8_t out2048[2048])
{
    const uint64_t byteOff = static_cast<uint64_t>(lba) * sectorSize + userDataOffset;
    in.clear();
    in.seekg(static_cast<std::streamoff>(byteOff), std::ios::beg);
    if (!in)
        return false;
    in.read(reinterpret_cast<char *>(out2048), 2048);
    return in.gcount() == 2048;
}

inline bool detectSectorLayout(std::ifstream &in, uint32_t &outSectorSize, uint32_t &outUserDataOffset, uint8_t outPvd[2048])
{
    struct Candidate { uint32_t secSize; uint32_t dataOff; };
    static constexpr Candidate kCandidates[] = {
        {2048u, 0u},   // Standard ISO 9660
        {2352u, 24u},  // RAW Mode2/XA Form1 (BIN/CUE)
        {2352u, 16u},  // RAW Mode1
        {2336u, 8u},   // Mode2/2336
    };
    for (const auto &c : kCandidates)
    {
        if (readSector(in, 16u, c.secSize, c.dataOff, outPvd))
        {
            if (outPvd[0] == 1 && std::memcmp(outPvd + 1, "CD001", 5) == 0)
            {
                outSectorSize = c.secSize;
                outUserDataOffset = c.dataOff;
                return true;
            }
        }
    }
    return false;
}

inline bool enumerateDir(std::ifstream &in,
                         uint32_t sectorSize,
                         uint32_t userDataOffset,
                         uint32_t dirLba,
                         uint32_t dirSize,
                         const std::string &prefix,
                         std::vector<IsoFileEntry> &outEntries,
                         int depth = 0,
                         bool recursive = true)
{
    if (depth > 16 || dirSize == 0)
        return true;

    const uint32_t numSectors = (dirSize + 2047u) / 2048u;
    std::vector<uint8_t> dirBuf(static_cast<size_t>(numSectors) * 2048u);
    for (uint32_t s = 0; s < numSectors; ++s)
    {
        if (!readSector(in, dirLba + s, sectorSize, userDataOffset, dirBuf.data() + static_cast<size_t>(s) * 2048u))
            return false;
    }

    size_t pos = 0;
    while (pos < dirSize)
    {
        const uint8_t recLen = dirBuf[pos];
        if (recLen == 0)
        {
            // Advance to next 2048-byte sector boundary
            pos = ((pos / 2048u) + 1u) * 2048u;
            continue;
        }
        if (pos + recLen > dirBuf.size() || recLen < 34)
            break;

        const uint8_t *rec = dirBuf.data() + pos;
        const uint32_t extentLba = readLe32(rec + 2);
        const uint32_t dataLen = readLe32(rec + 10);
        const uint8_t flags = rec[25];
        const uint8_t nameLen = rec[32];

        if (nameLen > 0 && pos + 33u + nameLen <= dirBuf.size())
        {
            const bool isDot = (nameLen == 1 && (rec[33] == 0x00 || rec[33] == 0x01));
            if (!isDot)
            {
                std::string rawName(reinterpret_cast<const char *>(rec + 33), nameLen);
                std::string cleanName = stripIsoVersion(rawName);
                if (!cleanName.empty())
                {
                    const bool isDir = (flags & 0x02u) != 0;
                    const std::string rel = prefix.empty() ? cleanName : (prefix + "/" + cleanName);
                    if (isDir)
                    {
                        outEntries.push_back({rel, extentLba, dataLen, true});
                        if (recursive && !enumerateDir(in, sectorSize, userDataOffset, extentLba, dataLen, rel, outEntries, depth + 1, recursive))
                            return false;
                    }
                    else
                    {
                        outEntries.push_back({rel, extentLba, dataLen, false});
                    }
                }
            }
        }
        pos += recLen;
    }
    return true;
}

inline bool readSmallFile(std::ifstream &in, uint32_t sectorSize, uint32_t userDataOffset, const IsoFileEntry &entry, std::string &outData)
{
    if (entry.size > 64u * 1024u)
        return false;
    outData.clear();
    outData.reserve(entry.size);
    uint8_t sec[2048];
    uint32_t rem = entry.size;
    uint32_t lba = entry.lba;
    while (rem > 0)
    {
        if (!readSector(in, lba++, sectorSize, userDataOffset, sec))
            return false;
        const uint32_t chunk = std::min<uint32_t>(rem, 2048u);
        outData.append(reinterpret_cast<const char *>(sec), chunk);
        rem -= chunk;
    }
    return true;
}

inline std::string parseBootIdFromSystemCnf(const std::string &cnf)
{
    // Looks for: BOOT2 = cdrom0:\SCES_508.88;1
    const size_t pos = cnf.find("cdrom0:");
    if (pos == std::string::npos)
        return {};
    size_t start = pos + 7;
    while (start < cnf.size() && (cnf[start] == '\\' || cnf[start] == '/'))
        ++start;
    size_t end = start;
    while (end < cnf.size() && cnf[end] != ';' && cnf[end] != '\r' && cnf[end] != '\n' && cnf[end] != ' ')
        ++end;
    return cnf.substr(start, end - start);
}

inline IsoValidationResult validateIso(const std::filesystem::path &isoPath,
                                       std::vector<IsoFileEntry> *outEntries = nullptr,
                                       bool quickRootOnly = false)
{
    IsoValidationResult res{};
    std::ifstream in(isoPath, std::ios::binary);
    if (!in)
    {
        res.error = "Cannot open ISO file.";
        return res;
    }

    uint8_t pvd[2048]{};
    if (!detectSectorLayout(in, res.sectorSize, res.userDataOffset, pvd))
    {
        res.error = "Not a valid ISO 9660 PS2 disc image.";
        return res;
    }

    res.volumeId = trimRight(std::string(reinterpret_cast<const char *>(pvd + 40), 32));
    const uint32_t rootLba = readLe32(pvd + 156 + 2);
    const uint32_t rootSize = readLe32(pvd + 156 + 10);

    std::vector<IsoFileEntry> localEntries;
    std::vector<IsoFileEntry> &entries = outEntries ? *outEntries : localEntries;
    entries.clear();
    if (!enumerateDir(in, res.sectorSize, res.userDataOffset, rootLba, rootSize, "", entries, 0, !quickRootOnly))
    {
        res.error = "Failed to read ISO 9660 directory tree.";
        return res;
    }

    bool hasSces = false;
    const IsoFileEntry *sysCnf = nullptr;
    for (const auto &e : entries)
    {
        if (!e.isDir)
        {
            ++res.fileCount;
            res.totalBytes += e.size;
            std::string upper = e.relPath;
            std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            if (upper == "SYSTEM.CNF")
                sysCnf = &e;
            if (upper == "SCES_508.88")
                hasSces = true;
        }
    }

    if (sysCnf)
    {
        std::string cnfText;
        if (readSmallFile(in, res.sectorSize, res.userDataOffset, *sysCnf, cnfText))
            res.bootId = parseBootIdFromSystemCnf(cnfText);
    }

    res.ok = true;
    std::string upperBoot = res.bootId;
    std::transform(upperBoot.begin(), upperBoot.end(), upperBoot.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    res.isPmw2Pal = hasSces || (upperBoot == "SCES_508.88");
    if (!res.isPmw2Pal)
    {
        res.error = res.bootId.empty()
            ? "Missing SCES_508.88 (Pac-Man World 2 Europe PAL required)."
            : ("Found " + res.bootId + ", but this port requires Pac-Man World 2 Europe PAL (SCES_508.88).");
    }
    return res;
}

inline bool extractIso(const std::filesystem::path &isoPath,
                       const std::filesystem::path &destDir,
                       const std::function<void(uint64_t doneBytes, uint64_t totalBytes, const std::string &currentFile)> &onProgress,
                       const std::atomic<bool> &cancelFlag,
                       std::string &outError)
{
    std::vector<IsoFileEntry> entries;
    const IsoValidationResult val = validateIso(isoPath, &entries);
    if (!val.ok || !val.isPmw2Pal)
    {
        outError = val.error.empty() ? "Invalid Pac-Man World 2 PAL ISO." : val.error;
        return false;
    }

    std::ifstream in(isoPath, std::ios::binary);
    if (!in)
    {
        outError = "Cannot open ISO file for extraction.";
        return false;
    }

    std::error_code ec;
    std::filesystem::create_directories(destDir, ec);
    if (ec)
    {
        outError = "Cannot create destination folder: " + destDir.string();
        return false;
    }

    uint64_t doneBytes = 0;
    std::vector<uint8_t> secBuf(2048u * 64u);

    for (const auto &e : entries)
    {
        if (cancelFlag.load())
        {
            outError = "Extraction cancelled.";
            return false;
        }

        const std::filesystem::path outPath = destDir / std::filesystem::path(e.relPath);
        if (e.isDir)
        {
            std::filesystem::create_directories(outPath, ec);
            continue;
        }

        std::filesystem::create_directories(outPath.parent_path(), ec);
        std::ofstream out(outPath, std::ios::binary | std::ios::trunc);
        if (!out)
        {
            outError = "Cannot create file: " + outPath.string();
            return false;
        }

        if (onProgress)
            onProgress(doneBytes, val.totalBytes, e.relPath);

        uint32_t rem = e.size;
        uint32_t lba = e.lba;
        if (val.sectorSize == 2048u && val.userDataOffset == 0u)
        {
            in.clear();
            in.seekg(static_cast<std::streamoff>(static_cast<uint64_t>(lba) * 2048u), std::ios::beg);
            while (rem > 0)
            {
                if (cancelFlag.load())
                {
                    outError = "Extraction cancelled.";
                    return false;
                }
                const uint32_t chunk = std::min<uint32_t>(rem, static_cast<uint32_t>(secBuf.size()));
                in.read(reinterpret_cast<char *>(secBuf.data()), chunk);
                if (static_cast<uint32_t>(in.gcount()) != chunk)
                {
                    outError = "Read error while extracting: " + e.relPath;
                    return false;
                }
                out.write(reinterpret_cast<const char *>(secBuf.data()), chunk);
                if (!out)
                {
                    outError = "Write error while extracting: " + e.relPath;
                    return false;
                }
                rem -= chunk;
                doneBytes += chunk;
                if (onProgress)
                    onProgress(doneBytes, val.totalBytes, e.relPath);
            }
        }
        else
        {
            uint8_t sec[2048];
            while (rem > 0)
            {
                if (cancelFlag.load())
                {
                    outError = "Extraction cancelled.";
                    return false;
                }
                if (!readSector(in, lba++, val.sectorSize, val.userDataOffset, sec))
                {
                    outError = "Read error while extracting: " + e.relPath;
                    return false;
                }
                const uint32_t chunk = std::min<uint32_t>(rem, 2048u);
                out.write(reinterpret_cast<const char *>(sec), chunk);
                if (!out)
                {
                    outError = "Write error while extracting: " + e.relPath;
                    return false;
                }
                rem -= chunk;
                doneBytes += chunk;
            }
            if (onProgress)
                onProgress(doneBytes, val.totalBytes, e.relPath);
        }
    }

    // Ensure virtual memory card folders exist
    std::filesystem::create_directories(destDir / "mc0", ec);
    std::filesystem::create_directories(destDir / "mc1", ec);
    return true;
}

} // namespace iso9660
