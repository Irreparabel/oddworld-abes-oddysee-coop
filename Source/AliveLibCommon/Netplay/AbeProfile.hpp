#pragma once

#include <algorithm>
#include <cmath>
#include <string>

#include "../Types.hpp"

// COOP: Name und Farben der beiden Abes samt Bedienlogik des Erstellungsbildschirms. Header-only und
// engine-frei. Nur Anzeige: nichts hiervon geht in die Simulation ein.
namespace Netplay {

constexpr size_t kMaxNameLength = 12;
constexpr s32 kColorCount = 27; // 0 = Original

struct Rgb
{
    u8 r, g, b;
};

struct AbeProfile
{
    std::string name;
    u8 skin = 0;
    u8 cloth = 0;
};

inline std::string CleanName(const std::string& in)
{
    std::string out;
    for (char c : in)
    {
        if (c >= 'a' && c <= 'z')
        {
            c = static_cast<char>(c - 'a' + 'A');
        }
        const bool ok = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '.' || c == '!' || c == '?' || c == '-';
        if (ok && out.size() < kMaxNameLength)
        {
            out += c;
        }
    }
    return out;
}

namespace Detail {

struct Tone
{
    float hue, sat, light; // light: Faktor auf die Helligkeit des Originalpixels
};

inline Tone ToneOf(s32 color)
{
    static constexpr float kHues[12] = {0, 20, 38, 55, 90, 130, 170, 200, 225, 260, 290, 325};
    if (color >= 1 && color <= 12)
    {
        return {kHues[color - 1], 0.65f, 1.1f};
    }
    if (color >= 13 && color <= 24)
    {
        return {kHues[color - 13], 0.6f, 0.6f};
    }
    return color == 25 ? Tone{0, 0, 1.5f} : Tone{0, 0, 0.45f};
}

inline Rgb HslToRgb(float h, float s, float l)
{
    const float a = s * std::min(l, 1.0f - l);
    const auto channel = [&](float n) {
        const float k = std::fmod(n + h / 30.0f, 12.0f);
        const float v = l - a * std::max(-1.0f, std::min({k - 3.0f, 9.0f - k, 1.0f}));
        return static_cast<u8>(std::lround(255.0f * v));
    };
    return {channel(0), channel(8), channel(4)};
}

inline void HueAndLight(Rgb c, float& hue, float& light)
{
    const s32 mx = std::max({c.r, c.g, c.b});
    const s32 mn = std::min({c.r, c.g, c.b});
    const float d = static_cast<float>(mx - mn);
    hue = 0;
    if (d > 0)
    {
        if (mx == c.r)
        {
            hue = std::fmod((c.g - c.b) / d, 6.0f);
        }
        else if (mx == c.g)
        {
            hue = (c.b - c.r) / d + 2.0f;
        }
        else
        {
            hue = (c.r - c.g) / d + 4.0f;
        }
        hue = std::fmod(hue * 60.0f + 360.0f, 360.0f);
    }
    light = (mx + mn) / 510.0f;
}

} // namespace Detail

// Farbe des Farbknopfs.
inline Rgb SwatchColor(s32 color)
{
    if (color <= 0 || color >= kColorCount)
    {
        return {0x3f, 0x8f, 0x86};
    }
    const auto t = Detail::ToneOf(color);
    return Detail::HslToRgb(t.hue, t.sat, std::min(0.9f, 0.42f * t.light));
}

// Farbe des Namens: hell genug zum Lesen.
inline Rgb NameColor(s32 color)
{
    if (color <= 0 || color >= kColorCount)
    {
        return {255, 255, 255};
    }
    const auto t = Detail::ToneOf(color);
    return Detail::HslToRgb(t.hue, t.sat, t.light > 1.3f ? 0.92f : 0.68f);
}

// Ein Paletteneintrag in PSX-15-Bit (r = Bits 0..4, Bit 15 = halbdurchsichtig, 0 = durchsichtig).
// Gruen/tuerkis ist Haut, alles andere Hose (samt Riemen).
inline u16 RecolorPsx(u16 entry, s32 skin, s32 cloth)
{
    if (entry == 0)
    {
        return 0;
    }
    const auto up = [](u32 v) { return static_cast<u8>((v << 3) | (v >> 2)); };
    const Rgb in{up(entry & 31u), up((entry >> 5) & 31u), up((entry >> 10) & 31u)};
    float hue = 0;
    float light = 0;
    Detail::HueAndLight(in, hue, light);
    const s32 color = (hue >= 75 && hue <= 230) ? skin : cloth;
    if (color <= 0 || color >= kColorCount)
    {
        return entry;
    }
    const auto t = Detail::ToneOf(color);
    const Rgb out = Detail::HslToRgb(t.hue, t.sat, std::min(0.92f, light * t.light));
    u16 result = static_cast<u16>((out.r >> 3) | ((out.g >> 3) << 5) | ((out.b >> 3) << 10) | (entry & 0x8000));
    return result != 0 ? result : u16(1); // 0 waere durchsichtig
}

inline std::string FormatProfile(const AbeProfile& p)
{
    return p.name + "\n" + std::to_string(p.skin) + "\n" + std::to_string(p.cloth) + "\n";
}

// false und out unveraendert, wenn der Text nicht passt.
inline bool ParseProfile(const std::string& text, AbeProfile& out)
{
    const size_t a = text.find('\n');
    const size_t b = a == std::string::npos ? a : text.find('\n', a + 1);
    if (b == std::string::npos)
    {
        return false;
    }
    const auto number = [](const std::string& s) {
        s32 v = 0;
        s32 digits = 0;
        for (const char c : s)
        {
            if (c >= '0' && c <= '9' && digits < 3)
            {
                v = v * 10 + (c - '0');
                ++digits;
            }
            else if (c != '\r' && c != '\n')
            {
                return -1;
            }
        }
        return digits > 0 ? v : -1;
    };
    const std::string name = CleanName(text.substr(0, a));
    const s32 skin = number(text.substr(a + 1, b - a - 1));
    const s32 cloth = number(text.substr(b + 1));
    if (name.empty() || skin < 0 || skin >= kColorCount || cloth < 0 || cloth >= kColorCount)
    {
        return false;
    }
    out = {name, static_cast<u8>(skin), static_cast<u8>(cloth)};
    return true;
}

// Masse des Bildschirms (640x480), von Zeichnen und Maus gemeinsam benutzt.
namespace Layout {
constexpr s32 kPanelLeft = 12;
constexpr s32 kPanelStep = 312;
constexpr s32 kPanelWidth = 304;
constexpr s32 kNameY = 256;
constexpr s32 kTabsY = 296;
constexpr s32 kGridX = 36; // Mitte des ersten Knopfs, relativ zum Bildschirm (linke Spalte)
constexpr s32 kGridY = 346;
constexpr s32 kGridStepX = 32;
constexpr s32 kGridStepY = 28;
constexpr s32 kGridColumns = 9;
constexpr s32 kSwatchRadius = 11;
constexpr s32 kReadyY = 430;
} // namespace Layout

enum class CreatorRow : u8
{
    Name,
    Tabs,
    Colors,
    Ready
};

struct CreatorPlayer
{
    AbeProfile profile;
    bool ready = false;
    bool editCloth = false; // welcher Farbsatz gerade gewaehlt wird
    CreatorRow row = CreatorRow::Name;
    s32 cursor = 0; // Farbe unter dem Tastaturzeiger
};

struct Creator
{
    CreatorPlayer player[2] = {{{"ABE", 0, 0}}, {{"MUDO", 1, 0}}};
    bool online = false;
    s32 local = 0;  // im Netz: die eigene Spalte
    s32 active = 0; // Spalte, die Eingaben bekommt

    CreatorPlayer& Current()
    {
        return player[active];
    }

    void SwitchPlayer()
    {
        if (!online)
        {
            active = 1 - active;
        }
    }

    void Up()
    {
        CreatorPlayer& p = Current();
        if (p.row == CreatorRow::Colors && p.cursor >= Layout::kGridColumns)
        {
            p.cursor -= Layout::kGridColumns;
        }
        else if (p.row != CreatorRow::Name)
        {
            p.row = static_cast<CreatorRow>(static_cast<u8>(p.row) - 1);
        }
    }

    void Down()
    {
        CreatorPlayer& p = Current();
        if (p.row == CreatorRow::Colors && p.cursor + Layout::kGridColumns < kColorCount)
        {
            p.cursor += Layout::kGridColumns;
        }
        else if (p.row != CreatorRow::Ready)
        {
            p.row = static_cast<CreatorRow>(static_cast<u8>(p.row) + 1);
        }
    }

    void Left()
    {
        Sideways(-1);
    }

    void Right()
    {
        Sideways(1);
    }

    void Confirm()
    {
        CreatorPlayer& p = Current();
        if (p.row == CreatorRow::Colors)
        {
            Pick(p.cursor);
        }
        else if (p.row == CreatorRow::Ready)
        {
            ToggleReady();
        }
        else if (p.row == CreatorRow::Name)
        {
            p.row = CreatorRow::Tabs;
        }
        else
        {
            p.row = CreatorRow::Colors;
        }
    }

    void Type(char c)
    {
        CreatorPlayer& p = Current();
        const std::string next = CleanName(p.profile.name + c);
        if (next != p.profile.name)
        {
            p.profile.name = next;
            p.ready = false;
        }
    }

    void Backspace()
    {
        CreatorPlayer& p = Current();
        if (!p.profile.name.empty())
        {
            p.profile.name.pop_back();
            p.ready = false;
        }
    }

    void Pick(s32 color)
    {
        CreatorPlayer& p = Current();
        if (color < 0 || color >= kColorCount)
        {
            return;
        }
        (p.editCloth ? p.profile.cloth : p.profile.skin) = static_cast<u8>(color);
        p.cursor = color;
        p.ready = false;
    }

    void ToggleReady()
    {
        CreatorPlayer& p = Current();
        p.ready = !p.ready && !p.profile.name.empty();
    }

    void Click(s32 x, s32 y)
    {
        using namespace Layout;
        const s32 side = x < kPanelLeft + kPanelStep ? 0 : 1;
        if (online && side != local)
        {
            return;
        }
        active = side;
        CreatorPlayer& p = Current();
        const s32 rx = x - side * kPanelStep; // alles relativ zur linken Spalte
        const s32 mid = kPanelLeft + kPanelWidth / 2;
        const auto inside = [&](s32 left, s32 top, s32 w, s32 h) { return rx >= left && rx < left + w && y >= top && y < top + h; };

        if (inside(mid - 110, kNameY, 220, 34))
        {
            p.row = CreatorRow::Name;
        }
        else if (inside(mid - 119, kTabsY, 110, 30) || inside(mid + 9, kTabsY, 110, 30))
        {
            p.row = CreatorRow::Tabs;
            p.editCloth = rx > mid;
        }
        else if (inside(mid - 80, kReadyY, 160, 30))
        {
            p.row = CreatorRow::Ready;
            ToggleReady();
        }
        else
        {
            for (s32 i = 0; i < kColorCount; ++i)
            {
                const s32 cx = kGridX + (i % kGridColumns) * kGridStepX;
                const s32 cy = kGridY + (i / kGridColumns) * kGridStepY;
                if (inside(cx - kSwatchRadius, cy - kSwatchRadius, 2 * kSwatchRadius + 1, 2 * kSwatchRadius + 1))
                {
                    p.row = CreatorRow::Colors;
                    Pick(i);
                    return;
                }
            }
        }
    }

private:
    void Sideways(s32 step)
    {
        CreatorPlayer& p = Current();
        if (p.row == CreatorRow::Tabs)
        {
            p.editCloth = step > 0;
        }
        else if (p.row == CreatorRow::Colors)
        {
            p.cursor = (p.cursor + step + kColorCount) % kColorCount;
        }
    }
};

} // namespace Netplay
