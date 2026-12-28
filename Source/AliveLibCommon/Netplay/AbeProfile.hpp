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
// Seite 0 sind die ersten Figuren und Effekte, danach je Theme eine Seite mit gleich vielen. Figur und Effekt
// eines Themes gehoeren paarweise zusammen.
constexpr s32 kThemeCount = 5;
constexpr s32 kPerTheme = 6;
constexpr s32 kClassicChants = 6;
constexpr s32 kClassicFigures = 13;
// Danach Themes nur mit Figuren, eine Seite je Theme. Sie haben keine Faehigkeit und bringen einen vorhandenen Effekt mit.
constexpr s32 kLookThemeCount = 10;
constexpr s32 kPerLookTheme = 5;
constexpr s32 kFirstLookFigure = kClassicFigures + kThemeCount * kPerTheme;
constexpr s32 kChantPages = 1 + kThemeCount;
constexpr s32 kPageCount = kChantPages + kLookThemeCount; // Seiten der Figuren
constexpr s32 kChantCount = kClassicChants + kThemeCount * kPerTheme;    // 0 = Funken des Originals, sonst Effekte aus ChantFx.hpp
constexpr s32 kFigureCount = kFirstLookFigure + kLookThemeCount * kPerLookTheme; // 0 = Abe (faerbbar), sonst Skins mit eigenen Farben (kFigures in CoopCreator.cpp)

// Effekt, den eine Figur beim Auswaehlen mitbringt (danach aenderbar); klassische Figuren lassen ihn, wie er ist (-1).
constexpr s32 ChantOf(s32 figure)
{
    constexpr u8 kLook[kLookThemeCount * kPerLookTheme] = {
        34, 27, 15, 8, 21, // WELTRAUM
        17, 4, 5, 8, 11, // MITTELALTER
        31, 22, 3, 1, 10, // WILDER WESTEN
        33, 2, 19, 15, 3, // DSCHUNGEL
        14, 4, 13, 28, 16, // SUESSIGKEITEN
        4, 21, 2, 33, 28, // ZIRKUS
        29, 7, 10, 23, 6, // JAPAN
        19, 5, 17, 30, 35, // GRIECHENLAND
        8, 22, 1, 23, 6, // GARTEN
        2, 5, 16, 3, 12, // URZEIT
    };
    return figure < kClassicFigures || figure >= kFigureCount ? -1
         : figure < kFirstLookFigure                         ? kClassicChants + figure - kClassicFigures
                                                             : kLook[figure - kFirstLookFigure];
}

struct Rgb
{
    u8 r, g, b;
};

struct AbeProfile
{
    std::string name;
    u8 skin = 0;
    u8 cloth = 0;
    u8 figure = 0;
    u8 chant = 0;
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
    return p.name + "\n" + std::to_string(p.skin) + "\n" + std::to_string(p.cloth) + "\n" + std::to_string(p.figure) + "\n" + std::to_string(p.chant) + "\n";
}

// false und out unveraendert, wenn der Text nicht passt.
inline bool ParseProfile(const std::string& text, AbeProfile& out)
{
    std::string line[5]; // Name, Haut, Hose, Figur, Chant; aeltere Dateien haben die letzten beiden nicht
    size_t lines = 0;
    for (size_t pos = 0; pos < text.size() && lines < 5; ++lines)
    {
        const size_t end = std::min(text.find('\n', pos), text.size());
        line[lines] = text.substr(pos, end - pos);
        pos = end + 1;
    }
    if (lines < 3)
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
    const std::string name = CleanName(line[0]);
    const s32 limit[4] = {kColorCount, kColorCount, kFigureCount, kChantCount};
    u8 value[4] = {};
    for (size_t i = 0; i < 4 && i + 1 < lines; ++i)
    {
        const s32 v = number(line[i + 1]);
        if (v < 0 || v >= limit[i])
        {
            return false;
        }
        value[i] = static_cast<u8>(v);
    }
    if (name.empty())
    {
        return false;
    }
    out = {name, value[0], value[1], value[2], value[3]};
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
constexpr s32 kTabCount = 4;
constexpr s32 kTabWidth = 68;
constexpr s32 kTabStep = 72;
constexpr s32 kTabX = 56; // Mitte des ersten Reiters (linke Spalte)
constexpr s32 kFigureColumns = 3;
constexpr s32 kFigureWidth = 92;
constexpr s32 kFigureHeight = 15;
constexpr s32 kFigureStepX = 96;
constexpr s32 kFigureX = 68; // Mitte des ersten Figurenknopfs (linke Spalte)
constexpr s32 kFigureY = 356;
constexpr s32 kFigureStepY = 16;
constexpr s32 kPageY = 329; // Zeile zum Blaettern ueber den Figuren und Effekten
constexpr s32 kPageWidth = 284;
constexpr s32 kPageHeight = 17;

// Themen-Seiten haben nur zwei Reihen Namen, ihre Felder duerfen hoeher sein als die der vollen ersten Seite.
constexpr s32 FigureHeight(s32 page)
{
    return page == 0 ? kFigureHeight : 19;
}

constexpr s32 FigureY(s32 page, s32 row) // Mitte
{
    return page == 0 ? kFigureY + row * kFigureStepY : 358 + row * 20;
}
} // namespace Layout

enum class CreatorRow : u8
{
    Name,
    Tabs,
    Page, // nur bei Figuren und Effekten
    Colors,
    Ready
};

enum class CreatorTab : u8
{
    Skin,
    Cloth,
    Figure,
    Chant
};

struct CreatorPlayer
{
    AbeProfile profile;
    bool ready = false;
    CreatorTab tab = CreatorTab::Skin; // was gerade gewaehlt wird
    CreatorRow row = CreatorRow::Name;
    s32 cursor = 0; // Farbe bzw. Figur unter dem Tastaturzeiger
    s32 page = 0;   // aufgeschlagene Seite bei Figuren und Effekten

    u8& Chosen()
    {
        switch (tab)
        {
            case CreatorTab::Skin:
                return profile.skin;
            case CreatorTab::Cloth:
                return profile.cloth;
            case CreatorTab::Figure:
                return profile.figure;
            default:
                return profile.chant;
        }
    }

    s32 Options() const
    {
        return tab == CreatorTab::Chant ? kChantCount : (tab == CreatorTab::Figure ? kFigureCount : kColorCount);
    }

    // Figuren und Effekte sind beschriftete Knoepfe, Farben runde Felder
    bool Named() const
    {
        return tab == CreatorTab::Figure || tab == CreatorTab::Chant;
    }

    s32 Columns() const
    {
        return Named() ? Layout::kFigureColumns : Layout::kGridColumns;
    }

    // Erste Auswahl der Seite und dahinter
    s32 First() const
    {
        if (!Named() || page == 0)
        {
            return 0;
        }
        return page < kChantPages ? Classic() + (page - 1) * kPerTheme : kFirstLookFigure + (page - kChantPages) * kPerLookTheme;
    }

    s32 End() const
    {
        if (!Named())
        {
            return Options();
        }
        return page == 0 ? Classic() : First() + (page < kChantPages ? kPerTheme : kPerLookTheme);
    }

    s32 Pages() const
    {
        return tab == CreatorTab::Chant ? kChantPages : kPageCount;
    }

    void SelectTab(CreatorTab next)
    {
        tab = next;
        cursor = Chosen();
        page = 0;
        while (Named() && cursor >= End() && page + 1 < Pages())
        {
            ++page;
        }
    }

    void Turn(s32 step)
    {
        page = (page + step + Pages()) % Pages();
        cursor = Chosen() >= First() && Chosen() < End() ? Chosen() : First();
    }

private:
    s32 Classic() const
    {
        return tab == CreatorTab::Chant ? kClassicChants : kClassicFigures;
    }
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
        if (p.row == CreatorRow::Colors && p.cursor - p.First() >= p.Columns())
        {
            p.cursor -= p.Columns();
        }
        else if (p.row != CreatorRow::Name)
        {
            StepRow(-1);
        }
    }

    void Down()
    {
        CreatorPlayer& p = Current();
        if (p.row == CreatorRow::Colors && p.cursor + p.Columns() < p.End())
        {
            p.cursor += p.Columns();
        }
        else if (p.row != CreatorRow::Ready)
        {
            StepRow(1);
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
            StepRow(1);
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

    void Pick(s32 option)
    {
        CreatorPlayer& p = Current();
        if (option < 0 || option >= p.Options())
        {
            return;
        }
        p.Chosen() = static_cast<u8>(option);
        p.cursor = option;
        if (p.tab == CreatorTab::Figure && ChantOf(option) >= 0)
        {
            p.profile.chant = static_cast<u8>(ChantOf(option));
        }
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
        else if (inside(kTabX - kTabWidth / 2, kTabsY, (kTabCount - 1) * kTabStep + kTabWidth, 30))
        {
            for (s32 i = 0; i < kTabCount; ++i)
            {
                if (inside(kTabX + i * kTabStep - kTabWidth / 2, kTabsY, kTabWidth, 30))
                {
                    p.row = CreatorRow::Tabs;
                    p.SelectTab(static_cast<CreatorTab>(i));
                }
            }
        }
        else if (p.Named() && inside(mid - kPageWidth / 2, kPageY, kPageWidth, kPageHeight))
        {
            p.row = CreatorRow::Page;
            p.Turn(rx < mid ? -1 : 1);
        }
        else if (inside(mid - 80, kReadyY, 160, 30))
        {
            p.row = CreatorRow::Ready;
            ToggleReady();
        }
        else
        {
            const bool figures = p.Named();
            const s32 first = p.First();
            for (s32 i = 0; i < p.End() - first; ++i)
            {
                const s32 cx = figures ? kFigureX + (i % kFigureColumns) * kFigureStepX : kGridX + (i % kGridColumns) * kGridStepX;
                const s32 cy = figures ? FigureY(p.page, i / kFigureColumns) : kGridY + (i / kGridColumns) * kGridStepY;
                const s32 w = figures ? kFigureWidth : 2 * kSwatchRadius + 1;
                const s32 h = figures ? FigureHeight(p.page) : 2 * kSwatchRadius + 1;
                if (inside(cx - w / 2, cy - h / 2, w, h))
                {
                    p.row = CreatorRow::Colors;
                    Pick(first + i);
                    return;
                }
            }
        }
    }

private:
    void StepRow(s32 step)
    {
        CreatorPlayer& p = Current();
        do
        {
            p.row = static_cast<CreatorRow>(static_cast<s32>(p.row) + step);
        } while (p.row == CreatorRow::Page && !p.Named());
    }

    void Sideways(s32 step)
    {
        CreatorPlayer& p = Current();
        if (p.row == CreatorRow::Tabs)
        {
            const s32 next = static_cast<s32>(p.tab) + step;
            if (next >= 0 && next < Layout::kTabCount)
            {
                p.SelectTab(static_cast<CreatorTab>(next));
            }
        }
        else if (p.row == CreatorRow::Page)
        {
            p.Turn(step);
        }
        else if (p.row == CreatorRow::Colors)
        {
            const s32 count = p.End() - p.First();
            p.cursor = p.First() + (p.cursor - p.First() + step + count) % count;
        }
    }
};

} // namespace Netplay
