#pragma once

#include <vector>

#include "../Types.hpp"

// COOP: Kompression 3 (RLE ueber 6-Bit-Token) fuer den Erstellungsbildschirm, mit Grenzen an beiden Enden.
// Die Engine-Fassung (Decompress_Type_3_4031E0) vertraut ihren Daten; dieser Weg liest die Dateien selbst.
namespace Netplay {

// data/size: was ab dem Token-Strom noch da ist; total: Zahl der Token laut Frame-Kopf. Die letzten total % 4
// Token stehen je in einem Byte, der Rest dicht gepackt. false bei zu kurzen Daten oder wenn out nicht reicht.
inline bool DecodeType3(const u8* data, size_t size, u32 total, std::vector<u8>& out)
{
    const u32 packed = total & ~3u;
    const u32 tail = total & 3u;
    const u64 packedBytes = static_cast<u64>(packed) / 4 * 3;
    if (packedBytes + tail > size)
    {
        return false;
    }
    const auto token = [&](u32 i) -> u8 {
        if (i >= packed)
        {
            return data[static_cast<size_t>(packedBytes) + (i - packed)] & 0x3F;
        }
        const u8* p = data + i / 4 * 3; // 4 Token in 3 Byte, niedrige Bits zuerst
        const u32 group = p[0] | (p[1] << 8) | (static_cast<u32>(p[2]) << 16);
        return static_cast<u8>((group >> (6 * (i % 4))) & 0x3F);
    };

    size_t pos = 0;
    for (u32 i = 0; i < total;)
    {
        const u8 code = token(i++);
        const u32 count = (code & 0x1F) + 1u;
        if (code & 0x20)
        {
            if (count > total - i || pos > out.size() || count > out.size() - pos)
            {
                return false;
            }
            for (u32 k = 0; k < count; ++k)
            {
                out[pos++] = token(i++);
            }
        }
        else
        {
            pos += code + 1u; // durchsichtige Pixel; out ist mit 0 vorbelegt
            if (pos > out.size())
            {
                return false;
            }
        }
    }
    return true;
}

// Kompression 4 und 5 (Shrykull): Laenge, dann woertliche Laeufe und Rueckverweise. out hat die erwartete Groesse.
inline bool DecodeType4(const u8* data, size_t size, std::vector<u8>& out)
{
    if (size < 4)
    {
        return false;
    }
    size_t pos = 4, done = 0;
    while (done < out.size())
    {
        if (pos >= size)
        {
            return false;
        }
        const u8 code = data[pos++];
        const size_t count = code & 0x80 ? ((code & 0x7Cu) >> 2) + 3u : code + 1u;
        if (code & 0x80)
        {
            if (pos >= size)
            {
                return false;
            }
            const size_t back = ((code & 3u) << 8) + data[pos++] + 1u;
            if (back > done)
            {
                return false;
            }
            for (size_t i = 0; i < count && done < out.size(); ++i, ++done)
            {
                out[done] = out[done - back];
            }
        }
        else
        {
            if (count > size - pos)
            {
                return false;
            }
            for (size_t i = 0; i < count && done < out.size(); ++i, ++done)
            {
                out[done] = data[pos + i];
            }
            pos += count;
        }
    }
    return true;
}

} // namespace Netplay
