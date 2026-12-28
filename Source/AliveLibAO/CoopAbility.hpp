#pragma once

#include <string>
#include <vector>

#include "../AliveLibCommon/Netplay/Abilities.hpp"
#include "FixedPoint.hpp"

namespace Netplay {
class StateHasher;
}

// COOP: Faehigkeiten der Theme-Figuren im Spiel. Nur im Coop-Build. Alles hier ist Simulation und laeuft auf beiden PCs
// gleich: Ausloeser ist ein Bit aus dem Lockstep-Pad, die Figuren beider Slots legt der Host mit StartSession fest.
// Keine Zeigerwerte, keine Gleitkommazahlen, keine Anzeige in die Entscheidungen.
namespace AO {

class Abe;
class BaseAliveGameObject;
class BaseGameObject;
class PathLine;

// Neues Spiel oder Spielstand: alles zurueck.
void CoopAbilityReset();
// Figuren fuer diese Sitzung (StartSession). Ohne Netzwerk zaehlt das Profil des Slots.
void CoopAbilitySetFigures(s32 figure0, s32 figure1);
void CoopAbilityClearFigures();

// Einmal je Frame am Anfang von Game_Loop_437630.
void CoopAbilityStep();

// Abe::vUpdate_41FDB0: bewegt die Faehigkeit diesen Helden gerade selbst? Dann faellt seine Bewegung in diesem Takt aus.
bool CoopAbilityMoves(Abe& hero);
// Abe.cpp: Bilder einer Bewegung zeigen, ohne sie auszufuehren.
void CoopAbeAnimation(Abe& hero, s16 motion);
// Abe::VTakeDamage_4214E0: true = Treffer verpufft.
bool CoopAbilityAbsorbs(Abe& hero, const BaseGameObject* pFrom);
// Abe::Motion_61_Respawn_42CD20 nach der Wahl des Orts: Extraleben und Aufschub setzen ihn an die letzte sichere Stelle.
void CoopAbilityRespawn(Abe& hero);

// Game_Loop_437630 vor dem Update: betaeubt, verzaubert oder abgelenkt; das Update faellt aus.
bool CoopAbilityHolds(BaseGameObject* pObj);
// Klammer um jedes Update: ein geblendeter Slig sieht niemanden (CoopAbilityHidden).
void CoopAbilityObserver(const BaseGameObject* pObj);
// Slig::IsInInvisibleZone_418870: ist pObj fuer den gerade laufenden Beobachter unsichtbar?
bool CoopAbilityHidden(const BaseGameObject* pObj);
// Event_Broadcast_417220: Samtpfoten machen beim Rennen keinen Laerm.
bool CoopAbilityMutes(s32 eventType, const BaseGameObject* pObj);

// Destruktor von BaseAliveGameObject bzw. neue Kollisionslinien: nichts Totes behalten.
void CoopAbilityForget(const BaseGameObject* pObj);
void CoopAbilityForgetLines();

void CoopAbilityHash(Netplay::StateHasher& hash);

// ---- Nur Anzeige ----

enum class AbilityMark : u8
{
    Bat,
    Frog,
    Sprint,
    Ghost,
    Soul,
    Snowman,
    Gift,
    Nose,
    Danger,
    Shock,
    Bridge,
    Arm,
    Fin,
    Shot,
    Stars,
    Voice,
    Wave,
    Code,
    Plate,
    Blade,
    Rope,
    Ball,
    Flash,
    Blind,
    Life,
    Moon,
    Beam,
    Swap,
    Puddle,
    Rocket
};

struct AbilityView
{
    AbilityMark mark;
    s32 x, y;   // Weltkoordinaten, Fusspunkt
    s32 x2, y2; // zweiter Punkt (Bruecke, Seil, Fangarm)
    s32 age;    // Takte seit Beginn
    s32 left;   // Takte bis zum Ende
    s32 dir;    // 1 rechts, -1 links
    bool half;  // hintere Ebene
};

// Was in diesem Bild zu zeichnen ist (Weltkoordinaten des aktiven Pfads).
std::vector<AbilityView> CoopAbilityViews();
// Statt des Objekts zeichnet die Anzeige etwas anderes (Fledermaus, Frosch, Schneemann, Flosse).
bool CoopAbilityHidesObject(const BaseGameObject* pObj);
// Zustand des lokalen Spielers fuer die Zeile unten links, leer ohne Faehigkeit.
std::string CoopAbilityStatus(u32 slot, bool& ready);

struct AbilityRadarDot
{
    s32 cellX, cellY; // Bildschirm relativ zum Helden: -1, 0, 1
    s32 x, y;         // 0..367, 0..239 in diesem Bildschirm
    s32 kind;         // 0 Slig, 1 Tier, 2 Mine, 3 Mudokon, 4 Abe
};
bool CoopAbilityRadar(std::vector<AbilityRadarDot>& dots);

} // namespace AO
