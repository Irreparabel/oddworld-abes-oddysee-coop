#pragma once

#include "../Types.hpp"
#include "AbeProfile.hpp"
#include "TravelPrompts.hpp"

// COOP: Faehigkeiten der Theme-Figuren: Tabelle, Dauer, Abkuehlzeit und Ladungen. Header-only, engine-frei und
// deterministisch (nur ganze Zahlen); die Wirkung im Spiel steht in AliveLibAO/CoopAbility.cpp.
namespace Netplay {

// Eigenes Bit im Lockstep-Pad, wie kCoopYes/kCoopNo: Taste F bzw. linker Stick gedrueckt (L3)
constexpr u32 kCoopAbility = 1u << 27;

enum class Ability : u8
{
    None,
    // Halloween
    Bat,
    Frog,
    Sprint,
    Ghost,
    Reaper,
    // Winter
    SnowPile,
    Gift,
    Nose,
    Stomp,
    Bridge,
    // Piraten
    Tentacle,
    Dive,
    Cannon,
    Parrot,
    Wave,
    // Cyber
    Hack,
    Plate,
    XRay,
    ExtraLife,
    Blade,
    // Aegypten
    Wake,
    Rope,
    Paws,
    Ball,
    Flash,
    // Weltraum
    Moon,
    Beam,
    Swap,
    Puddle,
    Rocket,
    Count
};

constexpr s32 kTicks = 30; // je Sekunde

struct AbilityInfo
{
    const char* name;  // Windows-1252, fuer die TTF-Anzeige im Spiel
    const char* what;  // kurz, Grossbuchstaben ohne Umlaute: Schrift des Erstellungsbildschirms
    s32 duration;      // Takte aktiv, 0 = wirkt sofort
    s32 cooldown;      // Takte danach
    s32 charges;       // je Abschnitt (Pfad), 0 = unbegrenzt
    bool passive;      // wirkt ohne Taste
};

inline const AbilityInfo& InfoOf(Ability a)
{
    constexpr s32 S = kTicks;
    static constexpr AbilityInfo k[static_cast<s32>(Ability::Count)] = {
        {"", "", 0, 0, 0, true},
        {"Fledermausflug", "FLIEGT 2 SEKUNDEN", 2 * S, 15 * S, 0, false},
        {"Froschtrank", "SLIG WIRD ZUM FROSCH", 0, 5 * S, 2, false},
        {"Wolfssprint", "SPRINTET UND SPRINGT WEIT", 3 * S, 8 * S, 0, false},
        {"Durchspuken", "GEHT DURCH EINE WAND", 0, 15 * S, 0, false},
        {"Aufschub", "HOLT TOTEN FREUND ZURUECK", 0, 5 * S, 1, false},
        {"Schneehaufen", "TARNT SICH IM STEHEN", 60 * S, 2 * S, 0, false},
        {"Geschenk", "LENKT EINEN SLIG AB", 0, 3 * S, 2, false},
        {"Rote Nase", "ZEIGT MINEN, LOCKT SLIGS", 10 * S, 5 * S, 0, false},
        {"Bodenstampfer", "WIRFT GEGNER UM", 0, 10 * S, 0, false},
        {"Eisbr\xFC"
         "cke",
         "BRUECKE FUER 6 SEKUNDEN", 6 * S, 8 * S, 0, false},
        {"Fangarm", "ZIEHT HEBEL, STEIN, FREUND", 0, 5 * S, 0, false},
        {"Abtauchen", "TAUCHT UNTER GEGNERN DURCH", 3 * S, 10 * S, 0, false},
        {"Mitspieler-Kanone", "SCHIESST HOCKENDEN FREUND", 0, 5 * S, 0, false},
        {"Nachplappern", "SCHICKT SLIGS WEG", 0, 12 * S, 0, false},
        {"Flutwelle", "SCHIEBT ALLES WEG", 0, 10 * S, 0, false},
        {"Fernzugriff", "OEFFNET TUEREN, STOPPT KUGELN", 5 * S, 10 * S, 0, false},
        {"Blechpanzer", "UEBERLEBT EINEN TREFFER", 0, 60 * S, 0, true},
        {"R\xF6ntgenblick", "ZEIGT NACHBARBILDSCHIRME", 3 * S, 10 * S, 0, false},
        {"Extraleben", "WEITER AN DERSELBEN STELLE", 0, 0, 1, true},
        {"Klingenschritt", "SATZ DURCH GEGNER", 0, 8 * S, 0, false},
        {"Totenwache", "ZEIGT TOEDLICHE STELLEN", 10 * S, 10 * S, 0, false},
        {"Bandagenseil", "ZIEHT FREUND HERAUF", 8 * S, 5 * S, 0, false},
        {"Samtpfoten", "LEISE UND OHNE STURZSCHADEN", 0, 0, 0, true},
        {"Kugelrollen", "KUGEL FAENGT SCHUESSE AB", 8 * S, 8 * S, 0, false},
        {"Sonnenblick", "BLENDET SLIGS 4 SEKUNDEN", 0, 15 * S, 0, false},
        {"Schwerelos", "SPRINGT HOCH, LANDET SANFT", 5 * S, 10 * S, 0, false},
        {"Traktorstrahl", "HEBT EINEN SLIG HOCH", 3 * S, 10 * S, 0, false},
        {"Platztausch", "TAUSCHT DEN PLATZ MIT FREUND", 0, 10 * S, 0, false},
        {"Klebepf\xFC"
         "tze",
         "GEGNER BLEIBEN KLEBEN", 0, 12 * S, 0, false},
        {"Raketenstart", "SCHIESST ABE EINE ETAGE HOCH", 0, 10 * S, 0, false},
    };
    return k[a < Ability::Count ? static_cast<s32>(a) : 0];
}

// Die erste Figur der fuenf ersten Themes hat keine Faehigkeit, die fuenf danach je eine; bei den neueren (kAbilityThemes) jede.
constexpr Ability AbilityOf(s32 figure)
{
    const s32 n = figure - kClassicFigures, own = figure - kFirstLookFigure;
    if (own >= 0 && own < kAbilityThemes * kPerLookTheme)
    {
        return static_cast<Ability>(kThemeCount * (kPerTheme - 1) + 1 + own);
    }
    return n < 0 || n >= kThemeCount * kPerTheme || n % kPerTheme == 0
             ? Ability::None
             : static_cast<Ability>(n / kPerTheme * (kPerTheme - 1) + n % kPerTheme);
}

// Uhr einer Faehigkeit
struct AbilityClock
{
    s32 active = 0;
    s32 cooldown = 0;
    s32 charges = 0;

    void NewSection(const AbilityInfo& info)
    {
        charges = info.charges;
    }

    bool Ready(const AbilityInfo& info) const
    {
        return active == 0 && cooldown == 0 && (info.charges == 0 || charges > 0);
    }

    void Start(const AbilityInfo& info)
    {
        active = info.duration;
        cooldown = info.duration == 0 ? info.cooldown : 0;
        if (info.charges > 0)
        {
            --charges;
        }
    }

    // vorzeitig oder regulaer zu Ende
    void Stop(const AbilityInfo& info)
    {
        active = 0;
        cooldown = info.cooldown;
    }

    // Ein Takt; true, wenn die Wirkung gerade ablaeuft
    bool Step(const AbilityInfo& info)
    {
        if (active > 0)
        {
            if (--active == 0)
            {
                Stop(info);
                return true;
            }
        }
        else if (cooldown > 0)
        {
            --cooldown;
        }
        return false;
    }
};

} // namespace Netplay
