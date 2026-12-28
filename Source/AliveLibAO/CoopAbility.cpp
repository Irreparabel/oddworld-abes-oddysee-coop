#include "stdafx_ao.h"
#include "CoopAbility.hpp"
#include "Elum.hpp"
#include "Mudokon.hpp"
#include "Paramite.hpp"
#include "PlatformBase.hpp"
#include "Scrab.hpp"
#include "Slog.hpp"

#include <algorithm>

#include "../AliveLibAE/Input.hpp"
#include "../AliveLibCommon/Netplay/StateHash.hpp"
#include "Abe.hpp"
#include "Collisions.hpp"
#include "CoopCreator.hpp"
#include "CoopNetplay.hpp"
#include "CoopState.hpp"
#include "CoopTravel.hpp"
#include "Door.hpp"
#include "Events.hpp"
#include "Game.hpp"
#include "Grid.hpp"
#include "Input.hpp"
#include "Lever.hpp"
#include "Map.hpp"
#include "Sfx.hpp"
#include "Slig.hpp"
#include "SwitchStates.hpp"
#include "DDCheat.hpp"
#include "stdlib.hpp"

// windows.h macht aus diesen Namen Makros
#undef min
#undef max
#undef near
#undef far

namespace AO {

PSX_RECT* CCSTD Rect_Clear_40C920(PSX_RECT* pRect);

namespace {

using Netplay::Ability;
using Netplay::AbilityInfo;
using Netplay::InfoOf;

enum class Move : u8
{
    None,
    Bat,
    Sprint,
    Ghost,
    Dive,
    Dash,
    Stay,
    Pulled,
    Shot,
    Float,
    Rocket
};

struct HeroState
{
    Ability ability = Ability::None;
    Netplay::AbilityClock clock;
    s32 section = -1; // Level und Pfad, fuer Ladungen und die sichere Stelle
    s32 shield = 0;   // Takte unverwundbar

    Move move = Move::None;
    s32 age = 0;
    s32 ticks = 0;
    s32 dir = 1;
    bool air = false;
    FP fromX = {}, fromY = {}, toX = {}, toY = {};
    FP velY = {};

    struct Place
    {
        bool on = false;
        s32 x = 0, y = 0;
        FP scale = {};
        bool flip = false;
    };
    Place safe;  // hier stand er und hat es mindestens eine Sekunde ueberlebt
    Place maybe; // hier stand er zuletzt, noch nicht bewaehrt
    s32 maybeAge = 0;
    s32 deadFor = 0;
    bool revive = false;

    s32 ropeX = 0, ropeBottom = 0;
};

enum class Hex : u8 // was einem Gegner gerade passiert
{
    Stun,
    Frog,
    Lure,
    Push,
    Off,
    Blind,
    Lift,  // haengt im Traktorstrahl; dir = Slot, targetX = Bodenhoehe
    Stick  // klebt fest, denkt und schiesst aber weiter; targetX = Stelle
};

struct Affected
{
    BaseAliveGameObject* pObj;
    Hex hex;
    s32 left, age;
    s32 targetX, dir;
    bool animated; // lief die Animation vorher?
    bool arrived;
};

struct Present
{
    bool on = false, half = false, open = false;
    s32 x = 0, y = 0, left = 0, age = 0;
};

struct IceBridge
{
    PathLine* pLine = nullptr;
    s32 gapLeft = 0, gapRight = 0, y = 0;
    s32 left = 0, age = 0;
    bool half = false;
};

struct Puddle
{
    bool on = false, half = false;
    s32 x = 0, y = 0, left = 0, age = 0;
};

constexpr s32 kStickTicks = 5 * Netplay::kTicks;
constexpr s32 kFreeTicks = 3 * Netplay::kTicks; // danach kann er weglaufen, ehe er wieder klebt

struct Spark // einmalige Anzeige
{
    AbilityView view;
    s32 life;
};

HeroState sHeroes[kMaxCoopPlayers];
std::vector<Affected> sAffected; // Reihenfolge des Hinzufuegens, auf beiden PCs gleich
Present sPresents[kMaxCoopPlayers];
IceBridge sBridges[kMaxCoopPlayers];
Puddle sPuddles[kMaxCoopPlayers];
std::vector<Spark> sSparks;
s32 sFigures[kMaxCoopPlayers] = {-1, -1};
bool sLatch[kMaxCoopPlayers] = {};
u32 sLastFrame = 0;
s16 sLastRescued = 0;
bool sObserverBlind = false;

constexpr s32 kFloorSearch = 6;

s32 X(const BaseAnimatedWithPhysicsGameObject& o)
{
    return FP_GetExponent(o.field_A8_xpos);
}

s32 Y(const BaseAnimatedWithPhysicsGameObject& o)
{
    return FP_GetExponent(o.field_AC_ypos);
}

bool Half(const BaseAnimatedWithPhysicsGameObject& o)
{
    return o.field_BC_sprite_scale == FP_FromDouble(0.5);
}

// Strecke in voller Groesse -> Groesse dieses Objekts
s32 Scaled(const BaseAnimatedWithPhysicsGameObject& o, s32 v)
{
    return Half(o) ? v / 2 : v;
}

s32 DirOf(BaseAnimatedWithPhysicsGameObject& o)
{
    return o.field_10_anim.field_4_flags.Get(AnimFlags::eBit5_FlipX) ? -1 : 1;
}

void Face(BaseAnimatedWithPhysicsGameObject& o, s32 dir)
{
    o.field_10_anim.field_4_flags.Set(AnimFlags::eBit5_FlipX, dir < 0);
}

s32 Section()
{
    return static_cast<s32>(gMap_507BA8.field_0_current_level) * 1000 + gMap_507BA8.field_2_current_path;
}

bool SameScreen(const BaseAnimatedWithPhysicsGameObject& a, const BaseAnimatedWithPhysicsGameObject& b)
{
    return a.field_B0_path_number == b.field_B0_path_number && a.field_B2_lvl_number == b.field_B2_lvl_number && SameCameraCell(CoopCellOf(a), CoopCellOf(b));
}

// Sichtbarer Teil des Bildschirms, in dem o steht (Zelle 1024x480, Bild ab +256/+120, 368x240)
PSX_RECT ScreenOf(const BaseAnimatedWithPhysicsGameObject& o)
{
    const CameraCell cell = CoopCellOf(o);
    PSX_RECT r = {};
    r.x = static_cast<s16>(cell.mX * 1024 + 256);
    r.y = static_cast<s16>(cell.mY * 480 + 120);
    r.w = static_cast<s16>(r.x + 368);
    r.h = static_cast<s16>(r.y + 240);
    return r;
}

u32 FloorMask(bool half)
{
    return half ? 0x10u : 1u;
}

u32 WallMask(bool half)
{
    return half ? 0x60u : 6u;
}

u32 SolidMask(bool half)
{
    return half ? 0xF0u : 0xFu;
}

bool Ray(s32 x1, s32 y1, s32 x2, s32 y2, u32 mask, FP* pHitX = nullptr, FP* pHitY = nullptr, PathLine** ppHit = nullptr)
{
    PathLine* pLine = nullptr;
    FP hitX = {}, hitY = {};
    if (!sCollisions_DArray_504C6C
        || !sCollisions_DArray_504C6C->RayCast_40C410(FP_FromInteger(x1), FP_FromInteger(y1), FP_FromInteger(x2), FP_FromInteger(y2), &pLine, &hitX, &hitY, mask))
    {
        return false;
    }
    if (pHitX)
    {
        *pHitX = hitX;
    }
    if (pHitY)
    {
        *pHitY = hitY;
    }
    if (ppHit)
    {
        *ppHit = pLine;
    }
    return true;
}

bool WallBetween(const BaseAnimatedWithPhysicsGameObject& a, s32 x, s32 y)
{
    const s32 up = Scaled(a, 25);
    return Ray(X(a), Y(a) - up, x, y - up, WallMask(Half(a)));
}

// Boden bei x zwischen y - reach und y + reach
PathLine* FloorAt(s32 x, s32 y, s32 reach, bool half, FP* pY = nullptr)
{
    PathLine* pLine = nullptr;
    return Ray(x, y - reach, x, y + reach, FloorMask(half), nullptr, pY, &pLine) ? pLine : nullptr;
}

bool IsEnemy(const BaseGameObject& o)
{
    return o.field_4_typeId == Types::eSlig_88 || o.field_4_typeId == Types::eSlog_89 || o.field_4_typeId == Types::eScrab_77 || o.field_4_typeId == Types::eParamite_62;
}

bool IsMine(const BaseGameObject& o)
{
    return o.field_4_typeId == Types::eMine_57 || o.field_4_typeId == Types::eUXB_99 || o.field_4_typeId == Types::eTimedMine_8;
}

bool Alive(const BaseAliveGameObject& o)
{
    return !o.field_6_flags.Get(BaseGameObject::eDead_Bit3) && o.field_100_health > FP_FromInteger(0);
}

// Lebende Gegner auf dem Bildschirm des Helden, ohne besessene
template <typename F>
void ForEnemies(const Abe& hero, F f)
{
    for (s32 i = 0; i < gBaseAliveGameObjects_4FC8A0->Size(); i++)
    {
        BaseAliveGameObject* pObj = gBaseAliveGameObjects_4FC8A0->ItemAt(i);
        if (pObj && IsEnemy(*pObj) && Alive(*pObj) && pObj->field_10_anim.field_4_flags.Get(AnimFlags::eBit3_Render) && SameScreen(hero, *pObj)
            && pObj->field_BC_sprite_scale == hero.field_BC_sprite_scale && CoopRiderSlot(pObj) < 0)
        {
            f(*pObj);
        }
    }
}

bool Calm(BaseAliveGameObject& o)
{
    if (o.field_4_typeId != Types::eSlig_88 || !o.field_F4_pLine)
    {
        return false;
    }
    Slig& slig = static_cast<Slig&>(o);
    return slig.BrainIs(&Slig::Brain_Idle_46D6E0) || slig.BrainIs(&Slig::Brain_Walking_46DE90) || slig.BrainIs(&Slig::Brain_Turning_46DC70);
}

void AddSpark(AbilityMark mark, s32 x, s32 y, s32 life, s32 dir, bool half, s32 x2 = 0, s32 y2 = 0)
{
    sSparks.push_back({{mark, x, y, x2, y2, 0, life, dir, half}, life});
}

void AddSpark(AbilityMark mark, BaseAnimatedWithPhysicsGameObject& at, s32 life, s32 x2 = 0, s32 y2 = 0)
{
    AddSpark(mark, X(at), Y(at), life, DirOf(at), Half(at), x2, y2);
}

// ---- Gegner festhalten ----

Affected* FindAffected(const BaseGameObject* pObj)
{
    for (Affected& a : sAffected)
    {
        if (a.pObj == pObj)
        {
            return &a;
        }
    }
    return nullptr;
}

void SligMotion(BaseAliveGameObject& o, s16 motion)
{
    if (o.field_4_typeId == Types::eSlig_88)
    {
        Slig& slig = static_cast<Slig&>(o);
        slig.field_FC_current_motion = motion;
        slig.field_FE_next_motion = -1;
        slig.VUpdateAnimData_464D00();
    }
}

// Ohne die Laufbewegungen der Engine verschoben: am Lift oder an der Falltuer an- bzw. abmelden, wie es sie sonst tun.
void SyncLift(BaseAliveGameObject& o)
{
    const bool onLift = o.field_F4_pLine && (o.field_F4_pLine->field_8_type == eLineTypes::eUnknown_32 || o.field_F4_pLine->field_8_type == eLineTypes::eUnknown_36);
    if (o.field_F8_pLiftPoint)
    {
        o.field_F8_pLiftPoint->VRemove(&o);
        o.field_F8_pLiftPoint->field_C_refCount--;
        o.field_F8_pLiftPoint = nullptr;
    }
    if (onLift)
    {
        PSX_RECT r = {};
        o.VGetBoundingRect(&r, 1);
        o.VOnCollisionWith({r.x, static_cast<s16>(r.y + 5)}, {r.w, static_cast<s16>(r.h + 5)}, ObjListPlatforms_50766C, 1, (TCollisionCallBack) &BaseAliveGameObject::OnTrapDoorIntersection_401C10);
    }
}

void Release(const Affected& a)
{
    if (a.animated)
    {
        a.pObj->field_10_anim.field_4_flags.Set(AnimFlags::eBit2_Animate);
    }
    if (a.hex == Hex::Lift)
    {
        a.pObj->field_AC_ypos = FP_FromInteger(a.targetX);
    }
    if ((a.hex == Hex::Lure || a.hex == Hex::Push) && a.pObj->field_F4_pLine && Alive(*a.pObj))
    {
        a.pObj->field_B4_velx = FP_FromInteger(0);
        SligMotion(*a.pObj, eSligMotions::Motion_0_StandIdle_467640);
        if (a.pObj->field_4_typeId == Types::eSlig_88)
        {
            // Was sein Gehirn vorher wollte (umdrehen, schiessen), wartet auf eine Bewegung, die es nicht mehr gibt.
            static_cast<Slig*>(a.pObj)->PauseALittle_46DBD0();
        }
    }
}

void Drop(const BaseGameObject* pObj, bool release)
{
    for (size_t i = 0; i < sAffected.size(); ++i)
    {
        if (sAffected[i].pObj == pObj)
        {
            if (release)
            {
                Release(sAffected[i]);
            }
            sAffected.erase(sAffected.begin() + static_cast<std::ptrdiff_t>(i));
            return;
        }
    }
}

void Affect(BaseAliveGameObject& o, Hex hex, s32 ticks, s32 targetX = 0, s32 dir = 1)
{
    Drop(&o, true);
    Affected a = {&o, hex, ticks, 0, targetX, dir, o.field_10_anim.field_4_flags.Get(AnimFlags::eBit2_Animate), false};
    if (hex == Hex::Lure)
    {
        Face(o, targetX < X(o) ? -1 : 1);
        SligMotion(o, eSligMotions::Motion_2_Walking_469130);
    }
    else if (hex != Hex::Blind && hex != Hex::Stick)
    {
        o.field_10_anim.field_4_flags.Clear(AnimFlags::eBit2_Animate);
    }
    sAffected.push_back(a);
}

// Einen Gegner auf seiner Linie verschieben. false: Wand oder Ende der Linie; atEdge sagt, welches von beiden.
bool Slide(BaseAliveGameObject& o, FP dx, bool& atEdge)
{
    atEdge = false;
    const s32 ahead = X(o) + FP_GetExponent(dx) + (dx < FP_FromInteger(0) ? -Scaled(o, 14) : Scaled(o, 14));
    if (WallBetween(o, ahead, Y(o)))
    {
        return false;
    }
    FP x = o.field_A8_xpos, y = o.field_AC_ypos;
    PathLine* pLine = o.field_F4_pLine->MoveOnLine_40CA20(&x, &y, dx);
    if (!pLine || !(FloorMask(Half(o)) & (1u << (static_cast<u32>(pLine->field_8_type) & 31u))))
    {
        atEdge = true;
        return false;
    }
    const PSX_RECT screen = ScreenOf(o);
    if (FP_GetExponent(x) < screen.x + 8 || FP_GetExponent(x) > screen.w - 8)
    {
        return false;
    }
    o.field_A8_xpos = x;
    o.field_AC_ypos = y;
    if (o.field_F4_pLine != pLine)
    {
        o.field_F4_pLine = pLine;
        SyncLift(o);
    }
    return true;
}

void Drive(Affected& a)
{
    BaseAliveGameObject& o = *a.pObj;
    bool edge = false;
    if (a.hex == Hex::Lift)
    {
        // 10 Takte hoch, 10 vor dem Ende wieder herunter; laesst Abe los oder stirbt er, kommt er gleich herunter
        if (sHeroes[a.dir].move != Move::Stay)
        {
            a.left = std::min(a.left, 10);
        }
        const s32 k = std::max(0, std::min(10, std::min(a.age, a.left)));
        o.field_AC_ypos = FP_FromInteger(a.targetX - Scaled(o, 70) * k / 10);
        return;
    }
    if (a.hex == Hex::Lure && !a.arrived)
    {
        const s32 way = a.targetX - X(o);
        const FP step = o.field_BC_sprite_scale * FP_FromDouble(2.25);
        if ((way < 3 && way > -3) || !Slide(o, way < 0 ? -step : step, edge))
        {
            a.arrived = true;
            SligMotion(o, eSligMotions::Motion_0_StandIdle_467640);
        }
    }
    else if (a.hex == Hex::Push && a.age < 15)
    {
        const FP step = o.field_BC_sprite_scale * FP_FromInteger(6);
        if (!Slide(o, a.dir < 0 ? -step : step, edge) && edge && o.field_4_typeId == Types::eSlig_88)
        {
            // ueber die Kante: ab hier faellt er wie sonst auch
            o.field_10_anim.field_4_flags.Set(AnimFlags::eBit2_Animate);
            o.field_A8_xpos += a.dir < 0 ? -step * FP_FromInteger(2) : step * FP_FromInteger(2);
            o.field_E8_LastLineYPos = o.field_AC_ypos;
            o.field_F4_pLine = nullptr;
            SyncLift(o);
            o.field_B4_velx = FP_FromInteger(0);
            o.field_B8_vely = FP_FromInteger(0);
            SligMotion(o, eSligMotions::Motion_7_Falling_46A1A0);
        }
    }
}

// Klebt: seine eigenen Schritte vom letzten Takt zuruecknehmen
void HoldInPuddle(Affected& a)
{
    BaseAliveGameObject& o = *a.pObj;
    if (a.age > kStickTicks || !o.field_F4_pLine || o.field_F8_pLiftPoint || CoopRiderSlot(&o) >= 0)
    {
        a.age = std::max(a.age, kStickTicks + 1);
        return;
    }
    bool edge = false;
    Slide(o, FP_FromInteger(a.targetX) - o.field_A8_xpos, edge);
}

// ---- Bewegung des Helden ----

// Nur aus gewoehnlichen Bewegungen heraus; alles andere (Tuer, Brunnen, Hebel, Chant, Elum ...) laeuft zu Ende.
bool Plain(const Abe& hero)
{
    const s32 m = hero.field_FC_current_motion;
    return (m >= eAbeMotions::Motion_0_Idle_423520 && m <= eAbeMotions::Motion_14_Speak_42FCD0 && m != eAbeMotions::Motion_3_Fall_42E7F0)
        || (m >= eAbeMotions::Motion_19_CrouchIdle_4284C0 && m <= eAbeMotions::Motion_28_RunTurn_425CE0)
        || (m >= eAbeMotions::Motion_35_RunLoop_425060 && m <= eAbeMotions::Motion_55_RunTurnToWalk_425F70)
        || m == eAbeMotions::Motion_72_PushWall_4292A0 // drueckt gegen die Wand, durch die er spuken will
        || (m >= eAbeMotions::Motion_159_Idle_RubEyes_423360 && m <= eAbeMotions::Motion_161_Idle_Yawn_4233E0);
}

bool CanAct(const Abe& hero, u32 slot)
{
    return Alive(hero) && CoopControlled(slot) == static_cast<const BaseAliveGameObject*>(&hero) && CoopOnActivePath(hero)
        && hero.field_10_anim.field_4_flags.Get(AnimFlags::eBit3_Render) && hero.field_F4_pLine && !hero.field_198_pThrowable
        && !hero.field_188_pOrbWhirlWind && Plain(hero) && sHeroes[slot].move == Move::None;
}

s32 SlotOf(const Abe& hero)
{
    return Coop().mPlayers.SlotOf(const_cast<Abe*>(&hero));
}

void LeaveGround(Abe& hero)
{
    hero.VOnTrapDoorOpen(); // vom Lift loesen
    hero.field_F4_pLine = nullptr;
    hero.field_E8_LastLineYPos = hero.field_AC_ypos;
    hero.field_FC_current_motion = eAbeMotions::Motion_3_Fall_42E7F0;
    hero.field_FE_next_motion = eAbeMotions::Motion_0_Idle_423520;
}

void BeginMove(Abe& hero, HeroState& h, Move move, s32 ticks, bool air, s16 lookLike)
{
    h.move = move;
    h.age = 0;
    h.ticks = ticks;
    h.dir = DirOf(hero);
    h.air = air;
    h.velY = FP_FromInteger(0);
    h.fromX = hero.field_A8_xpos;
    h.fromY = hero.field_AC_ypos;
    hero.ToIdle_422D50();
    if (air)
    {
        LeaveGround(hero);
    }
    CoopAbeAnimation(hero, lookLike);
}

void EndMove(Abe& hero, HeroState& h)
{
    h.move = Move::None;
    if (!Alive(hero))
    {
        return;
    }
    hero.field_B4_velx = FP_FromInteger(0);
    hero.field_B8_vely = FP_FromInteger(0);
    hero.field_108_bMotionChanged = TRUE;
    if (hero.field_F4_pLine)
    {
        hero.ToIdle_422D50();
        hero.field_E8_LastLineYPos = hero.field_AC_ypos;
        // zurueck aufs Raster, auch ausserhalb des Kamerabilds (MapFollowMe tut es nur dort)
        const s32 x = X(hero), snapped = (x & ~0x3FF) + SnapToXGrid_41FAA0(hero.field_BC_sprite_scale, x & 0x3FF);
        if (!WallBetween(hero, snapped, Y(hero)))
        {
            hero.field_A8_xpos = FP_FromInteger(snapped);
        }
        SyncLift(hero);
        hero.MapFollowMe_401D30(TRUE);
    }
    else
    {
        LeaveGround(hero);
        hero.field_120_x_vel_slow_by = FP_FromDouble(0.3);
        hero.field_2A8_flags.Set(Flags_2A8::e2A8_Bit8_bLandSoft);
    }
}

bool Inside(const Abe& hero, FP x, FP y)
{
    const PSX_RECT r = ScreenOf(hero);
    return FP_GetExponent(x) > r.x + 10 && FP_GetExponent(x) < r.w - 10 && FP_GetExponent(y) > r.y + 20 && FP_GetExponent(y) < r.h;
}

// In der Luft; false bei Wand, Decke, Boden oder Bildrand
bool Fly(Abe& hero, FP dx, FP dy)
{
    const FP x = hero.field_A8_xpos + dx, y = hero.field_AC_ypos + dy;
    const s32 up = Scaled(hero, 30);
    const s32 body = dx < FP_FromInteger(0) ? -Scaled(hero, 12) : Scaled(hero, 12);
    if (dx != FP_FromInteger(0) && WallBetween(hero, FP_GetExponent(x) + body, FP_GetExponent(y)))
    {
        return false; // Abstand halten: am Ende rastet er noch aufs Raster ein
    }
    if (!Inside(hero, x, y) || Ray(X(hero), Y(hero), FP_GetExponent(x), FP_GetExponent(y), SolidMask(Half(hero)))
        || Ray(X(hero), Y(hero) - up, FP_GetExponent(x), FP_GetExponent(y) - up, SolidMask(Half(hero))))
    {
        return false;
    }
    hero.field_A8_xpos = x;
    hero.field_AC_ypos = y;
    return true;
}

// Am Boden; false bei Wand oder Bildrand. Endet die Linie: fallOff = true
bool Glide(Abe& hero, FP dx, bool& fallOff)
{
    fallOff = false;
    const s32 ahead = X(hero) + FP_GetExponent(dx) + (dx < FP_FromInteger(0) ? -Scaled(hero, 12) : Scaled(hero, 12));
    if (WallBetween(hero, ahead, Y(hero)))
    {
        return false;
    }
    FP x = hero.field_A8_xpos, y = hero.field_AC_ypos;
    PathLine* pLine = hero.field_F4_pLine->MoveOnLine_40CA20(&x, &y, dx);
    if (!pLine || !(FloorMask(Half(hero)) & (1u << (static_cast<u32>(pLine->field_8_type) & 31u))))
    {
        fallOff = true;
        return false;
    }
    if (!Inside(hero, x, y - FP_FromInteger(1)))
    {
        return false;
    }
    hero.field_A8_xpos = x;
    hero.field_AC_ypos = y;
    hero.field_F4_pLine = pLine;
    return true;
}

// Flugbahn mit Schwerkraft; true, solange sie dauert. Landet auf Boden, prallt an Waenden ab.
bool Arc(Abe& hero, HeroState& h, FP velX, FP gravity)
{
    const FP x = hero.field_A8_xpos + velX, y = hero.field_AC_ypos + h.velY;
    h.velY = std::min(h.velY + gravity, hero.field_BC_sprite_scale * FP_FromInteger(18));
    PathLine* pLine = nullptr;
    FP hitX = {}, hitY = {};
    if (y >= hero.field_AC_ypos && Ray(X(hero), Y(hero) - 1, FP_GetExponent(x), FP_GetExponent(y) + 1, FloorMask(Half(hero)), &hitX, &hitY, &pLine))
    {
        hero.field_A8_xpos = hitX;
        hero.field_AC_ypos = FP_NoFractional(hitY);
        hero.field_F4_pLine = pLine;
        return false;
    }
    if (!Fly(hero, velX, y - hero.field_AC_ypos) && !Fly(hero, FP_FromInteger(0), y - hero.field_AC_ypos))
    {
        return false;
    }
    return true;
}

s32 PadIndex(u32 slot)
{
    return static_cast<s32>(Coop().mPlayers.PadIndexAt(slot));
}

bool Pressed(u32 slot, u32 command)
{
    return Input().IsAnyPressed(PadIndex(slot) == 0 ? InputObject::PadIndex::First : InputObject::PadIndex::Second, command);
}

bool NewlyPressed(u32 slot, u32 command)
{
    return Input().IsAnyHeld(PadIndex(slot) == 0 ? InputObject::PadIndex::First : InputObject::PadIndex::Second, command);
}

s32 SteerX(u32 slot)
{
    return Pressed(slot, sInputKey_Right_4C6590) ? 1 : (Pressed(slot, sInputKey_Left_4C6594) ? -1 : 0);
}

void DashHits(Abe& hero, FP before)
{
    const s32 a = std::min<s32>(FP_GetExponent(before), X(hero)) - Scaled(hero, 6), b = std::max<s32>(FP_GetExponent(before), X(hero)) + Scaled(hero, 6);
    const s32 dir = DirOf(hero);
    ForEnemies(hero, [&](BaseAliveGameObject& o) {
        const Affected* pOld = FindAffected(&o);
        if (X(o) < a || X(o) > b || std::abs(Y(o) - Y(hero)) > Scaled(hero, 30) || (pOld && pOld->hex == Hex::Stun))
        {
            return;
        }
        AddSpark(AbilityMark::Blade, o, 16);
        // Von hinten faellt ein Slig um, wer Abe kommen sieht, taumelt nur.
        if (o.field_4_typeId == Types::eSlig_88 && DirOf(o) == dir)
        {
            Drop(&o, true);
            o.VTakeDamage(&hero);
        }
        else
        {
            Affect(o, Hex::Stun, 75);
        }
    });
}

void MoveHero(Abe& hero, HeroState& h, u32 slot)
{
    const FP scale = hero.field_BC_sprite_scale;
    const FP zero = FP_FromInteger(0);
    bool fall = false;
    switch (h.move)
    {
        case Move::Bat:
        {
            const s32 dir = SteerX(slot);
            if (dir != 0)
            {
                Face(hero, dir);
                Fly(hero, scale * FP_FromInteger(4 * dir), zero);
            }
            const s32 lift = h.age < 6 || Pressed(slot, sInputKey_Up_4C6598) ? -3 : (Pressed(slot, sInputKey_Down_4C659C) ? 3 : 0);
            Fly(hero, zero, scale * FP_FromInteger(lift));
            if (h.age % 12 == 0)
            {
                SFX_Play_43AD70(SoundEffect::Bat1_41, 40, &hero);
            }
            break;
        }

        case Move::Sprint:
        {
            const s32 dir = SteerX(slot);
            if (dir != 0 && !h.air)
            {
                h.dir = dir;
                Face(hero, dir);
            }
            const FP step = scale * FP_FromInteger(8 * h.dir);
            if (h.air)
            {
                if (!Arc(hero, h, step, scale * FP_FromDouble(1.2)))
                {
                    if (!hero.field_F4_pLine)
                    {
                        EndMove(hero, h);
                        return;
                    }
                    h.air = false;
                    h.velY = FP_FromInteger(0);
                }
            }
            else if (Pressed(slot, sInputKey_Hop_4C65A0 | sInputKey_Up_4C6598))
            {
                h.air = true;
                h.velY = scale * FP_FromInteger(-10);
                hero.field_F4_pLine = nullptr;
                SyncLift(hero);
                hero.field_AC_ypos -= FP_FromInteger(4); // sonst trifft der erste Schritt den eigenen Boden
            }
            else if (!Glide(hero, step, fall))
            {
                if (!fall)
                {
                    EndMove(hero, h);
                    return;
                }
                h.air = true;
                h.velY = FP_FromInteger(0);
                hero.field_F4_pLine = nullptr;
                SyncLift(hero);
            }
            if (h.age % 10 == 0)
            {
                Event_Broadcast_417220(kEventNoise_0, &hero);
                Event_Broadcast_417220(kEventSuspiciousNoise_10, &hero);
                SFX_Play_43AD70(SoundEffect::AbeGenericMovement_37, 60, &hero);
            }
            break;
        }

        case Move::Dive:
        {
            const s32 dir = SteerX(slot);
            if (dir != 0)
            {
                Face(hero, dir);
                Glide(hero, scale * FP_FromInteger(5 * dir), fall);
            }
            break;
        }

        case Move::Dash:
        {
            const FP before = hero.field_A8_xpos;
            const bool moved = Glide(hero, scale * FP_FromInteger(14 * h.dir), fall);
            DashHits(hero, before);
            if (!moved)
            {
                h.age = h.ticks;
            }
            break;
        }

        case Move::Ghost:
        case Move::Pulled:
        {
            const FP part = FP_FromInteger(h.age + 1) / FP_FromInteger(h.ticks);
            hero.field_A8_xpos = h.fromX + (h.toX - h.fromX) * part;
            hero.field_AC_ypos = h.fromY + (h.toY - h.fromY) * part;
            break;
        }

        case Move::Float: // Mondsprung
        {
            const s32 dir = SteerX(slot);
            if (dir != 0)
            {
                Face(hero, dir);
            }
            if (!Arc(hero, h, scale * FP_FromInteger(4 * dir), scale * FP_FromDouble(0.45)))
            {
                if (hero.field_F4_pLine || h.velY >= FP_FromInteger(0))
                {
                    h.age = h.ticks;
                }
                else
                {
                    h.velY = FP_FromInteger(0); // Kopf angestossen: ab jetzt sinken
                }
            }
            break;
        }

        case Move::Rocket:
        {
            constexpr s32 kFuse = 12; // erst zuenden, dann hoch
            if (h.age < kFuse)
            {
                break;
            }
            const FP part = FP_FromInteger(h.age + 1 - kFuse) / FP_FromInteger(h.ticks - kFuse);
            hero.field_AC_ypos = h.fromY + (h.toY - h.fromY) * part * part;
            break;
        }

        case Move::Shot:
            if (!Arc(hero, h, scale * FP_FromInteger(7 * h.dir), scale * FP_FromDouble(0.9)))
            {
                h.age = h.ticks;
            }
            break;

        default:
            break; // Stay
    }

    if (++h.age >= h.ticks)
    {
        const Move done = h.move;
        if (done == Move::Ghost || done == Move::Pulled || done == Move::Rocket)
        {
            hero.field_A8_xpos = h.toX;
            hero.field_AC_ypos = h.toY;
            FP floorY = {};
            if (PathLine* pLine = FloorAt(X(hero), Y(hero), Scaled(hero, 12), Half(hero), &floorY))
            {
                hero.field_AC_ypos = FP_NoFractional(floorY);
                hero.field_F4_pLine = pLine;
            }
        }
        EndMove(hero, h);
    }
}

// ---- Wirkungen ----

void Detonate(Abe& hero, HeroState& h, s32 x, s32 range)
{
    std::vector<BaseAliveGameObject*> mines; // erst sammeln: die Explosion legt Objekte an
    for (s32 i = 0; i < gBaseAliveGameObjects_4FC8A0->Size(); i++)
    {
        BaseAliveGameObject* pObj = gBaseAliveGameObjects_4FC8A0->ItemAt(i);
        if (pObj && IsMine(*pObj) && !pObj->field_6_flags.Get(BaseGameObject::eDead_Bit3) && SameScreen(hero, *pObj)
            && std::abs(X(*pObj) - x) < range && std::abs(Y(*pObj) - Y(hero)) < Scaled(hero, 30))
        {
            mines.push_back(pObj);
        }
    }
    for (BaseAliveGameObject* pMine : mines)
    {
        h.shield = std::max(h.shield, 30);
        if (pMine->field_4_typeId == Types::eMine_57)
        {
            pMine->VTakeDamage(&hero);
        }
        else
        {
            pMine->VOnThrowableHit(&hero);
        }
    }
}

bool MineAhead(const Abe& hero, s32 x, s32 range)
{
    for (s32 i = 0; i < gBaseAliveGameObjects_4FC8A0->Size(); i++)
    {
        const BaseAliveGameObject* pObj = gBaseAliveGameObjects_4FC8A0->ItemAt(i);
        if (pObj && IsMine(*pObj) && !pObj->field_6_flags.Get(BaseGameObject::eDead_Bit3) && SameScreen(hero, *pObj)
            && std::abs(X(*pObj) - x) < range && std::abs(Y(*pObj) - Y(hero)) < Scaled(hero, 30))
        {
            return true;
        }
    }
    return false;
}

// Naechster Gegner vor Abe mit freier Sicht
BaseAliveGameObject* EnemyAhead(Abe& hero, s32 range, Types type)
{
    BaseAliveGameObject* pBest = nullptr;
    s32 best = range;
    const s32 dir = DirOf(hero);
    ForEnemies(hero, [&](BaseAliveGameObject& o) {
        const s32 d = (X(o) - X(hero)) * dir;
        if (o.field_4_typeId == type && d > 0 && d < best && std::abs(Y(o) - Y(hero)) < Scaled(hero, 45) && !WallBetween(hero, X(o), Y(o)))
        {
            pBest = &o;
            best = d;
        }
    });
    return pBest;
}

bool StartGhost(Abe& hero, HeroState& h)
{
    // hinter der naechsten Wand vor Abe den ersten freien Platz mit Boden suchen
    const s32 dir = DirOf(hero), step = Scaled(hero, 25);
    bool crossed = false;
    for (s32 n = 1; n <= 7; ++n)
    {
        const s32 x = X(hero) + dir * step * n;
        crossed = crossed || WallBetween(hero, x, Y(hero));
        FP floorY = {};
        if (!crossed || !Inside(hero, FP_FromInteger(x), hero.field_AC_ypos - FP_FromInteger(1)) || !FloorAt(x, Y(hero), Scaled(hero, 20), Half(hero), &floorY))
        {
            continue;
        }
        // Platz fuer Abes Breite, nicht mitten in der Mauer
        const s32 up = FP_GetExponent(floorY) - Scaled(hero, 25), body = Scaled(hero, 11);
        if (Ray(x - body, up, x + body, up, WallMask(Half(hero))))
        {
            continue;
        }
        BeginMove(hero, h, Move::Ghost, 24, true, eAbeMotions::Motion_42_SneakLoop_424BB0);
        h.toX = FP_FromInteger(x);
        h.toY = FP_NoFractional(floorY);
        h.shield = 26;
        return true;
    }
    return false;
}

bool StartRocket(Abe& hero, HeroState& h)
{
    // naechster Boden ueber Abe, auf dem er stehen kann; dazwischen darf eine Decke sein
    const PSX_RECT screen = ScreenOf(hero);
    s32 from = Y(hero) - Scaled(hero, 40);
    for (s32 n = 0; n < 4 && from > screen.y + 20; ++n)
    {
        FP floorY = {};
        if (!Ray(X(hero), from, X(hero), screen.y + 20, FloorMask(Half(hero)), nullptr, &floorY))
        {
            return false;
        }
        const s32 y = FP_GetExponent(floorY), body = Scaled(hero, 11), up = y - Scaled(hero, 25);
        if (Inside(hero, hero.field_A8_xpos, FP_FromInteger(y - 1)) && !Ray(X(hero), y - 2, X(hero), y - Scaled(hero, 48), SolidMask(Half(hero)))
            && !Ray(X(hero) - body, up, X(hero) + body, up, WallMask(Half(hero))))
        {
            BeginMove(hero, h, Move::Rocket, 30, true, eAbeMotions::Motion_3_Fall_42E7F0);
            h.toX = hero.field_A8_xpos;
            h.toY = FP_FromInteger(y);
            h.shield = 34;
            return true;
        }
        from = y - 4;
    }
    return false;
}

// Beide Helden tauschen Stelle, Linie und Blick
void SwapPlaces(Abe& a, Abe& b)
{
    AddSpark(AbilityMark::Swap, a, 24);
    AddSpark(AbilityMark::Swap, b, 24);
    a.ToIdle_422D50();
    b.ToIdle_422D50();
    std::swap(a.field_A8_xpos, b.field_A8_xpos);
    std::swap(a.field_AC_ypos, b.field_AC_ypos);
    std::swap(a.field_F4_pLine, b.field_F4_pLine);
    for (Abe* p : {&a, &b})
    {
        p->field_B4_velx = FP_FromInteger(0);
        p->field_B8_vely = FP_FromInteger(0);
        p->field_E8_LastLineYPos = p->field_AC_ypos;
        p->field_108_bMotionChanged = TRUE;
        p->MapFollowMe_401D30(TRUE);
    }
}

bool StartBridge(const Abe& hero, IceBridge& bridge, s32 dir, s32 ticks)
{
    if (bridge.pLine || !sCollisions_DArray_504C6C)
    {
        return false;
    }
    const bool half = Half(hero);
    const PSX_RECT screen = ScreenOf(hero);
    const s32 y = Y(hero);
    const auto inside = [&](s32 x) { return x > screen.x && x < screen.w; };
    s32 edge = X(hero);
    s32 n = 0;
    for (; n < 9 && FloorAt(edge, y, kFloorSearch, half); ++n)
    {
        edge += dir * 8;
    }
    if (n == 0 || n == 9 || !inside(edge))
    {
        return false; // keine Kante vor Abe
    }
    const s32 longest = half ? 130 : 260;
    s32 far = edge;
    bool landed = false;
    while (std::abs(far - edge) < longest && inside(far + dir * 8) && !Ray(far, y - 3, far + dir * 8, y - 3, WallMask(half)))
    {
        far += dir * 8;
        if (FloorAt(far, y, kFloorSearch, half))
        {
            landed = true;
            break;
        }
    }
    if (std::abs(far - edge) < 16)
    {
        return false;
    }
    // Nur in einen freien Platz: Add_Dynamic_Collision_Line ueberschreibt sonst den letzten.
    bool space = false;
    const Collisions& all = *sCollisions_DArray_504C6C;
    for (s32 i = all.field_8_item_count; i < all.field_C_max_count; ++i)
    {
        const PSX_RECT& r = all.field_0_pArray[i].field_0_rect;
        space = space || (!r.x && !r.y && !r.w && !r.h);
    }
    if (!space)
    {
        return false;
    }
    const s32 near24 = edge - dir * 24, far24 = landed ? far + dir * 24 : far;
    bridge = {};
    bridge.pLine = sCollisions_DArray_504C6C->Add_Dynamic_Collision_Line_40C8A0(static_cast<s16>(std::min(near24, far24)), static_cast<s16>(y), static_cast<s16>(std::max(near24, far24)), static_cast<s16>(y),
                                                                                half ? eLineTypes::eBackgroundFloor_4 : eLineTypes::eFloor_0);
    bridge.gapLeft = std::min(edge, far);
    bridge.gapRight = std::max(edge, far);
    bridge.y = y;
    bridge.left = ticks;
    bridge.half = half;
    return true;
}

// Die Bruecke ist weg: jeder faellt auf seine Art. Tote bleiben in ihrer Sterbebewegung, sonst kaeme niemand zurueck.
void FallFromBridge(BaseAliveGameObject& o)
{
    o.field_F4_pLine = nullptr;
    o.field_E8_LastLineYPos = o.field_AC_ypos;
    if (!Alive(o))
    {
        return;
    }
    if (CoopIsHero(&o))
    {
        Abe& hero = static_cast<Abe&>(o);
        const s32 slot = SlotOf(hero);
        const BaseGameObject* pControlled = slot >= 0 ? CoopControlled(static_cast<u32>(slot)) : nullptr;
        if (pControlled && pControlled->field_4_typeId == Types::eElum_26)
        {
            return; // sitzt auf dem Elum und faellt mit ihm
        }
        if (slot >= 0 && sHeroes[slot].move != Move::None)
        {
            EndMove(hero, sHeroes[slot]);
        }
        else
        {
            hero.VSetMotion(eAbeMotions::Motion_93_WalkOffEdge_429840);
        }
        return;
    }
    Drop(&o, true);
    switch (o.field_4_typeId)
    {
        case Types::eSlig_88:
            o.VSetMotion(eSligMotions::Motion_39_OutToFall_46A9E0);
            break;
        case Types::eSlog_89:
            o.VSetMotion(eSlogMotions::Motion_4_Fall_4750C0);
            break;
        case Types::eScrab_77:
            o.VSetMotion(eScrabMotions::Motion_15_ToFall_45F180);
            break;
        case Types::eParamite_62:
            o.VSetMotion(eParamiteMotions::Motion_12_Falling_44C960);
            break;
        case Types::eElum_26:
            o.VSetMotion(eElumMotions::Motion_23_WalkOffEdge_415E90);
            break;
        case Types::eMudokon_75:
            o.VSetMotion(eMudMotions::Motion_49_WalkOffEdge_43E800);
            break;
        default:
            break;
    }
}

// Wer an den Enden auf die Bruecke bzw. von ihr herunter laeuft, wechselt die Linie; schmilzt sie, faellt er.
void StepBridge(IceBridge& bridge)
{
    if (!bridge.pLine)
    {
        return;
    }
    ++bridge.age;
    const bool melting = --bridge.left <= 0;
    for (s32 i = 0; i < gBaseAliveGameObjects_4FC8A0->Size(); i++)
    {
        BaseAliveGameObject* pObj = gBaseAliveGameObjects_4FC8A0->ItemAt(i);
        if (!pObj || !pObj->field_F4_pLine || pObj->field_F8_pLiftPoint || Half(*pObj) != bridge.half)
        {
            continue;
        }
        const s32 x = X(*pObj);
        const bool above = x > bridge.gapLeft - 10 && x < bridge.gapRight + 10;
        if (pObj->field_F4_pLine == bridge.pLine)
        {
            if (!above)
            {
                PathLine* pFloor = nullptr;
                const Collisions& all = *sCollisions_DArray_504C6C;
                for (s32 k = 0; k < all.field_8_item_count && !pFloor; ++k) // nur feste Linien
                {
                    PathLine& line = all.field_0_pArray[k];
                    if (line.field_8_type == bridge.pLine->field_8_type && x >= std::min(line.field_0_rect.x, line.field_0_rect.w) && x <= std::max(line.field_0_rect.x, line.field_0_rect.w)
                        && std::abs(line.field_0_rect.y - bridge.y) <= kFloorSearch + 2)
                    {
                        pFloor = &line;
                    }
                }
                if (pFloor)
                {
                    pObj->field_F4_pLine = pFloor;
                    continue;
                }
            }
            if (melting)
            {
                FallFromBridge(*pObj);
            }
        }
        else if (above && x > bridge.gapLeft - 6 && x < bridge.gapRight + 6 && std::abs(Y(*pObj) - bridge.y) <= 3)
        {
            pObj->field_F4_pLine = bridge.pLine;
        }
    }
    if (melting)
    {
        Rect_Clear_40C920(&bridge.pLine->field_0_rect);
        bridge = {};
    }
}

void ShiftItem(BaseAliveGameObject& item, s32 dx)
{
    const FP by = FP_FromInteger(dx);
    item.field_A8_xpos += by;
    item.field_D4_collection_rect.x += by;
    item.field_D4_collection_rect.w += by;
}

bool IsItem(const BaseGameObject& o)
{
    return o.field_4_typeId == Types::eRock_70 || o.field_4_typeId == Types::eGrenade_40 || o.field_4_typeId == Types::eMeat_54;
}

bool StartTentacle(Abe& hero, Abe* pPartner, HeroState* pOther, u32 otherSlot)
{
    const s32 dir = DirOf(hero), range = Scaled(hero, 220);
    s32 best = range;
    Lever* pLever = nullptr;
    BaseAliveGameObject* pItem = nullptr;
    for (s32 i = 0; i < gBaseGameObject_list_9F2DF0->Size(); i++)
    {
        BaseGameObject* pObj = gBaseGameObject_list_9F2DF0->ItemAt(i);
        const bool lever = pObj && pObj->field_4_typeId == Types::eLever_97;
        const bool item = pObj && IsItem(*pObj) && pObj->field_6_flags.Get(BaseGameObject::eInteractive_Bit8);
        if ((!lever && !item) || pObj->field_6_flags.Get(BaseGameObject::eDead_Bit3))
        {
            continue;
        }
        auto& at = *static_cast<BaseAnimatedWithPhysicsGameObject*>(pObj);
        const s32 d = (X(at) - X(hero)) * dir;
        if (d < Scaled(hero, 25) || d >= best || std::abs(Y(at) - Y(hero)) > Scaled(hero, lever ? 60 : 12) || !SameScreen(hero, at) || WallBetween(hero, X(at), Y(hero))
            || (lever && static_cast<Lever*>(pObj)->field_E8_state != LeverState::eWaiting_0))
        {
            continue;
        }
        best = d;
        pLever = lever ? static_cast<Lever*>(pObj) : nullptr;
        pItem = item ? static_cast<BaseAliveGameObject*>(pObj) : nullptr;
    }
    const s32 partnerWay = pPartner ? (X(*pPartner) - X(hero)) * dir : 0;
    if (pPartner && Half(*pPartner) == Half(hero) && CanAct(*pPartner, otherSlot) && SameScreen(hero, *pPartner) && partnerWay > Scaled(hero, 35) && partnerWay < best
        && std::abs(Y(*pPartner) - Y(hero)) < Scaled(hero, 90) && !WallBetween(hero, X(*pPartner), Y(*pPartner)))
    {
        AddSpark(AbilityMark::Arm, hero, 20, X(*pPartner), Y(*pPartner) - Scaled(hero, 20));
        BeginMove(*pPartner, *pOther, Move::Pulled, 18, true, eAbeMotions::Motion_3_Fall_42E7F0);
        const s32 beside = X(hero) + dir * Scaled(hero, 25);
        const bool floor = FloorAt(beside, Y(hero), Scaled(hero, 12), Half(hero)) && !WallBetween(hero, beside + dir * Scaled(hero, 11), Y(hero));
        pOther->toX = floor ? FP_FromInteger(beside) : hero.field_A8_xpos; // vor ihm eine Luecke: direkt zu ihm
        pOther->toY = hero.field_AC_ypos - FP_FromInteger(2);
        pOther->shield = 20;
        return true;
    }
    if (pLever)
    {
        AddSpark(AbilityMark::Arm, hero, 20, X(*pLever), Y(*pLever) - Scaled(hero, 20));
        pLever->VPull(dir > 0 ? 1 : 0);
        return true;
    }
    if (pItem)
    {
        AddSpark(AbilityMark::Arm, hero, 20, X(*pItem), Y(*pItem));
        ShiftItem(*pItem, X(hero) + dir * Scaled(hero, 20) - X(*pItem));
        return true;
    }
    return false;
}

void StartWave(Abe& hero, Abe* pPartner, HeroState* pOther, u32 otherSlot)
{
    const s32 dir = DirOf(hero), range = Scaled(hero, 230), level = Scaled(hero, 45);
    const auto reached = [&](BaseAnimatedWithPhysicsGameObject& o) {
        const s32 d = (X(o) - X(hero)) * dir;
        return d > 0 && d < range && std::abs(Y(o) - Y(hero)) < level && SameScreen(hero, o) && !WallBetween(hero, X(o), Y(o));
    };
    ForEnemies(hero, [&](BaseAliveGameObject& o) {
        if (o.field_F4_pLine && reached(o))
        {
            Affect(o, Hex::Push, 45, 0, dir);
        }
    });
    for (s32 i = 0; i < gBaseAliveGameObjects_4FC8A0->Size(); i++)
    {
        BaseAliveGameObject* pObj = gBaseAliveGameObjects_4FC8A0->ItemAt(i);
        if (!pObj || !IsItem(*pObj) || !reached(*pObj))
        {
            continue;
        }
        if (!pObj->field_6_flags.Get(BaseGameObject::eInteractive_Bit8))
        {
            pObj->field_B4_velx = FP_FromInteger(dir * 5); // fliegt oder rollt noch
        }
        else if (const s32 x = X(*pObj) + dir * Scaled(hero, 50); !WallBetween(*pObj, x, Y(*pObj)) && FloorAt(x, Y(*pObj), 8, Half(hero)))
        {
            ShiftItem(*pObj, x - X(*pObj));
        }
    }
    if (pPartner && CanAct(*pPartner, otherSlot) && reached(*pPartner))
    {
        const s32 x = X(*pPartner) + dir * Scaled(hero, 75);
        if (!WallBetween(*pPartner, x + dir * 12, Y(*pPartner)) && Inside(*pPartner, FP_FromInteger(x), pPartner->field_AC_ypos - FP_FromInteger(1)))
        {
            BeginMove(*pPartner, *pOther, Move::Pulled, 14, true, eAbeMotions::Motion_3_Fall_42E7F0);
            pOther->toX = FP_FromInteger(x);
            pOther->toY = pPartner->field_AC_ypos - FP_FromInteger(2);
        }
    }
}

void FinishHack(const Abe& hero)
{
    for (s32 i = 0; i < gBaseGameObject_list_9F2DF0->Size(); i++)
    {
        BaseGameObject* pObj = gBaseGameObject_list_9F2DF0->ItemAt(i);
        if (!pObj || pObj->field_6_flags.Get(BaseGameObject::eDead_Bit3))
        {
            continue;
        }
        if (pObj->field_4_typeId == Types::eDoor_21)
        {
            // Tueren, die auf mehrere Aufgaben warten, bleiben zu: sie gehoeren zum Spielablauf.
            Door& door = *static_cast<Door*>(pObj);
            if (SameScreen(hero, door) && door.field_EC_current_state == DoorStates::eClosed_1 && door.field_E8_start_state != DoorStates::eHubDoorClosed_2 && door.field_F0_switch_id > 1)
            {
                SwitchStates_Do_Operation_436A10(door.field_F0_switch_id, door.field_EE_door_closed == Choice_short::eYes_1 ? SwitchOp::eSetTrue_0 : SwitchOp::eSetFalse_1);
                AddSpark(AbilityMark::Code, door, 40);
                LOG_INFO("COOPABILITY Fernzugriff Tuer, Schalter " << door.field_F0_switch_id);
            }
        }
        else if ((pObj->field_4_typeId == Types::SecurityOrb_53 || pObj->field_4_typeId == Types::eSecurityClaw_31) && SameScreen(hero, *static_cast<BaseAliveGameObject*>(pObj)))
        {
            Affect(*static_cast<BaseAliveGameObject*>(pObj), Hex::Off, 10 * Netplay::kTicks);
            LOG_INFO("COOPABILITY Fernzugriff Kugel, Typ " << static_cast<s32>(pObj->field_4_typeId));
        }
    }
}

// Ausloesen; false = hier geht es nicht, es kostet nichts
bool Use(Abe& hero, u32 slot)
{
    HeroState& h = sHeroes[slot];
    const u32 otherSlot = slot ^ 1u;
    Abe* pPartner = Coop().mPlayers.HeroAt(otherSlot);
    HeroState& other = sHeroes[otherSlot];
    const s32 dir = DirOf(hero);
    const bool onLift = hero.field_F8_pLiftPoint != nullptr;
    switch (h.ability)
    {
        case Ability::Bat:
            BeginMove(hero, h, Move::Bat, InfoOf(h.ability).duration, true, eAbeMotions::Motion_3_Fall_42E7F0);
            hero.field_AC_ypos -= FP_FromInteger(4);
            h.shield = h.ticks;
            AddSpark(AbilityMark::Shock, hero, 14);
            return true;

        case Ability::Frog:
            if (BaseAliveGameObject* pSlig = EnemyAhead(hero, Scaled(hero, 210), Types::eSlig_88))
            {
                AddSpark(AbilityMark::Shot, hero, 10, X(*pSlig), Y(*pSlig));
                Affect(*pSlig, Hex::Frog, 8 * Netplay::kTicks);
                SFX_Play_43AD70(SoundEffect::ParticleBurst_32, 80, &hero);
                return true;
            }
            return false;

        case Ability::Sprint:
            if (onLift)
            {
                return false;
            }
            BeginMove(hero, h, Move::Sprint, InfoOf(h.ability).duration, false, eAbeMotions::Motion_35_RunLoop_425060);
            return true;

        case Ability::Ghost:
            return StartGhost(hero, h);

        case Ability::Reaper:
            if (pPartner && pPartner->field_100_health <= FP_FromInteger(0) && other.deadFor > 0 && other.deadFor < 5 * Netplay::kTicks && other.safe.on && SameScreen(hero, *pPartner)
                && std::abs(X(*pPartner) - X(hero)) < Scaled(hero, 70) && std::abs(Y(*pPartner) - Y(hero)) < Scaled(hero, 45))
            {
                other.revive = true;
                AddSpark(AbilityMark::Soul, *pPartner, 60, X(hero), Y(hero));
                SFX_Play_43AD70(SoundEffect::PossessEffect_21, 90);
                return true;
            }
            return false;

        case Ability::SnowPile:
            if (onLift)
            {
                return false;
            }
            BeginMove(hero, h, Move::Stay, InfoOf(h.ability).duration, false, eAbeMotions::Motion_0_Idle_423520);
            return true;

        case Ability::Gift:
        {
            Present& gift = sPresents[slot];
            const s32 x = X(hero) + dir * Scaled(hero, 22);
            FP floorY = {};
            if (gift.on || !FloorAt(x, Y(hero), 8, Half(hero), &floorY))
            {
                return false;
            }
            gift = {};
            gift.on = true;
            gift.half = Half(hero);
            gift.x = x;
            gift.y = FP_GetExponent(floorY);
            gift.left = 60 * Netplay::kTicks;
            return true;
        }

        case Ability::Nose:
        case Ability::XRay:
        case Ability::Wake:
        case Ability::Ball:
        case Ability::Moon:
            return true;

        case Ability::Stomp:
            AddSpark(AbilityMark::Shock, hero, 24);
            SFX_Play_43AD70(SoundEffect::FallingItemLand_73, 120, &hero);
            Event_Broadcast_417220(kEventNoise_0, &hero);
            ForEnemies(hero, [&](BaseAliveGameObject& o) {
                if (o.field_F4_pLine && std::abs(Y(o) - Y(hero)) < Scaled(hero, 30))
                {
                    Affect(o, Hex::Stun, 75);
                }
            });
            Detonate(hero, h, X(hero), Scaled(hero, 130));
            return true;

        case Ability::Bridge:
            if (StartBridge(hero, sBridges[slot], dir, InfoOf(h.ability).duration))
            {
                SFX_Play_43AD70(SoundEffect::BellChime_HighPitch_50, 60, &hero);
                return true;
            }
            return false;

        case Ability::Tentacle:
            return StartTentacle(hero, pPartner, &other, otherSlot);

        case Ability::Dive:
            if (onLift)
            {
                return false;
            }
            BeginMove(hero, h, Move::Dive, InfoOf(h.ability).duration, false, eAbeMotions::Motion_0_Idle_423520);
            h.shield = h.ticks;
            AddSpark(AbilityMark::Wave, hero, 14);
            return true;

        case Ability::Cannon:
        {
            const s32 m = pPartner ? pPartner->field_FC_current_motion : -1;
            const bool crouching = m == eAbeMotions::Motion_19_CrouchIdle_4284C0 || m == eAbeMotions::Motion_21_StandToCrouch_427F40;
            if (!crouching || Half(*pPartner) != Half(hero) || !CanAct(*pPartner, otherSlot) || !SameScreen(hero, *pPartner) || std::abs(X(*pPartner) - X(hero)) > Scaled(hero, 50) || std::abs(Y(*pPartner) - Y(hero)) > 10)
            {
                return false;
            }
            AddSpark(AbilityMark::Flash, hero, 12);
            SFX_Play_43AD70(SoundEffect::Fire_69, 120, &hero);
            Face(*pPartner, dir);
            BeginMove(*pPartner, other, Move::Shot, 90, true, eAbeMotions::Motion_3_Fall_42E7F0);
            other.velY = hero.field_BC_sprite_scale * FP_FromInteger(-13);
            other.shield = 60;
            pPartner->field_AC_ypos -= FP_FromInteger(4);
            return true;
        }

        case Ability::Parrot:
        {
            bool any = false;
            ForEnemies(hero, [&](BaseAliveGameObject& o) {
                if (Calm(o))
                {
                    const s32 away = X(o) < X(hero) ? -1 : 1;
                    Affect(o, Hex::Lure, 6 * Netplay::kTicks, X(o) + away * Scaled(hero, 110));
                    any = true;
                }
            });
            if (any)
            {
                AddSpark(AbilityMark::Voice, hero, 30);
                Slig::Slig_GameSpeak_SFX_46F560(SligSpeak::eHereBoy_1, 0, 200, &hero);
            }
            return any;
        }

        case Ability::Wave:
            AddSpark(AbilityMark::Wave, hero, 30);
            SFX_Play_43AD70(SoundEffect::AirStream_28, 110, &hero);
            StartWave(hero, pPartner, &other, otherSlot);
            return true;

        case Ability::Hack:
            // laenger als die Uhr: die Wirkung kommt in deren letztem Takt, die Uhr beendet dann auch die Bewegung
            BeginMove(hero, h, Move::Stay, InfoOf(h.ability).duration + 10, false, eAbeMotions::Motion_0_Idle_423520);
            return true;

        case Ability::Blade:
            if (onLift || (hero.field_FC_current_motion >= eAbeMotions::Motion_24_RollBegin_427A20 && hero.field_FC_current_motion <= eAbeMotions::Motion_41_StandingToRun_425530))
            {
                return false; // nicht aus dem Rennen
            }
            BeginMove(hero, h, Move::Dash, 9, false, eAbeMotions::Motion_35_RunLoop_425060);
            h.shield = 14;
            AddSpark(AbilityMark::Sprint, hero, 14, X(hero) + dir * Scaled(hero, 126), Y(hero));
            return true;

        case Ability::Rope:
        {
            const s32 x = X(hero) + dir * Scaled(hero, 24);
            if (onLift || FloorAt(x, Y(hero), kFloorSearch, Half(hero)) || WallBetween(hero, x, Y(hero)))
            {
                return false; // keine Kante vor Abe
            }
            const s32 lowest = std::min<s32>(Y(hero) + Scaled(hero, 230), ScreenOf(hero).h);
            FP hitY = {};
            const bool ground = Ray(x, Y(hero) + kFloorSearch, x, lowest, FloorMask(Half(hero)), nullptr, &hitY);
            BeginMove(hero, h, Move::Stay, InfoOf(h.ability).duration, false, eAbeMotions::Motion_19_CrouchIdle_4284C0);
            h.ropeX = x;
            h.ropeBottom = ground ? FP_GetExponent(hitY) - 6 : lowest;
            return true;
        }

        case Ability::Flash:
            AddSpark(AbilityMark::Flash, hero, 20);
            SFX_Play_43AD70(SoundEffect::PossessEffect_23, 100, &hero);
            ForEnemies(hero, [](BaseAliveGameObject& o) {
                if (o.field_4_typeId == Types::eSlig_88)
                {
                    Affect(o, Hex::Blind, 4 * Netplay::kTicks);
                }
            });
            return true;

        case Ability::Beam:
        {
            BaseAliveGameObject* pSlig = onLift ? nullptr : EnemyAhead(hero, Scaled(hero, 230), Types::eSlig_88);
            if (!pSlig || !pSlig->field_F4_pLine || pSlig->field_F8_pLiftPoint)
            {
                return false;
            }
            Affect(*pSlig, Hex::Lift, InfoOf(h.ability).duration, Y(*pSlig), static_cast<s32>(slot));
            BeginMove(hero, h, Move::Stay, InfoOf(h.ability).duration, false, eAbeMotions::Motion_0_Idle_423520);
            SFX_Play_43AD70(SoundEffect::PossessEffect_21, 90, &hero);
            return true;
        }

        case Ability::Swap:
            if (!pPartner || onLift || pPartner->field_F8_pLiftPoint || Half(*pPartner) != Half(hero) || !CanAct(*pPartner, otherSlot) || !SameScreen(hero, *pPartner)
                || other.clock.active > 0 || hero.field_F4_pLine == sBridges[0].pLine || hero.field_F4_pLine == sBridges[1].pLine
                || pPartner->field_F4_pLine == sBridges[0].pLine || pPartner->field_F4_pLine == sBridges[1].pLine)
            {
                return false;
            }
            SwapPlaces(hero, *pPartner);
            h.shield = other.shield = 15;
            SFX_Play_43AD70(SoundEffect::PossessEffect_21, 100, &hero);
            return true;

        case Ability::Puddle:
        {
            FP floorY = {};
            if (onLift || !FloorAt(X(hero), Y(hero), 8, Half(hero), &floorY))
            {
                return false;
            }
            sPuddles[slot] = {true, Half(hero), X(hero), FP_GetExponent(floorY), 20 * Netplay::kTicks, 0};
            SFX_Play_43AD70(SoundEffect::ParticleBurst_32, 60, &hero);
            return true;
        }

        case Ability::Rocket:
            if (onLift || !StartRocket(hero, h))
            {
                return false;
            }
            SFX_Play_43AD70(SoundEffect::Fire_69, 120, &hero);
            Event_Broadcast_417220(kEventNoise_0, &hero);
            Event_Broadcast_417220(kEventSuspiciousNoise_10, &hero);
            return true;

        default:
            return false; // wirkt von selbst
    }
}

// Vom Partner bewegt (gezogen, abgeschossen): hat mit der eigenen Faehigkeit und ihrer Uhr nichts zu tun.
bool Moved(const HeroState& h)
{
    return h.move == Move::Pulled || h.move == Move::Shot;
}

void StopAbility(Abe* pHero, HeroState& h)
{
    if (h.clock.active > 0)
    {
        h.clock.Stop(InfoOf(h.ability));
    }
    if (pHero && h.move != Move::None)
    {
        h.shield = std::min(h.shield, 5); // der Schutz gehoerte zur Bewegung
        EndMove(*pHero, h);
    }
    h.move = Move::None;
}

// Laufende Wirkung, einmal je Takt
void Active(Abe& hero, u32 slot)
{
    HeroState& h = sHeroes[slot];
    const s32 passed = InfoOf(h.ability).duration - h.clock.active;
    switch (h.ability)
    {
        case Ability::SnowPile:
        {
            bool touched = false;
            ForEnemies(hero, [&](BaseAliveGameObject& o) { touched = touched || (std::abs(X(o) - X(hero)) < Scaled(hero, 12) && std::abs(Y(o) - Y(hero)) < Scaled(hero, 20)); });
            if (touched || (passed > 8 && Pressed(slot, 0xF000u | sInputKey_Hop_4C65A0 | sInputKey_DoAction_4C65A4)))
            {
                AddSpark(AbilityMark::Shock, hero, 14);
                StopAbility(&hero, h);
            }
            break;
        }

        case Ability::Nose:
            if (passed % 60 == 1)
            {
                Event_Broadcast_417220(kEventSuspiciousNoise_10, &hero);
            }
            break;

        case Ability::Moon:
            if (!hero.field_F4_pLine)
            {
                hero.field_2A8_flags.Set(Flags_2A8::e2A8_Bit8_bLandSoft);
            }
            else if (Pressed(slot, sInputKey_Hop_4C65A0) && !hero.field_F8_pLiftPoint && CanAct(hero, slot))
            {
                BeginMove(hero, h, Move::Float, 90, true, eAbeMotions::Motion_3_Fall_42E7F0);
                h.velY = hero.field_BC_sprite_scale * FP_FromInteger(-10);
                hero.field_AC_ypos -= FP_FromInteger(4);
            }
            break;

        case Ability::Hack:
            if (h.clock.active == 1)
            {
                FinishHack(hero);
                SFX_Play_43AD70(SoundEffect::IndustrialTrigger_97, 80, &hero);
            }
            break;

        case Ability::Ball:
        {
            const s32 x = X(hero) + DirOf(hero) * Scaled(hero, 24);
            bool broken = MineAhead(hero, x, Scaled(hero, 18));
            if (broken)
            {
                Detonate(hero, h, x, Scaled(hero, 18));
            }
            ForEnemies(hero, [&](BaseAliveGameObject& o) {
                if (!broken && std::abs(X(o) - x) < Scaled(hero, 14) && std::abs(Y(o) - Y(hero)) < Scaled(hero, 30))
                {
                    Affect(o, Hex::Stun, 60);
                    broken = true;
                }
            });
            if (broken)
            {
                AddSpark(AbilityMark::Shock, hero, 14);
                StopAbility(&hero, h);
            }
            break;
        }

        case Ability::Rope:
        {
            const u32 otherSlot = slot ^ 1u;
            Abe* pPartner = Coop().mPlayers.HeroAt(otherSlot);
            HeroState& other = sHeroes[otherSlot];
            if (pPartner && other.move == Move::None && CanAct(*pPartner, otherSlot) && Half(*pPartner) == Half(hero) && SameScreen(hero, *pPartner) && std::abs(X(*pPartner) - h.ropeX) < Scaled(hero, 28)
                && Y(*pPartner) > Y(hero) + Scaled(hero, 25) && Y(*pPartner) < h.ropeBottom + Scaled(hero, 20) && Pressed(otherSlot, sInputKey_Up_4C6598))
            {
                BeginMove(*pPartner, other, Move::Pulled, 40, true, eAbeMotions::Motion_3_Fall_42E7F0);
                other.toX = hero.field_A8_xpos - FP_FromInteger(DirOf(hero) * Scaled(hero, 24));
                other.toY = hero.field_AC_ypos - FP_FromInteger(2);
                other.shield = 45;
                h.clock.active = 42;
                h.ticks = h.age + 42;
            }
            break;
        }

        default:
            break;
    }
}

void StepPresent(Present& gift)
{
    if (!gift.on)
    {
        return;
    }
    ++gift.age;
    if (--gift.left <= 0)
    {
        gift = {};
        return;
    }
    if (gift.open)
    {
        return;
    }
    for (s32 i = 0; i < gBaseAliveGameObjects_4FC8A0->Size(); i++)
    {
        BaseAliveGameObject* pObj = gBaseAliveGameObjects_4FC8A0->ItemAt(i);
        if (!pObj || !Alive(*pObj) || !Calm(*pObj) || !CoopOnActivePath(*pObj) || Half(*pObj) != gift.half || CoopRiderSlot(pObj) >= 0 || FindAffected(pObj)
            || std::abs(Y(*pObj) - gift.y) > 25 || std::abs(X(*pObj) - gift.x) > Scaled(*pObj, 250) || WallBetween(*pObj, gift.x, gift.y))
        {
            continue;
        }
        const s32 side = X(*pObj) < gift.x ? -1 : 1;
        const s32 ticks = std::abs(X(*pObj) - gift.x) * 4 / (gift.half ? 4 : 9) + 6 * Netplay::kTicks;
        Affect(*pObj, Hex::Lure, ticks, gift.x + side * Scaled(*pObj, 14));
        gift.open = true;
        gift.left = ticks;
        return;
    }
}

void StepPuddle(Puddle& puddle)
{
    if (!puddle.on)
    {
        return;
    }
    ++puddle.age;
    if (--puddle.left <= 0)
    {
        puddle = {};
        return;
    }
    for (s32 i = 0; i < gBaseAliveGameObjects_4FC8A0->Size(); i++)
    {
        BaseAliveGameObject* pObj = gBaseAliveGameObjects_4FC8A0->ItemAt(i);
        if (!pObj || !IsEnemy(*pObj) || !Alive(*pObj) || !pObj->field_F4_pLine || pObj->field_F8_pLiftPoint || !CoopOnActivePath(*pObj) || Half(*pObj) != puddle.half
            || CoopRiderSlot(pObj) >= 0 || FindAffected(pObj) || std::abs(X(*pObj) - puddle.x) > Scaled(*pObj, 22) || std::abs(Y(*pObj) - puddle.y) > 8)
        {
            continue;
        }
        Affect(*pObj, Hex::Stick, kStickTicks + kFreeTicks, X(*pObj));
        SFX_Play_43AD70(SoundEffect::ParticleBurst_32, 50, pObj);
        LOG_INFO("COOPABILITY klebt fest, Typ " << static_cast<s32>(pObj->field_4_typeId) << " x " << X(*pObj) << " frame " << gnFrameCount_507670);
    }
}

void StepHero(u32 slot)
{
    HeroState& h = sHeroes[slot];
    const bool pressed = sLatch[slot];
    sLatch[slot] = false;
    Abe* pHero = Coop().mPlayers.HeroAt(slot);
    const s32 figure = sFigures[slot] >= 0 ? sFigures[slot] : (CoopNetplayInSession() ? 0 : CoopProfile(slot).figure);
    const Ability ability = Netplay::AbilityOf(figure);
    if (ability != h.ability)
    {
        StopAbility(pHero, h);
        h = {};
        h.ability = ability;
    }
    if (!pHero)
    {
        h.move = Move::None;
        return;
    }
    const AbilityInfo& info = InfoOf(ability);

    const s32 section = Section();
    if (h.section != section)
    {
        StopAbility(CoopOnActivePath(*pHero) ? pHero : nullptr, h);
        h.section = section;
        h.safe = h.maybe = {};
        h.revive = false;
        const s32 collected = ability == Ability::ExtraLife ? h.clock.charges : 0; // durch gerettete Mudokons
        h.clock.NewSection(info);
        h.clock.charges = std::max(h.clock.charges, collected);
        h.clock.cooldown = 0;
        sPresents[slot] = {};
        sPuddles[slot] = {};
    }

    Abe& hero = *pHero;
    const bool alive = Alive(hero) && hero.field_FC_current_motion != eAbeMotions::Motion_61_Respawn_42CD20;
    h.deadFor = alive ? 0 : h.deadFor + 1;
    if (!alive)
    {
        StopAbility(nullptr, h);
        // Aufschub: nicht erst das ganze Schrumpfen abwarten
        if (h.revive && hero.field_FC_current_motion == eAbeMotions::Motion_60_Dead_42C4C0 && (hero.field_114_gnFrame == 1 || hero.field_114_gnFrame == 2))
        {
            hero.field_118_timer = std::min(hero.field_118_timer, static_cast<s32>(gnFrameCount_507670) - 1);
        }
        return;
    }
    h.revive = false;
    h.shield = std::max(0, h.shield - 1); // laeuft nicht schon waehrend des Respawns ab
    ++h.maybeAge;

    if (hero.field_F4_pLine && !hero.field_F8_pLiftPoint && h.move == Move::None && CoopOnActivePath(hero) && hero.IsStanding_41FC10()
        && hero.field_F4_pLine->field_8_type == (Half(hero) ? eLineTypes::eBackgroundFloor_4 : eLineTypes::eFloor_0) && hero.field_F4_pLine != sBridges[0].pLine && hero.field_F4_pLine != sBridges[1].pLine)
    {
        // Nicht die Stelle merken, an der ihn gleich etwas toetet: erst uebernehmen, wenn er sie ueberlebt hat.
        const HeroState::Place here = {true, X(hero), Y(hero), hero.field_BC_sprite_scale, static_cast<bool>(hero.field_10_anim.field_4_flags.Get(AnimFlags::eBit5_FlipX))};
        if (!h.maybe.on || h.maybeAge >= Netplay::kTicks)
        {
            h.safe = h.maybe.on ? h.maybe : here;
            h.maybe = here;
            h.maybeAge = 0;
        }
    }

    if (ability == Ability::Paws && !hero.field_F4_pLine)
    {
        hero.field_2A8_flags.Set(Flags_2A8::e2A8_Bit8_bLandSoft);
    }
    if (ability == Ability::Plate && h.clock.cooldown > 0)
    {
        // Der Freund zieht das Blech mit der Aktionstaste wieder auf.
        const u32 otherSlot = slot ^ 1u;
        const Abe* pPartner = Coop().mPlayers.HeroAt(otherSlot);
        if (pPartner && Alive(*pPartner) && SameScreen(hero, *pPartner) && std::abs(X(*pPartner) - X(hero)) < 35 && std::abs(Y(*pPartner) - Y(hero)) < 20
            && NewlyPressed(otherSlot, sInputKey_DoAction_4C65A4))
        {
            h.clock.cooldown = 0;
            SFX_Play_43AD70(SoundEffect::WheelSqueak_36, 90, &hero);
            AddSpark(AbilityMark::Plate, hero, 20);
        }
    }

    if (h.clock.active > 0)
    {
        Active(hero, slot);
    }
    const bool wasActive = h.clock.active > 0;
    if (h.clock.Step(info) && h.move != Move::None && !Moved(h))
    {
        EndMove(hero, h);
    }
    if (pressed && !info.passive && !CoopTravelPromptAsks(slot))
    {
        if (wasActive)
        {
            if (info.duration - h.clock.active > 10 && ability != Ability::Bridge && ability != Ability::Hack)
            {
                if (Moved(h))
                {
                    h.clock.Stop(info);
                }
                else
                {
                    StopAbility(&hero, h); // nochmal gedrueckt: vorzeitig beenden
                }
            }
        }
        else if (h.clock.Ready(info) && CanAct(hero, slot) && Use(hero, slot))
        {
            h.clock.Start(info);
            LOG_INFO("COOPABILITY slot " << slot << " " << static_cast<s32>(ability) << " x " << X(hero) << " y " << Y(hero) << " frame " << gnFrameCount_507670);
        }
        else
        {
            SFX_Play_43AD70(SoundEffect::MenuNavigation_61, 35, &hero);
        }
    }
}

} // namespace

void CoopAbilityReset()
{
    for (u32 slot = 0; slot < kMaxCoopPlayers; ++slot)
    {
        sHeroes[slot] = {};
        sPresents[slot] = {};
        sPuddles[slot] = {};
        if (sBridges[slot].pLine) // Neustart im selben Pfad: die Linie bliebe sonst als unsichtbarer Steg stehen
        {
            Rect_Clear_40C920(&sBridges[slot].pLine->field_0_rect);
        }
        sBridges[slot] = {};
        sLatch[slot] = false;
    }
    sAffected.clear();
    sSparks.clear();
    sLastRescued = sRescuedMudokons_5076C0;
    sObserverBlind = false;
    sLastFrame = 0xFFFFFFFF;
}

void CoopAbilitySetFigures(s32 figure0, s32 figure1)
{
    sFigures[0] = figure0;
    sFigures[1] = figure1;
    CoopAbilityReset();
}

void CoopAbilityClearFigures()
{
    sFigures[0] = sFigures[1] = -1;
}

void CoopAbilityStep()
{
    // Tastendruck jedes Takts merken, auch wenn gerade kein Simulationsframe kommt (wie CoopStepTravelPrompts)
    for (u32 slot = 0; slot < kMaxCoopPlayers; ++slot)
    {
        const s32 pad = Coop().mPlayers.HeroAt(slot) ? PadIndex(slot) : 0;
        if (Coop().mPlayers.HeroAt(slot) && pad < 2 && (::Input().field_0_pads[pad].field_C_held & Netplay::kCoopAbility))
        {
            sLatch[slot] = true;
        }
    }
    if (sLastFrame == gnFrameCount_507670 || !sCollisions_DArray_504C6C || !gMap_507BA8.field_D4_pPathData)
    {
        return;
    }
    sLastFrame = gnFrameCount_507670;

    for (Spark& s : sSparks)
    {
        ++s.view.age;
        --s.view.left;
    }
    sSparks.erase(std::remove_if(sSparks.begin(), sSparks.end(), [](const Spark& s) { return s.view.left <= 0; }), sSparks.end());

    for (size_t i = 0; i < sAffected.size();)
    {
        Affected& a = sAffected[i];
        ++a.age;
        if (--a.left <= 0 || !CoopOnActivePath(*a.pObj))
        {
            Release(a);
            sAffected.erase(sAffected.begin() + static_cast<std::ptrdiff_t>(i));
            continue;
        }
        if (a.hex == Hex::Stick)
        {
            HoldInPuddle(a);
        }
        ++i;
    }

    // gerettete Mudokons geben dem Extraleben neue Ladungen
    if (sRescuedMudokons_5076C0 > sLastRescued)
    {
        for (HeroState& h : sHeroes)
        {
            if (h.ability == Ability::ExtraLife)
            {
                h.clock.charges = std::min(3, h.clock.charges + sRescuedMudokons_5076C0 - sLastRescued);
            }
        }
    }
    sLastRescued = sRescuedMudokons_5076C0;

    for (u32 slot = 0; slot < kMaxCoopPlayers; ++slot)
    {
        StepHero(slot);
        StepPresent(sPresents[slot]);
        StepBridge(sBridges[slot]);
        StepPuddle(sPuddles[slot]);
    }
}

bool CoopAbilityMoves(Abe& hero)
{
    const s32 slot = SlotOf(hero);
    if (slot < 0 || sHeroes[slot].move == Move::None)
    {
        return false;
    }
    HeroState& h = sHeroes[slot];
    if (!Alive(hero) || hero.field_106_shot)
    {
        StopAbility(&hero, h);
        return false;
    }
    if (!h.air && !hero.field_F4_pLine)
    {
        StopAbility(&hero, h); // Boden unter ihm verschwunden
        return true;
    }
    const bool moved = Moved(h) || h.move == Move::Float; // der Mondsprung ist nur ein Teil der Wirkung
    MoveHero(hero, h, static_cast<u32>(slot));
    if (!moved && h.move == Move::None && h.clock.active > 0 && h.ability != Ability::None)
    {
        h.clock.Stop(InfoOf(h.ability));
    }
    return true;
}

// Der geschluckte Stromschlag darf nicht als "steht unter Strom" haengen bleiben: das sperrt Tueren und Speicherpunkte.
static void Unshock(Abe& hero, const BaseGameObject* pFrom)
{
    if (pFrom->field_4_typeId == Types::eElectrocute_103)
    {
        hero.field_10A_flags.Clear(Flags_10A::e10A_Bit5_Electrocuted);
    }
}

// Waere der Treffer ueberhaupt gefaehrlich? In Tuer, Brunnen und beim Respawn nicht (wie Abe::VTakeDamage_4214E0).
static bool Vulnerable(const Abe& hero)
{
    const s32 m = hero.field_FC_current_motion;
    return hero.field_10_anim.field_4_flags.Get(AnimFlags::eBit3_Render) && m != eAbeMotions::Motion_61_Respawn_42CD20
        && !(m >= eAbeMotions::Motion_74_JumpIntoWell_430EC0 && m <= eAbeMotions::Motion_85_ToWellShotOut_431710)
        && m != eAbeMotions::Motion_156_DoorEnter_42D370 && m != eAbeMotions::Motion_157_DoorExit_42D780
        && m != eAbeMotions::Motion_162_ToShrykull_42F410 && m != eAbeMotions::Motion_163_ShrykullEnd_42F520;
}

bool CoopAbilityAbsorbs(Abe& hero, const BaseGameObject* pFrom)
{
    const s32 slot = SlotOf(hero);
    // Elektrowand: meldet sich nur an, toedlich ist erst Electrocute. AbilityRing tut Abe nichts.
    if (slot < 0 || !Alive(hero) || pFrom->field_4_typeId == Types::eGasClock_16 || pFrom->field_4_typeId == Types::eElectricWall_25 || pFrom->field_4_typeId == Types::eAbilityRing_69)
    {
        return false;
    }
    HeroState& h = sHeroes[slot];
    if (h.shield > 0)
    {
        Unshock(hero, pFrom);
        return true;
    }
    if (h.ability == Ability::Ball && h.clock.active > 0 && (pFrom->field_4_typeId == Types::eBullet_10 || pFrom->field_4_typeId == Types::eExplosion_74 || pFrom->field_4_typeId == Types::eBaseBomb_30))
    {
        h.shield = 15;
        AddSpark(AbilityMark::Shock, hero, 14);
        StopAbility(&hero, h);
        return true;
    }
    if (h.ability == Ability::Plate && h.clock.cooldown == 0 && Vulnerable(hero))
    {
        Unshock(hero, pFrom);
        h.shield = 45;
        h.clock.Start(InfoOf(h.ability));
        LOG_INFO("COOPABILITY Blech faengt ab, slot " << slot << " von Typ " << static_cast<s32>(pFrom->field_4_typeId) << " frame " << gnFrameCount_507670);
        AddSpark(AbilityMark::Plate, hero, 30);
        SFX_Play_43AD70(SoundEffect::RockBounceOnMine_29, 120, &hero);
        return true;
    }
    return false;
}

void CoopAbilityRespawn(Abe& hero)
{
    const s32 slot = SlotOf(hero);
    if (slot < 0)
    {
        return;
    }
    HeroState& h = sHeroes[slot];
    const bool extra = h.ability == Ability::ExtraLife && h.clock.charges > 0;
    if ((h.revive || extra) && h.safe.on && h.section == Section())
    {
        if (!h.revive)
        {
            --h.clock.charges;
        }
        // wie CoopPrepareRespawnBeside: Schritt 1 des Respawns setzt ihn 30 * Groesse tiefer
        hero.field_140_saved_camera = gMap_507BA8.field_4_current_camera;
        hero.field_142_saved_path = gMap_507BA8.field_2_current_path;
        hero.field_144_saved_level = gMap_507BA8.field_0_current_level;
        hero.field_BC_sprite_scale = h.safe.scale;
        hero.field_138_zone_top_left.field_0_x = static_cast<s16>(h.safe.x);
        hero.field_138_zone_top_left.field_2_y = static_cast<s16>(h.safe.y - 4 - FP_GetExponent(h.safe.scale * FP_FromInteger(30)));
        hero.field_2A8_flags.Set(Flags_2A8::e2A8_eBit16_AbeSpawnDir, h.safe.flip);
        h.shield = 60;
        AddSpark(AbilityMark::Life, h.safe.x, h.safe.y, 50, 1, h.safe.scale == FP_FromDouble(0.5));
        LOG_INFO("COOPABILITY Respawn slot " << slot << " x " << h.safe.x << " y " << h.safe.y);
    }
    h.revive = false;
    h.maybe = {};
}

bool CoopAbilityHolds(BaseGameObject* pObj)
{
    if (sAffected.empty())
    {
        return false;
    }
    Affected* pEntry = FindAffected(pObj);
    if (!pEntry || pEntry->hex == Hex::Blind || pEntry->hex == Hex::Stick)
    {
        return false;
    }
    BaseAliveGameObject& o = *pEntry->pObj;
    const bool enemy = pEntry->hex != Hex::Off;
    if (!Alive(o) || (enemy && (o.field_106_shot || !o.field_F4_pLine)) || Event_Get_417250(kEventDeathReset_4) || CoopRiderSlot(pObj) >= 0)
    {
        Drop(pObj, true); // getroffen, faellt, wird besessen oder die Welt setzt sich zurueck: normal weiter
        return false;
    }
    Drive(*pEntry);
    return true;
}

void CoopAbilityObserver(const BaseGameObject* pObj)
{
    const Affected* pEntry = pObj && !sAffected.empty() ? FindAffected(pObj) : nullptr;
    sObserverBlind = pEntry && pEntry->hex == Hex::Blind;
}

bool CoopAbilityHidden(const BaseGameObject* pObj)
{
    if (sObserverBlind)
    {
        return true;
    }
    for (u32 slot = 0; slot < kMaxCoopPlayers; ++slot)
    {
        const HeroState& h = sHeroes[slot];
        if (static_cast<const BaseGameObject*>(Coop().mPlayers.HeroAt(slot)) == pObj && pObj)
        {
            return h.move == Move::Dive || h.move == Move::Ghost || (h.move == Move::Stay && h.ability == Ability::SnowPile);
        }
    }
    return false;
}

bool CoopAbilityMutes(s32 eventType, const BaseGameObject* pObj)
{
    if (eventType != kEventNoise_0 && eventType != kEventSuspiciousNoise_10)
    {
        return false;
    }
    for (u32 slot = 0; slot < kMaxCoopPlayers; ++slot)
    {
        const Abe* pHero = Coop().mPlayers.HeroAt(slot);
        if (pHero && static_cast<const BaseGameObject*>(pHero) == pObj && sHeroes[slot].ability == Ability::Paws)
        {
            const s32 m = pHero->field_FC_current_motion;
            return m == eAbeMotions::Motion_27_RunSlideStop_425B60 || m == eAbeMotions::Motion_28_RunTurn_425CE0 || m == eAbeMotions::Motion_35_RunLoop_425060
                || m == eAbeMotions::Motion_41_StandingToRun_425530 || (m >= eAbeMotions::Motion_50_WalkToRun_424560 && m <= eAbeMotions::Motion_55_RunTurnToWalk_425F70)
                || m == eAbeMotions::Motion_98_LandSoft_42ED40;
        }
    }
    return false;
}

void CoopAbilityForget(const BaseGameObject* pObj)
{
    Drop(pObj, false);
}

void CoopAbilityForgetLines()
{
    for (IceBridge& bridge : sBridges)
    {
        bridge = {};
    }
}

void CoopAbilityHash(Netplay::StateHasher& hash)
{
    for (u32 slot = 0; slot < kMaxCoopPlayers; ++slot)
    {
        const HeroState& h = sHeroes[slot];
        hash.AddU8(static_cast<u8>(h.ability));
        hash.AddU8(static_cast<u8>(h.move));
        for (const s32 v : {h.clock.active, h.clock.cooldown, h.clock.charges, h.shield, h.age, h.safe.x, h.safe.y, sBridges[slot].left, sPresents[slot].left, sPuddles[slot].left, sPuddles[slot].x})
        {
            hash.AddU32(static_cast<u32>(v));
        }
    }
    hash.AddU32(static_cast<u32>(sAffected.size()));
    for (const Affected& a : sAffected)
    {
        hash.AddU8(static_cast<u8>(a.hex));
        hash.AddU32(static_cast<u32>(a.left));
    }
}

// ---- Nur Anzeige ----

std::vector<AbilityView> CoopAbilityViews()
{
    std::vector<AbilityView> views;
    for (const Spark& s : sSparks)
    {
        views.push_back(s.view);
    }
    const auto add = [&](AbilityMark mark, BaseAnimatedWithPhysicsGameObject& o, s32 age, s32 left, s32 x2 = 0, s32 y2 = 0) {
        views.push_back({mark, X(o), Y(o), x2, y2, age, left, DirOf(o), Half(o)});
    };
    const u32 local = CoopNetplayLocalSlot();
    for (u32 slot = 0; slot < kMaxCoopPlayers; ++slot)
    {
        const HeroState& h = sHeroes[slot];
        const Present& gift = sPresents[slot];
        const IceBridge& bridge = sBridges[slot];
        if (gift.on)
        {
            views.push_back({AbilityMark::Gift, gift.x, gift.y, gift.open ? 1 : 0, 0, gift.age, gift.left, 1, gift.half});
        }
        if (const Puddle& puddle = sPuddles[slot]; puddle.on)
        {
            views.push_back({AbilityMark::Puddle, puddle.x, puddle.y, 0, 0, puddle.age, puddle.left, 1, puddle.half});
        }
        if (bridge.pLine)
        {
            views.push_back({AbilityMark::Bridge, bridge.gapLeft, bridge.y, bridge.gapRight, bridge.y, bridge.age, bridge.left, 1, bridge.half});
        }
        Abe* pHero = Coop().mPlayers.HeroAt(slot);
        if (!pHero || !CoopOnActivePath(*pHero))
        {
            continue;
        }
        const s32 left = h.move != Move::None ? h.ticks - h.age : h.clock.active;
        switch (h.move)
        {
            case Move::Bat:
                add(AbilityMark::Bat, *pHero, h.age, left);
                break;
            case Move::Ghost:
                add(AbilityMark::Ghost, *pHero, h.age, left);
                break;
            case Move::Dive:
                add(AbilityMark::Fin, *pHero, h.age, left);
                break;
            case Move::Rocket:
                add(AbilityMark::Rocket, *pHero, h.age, left);
                break;
            case Move::Sprint:
                add(AbilityMark::Sprint, *pHero, h.age, left, X(*pHero) - DirOf(*pHero) * 60, Y(*pHero));
                break;
            default:
                break;
        }
        if (h.clock.active > 0)
        {
            const s32 age = InfoOf(h.ability).duration - h.clock.active;
            if (h.ability == Ability::SnowPile)
            {
                add(AbilityMark::Snowman, *pHero, age, h.clock.active);
            }
            else if (h.ability == Ability::Nose)
            {
                add(AbilityMark::Nose, *pHero, age, h.clock.active);
            }
            else if (h.ability == Ability::Moon)
            {
                add(AbilityMark::Moon, *pHero, age, h.clock.active);
            }
            else if (h.ability == Ability::Hack)
            {
                add(AbilityMark::Code, *pHero, age, h.clock.active);
            }
            else if (h.ability == Ability::Ball)
            {
                add(AbilityMark::Ball, *pHero, age, h.clock.active);
            }
            else if (h.ability == Ability::Rope)
            {
                add(AbilityMark::Rope, *pHero, age, h.clock.active, h.ropeX, h.ropeBottom);
            }

            // Rote Nase: Minen fuer beide. Totenwache: alles Toedliche, nur fuer den Anubis-Spieler.
            const bool wake = h.ability == Ability::Wake && slot == local;
            if (h.ability == Ability::Nose || wake)
            {
                for (s32 i = 0; i < gBaseGameObject_list_9F2DF0->Size(); i++)
                {
                    BaseGameObject* pObj = gBaseGameObject_list_9F2DF0->ItemAt(i);
                    if (pObj && !pObj->field_6_flags.Get(BaseGameObject::eDead_Bit3)
                        && (IsMine(*pObj) || (wake && (pObj->field_4_typeId == Types::eMeatSaw_56 || pObj->field_4_typeId == Types::eElectricWall_25 || pObj->field_4_typeId == Types::eRollingBall_72)))
                        && SameScreen(*pHero, *static_cast<BaseAnimatedWithPhysicsGameObject*>(pObj)))
                    {
                        add(AbilityMark::Danger, *static_cast<BaseAnimatedWithPhysicsGameObject*>(pObj), age, h.clock.active);
                    }
                }
                for (Path_TLV* pTlv = wake ? gMap_507BA8.TLV_First_Of_Type_In_Camera_4464A0(TlvTypes::DeathDrop_5, 0) : nullptr; pTlv; pTlv = Path_TLV::TLV_Next_Of_Type_446500(pTlv, TlvTypes::DeathDrop_5))
                {
                    const s32 x = (pTlv->field_10_top_left.field_0_x + pTlv->field_14_bottom_right.field_0_x) / 2;
                    views.push_back({AbilityMark::Danger, x, std::min<s32>(pTlv->field_10_top_left.field_2_y, ScreenOf(*pHero).h - 4), 0, 0, age, h.clock.active, 1, false});
                }
                if (wake && pHero->field_F4_pLine)
                {
                    // die beiden naechsten Kanten: geht es dort zu tief hinunter?
                    for (const s32 dir : {-1, 1})
                    {
                        for (s32 n = 1; n < 12; ++n)
                        {
                            const s32 x = X(*pHero) + dir * n * Scaled(*pHero, 12);
                            if (FloorAt(x, Y(*pHero), 10, Half(*pHero)))
                            {
                                continue;
                            }
                            if (!Ray(x, Y(*pHero), x, Y(*pHero) + Scaled(*pHero, 180), FloorMask(Half(*pHero))))
                            {
                                views.push_back({AbilityMark::Danger, x + dir * 8, Y(*pHero), 0, 0, age, h.clock.active, 1, Half(*pHero)});
                            }
                            break;
                        }
                    }
                }
            }
        }
        if (h.ability == Ability::Plate && h.clock.cooldown == 0 && Alive(*pHero) && gnFrameCount_507670 % 90 < 12)
        {
            add(AbilityMark::Plate, *pHero, static_cast<s32>(gnFrameCount_507670 % 90), 12 - static_cast<s32>(gnFrameCount_507670 % 90));
        }
    }
    for (const Affected& a : sAffected)
    {
        if (a.hex == Hex::Frog)
        {
            add(AbilityMark::Frog, *a.pObj, a.age, a.left);
        }
        else if (a.hex == Hex::Stun || a.hex == Hex::Push)
        {
            add(AbilityMark::Stars, *a.pObj, a.age, a.left);
        }
        else if (a.hex == Hex::Lift)
        {
            views.push_back({AbilityMark::Beam, X(*a.pObj), a.targetX, 0, 0, a.age, a.left, 1, Half(*a.pObj)});
        }
        else if (a.hex == Hex::Blind)
        {
            add(AbilityMark::Blind, *a.pObj, a.age, a.left);
        }
        else if (a.hex == Hex::Off)
        {
            add(AbilityMark::Code, *a.pObj, a.age, a.left);
        }
    }
    return views;
}

bool CoopAbilityHidesObject(const BaseGameObject* pObj)
{
    for (const Affected& a : sAffected)
    {
        if (a.pObj == pObj && a.hex == Hex::Frog)
        {
            return true;
        }
    }
    for (u32 slot = 0; slot < kMaxCoopPlayers; ++slot)
    {
        const HeroState& h = sHeroes[slot];
        if (static_cast<const BaseGameObject*>(Coop().mPlayers.HeroAt(slot)) == pObj && pObj)
        {
            return h.move == Move::Bat || h.move == Move::Dive || (h.move == Move::Stay && h.ability == Ability::SnowPile);
        }
    }
    return false;
}

std::string CoopAbilityStatus(u32 slot, bool& ready)
{
    ready = false;
    if (slot >= kMaxCoopPlayers || sHeroes[slot].ability == Ability::None || !Coop().mPlayers.HeroAt(slot))
    {
        return {};
    }
    const HeroState& h = sHeroes[slot];
    const AbilityInfo& info = InfoOf(h.ability);
    std::string text = info.name;
    if (info.charges > 0)
    {
        text += " x" + std::to_string(h.clock.charges);
    }
    ready = h.clock.Ready(info);
    if (h.clock.active > 0 || h.clock.cooldown > 0)
    {
        text += "  " + std::to_string((std::max(h.clock.active, h.clock.cooldown) + Netplay::kTicks - 1) / Netplay::kTicks) + " s";
    }
    else if (ready && !info.passive)
    {
        text += "  [F / L3]";
    }
    return text;
}

bool CoopAbilityRadar(std::vector<AbilityRadarDot>& dots)
{
    dots.clear();
    bool on = false;
    for (const HeroState& h : sHeroes)
    {
        on = on || (h.ability == Ability::XRay && h.clock.active > 0);
    }
    const Abe* pMe = Coop().mPlayers.HeroAt(CoopNetplayLocalSlot());
    if (!on || !pMe || !CoopOnActivePath(*pMe))
    {
        return false;
    }
    const CameraCell here = CoopCellOf(*pMe);
    for (s32 i = 0; i < gBaseAliveGameObjects_4FC8A0->Size(); i++)
    {
        const BaseAliveGameObject* pObj = gBaseAliveGameObjects_4FC8A0->ItemAt(i);
        if (!pObj || pObj->field_6_flags.Get(BaseGameObject::eDead_Bit3) || !CoopOnActivePath(*pObj))
        {
            continue;
        }
        const s32 kind = pObj->field_4_typeId == Types::eSlig_88 ? 0 : (IsEnemy(*pObj) ? 1 : (IsMine(*pObj) ? 2 : (pObj->field_4_typeId == Types::eMudokon_75 || pObj->field_4_typeId == Types::eMudokon_52 ? 3 : (CoopIsHero(pObj) ? 4 : -1))));
        const CameraCell cell = CoopCellOf(*pObj);
        const s32 dx = cell.mX - here.mX, dy = cell.mY - here.mY;
        if (kind < 0 || std::abs(dx) > 1 || std::abs(dy) > 1)
        {
            continue;
        }
        dots.push_back({dx, dy, std::min(367, std::max(0, X(*pObj) - cell.mX * 1024 - 256)), std::min(239, std::max(0, Y(*pObj) - cell.mY * 480 - 120)), kind});
    }
    return true;
}

} // namespace AO
