#pragma once

#include <cstring>
#include <map>
#include <tuple>
#include <vector>

#include "AbeFrameDecode.hpp"

// COOP: Skin-Datei (sprite-tool/export_spiel.py): je Originalframe ein Ersatzbild mit eigener Palette.
// Engine-frei und mit Grenzpruefung, die Datei kommt von der Platte. Nur Anzeige.
namespace Netplay {

struct SkinFrame
{
    u8 sourceW = 0, sourceH = 0; // Groesse des Originalframes, zur Kontrolle der Zuordnung
    s16 dx = 0, dy = 0;          // linke obere Ecke gegenueber dem Originalframe, in Pixeln
    u8 w = 0, h = 0;
    std::vector<u16> pal;   // PSX-15-Bit, Eintrag 0 durchsichtig
    std::vector<u8> pixels; // Zeilen auf 4 Byte aufgefuellt

    s32 Stride() const
    {
        return (w + 3) & ~3;
    }
};

class AbeSkin final
{
public:
    // Abes Platz im Texturspeicher und seine Palette
    static constexpr s32 kMaxW = 135;
    static constexpr s32 kMaxH = 80;
    static constexpr u32 kMaxColors = 64;

    // false (und leer) bei jeder Unstimmigkeit
    bool Load(const std::vector<u8>& file)
    {
        mFrames.clear();
        size_t pos = 0;
        u32 magic = 0, version = 0, count = 0;
        if (!Get(file, pos, magic) || !Get(file, pos, version) || !Get(file, pos, count) || magic != 0x4B534241u || version != 1)
        {
            return false;
        }
        std::map<Key, SkinFrame> frames;
        for (u32 i = 0; i < count; ++i)
        {
            u32 resource = 0, table = 0, tokens = 0, bytes = 0;
            u16 index = 0, colors = 0;
            SkinFrame f;
            const bool head = Get(file, pos, resource) && Get(file, pos, table) && Get(file, pos, index) && Get(file, pos, f.sourceW) && Get(file, pos, f.sourceH)
                           && Get(file, pos, f.dx) && Get(file, pos, f.dy) && Get(file, pos, f.w) && Get(file, pos, f.h)
                           && Get(file, pos, colors) && Get(file, pos, tokens) && Get(file, pos, bytes);
            if (!head || f.w == 0 || f.h == 0 || f.w > kMaxW || f.h > kMaxH || colors == 0 || colors > kMaxColors)
            {
                return false;
            }
            f.pal.resize(colors);
            for (u16& c : f.pal)
            {
                if (!Get(file, pos, c))
                {
                    return false;
                }
            }
            if (bytes > file.size() - pos)
            {
                return false;
            }
            f.pixels.assign(static_cast<size_t>(f.Stride()) * f.h, 0);
            if (!DecodeType3(file.data() + pos, bytes, tokens, f.pixels))
            {
                return false;
            }
            pos += bytes;
            frames[Key{resource, table, index}] = std::move(f);
        }
        mFrames = std::move(frames);
        return !mFrames.empty();
    }

    // nullptr, wenn der Skin fuer diesen Frame kein Bild hat
    const SkinFrame* Find(u32 resource, u32 table, s32 index, s32 sourceW, s32 sourceH) const
    {
        const auto it = mFrames.find(Key{resource, table, static_cast<u16>(index)});
        return it != mFrames.end() && it->second.sourceW == sourceW && it->second.sourceH == sourceH ? &it->second : nullptr;
    }

    bool Empty() const
    {
        return mFrames.empty();
    }

private:
    using Key = std::tuple<u32, u32, u16>;

    template <class T>
    static bool Get(const std::vector<u8>& file, size_t& pos, T& out)
    {
        if (file.size() - pos < sizeof(T))
        {
            return false;
        }
        std::memcpy(&out, file.data() + pos, sizeof(T));
        pos += sizeof(T);
        return true;
    }

    std::map<Key, SkinFrame> mFrames;
};

} // namespace Netplay
