#include "stdafx_ao.h"
#include "CoopCreator.hpp"
#include "../AliveLibCommon/Netplay/Abilities.hpp"

#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "logger.hpp"
#include "Abe.hpp"
#include "CoopChant.hpp"
#include "CoopNetplay.hpp"
#include "CoopState.hpp"
#include "AnimResources.hpp"
#include "Font.hpp"
#include "PsxDisplay.hpp"
#include "ResourceManager.hpp"
#include "ScreenManager.hpp"
#include "GameAutoPlayer.hpp"
#include "Game.hpp"
#include "Sys.hpp"
#include "../AliveLibCommon/Sys_common.hpp"
#include "../AliveLibCommon/Netplay/AbeFrameDecode.hpp"
#include "../AliveLibCommon/Netplay/AbeSkin.hpp"
#include "../AliveLibAE/Renderer/IRenderer.hpp"

namespace AO {

namespace {

using Netplay::AbeProfile;
using Netplay::Creator;
using Netplay::CreatorRow;
using Netplay::Rgb;

// ---- Profile ----

struct Profiles
{
    AbeProfile player[2] = {{"ABE", 0, 0}, {"MUDO", 1, 0}};
    bool partnerReady = false;
    bool loaded = false;
};
Profiles sProfiles;

u32 LocalSlot()
{
    return CoopNetplayActive() ? CoopNetplayLocalSlot() : 0u;
}

const char* ProfileFile(u32 slot)
{
    return (CoopNetplayActive() || slot == 0) ? "abe_profil.txt" : "abe_profil2.txt";
}

void LoadProfile(u32 slot)
{
    std::ifstream in(ProfileFile(slot), std::ios::binary);
    if (in)
    {
        std::ostringstream text;
        text << in.rdbuf();
        Netplay::ParseProfile(text.str(), sProfiles.player[slot]);
    }
}

void SaveProfile(u32 slot)
{
    std::ofstream out(ProfileFile(slot), std::ios::binary | std::ios::trunc);
    out << Netplay::FormatProfile(sProfiles.player[slot]);
    if (!out)
    {
        LOG_WARNING("COOPCREATOR " << ProfileFile(slot) << " nicht schreibbar");
    }
}

void EnsureProfiles()
{
    if (sProfiles.loaded)
    {
        return;
    }
    sProfiles.loaded = true;
    if (CoopNetplayActive())
    {
        LoadProfile(LocalSlot());
    }
    else
    {
        LoadProfile(0);
        LoadProfile(1);
    }
}

// ---- Spieldaten (eigene Leser, beruehrt den Ressourcen-Heap der Simulation nicht) ----

using Bytes = std::vector<u8>;

template <class T>
T ReadAt(const Bytes& b, size_t pos)
{
    T v{};
    if (pos <= b.size() && b.size() - pos >= sizeof(T)) // ohne Ueberlauf in 32 Bit
    {
        std::memcpy(&v, b.data() + pos, sizeof(T));
    }
    return v;
}

Bytes ReadLvlFile(const char* lvl, const char* name)
{
    std::ifstream in(lvl, std::ios::binary);
    if (!in)
    {
        in.open(std::string("levels/") + lvl, std::ios::binary);
    }
    Bytes head(32);
    if (!in || !in.read(reinterpret_cast<char*>(head.data()), head.size()))
    {
        return {};
    }
    const u32 count = ReadAt<u32>(head, 16);
    if (count > 4096)
    {
        return {};
    }
    Bytes table(count * 24);
    in.read(reinterpret_cast<char*>(table.data()), table.size());
    for (u32 i = 0; in && i < count; ++i)
    {
        if (std::strncmp(reinterpret_cast<const char*>(&table[i * 24]), name, 12) == 0)
        {
            const u32 size = ReadAt<u32>(table, i * 24 + 20);
            Bytes data(size < 16u * 1024 * 1024 ? size : 0);
            in.seekg(static_cast<std::streamoff>(ReadAt<u32>(table, i * 24 + 12)) * 2048);
            in.read(reinterpret_cast<char*>(data.data()), data.size());
            return in ? data : Bytes{};
        }
    }
    return {};
}

// Nutzdaten des ersten Chunks dieses Typs, in dem accept zustimmt (16 Byte Kopf: size, ref, flags, type, id).
template <class Accept>
Bytes Chunk(const Bytes& file, const char* type, Accept accept)
{
    for (size_t pos = 0; pos + 16 <= file.size();)
    {
        const u32 size = ReadAt<u32>(file, pos);
        if (size < 16 || size > file.size() - pos)
        {
            break;
        }
        if (std::memcmp(&file[pos + 8], type, 4) == 0)
        {
            Bytes body(file.begin() + pos + 16, file.begin() + pos + size);
            if (accept(body))
            {
                return body;
            }
        }
        pos += size;
    }
    return {};
}

struct Figure
{
    const char* name; // Knopf im Erstellungsbildschirm
    const char* file;
};
// Reihenfolge = AbeProfile::figure (Datei und Protokoll): Neues nur hinten anhaengen
constexpr Figure kFigures[Netplay::kFigureCount] = {
    {"ABE", nullptr},
    {"KNOCHEN", "skins/knochengeist.abeskin"},
    {"SLIG", "skins/slig.abeskin"},
    {"GLUKKON", "skins/glukkon.abeskin"},
    {"SCRAB", "skins/scrab.abeskin"},
    {"IMKER", "skins/imker.abeskin"},
    {"TAUCHER", "skins/taucher.abeskin"},
    {"PARAMIT", "skins/paramit.abeskin"},
    {"METZGER", "skins/metzger.abeskin"},
    {"MOTTE", "skins/mondmotte.abeskin"},
    {"GLUT", "skins/glut.abeskin"},
    {"PFEILGIFT", "skins/pfeilgift.abeskin"},
    {"FLICKEN", "skins/flicken.abeskin"},
    // Themes, je kPerTheme Figuren
    {"KUERBIS", "skins/kuerbis.abeskin"},
    {"GRAF ABE", "skins/vampir.abeskin"},
    {"HEXE", "skins/hexe.abeskin"},
    {"WERWOLF", "skins/werwolf.abeskin"},
    {"GESPENST", "skins/gespenst.abeskin"},
    {"SENSENMANN", "skins/sensenmann.abeskin"},
    {"FROST", "skins/frost.abeskin"},
    {"SCHNEEMANN", "skins/schneemann.abeskin"},
    {"SANTA", "skins/santa.abeskin"},
    {"RENTIER", "skins/rentier.abeskin"},
    {"YETI", "skins/yeti.abeskin"},
    {"EISKOENIG", "skins/eiskoenig.abeskin"},
    {"PIRAT", "skins/pirat.abeskin"},
    {"KRAKE", "skins/krake.abeskin"},
    {"HAI", "skins/hai.abeskin"},
    {"KANONIER", "skins/kanonier.abeskin"},
    {"PAPAGEI", "skins/papagei.abeskin"},
    {"NEPTUN", "skins/neptun.abeskin"},
    {"NEON", "skins/cyber.abeskin"},
    {"HACKER", "skins/hacker.abeskin"},
    {"ROBOTER", "skins/roboter.abeskin"},
    {"CYBORG", "skins/cyborg.abeskin"},
    {"ARCADE", "skins/arcade.abeskin"},
    {"SAMURAI", "skins/samurai.abeskin"},
    {"PHARAO", "skins/pharao.abeskin"},
    {"ANUBIS", "skins/anubis.abeskin"},
    {"MUMIE", "skins/mumie.abeskin"},
    {"BASTET", "skins/bastet.abeskin"},
    {"SKARABAEUS", "skins/skarabaeus.abeskin"},
    {"RA", "skins/ra.abeskin"},
    // Themes ohne Faehigkeit, je kPerLookTheme Figuren
    // WELTRAUM
    {"ASTRONAUT", "skins/astronaut.abeskin"},
    {"BESUCHER", "skins/besucher.abeskin"},
    {"STERNE", "skins/sterne.abeskin"},
    {"ZYKLOP", "skins/zyklop.abeskin"},
    {"RAKETE", "skins/rakete.abeskin"},
    // MITTELALTER
    {"RITTER", "skins/ritter.abeskin"},
    {"HOFNARR", "skins/hofnarr.abeskin"},
    {"DRACHE", "skins/drache.abeskin"},
    {"ZAUBERER", "skins/zauberer.abeskin"},
    {"PESTDOKTOR", "skins/pestdoktor.abeskin"},
    // WILDER WESTEN
    {"SHERIFF", "skins/sheriff.abeskin"},
    {"BANDIT", "skins/bandit.abeskin"},
    {"KAKTUS", "skins/kaktus.abeskin"},
    {"GEIER", "skins/geier.abeskin"},
    {"COWBOY", "skins/cowboy.abeskin"},
    // DSCHUNGEL
    {"TIGER", "skins/tiger.abeskin"},
    {"GORILLA", "skins/gorilla.abeskin"},
    {"VENUSFALLE", "skins/venusfalle.abeskin"},
    {"CHAMAELEON", "skins/chamaeleon.abeskin"},
    {"STEINWACHE", "skins/steinwache.abeskin"},
    // SUESSIGKEITEN
    {"LEBKUCHEN", "skins/lebkuchen.abeskin"},
    {"GUMMIBAER", "skins/gummibaer.abeskin"},
    {"EISWAFFEL", "skins/eiswaffel.abeskin"},
    {"DONUT", "skins/donut.abeskin"},
    {"ZUCKERWATTE", "skins/zuckerwatte.abeskin"},
    // ZIRKUS
    {"DIREKTOR", "skins/direktor.abeskin"},
    {"CLOWN", "skins/clown.abeskin"},
    {"KRAFTPROTZ", "skins/kraftprotz.abeskin"},
    {"LOEWE", "skins/loewe.abeskin"},
    {"POPCORN", "skins/popcorn.abeskin"},
    // JAPAN
    {"NINJA", "skins/ninja.abeskin"},
    {"ONI", "skins/oni.abeskin"},
    {"FUCHSGEIST", "skins/fuchsgeist.abeskin"},
    {"KAPPA", "skins/kappa.abeskin"},
    {"LATERNE", "skins/laterne.abeskin"},
    // GRIECHENLAND
    {"MEDUSA", "skins/medusa.abeskin"},
    {"MINOTAURUS", "skins/minotaurus.abeskin"},
    {"SPARTANER", "skins/spartaner.abeskin"},
    {"ZEUS", "skins/zeus.abeskin"},
    {"IKARUS", "skins/ikarus.abeskin"},
    // GARTEN
    {"PILZ", "skins/pilz.abeskin"},
    {"ZWERG", "skins/zwerg.abeskin"},
    {"BIENE", "skins/biene.abeskin"},
    {"SCHNECKE", "skins/schnecke.abeskin"},
    {"SCHEUCHE", "skins/scheuche.abeskin"},
    // URZEIT
    {"STEINZEIT", "skins/steinzeit.abeskin"},
    {"T REX", "skins/trex.abeskin"},
    {"TRICERATOPS", "skins/triceratops.abeskin"},
    {"STEGO", "skins/stego.abeskin"},
    {"MAMMUT", "skins/mammut.abeskin"},
};

// Reihenfolge = AbeProfile::chant und Netplay::Chant::Painter::Draw
constexpr const char* kChants[Netplay::kChantCount] = {
    "ORIGINAL", "VOEGEL", "HAENDE", "URKLANG", "PUPPE", "SHRYKULL",
    "KUERBISSE", "BLUTMOND", "HEXENKESSEL", "WOLFSRUDEL", "SPUK", "SEELENUHR",
    "EISZEIT", "SCHNEEBALL", "SCHLITTEN", "POLARLICHT", "LAWINE", "SCHWERTER",
    "SCHIFF", "FANGARME", "HAIANGRIFF", "LUNTE", "SCHATZKARTE", "STRUDEL",
    "HACK", "TROJANER", "ZAHNRAEDER", "LASERSCAN", "PILLENJAGD", "NEONKLINGE",
    "HORUS", "WAAGE", "BANDAGEN", "KATZEN", "SONNENKUGEL", "FALKE",
    "MONDLANDUNG", "ENTFUEHRUNG", "STERNBILD", "SCHLEIMFLUT", "COUNTDOWN",
    "LANZENRITT", "SPRINGTEUFEL", "DRACHENFEUER", "RUNENKREIS", "RABEN",
    "HIGH NOON", "ZUGRAUB", "STACHELN", "GEIER", "GEISTERHERDE",
    "TIGERSPRUNG", "TROMMELN", "SCHNAPPFALLE", "FARBENRAUSCH", "TEMPELFLUCH",
    "HEXENHAUS", "GUMMIPARADE", "SOFTEIS", "DONUTREGEN", "ZUCKERSTURM",
    "MANEGE", "CLOWNSAUTO", "LUKAS", "FEUERREIFEN", "POPCORN",
    "KLONE", "HOELLENTOR", "FUCHSFEUER", "FLUSSGEIST", "LATERNEN",
    "SCHLANGEN", "LABYRINTH", "PHALANX", "OLYMP", "SONNENFLUG",
    "HEXENRING", "ZWERGE", "HONIGWABE", "SPIRALE", "KORNFELD",
    "HOEHLENBILD", "URZEITJAEGER", "STAMPEDE", "SONNENPLATTE", "EISZEITHERDE"};
static_assert(Netplay::kChantCount == Netplay::Chant::kEffects, "Namen und Effekte muessen zusammenpassen");

constexpr const char* kPages[Netplay::kPageCount] = {"KLASSIK", "HALLOWEEN", "WINTER", "PIRATEN", "CYBER", "AEGYPTEN",
    "WELTRAUM", "MITTELALTER", "WILDER WESTEN", "DSCHUNGEL", "SUESSIGKEITEN",
    "ZIRKUS", "JAPAN", "GRIECHENLAND", "GARTEN", "URZEIT"};

// Skin-Datei der Figur, beim ersten Gebrauch geladen. Ohne Datei leer: dann bleibt es beim Original.
const Netplay::AbeSkin& SkinOf(s32 figure)
{
    static Netplay::AbeSkin skins[Netplay::kFigureCount];
    static bool loaded[Netplay::kFigureCount] = {true};
    if (!loaded[figure])
    {
        loaded[figure] = true;
        std::ifstream in(kFigures[figure].file, std::ios::binary);
        const Bytes data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (skins[figure].Load(data))
        {
            LOG_INFO("COOPSKIN " << kFigures[figure].file << " geladen");
        }
        else
        {
            LOG_WARNING("COOPSKIN " << kFigures[figure].file << " fehlt oder ist kaputt, Abe bleibt im Original");
        }
    }
    return skins[figure];
}

struct Frame
{
    s32 w = 0, h = 0, x = 0, y = 0;
    std::vector<u8> pixels;
};

struct Anim
{
    std::vector<u16> pal;
    std::vector<Frame> frames;
    u32 resource = 0, table = 0; // woher, fuer die Zuordnung der Skins
    s32 frameMs = 33;  // wie im Spiel: Takte je Bild (Kopf der Animation) bei 30 Takten je Sekunde
    s32 loopStart = 0; // ab hier wiederholt sich die Animation

    s32 Duration() const
    {
        return frameMs * static_cast<s32>(frames.size());
    }
};

Anim LoadAnim(const char* ban, u32 resource, u32 table)
{
    Anim anim;
    anim.resource = resource;
    anim.table = table;
    const Bytes res = Chunk(ReadLvlFile("r1.lvl", ban), "Anim", [table](const Bytes& b) {
        const s16 count = ReadAt<s16>(b, table + 2);
        return table + 8 <= b.size() && count > 0 && count < 200;
    });
    if (res.empty())
    {
        return anim;
    }
    const s16 count = ReadAt<s16>(res, table + 2);
    anim.frameMs = std::max<s32>(1, ReadAt<u16>(res, table)) * 1000 / 30;
    anim.loopStart = ReadAt<s16>(res, table + 4);
    for (s32 i = 0; i < count; ++i)
    {
        const u32 info = ReadAt<u32>(res, table + 8 + 4 * i);
        const u32 header = ReadAt<u32>(res, info);
        Frame f;
        f.w = ReadAt<u8>(res, header + 4);
        f.h = ReadAt<u8>(res, header + 5);
        // Abes Frames: 8 Bit, Kompression 3; der Shrykull (Chant-Effekt): Kompression 4
        const u8 compression = ReadAt<u8>(res, header + 7);
        if (ReadAt<u8>(res, header + 6) != 8 || (compression != 3 && compression != 4) || f.w == 0 || f.h == 0)
        {
            return Anim{};
        }
        f.x = ReadAt<s16>(res, info + 8) * 40 / 23; // PSX-Einheiten -> Pixel
        f.y = ReadAt<s16>(res, info + 10);
        const s32 stride = (f.w + 3) & ~3;
        const u32 total = ReadAt<u32>(res, header + 8);
        const size_t stream = static_cast<size_t>(header) + (compression == 3 ? 12 : 8);
        std::vector<u8> raw(stride * f.h, 0);
        if (header >= res.size() || stream > res.size() || !(compression == 3 ? Netplay::DecodeType3(res.data() + stream, res.size() - stream, total, raw) : Netplay::DecodeType4(res.data() + stream, res.size() - stream, raw)))
        {
            return Anim{};
        }
        f.pixels.resize(f.w * f.h);
        for (s32 y = 0; y < f.h; ++y)
        {
            std::memcpy(&f.pixels[y * f.w], &raw[y * stride], f.w);
        }
        if (anim.pal.empty())
        {
            const u32 clut = ReadAt<u32>(res, header);
            const u32 colors = ReadAt<u32>(res, clut);
            for (u32 c = 0; c < colors && c < 256; ++c)
            {
                anim.pal.push_back(ReadAt<u16>(res, clut + 4 + 2 * c));
            }
        }
        anim.frames.push_back(std::move(f));
    }
    anim.pal.resize(256, 0);
    return anim;
}

struct Assets
{
    std::vector<u32> background; // 640x240
    Bytes font;                  // File_Font
    Anim idle, hello, chant;
};

u32 Argb(u32 r, u32 g, u32 b)
{
    return 0xFF000000u | (r << 16) | (g << 8) | b;
}

u32 Expand5(u32 v)
{
    return (v << 3) | (v >> 2);
}

// Paletteneintrag in PSX-15-Bit (r unten)
u32 PsxArgb(u16 c)
{
    return Argb(Expand5(c & 31u), Expand5((c >> 5) & 31u), Expand5((c >> 10) & 31u));
}

Assets LoadAssets()
{
    Assets a;
    a.background.assign(640 * 240, Argb(20, 14, 8));
    const auto any = [](const Bytes&) { return true; };
    const Bytes bits = Chunk(ReadLvlFile("f1.lvl", "F1P05C01.CAM"), "Bits", any);
    size_t pos = 0;
    for (s32 x0 = 0; x0 < 640; x0 += 16) // 40 Streifen, Pixel r<<11 | g<<6 | b
    {
        const u16 length = ReadAt<u16>(bits, pos);
        if (length < 16 * 240 * 2 || pos + 2 + length > bits.size())
        {
            break;
        }
        for (s32 i = 0; i < 16 * 240; ++i)
        {
            const u16 c = ReadAt<u16>(bits, pos + 2 + 2 * i);
            // gleich um ein Viertel abgedunkelt
            a.background[(i / 16) * 640 + x0 + i % 16] = Argb(Expand5((c >> 11) & 31u) * 3 / 4, Expand5((c >> 6) & 31u) * 3 / 4, Expand5(c & 31u) * 3 / 4);
        }
        pos += 2 + length;
    }
    a.font = Chunk(ReadLvlFile("s1.lvl", "S1P01C01.CAM"), "Font", any);
    a.idle = LoadAnim("ABEBSIC1.BAN", AOResourceID::kAbebsic1AOResID, 55968);
    a.hello = LoadAnim("ABEBSIC1.BAN", AOResourceID::kAbebsic1AOResID, 56108);
    a.chant = LoadAnim("ABEOMM.BAN", AOResourceID::kAbeommAOResID, 9516);
    return a;
}

// ---- Zeichnen (640x480 ARGB) ----

struct Canvas
{
    std::vector<u32> px = std::vector<u32>(640 * 480, 0xFF000000u);

    void Set(s32 x, s32 y, u32 c)
    {
        if (x >= 0 && y >= 0 && x < 640 && y < 480)
        {
            px[y * 640 + x] = c;
        }
    }

    void Blend(s32 x, s32 y, s32 w, s32 h, Rgb c, u32 alpha)
    {
        for (s32 yy = std::max(y, 0); yy < std::min(y + h, 480); ++yy)
        {
            for (s32 xx = std::max(x, 0); xx < std::min(x + w, 640); ++xx)
            {
                u32& p = px[yy * 640 + xx];
                const auto mix = [&](u32 old, u32 next) { return (old * (255 - alpha) + next * alpha) / 255; };
                p = Argb(mix((p >> 16) & 255, c.r), mix((p >> 8) & 255, c.g), mix(p & 255, c.b));
            }
        }
    }

    void Rect(s32 x, s32 y, s32 w, s32 h, s32 line, Rgb c)
    {
        Blend(x, y, w, line, c, 255);
        Blend(x, y + h - line, w, line, c, 255);
        Blend(x, y, line, h, c, 255);
        Blend(x + w - line, y, line, h, c, 255);
    }

    void Panel(s32 x, s32 y, s32 w, s32 h)
    {
        Blend(x, y, w, h, {12, 8, 5}, 209);
        Rect(x, y, w, h, 3, {0x8a, 0x6a, 0x3a});
        Rect(x + 6, y + 6, w - 12, h - 12, 1, {0x3a, 0x2a, 0x14});
    }

    void Disc(s32 cx, s32 cy, s32 radius, Rgb c)
    {
        for (s32 y = -radius; y <= radius; ++y)
        {
            for (s32 x = -radius; x <= radius; ++x)
            {
                if (x * x + y * y <= radius * radius + radius)
                {
                    Set(cx + x, cy + y, Argb(c.r, c.g, c.b));
                }
            }
        }
    }
};

const Font_AtlasEntry* Glyph(char c)
{
    return (c > 32 && c <= 126) ? &sFont1Atlas_4C56E8[c - 31] : nullptr;
}

s32 TextWidth(const std::string& s, float k)
{
    float w = 0;
    for (const char c : s)
    {
        const Font_AtlasEntry* g = Glyph(c);
        w += (g ? g->field_2_width : sFont1Atlas_4C56E8[0].field_2_width + sFont1Atlas_4C56E8[1].field_2_width) + sFont1Atlas_4C56E8[0].field_2_width;
    }
    return static_cast<s32>(w * k);
}

// Spielschrift (4 Bit), mittig um x, mit Schatten
void Text(Canvas& cv, const Assets& a, const std::string& s, s32 x, s32 y, Rgb color, float k)
{
    const s32 atlasW = ReadAt<s16>(a.font, 0);
    if (atlasW <= 0)
    {
        return;
    }
    float left = static_cast<float>(x - TextWidth(s, k) / 2);
    for (const char c : s)
    {
        const Font_AtlasEntry* g = Glyph(c);
        if (!g)
        {
            left += (sFont1Atlas_4C56E8[0].field_2_width * 2 + sFont1Atlas_4C56E8[1].field_2_width) * k;
            continue;
        }
        const s32 w = static_cast<s32>(g->field_2_width * k);
        const s32 h = static_cast<s32>(g->field_3_height * k);
        for (s32 pass = 0; pass < 2; ++pass)
        {
            for (s32 dy = 0; dy < h; ++dy)
            {
                for (s32 dx = 0; dx < w; ++dx)
                {
                    const s32 u = g->field_0_x + static_cast<s32>(dx / k);
                    const s32 v = g->field_1_y + static_cast<s32>(dy / k);
                    const u8 byte = ReadAt<u8>(a.font, 40 + v * (atlasW / 2) + u / 2);
                    const u16 entry = ReadAt<u16>(a.font, 8 + 2 * ((byte >> (4 * (u % 2))) & 15));
                    if (entry == 0)
                    {
                        continue;
                    }
                    const u32 grey = std::min(255u, Expand5(entry & 31u) * 2); // heller, wie im Spiel mit Farbwert ueber 128
                    const s32 offset = pass == 0 ? 2 : 0;
                    cv.Set(static_cast<s32>(left) + dx + offset, y + dy + offset,
                           pass == 0 ? Argb(0, 0, 0) : Argb(grey * color.r / 255, grey * color.g / 255, grey * color.b / 255));
                }
            }
        }
        left += (g->field_2_width + sFont1Atlas_4C56E8[0].field_2_width) * k;
    }
}

// (x, y) = Fusspunkt. Spielpixel sind doppelt so hoch wie breit.
void DrawAbe(Canvas& cv, const Anim& anim, s32 ms, const AbeProfile& p, s32 x, s32 y, float scale, bool flip)
{
    if (anim.frames.empty())
    {
        return;
    }
    const s32 count = static_cast<s32>(anim.frames.size());
    const s32 loop = anim.loopStart >= 0 && anim.loopStart < count ? anim.loopStart : 0;
    s32 index = ms / anim.frameMs;
    if (index >= count)
    {
        index = loop + (index - loop) % (count - loop);
    }
    const Frame& f = anim.frames[index];
    const Netplay::SkinFrame* skin = SkinOf(p.figure).Find(anim.resource, anim.table, index, f.w, f.h);
    const s32 frameW = skin ? skin->w : f.w;
    const s32 frameH = skin ? skin->h : f.h;
    const s32 stride = skin ? skin->Stride() : f.w;
    const std::vector<u8>& pixels = skin ? skin->pixels : f.pixels;
    u32 pal[256] = {};
    for (s32 i = 0; i < 256; ++i)
    {
        const u16 c = skin ? (static_cast<size_t>(i) < skin->pal.size() ? skin->pal[i] : u16(0)) : Netplay::RecolorPsx(anim.pal[i], p.skin, p.cloth);
        pal[i] = c == 0 ? 0u : PsxArgb(c);
    }
    const s32 w = static_cast<s32>(frameW * scale);
    const s32 h = static_cast<s32>(frameH * 2 * scale);
    const s32 left = static_cast<s32>((f.x + (skin ? skin->dx : 0)) * scale);
    const s32 top = y + static_cast<s32>((f.y + (skin ? skin->dy : 0)) * 2 * scale);
    for (s32 dy = 0; dy < h; ++dy)
    {
        for (s32 dx = 0; dx < w; ++dx)
        {
            const s32 sx = std::min(frameW - 1, static_cast<s32>(dx / scale));
            const s32 sy = std::min(frameH - 1, static_cast<s32>(dy / (2 * scale)));
            const u32 c = pal[pixels[sy * stride + sx]];
            if (c != 0)
            {
                cv.Set(flip ? x - left - dx : x + left + dx, top + dy, c);
            }
        }
    }
}

void DrawScreen(Canvas& cv, const Assets& a, const Creator& c, s32 ms, const s32* helloSince, const s32* chantSince, bool partnerConnected)
{
    namespace L = Netplay::Layout;
    for (s32 y = 0; y < 480; ++y)
    {
        std::memcpy(&cv.px[y * 640], &a.background[(y / 2) * 640], 640 * sizeof(u32));
    }
    const Rgb gold{0xff, 0xdc, 0x9b};
    const Rgb dim{0xc9, 0xa8, 0x6c};
    const Rgb white{255, 255, 255};
    Text(cv, a, "WER BIST DU?", 320, 12, gold, 1.3f);

    for (s32 i = 0; i < 2; ++i)
    {
        const Netplay::CreatorPlayer& p = c.player[i];
        const bool mine = !c.online || i == c.local;
        const bool focus = mine && i == c.active;
        const s32 x = L::kPanelLeft + L::kPanelWidth / 2 + i * L::kPanelStep;
        const auto marker = [&](bool on, s32 left, s32 top, s32 w, s32 h) {
            if (focus && on)
            {
                cv.Rect(left - 2, top - 2, w + 4, h + 4, 2, white);
            }
        };
        const auto button = [&](const char* label, s32 bx, s32 by, s32 w, bool on) {
            cv.Panel(bx - w / 2, by, w, 30);
            if (on)
            {
                cv.Blend(bx - w / 2 + 4, by + 4, w - 8, 22, {190, 120, 40}, 115);
            }
            Text(cv, a, label, bx, by + 7, on ? white : dim, 0.65f);
        };

        cv.Panel(x - L::kPanelWidth / 2, 46, L::kPanelWidth, 424);
        Text(cv, a, i == 0 ? "SPIELER 1" : "SPIELER 2", x, 52, dim, 0.7f);

        if (c.online && !mine && !partnerConnected)
        {
            Text(cv, a, "WARTE AUF", x, 200, gold, 0.9f);
            Text(cv, a, "MITSPIELER ...", x, 230, gold, 0.9f);
            continue;
        }

        const bool greeting = ms - helloSince[i] < a.hello.Duration(); // Gruss genau einmal
        const bool chants = p.ready || p.tab == Netplay::CreatorTab::Chant;
        const auto effect = [&](bool front) {
            if (chants)
            {
                const Netplay::Chant::Frame frame{{static_cast<float>(x), 252.0f}, 1.45f, i == 1 ? -1.0f : 1.0f};
                CoopChantPreview(cv.px.data(), i, p.profile.chant, ms - chantSince[i], frame, x - L::kPanelWidth / 2 + 3, 70, x + L::kPanelWidth / 2 - 4, 254, front);
            }
        };
        effect(false);
        DrawAbe(cv, chants ? a.chant : (greeting ? a.hello : a.idle), chants || !greeting ? ms : ms - helloSince[i], p.profile, x, 252, 1.45f, i == 1);
        effect(true);
        const Rgb nameColor = Netplay::NameColor(p.profile.skin);
        Text(cv, a, p.profile.name, x, 76, nameColor, 0.9f);

        cv.Panel(x - 110, L::kNameY, 220, 34);
        const std::string cursor = (focus && (ms / 500) % 2 == 0) ? "-" : " ";
        Text(cv, a, p.profile.name + cursor, x, L::kNameY + 9, nameColor, 0.8f);
        marker(p.row == CreatorRow::Name, x - 110, L::kNameY, 220, 34);

        const char* const tabs[] = {"HAUT", "HOSE", "FIGUR", "CHANT"};
        for (s32 n = 0; n < L::kTabCount; ++n)
        {
            const s32 tx = L::kTabX + i * L::kPanelStep + n * L::kTabStep;
            const bool on = static_cast<s32>(p.tab) == n;
            button(tabs[n], tx, L::kTabsY, L::kTabWidth, on);
            marker(p.row == CreatorRow::Tabs && on, tx - L::kTabWidth / 2, L::kTabsY, L::kTabWidth, 30);
        }

        const bool figures = p.Named();
        const bool chantTab = p.tab == Netplay::CreatorTab::Chant;
        if (figures)
        {
            const s32 left = x - L::kPageWidth / 2;
            cv.Blend(left, L::kPageY, L::kPageWidth, L::kPageHeight, {0x3a, 0x2a, 0x14}, 200);
            Text(cv, a, std::string(kPages[p.page]) + "  " + std::to_string(p.page + 1) + " VON " + std::to_string(p.Pages()), x, L::kPageY + 2, gold, 0.6f);
            for (s32 dy = -5; dy <= 5; ++dy) // Pfeile
            {
                const s32 w = 6 - (dy < 0 ? -dy : dy);
                cv.Blend(left + 14 - w, L::kPageY + L::kPageHeight / 2 + dy, w, 1, gold, 255);
                cv.Blend(left + L::kPageWidth - 14, L::kPageY + L::kPageHeight / 2 + dy, w, 1, gold, 255);
            }
            marker(p.row == CreatorRow::Page, left, L::kPageY, L::kPageWidth, L::kPageHeight);
        }
        for (s32 n = p.First(); figures && n < p.End(); ++n)
        {
            const s32 cell = n - p.First();
            const s32 fx = L::kFigureX + i * L::kPanelStep + (cell % L::kFigureColumns) * L::kFigureStepX;
            const s32 fh = L::FigureHeight(p.page);
            const s32 fy = L::FigureY(p.page, cell / L::kFigureColumns) - fh / 2;
            const bool on = n == (chantTab ? p.profile.chant : p.profile.figure);
            cv.Blend(fx - L::kFigureWidth / 2, fy, L::kFigureWidth, fh, on ? Rgb{190, 120, 40} : Rgb{0x1c, 0x13, 0x0a}, on ? 150 : 200);
            cv.Rect(fx - L::kFigureWidth / 2, fy, L::kFigureWidth, fh, 1, on ? Rgb{0xff, 0xe9, 0xa8} : Rgb{0x8a, 0x6a, 0x3a});
            const char* const label = chantTab ? kChants[n] : kFigures[n].name;
            Text(cv, a, label, fx, fy + (fh - 13) / 2, on ? white : dim, TextWidth(label, 0.5f) > L::kFigureWidth - 6 ? 0.45f : 0.5f);
            marker(p.row == CreatorRow::Colors && p.cursor == n, fx - L::kFigureWidth / 2, fy, L::kFigureWidth, fh);
        }

        if (p.tab == Netplay::CreatorTab::Figure && p.page > 0) // Platz unter den sechs Figuren eines Themes: was kann sie?
        {
            const s32 shown = p.row == CreatorRow::Colors && focus ? p.cursor : p.profile.figure;
            const Netplay::Ability ability = Netplay::AbilityOf(shown);
            if (shown >= p.First() && shown < p.End() && ability != Netplay::Ability::None)
            {
                const Netplay::AbilityInfo& info = Netplay::InfoOf(ability);
                Text(cv, a, info.passive ? "WIRKT VON SELBST" : "TASTE F ODER L3", x, 393, dim, 0.5f);
                Text(cv, a, info.what, x, 408, gold, 0.6f);
            }
        }

        const s32 chosen = p.tab == Netplay::CreatorTab::Cloth ? p.profile.cloth : p.profile.skin;
        for (s32 n = 0; !figures && n < Netplay::kColorCount; ++n)
        {
            const s32 sx = L::kGridX + i * L::kPanelStep + (n % L::kGridColumns) * L::kGridStepX;
            const s32 sy = L::kGridY + (n / L::kGridColumns) * L::kGridStepY;
            cv.Disc(sx, sy, L::kSwatchRadius + 1, n == chosen ? Rgb{0xff, 0xe9, 0xa8} : Rgb{0x1c, 0x13, 0x0a});
            cv.Disc(sx, sy, L::kSwatchRadius - 1, Netplay::SwatchColor(n));
            if (n == 0)
            {
                Text(cv, a, "O", sx, sy - 7, white, 0.6f);
            }
            marker(p.row == CreatorRow::Colors && p.cursor == n, sx - L::kSwatchRadius, sy - L::kSwatchRadius, 2 * L::kSwatchRadius + 1, 2 * L::kSwatchRadius + 1);
        }

        button(p.ready ? "BEREIT!" : "FERTIG", x, L::kReadyY, 160, p.ready);
        marker(p.row == CreatorRow::Ready, x - 80, L::kReadyY, 160, 30);
    }
}

// ---- Eingabe ----

struct Input
{
    Creator* creator = nullptr;
    SDL_FRect view = {}; // Bildschirm im Fenster, in Fensterkoordinaten
};
Input sInput;

void Navigate(Creator& c, SDL_GamepadButton button)
{
    switch (button)
    {
        case SDL_GAMEPAD_BUTTON_DPAD_UP:
            c.Up();
            break;
        case SDL_GAMEPAD_BUTTON_DPAD_DOWN:
            c.Down();
            break;
        case SDL_GAMEPAD_BUTTON_DPAD_LEFT:
            c.Left();
            break;
        case SDL_GAMEPAD_BUTTON_DPAD_RIGHT:
            c.Right();
            break;
        case SDL_GAMEPAD_BUTTON_SOUTH:
            c.Confirm();
            break;
        case SDL_GAMEPAD_BUTTON_START:
            c.ToggleReady();
            break;
        default:
            break;
    }
}

// Tastendruecke, Text, Maus und Gamepad gehoeren dem Bildschirm; alles andere (Loslassen, Fenster, Beenden)
// geht weiter an das Spiel, damit keine Taste haengen bleibt.
bool OnEvent(const SDL_Event& e)
{
    Creator& c = *sInput.creator;
    switch (e.type)
    {
        case SDL_EVENT_TEXT_INPUT:
            for (const char* s = e.text.text; *s; ++s)
            {
                c.Type(*s);
            }
            return true;

        case SDL_EVENT_KEY_DOWN:
            switch (e.key.scancode)
            {
                case SDL_SCANCODE_UP:
                    c.Up();
                    break;
                case SDL_SCANCODE_DOWN:
                    c.Down();
                    break;
                case SDL_SCANCODE_LEFT:
                    c.Left();
                    break;
                case SDL_SCANCODE_RIGHT:
                    c.Right();
                    break;
                case SDL_SCANCODE_RETURN:
                case SDL_SCANCODE_KP_ENTER:
                    if (!e.key.repeat)
                    {
                        c.Confirm();
                    }
                    break;
                case SDL_SCANCODE_BACKSPACE:
                    c.Backspace();
                    break;
                case SDL_SCANCODE_TAB:
                    c.SwitchPlayer();
                    break;
                default:
                    break;
            }
            return true;

        case SDL_EVENT_MOUSE_BUTTON_DOWN:
            if (e.button.button == SDL_BUTTON_LEFT && sInput.view.w > 0 && sInput.view.h > 0)
            {
                c.Click(static_cast<s32>((e.button.x - sInput.view.x) * 640 / sInput.view.w),
                        static_cast<s32>((e.button.y - sInput.view.y) * 480 / sInput.view.h));
            }
            return true;

        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            Navigate(c, static_cast<SDL_GamepadButton>(e.gbutton.button));
            return true;

        default:
            return false;
    }
}

// 4:3 mittig in ein Feld der Groesse w x h
SDL_FRect Fit(s32 w, s32 h)
{
    const float scale = std::min(w / 640.0f, h / 480.0f);
    return {(w - 640 * scale) / 2, (h - 480 * scale) / 2, 640 * scale, 480 * scale};
}

} // namespace

const Netplay::AbeProfile& CoopProfile(u32 slot)
{
    EnsureProfiles();
    return sProfiles.player[slot < 2 ? slot : 0];
}

void CoopSetPartnerProfile(const Netplay::AbeProfile& profile, bool ready)
{
    EnsureProfiles();
    sProfiles.player[1 - LocalSlot()] = profile;
    sProfiles.partnerReady = ready;
}

void CoopRunCreator()
{
    EnsureProfiles();
    const bool online = CoopNetplayActive();
    if (online && !CoopNetplayWantsCreator())
    {
        return;
    }
    if (GetGameAutoPlayer().IsRecording() || GetGameAutoPlayer().IsPlaying())
    {
        return;
    }

    SDL_Window* window = Sys_GetWindowHandle_48E930();
    SDL_Renderer* renderer = window ? SDL_GetRenderer(window) : nullptr;
    SDL_Texture* texture = renderer ? SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STREAMING, 640, 480) : nullptr;
    if (!texture)
    {
        LOG_WARNING("COOPCREATOR kein Bildschirm: " << SDL_GetError());
        return;
    }
    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

    const Assets assets = LoadAssets();
    Creator creator;
    creator.online = online;
    creator.local = static_cast<s32>(LocalSlot());
    creator.active = creator.local;
    for (s32 i = 0; i < 2; ++i)
    {
        creator.player[i].profile = sProfiles.player[i];
    }
    sProfiles.partnerReady = false;

    sInput.creator = &creator;
    gSysEventHook = &OnEvent;
    SDL_StartTextInput(window);

    Canvas canvas;
    s32 helloSince[2] = {-10000, -10000};
    s32 chantSince[2] = {};
    s32 chantSeen[2] = {-1, -1}; // laufender Effekt, -1 = keiner zu sehen
    u32 seen[2] = {0xFFFFFFFF, 0xFFFFFFFF};
    u32 frames = 0;
    const auto start = std::chrono::steady_clock::now();
    for (;;)
    {
        SYS_EventsPump_44FF90();

        const s32 ms = static_cast<s32>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count());
        if (online)
        {
            const Netplay::CreatorPlayer& mine = creator.player[creator.local];
            sProfiles.player[creator.local] = mine.profile;
            // etwa alle 250 ms senden: eine einzelne verlorene oder zu fruehe Meldung haelt niemanden fest
            CoopNetplayPollLobby();
            if (frames % 16 == 0)
            {
                CoopNetplayShareProfile(mine.profile, mine.ready);
            }
            Netplay::CreatorPlayer& other = creator.player[1 - creator.local];
            other.profile = sProfiles.player[1 - creator.local];
            other.ready = sProfiles.partnerReady;
        }
        for (s32 i = 0; i < 2; ++i)
        {
            const u32 colors = (creator.player[i].profile.figure * 256u + creator.player[i].profile.skin) * 256u + creator.player[i].profile.cloth;
            if (seen[i] != 0xFFFFFFFF && seen[i] != colors)
            {
                helloSince[i] = ms;
            }
            seen[i] = colors;
            const Netplay::CreatorPlayer& p = creator.player[i];
            const s32 chant = p.ready || p.tab == Netplay::CreatorTab::Chant ? p.profile.chant : -1;
            if (chant != chantSeen[i])
            {
                chantSince[i] = ms;
                chantSeen[i] = chant;
            }
        }

        DrawScreen(canvas, assets, creator, ms, helloSince, chantSince, !online || CoopNetplayConnected());

        s32 outW = 0, outH = 0, winW = 0, winH = 0;
        SDL_GetCurrentRenderOutputSize(renderer, &outW, &outH);
        SDL_GetWindowSize(window, &winW, &winH);
        sInput.view = Fit(winW, winH);
        const SDL_FRect dst = Fit(outW, outH);
        SDL_UpdateTexture(texture, nullptr, canvas.px.data(), 640 * sizeof(u32));
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_RenderTexture(renderer, texture, nullptr, &dst);
        SDL_RenderPresent(renderer);
        ++frames;

        const bool bothReady = creator.player[0].ready && creator.player[1].ready;
        if (bothReady || (online && CoopNetplayHostStarted()))
        {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10)); // kurz genug, um kein 66-ms-Bild zu verschlucken
    }

    // Letzten Stand noch einmal senden, damit der Mitspieler "beide fertig" sicher sieht.
    if (online)
    {
        const Netplay::CreatorPlayer& mine = creator.player[creator.local];
        CoopNetplayShareProfile(mine.profile, true);
        sProfiles.player[creator.local] = mine.profile;
        SaveProfile(static_cast<u32>(creator.local));
    }
    else
    {
        for (u32 i = 0; i < 2; ++i)
        {
            sProfiles.player[i] = creator.player[i].profile;
            SaveProfile(i);
        }
    }

    SDL_StopTextInput(window);
    gSysEventHook = nullptr;
    sInput.creator = nullptr;
    SDL_DestroyTexture(texture);
}

const std::vector<Netplay::Chant::Ghost>& CoopShrykullGhosts()
{
    static const std::vector<Netplay::Chant::Ghost> sGhosts = [] {
        std::vector<Netplay::Chant::Ghost> ghosts;
        for (const u32 table : {92004u, 92040u}) // Verwandlung, Umlauf (Shrykull.cpp)
        {
            const Anim anim = LoadAnim("SHRMORPH.BAN", AOResourceID::kShrmorphAOResID, table);
            for (const Frame& f : anim.frames)
            {
                Netplay::Chant::Ghost g{f.w, f.h, f.x, f.y, std::vector<u8>(f.pixels.size())};
                for (size_t i = 0; i < f.pixels.size(); ++i)
                {
                    const u16 c = anim.pal[f.pixels[i]];
                    const u32 light = Expand5(std::max({c & 31, (c >> 5) & 31, (c >> 10) & 31}));
                    g.light[i] = static_cast<u8>(c == 0 ? 0u : std::max(8u, light));
                }
                ghosts.push_back(std::move(g));
            }
        }
        if (ghosts.size() <= 7)
        {
            LOG_WARNING("COOPCHANT Shrykull-Bilder fehlen, Effekt ohne Geist");
            ghosts.clear();
        }
        return ghosts;
    }();
    return sGhosts;
}

void CoopApplyHeroColors(Abe& abe)
{
    const s32 slot = Coop().mPlayers.SlotOf(&abe);
    Animation& anim = abe.field_10_anim;
    const s16 depth = anim.field_90_pal_depth;
    if (slot < 0 || slot > 1 || !anim.field_20_ppBlock || !*anim.field_20_ppBlock || (depth != 16 && depth != 64 && depth != 256))
    {
        return;
    }
    const FrameInfoHeader* pInfo = anim.Get_FrameHeader_403A00(-1);
    if (!pInfo)
    {
        return;
    }
    const u8* block = *anim.field_20_ppBlock;
    const FrameHeader* pFrame = reinterpret_cast<const FrameHeader*>(block + pInfo->field_0_frame_header_offset);
    const u8* clut = block + pFrame->field_0_clut_offset;
    u32 count = 0;
    std::memcpy(&count, clut, sizeof(count));

    const Netplay::AbeProfile& p = CoopProfile(static_cast<u32>(slot));
    u16 pal[256] = {};
    for (u32 i = 0; i < count && i < static_cast<u32>(depth); ++i)
    {
        u16 entry = 0;
        std::memcpy(&entry, clut + 4 + 2 * i, sizeof(entry));
        pal[i] = Netplay::RecolorPsx(entry, p.skin, p.cloth);
    }
    IRenderer::GetRenderer()->PalSetData(IRenderer::PalRecord{anim.field_8C_pal_vram_xy.field_0_x, anim.field_8C_pal_vram_xy.field_2_y, depth}, reinterpret_cast<const u8*>(pal));
}

namespace {

s32 FigureOf(Abe& abe)
{
    const s32 slot = Coop().mPlayers.SlotOf(&abe);
    return slot < 0 || slot > 1 ? 0 : CoopProfile(static_cast<u32>(slot)).figure;
}

} // namespace

void CoopBeginHeroSkin(Abe& abe)
{
    if (FigureOf(abe) != 0)
    {
        // Markieren: nur wenn VRender das Polygon wirklich neu baut, hat es danach wieder einen Typ.
        abe.field_10_anim.field_2C_ot_data[gPsxDisplay_504C78.field_A_buffer_index].mBase.header.rgb_code.code_or_pad = 0;
    }
}

void CoopEndHeroSkin(Abe& abe)
{
    const s32 figure = FigureOf(abe);
    Animation& anim = abe.field_10_anim;
    Poly_FT4* pPoly = &anim.field_2C_ot_data[gPsxDisplay_504C78.field_A_buffer_index];
    if (figure == 0 || pPoly->mBase.header.rgb_code.code_or_pad == 0 || !anim.field_4_flags.Get(AnimFlags::eBit13_Is8Bit) || !anim.field_20_ppBlock || !*anim.field_20_ppBlock)
    {
        return;
    }

    const u32 resource = ResourceManager::Get_Header_455620(anim.field_20_ppBlock)->field_C_id;
    const s32 index = std::max<s32>(anim.field_92_current_frame, 0);
    s16 sourceW = 0;
    s16 sourceH = 0;
    anim.Get_Frame_Width_Height_403E80(&sourceW, &sourceH);
    const Netplay::SkinFrame* f = SkinOf(figure).Find(resource, static_cast<u32>(anim.field_18_frame_table_offset), index, sourceW, sourceH);
    if (!f)
    {
        static std::set<s32> sReported; // je Animation einmal; ohne Datei hat SkinOf schon gewarnt
        if (!SkinOf(figure).Empty() && sReported.insert(anim.field_18_frame_table_offset).second)
        {
            LOG_WARNING("COOPSKIN kein Bild: Ressource " << resource << " Tabelle " << anim.field_18_frame_table_offset << " Frame " << index);
        }
        return;
    }

    const PSX_RECT rect = {anim.field_84_vram_rect.x, anim.field_84_vram_rect.y, static_cast<s16>(f->Stride() / 2), f->h};
    if (rect.w > anim.field_84_vram_rect.w || rect.h > anim.field_84_vram_rect.h || static_cast<s32>(f->pal.size()) > anim.field_90_pal_depth)
    {
        return; // kein Platz (z. B. Notbehelf der Wiedergabe bei vollem Texturspeicher)
    }
    u16 pal[256] = {};
    std::copy(f->pal.begin(), f->pal.end(), pal);
    IRenderer& renderer = *IRenderer::GetRenderer();
    renderer.Upload(IRenderer::BitDepth::e8Bit, rect, f->pixels.data());
    renderer.PalSetData(IRenderer::PalRecord{anim.field_8C_pal_vram_xy.field_0_x, anim.field_8C_pal_vram_xy.field_2_y, anim.field_90_pal_depth}, reinterpret_cast<const u8*>(pal));

    // Das Polygon des Originals sitzt schon richtig; die Figur wird relativ zu seiner Ecke gesetzt.
    const double scale = FP_GetDouble(anim.field_14_scale);
    const auto scaled = [scale](s32 v) { return static_cast<s32>(std::lround(v * scale)); };
    const bool flip = anim.field_4_flags.Get(AnimFlags::eBit5_FlipX);
    const s32 w = std::max(1, scaled(f->w));
    const s32 h = std::max(1, scaled(f->h));
    const s32 left = flip ? X1(pPoly) - scaled(f->dx) - w + 1 : X0(pPoly) + scaled(f->dx);
    const s32 top = Y0(pPoly) + scaled(f->dy);
    const s16 x0 = static_cast<s16>(left);
    const s16 x1 = static_cast<s16>(left + w - 1);
    const s16 y0 = static_cast<s16>(top);
    const s16 y1 = static_cast<s16>(top + h - 1);
    SetXY0(pPoly, x0, y0);
    SetXY1(pPoly, x1, y0);
    SetXY2(pPoly, x0, y1);
    SetXY3(pPoly, x1, y1);

    const u8 uMin = static_cast<u8>((rect.x & 63) * 2);
    const u8 uMax = static_cast<u8>(uMin + f->w - 1);
    const u8 vMin = static_cast<u8>(rect.y);
    const u8 vMax = static_cast<u8>(vMin + f->h - 1);
    SetUV0(pPoly, flip ? uMax : uMin, vMin);
    SetUV1(pPoly, flip ? uMin : uMax, vMin);
    SetUV2(pPoly, flip ? uMax : uMin, vMax);
    SetUV3(pPoly, flip ? uMin : uMax, vMax);

    pScreenManager_4FF7C8->InvalidateRect_406E40(x0, y0, x1, y1, pScreenManager_4FF7C8->field_2E_idx);
}

} // namespace AO
