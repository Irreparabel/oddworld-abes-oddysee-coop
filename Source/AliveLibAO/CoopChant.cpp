#include "stdafx_ao.h"

// Auch im Debug-Build optimieren: hier wird je Bild jeder beleuchtete Bildpunkt gerechnet. Deshalb benutzt nur
// diese Datei den Painter aus ChantFx.hpp.
#ifdef _MSC_VER
    #pragma runtime_checks("", off)
    #pragma optimize("gt", on)
#endif

#include "CoopChant.hpp"

#include <algorithm>
#include <memory>
#include <vector>

#include "../AliveLibCommon/Netplay/AbilityFx.hpp"
#include "Abe.hpp"
#include "CoopAbility.hpp"
#include "CoopCreator.hpp"
#include "CoopState.hpp"
#include "Game.hpp"
#include "Map.hpp"
#include "OrbWhirlWind.hpp"
#include "Particle.hpp"
#include "Primitives.hpp"
#include "ScreenManager.hpp"

namespace AO {

namespace {

namespace Fx = Netplay::Chant;

constexpr s32 kOrbFrameTable = 1492; // OMMFLARE.BAN, siehe Abe::New_RandomizedChant_Particle

float ToFloat(FP v)
{
    return static_cast<float>(FP_GetDouble(v));
}

const Fx::Ghost* GhostFor(float t, float osc)
{
    const std::vector<Fx::Ghost>& all = CoopShrykullGhosts();
    if (all.size() <= 7)
    {
        return nullptr;
    }
    const size_t frame = t < 49 ? static_cast<size_t>(std::max(0.0f, (t - 14) / 5)) : 7 + static_cast<size_t>(osc / 2) % (all.size() - 7);
    return &all[std::min(frame, all.size() - 1)];
}

// Was CoopLightPrim in das Bild addiert
struct Sheet
{
    Prim_CoopLight prim = {};
    std::vector<Fx::Light*> lights;
    float dark = 0;
    s32 flash = 0;
    s32 x0 = 0, y0 = 0, x1 = -1, y1 = -1;

    void Measure()
    {
        x0 = Fx::kW;
        y0 = Fx::kH;
        x1 = y1 = -1;
        for (Fx::Light* light : lights)
        {
            light->Finish(x0, y0, x1, y1);
        }
        if (dark > 0.01f || flash > 0)
        {
            x0 = y0 = 0;
            x1 = Fx::kW - 1;
            y1 = Fx::kH - 1;
        }
    }

    void Row(s32 y, s32* rgb) const
    {
        for (s32 x = x0 * 3; x < x1 * 3 + 3; ++x)
        {
            rgb[x] = flash;
        }
        for (const Fx::Light* light : lights)
        {
            light->AddRow(y, rgb);
        }
    }
};

void DrawSheet(const Prim_CoopLight& prim, const CoopLightTarget& to)
{
    const Sheet& sheet = *static_cast<const Sheet*>(prim.mData);
    static s32 rgb[Fx::kW * 3];
    const s32 keep = static_cast<s32>(256 * (1.0f - sheet.dark));
    const s32 xa = std::max(sheet.x0, to.mClipLeft - to.mOffsetX), xb = std::min(sheet.x1, to.mClipRight - to.mOffsetX);
    const s32 ya = std::max(sheet.y0, to.mClipTop - to.mOffsetY), yb = std::min(sheet.y1, to.mClipBottom - to.mOffsetY);
    for (s32 y = ya; y <= yb; ++y)
    {
        sheet.Row(y, rgb);
        u16* row = to.mPixels + (y + to.mOffsetY) * to.mPitch + to.mOffsetX;
        for (s32 x = xa; x <= xb; ++x)
        {
            const s32* add = rgb + x * 3;
            if (keep == 256 && (add[0] | add[1] | add[2]) < 4)
            {
                continue;
            }
            const u32 old = row[x];
            const auto channel = [&](u32 shift, s32 plus) {
                const s32 v = static_cast<s32>((old >> shift) & 31u) * 8 * keep / 256 + plus;
                return static_cast<u32>(std::min(31, (v + 4) >> 3)) << shift;
            };
            const u32 rest = old & ~((31u << to.mRedShift) | (31u << to.mGreenShift) | (31u << to.mBlueShift));
            row[x] = static_cast<u16>(rest | channel(to.mRedShift, add[0]) | channel(to.mGreenShift, add[1]) | channel(to.mBlueShift, add[2]));
        }
    }
}

struct Chanter
{
    Fx::Timeline line;
    OrbWhirlWind* pOrbs = nullptr; // die Funken des Originals, solange es sie gibt
    Fx::Vec victim;                // Weltkoordinaten
    float victimDir = 1;
    bool behind = false;                    // Opfer hinter Abe
    BaseAliveGameObject* pVictim = nullptr; // nur in diesem Takt gueltig
    std::unique_ptr<Fx::Painter> painter;
    Fx::Look look;
    Sheet back, front;
    bool draw = false;
};

Chanter sChanters[kMaxCoopPlayers];
u32 sLastFrame = 0;

struct Restore
{
    BaseAnimatedWithPhysicsGameObject* pObj;
    s16 r, g, b, x, y;
};
std::vector<Restore> sRestore;
std::vector<BaseGameObject*> sHidden;

bool OnActivePath(const BaseAnimatedWithPhysicsGameObject& obj)
{
    return gMap_507BA8.field_2_current_path == obj.field_B0_path_number && gMap_507BA8.field_0_current_level == obj.field_B2_lvl_number;
}

// Fusspunkt auf dem Bildschirm, wie BaseAnimatedWithPhysicsGameObject::VRender_417DA0
Fx::Vec ToScreen(float worldX, float worldY)
{
    const FP_Point& cam = *pScreenManager_4FF7C8->field_10_pCamPos;
    return {(worldX + pScreenManager_4FF7C8->field_14_xpos - ToFloat(cam.field_0_x)) * 40.0f / 23.0f,
            (worldY + pScreenManager_4FF7C8->field_16_ypos - ToFloat(cam.field_4_y)) * 2.0f};
}

Fx::Vec World(const BaseAnimatedWithPhysicsGameObject& obj)
{
    return {ToFloat(obj.field_A8_xpos) + obj.field_CA_xOffset, ToFloat(obj.field_AC_ypos) + obj.field_C8_yOffset};
}

float Facing(BaseAnimatedWithPhysicsGameObject& obj)
{
    return obj.field_10_anim.field_4_flags.Get(AnimFlags::eBit5_FlipX) ? -1.0f : 1.0f;
}

bool Listed(const BaseGameObject* pObj)
{
    for (s32 i = 0; i < gObjList_drawables_504618->Size(); i++)
    {
        if (gObjList_drawables_504618->ItemAt(i) == pObj)
        {
            return true;
        }
    }
    return false;
}

void Remember(BaseAnimatedWithPhysicsGameObject& obj)
{
    sRestore.push_back({&obj, obj.field_C0_r, obj.field_C2_g, obj.field_C4_b, obj.field_CA_xOffset, obj.field_C8_yOffset});
}

// PossessionFlicker setzt jeden zweiten Takt (128, 255, 255)
void Tint(BaseAnimatedWithPhysicsGameObject& obj, s32 effect)
{
    if (obj.field_C0_r == 128 && obj.field_C2_g == 255 && obj.field_C4_b == 255)
    {
        const Fx::Color c = Fx::Flicker(effect);
        obj.field_C0_r = static_cast<s16>(c.r);
        obj.field_C2_g = static_cast<s16>(c.g);
        obj.field_C4_b = static_cast<s16>(c.b);
    }
}

void Hide(BaseGameObject* pObj)
{
    if (pObj->field_6_flags.Get(BaseGameObject::eDrawable_Bit4) && !pObj->field_6_flags.Get(BaseGameObject::eDead_Bit3))
    {
        pObj->field_6_flags.Clear(BaseGameObject::eDrawable_Bit4);
        pObj->field_6_flags.Set(BaseGameObject::eCantKill_Bit11); // wie die Zeichenschleife
        sHidden.push_back(pObj);
    }
}

void Follow(Chanter& c, u32 slot, Abe& abe, bool step)
{
    const bool chanting = abe.field_FC_current_motion == eAbeMotions::Motion_150_Chant_42FD50 && abe.field_100_health > FP_FromInteger(0);
    const ChantStates state = chanting ? abe.field_110_state.chant : ChantStates::eIdleChanting_0;
    auto seen = Fx::Timeline::Seen::Nothing;
    bool possessed = false;
    if (chanting)
    {
        switch (state)
        {
            case ChantStates::ePossessVictim_1:
            case ChantStates::ePossessedVictim_2:
                seen = Fx::Timeline::Seen::Flying;
                break;
            case ChantStates::eWaitForUnpossessing_3:
                possessed = true;
                break;
            default:
                seen = abe.field_188_pOrbWhirlWind ? Fx::Timeline::Seen::Charging : Fx::Timeline::Seen::Chanting;
                break;
        }
    }

    if (abe.field_188_pOrbWhirlWind)
    {
        c.pOrbs = abe.field_188_pOrbWhirlWind;
    }
    else if (c.pOrbs && !Listed(c.pOrbs))
    {
        c.pOrbs = nullptr;
    }

    const auto before = c.line.phase;
    if (step)
    {
        c.line.Step(seen, possessed);
    }
    if (before != c.line.phase && c.line.phase == Fx::Timeline::Phase::Flight)
    {
        LOG_INFO("COOPCHANT slot " << slot << " Flug frame " << gnFrameCount_507670);
    }

    // Vor dem Flug: wer wird es wohl? Dieselbe Wahl wie Abe::FindObjectToPossess_421410 (der erste der Liste, nicht der
    // naechste). Die Buehne kennt so Ort und Seite schon vorher und springt beim Abflug nicht um.
    if (seen == Fx::Timeline::Seen::Chanting || seen == Fx::Timeline::Seen::Charging)
    {
        c.behind = false;
        for (s32 i = 0; i < gBaseAliveGameObjects_4FC8A0->Size(); i++)
        {
            BaseAliveGameObject* pObj = gBaseAliveGameObjects_4FC8A0->ItemAt(i);
            if (!pObj || pObj->field_4_typeId != Types::eSlig_88 || pObj->field_100_health <= FP_FromInteger(0) || !pObj->field_10A_flags.Get(Flags_10A::e10A_Bit1_Can_Be_Possessed)
                || !OnActivePath(*pObj) || CoopPossessionTaken(pObj, &abe) || !SameCameraCell(CoopCellOf(*pObj), CoopCellOf(abe)))
            {
                continue;
            }
            c.victim = World(*pObj);
            c.victimDir = Facing(*pObj);
            c.behind = pObj->field_A8_xpos != abe.field_A8_xpos && (pObj->field_A8_xpos < abe.field_A8_xpos) == (Facing(abe) > 0);
            break;
        }
    }

    c.pVictim = nullptr;
    BaseAliveGameObject* pControlled = CoopControlled(slot);
    if (seen == Fx::Timeline::Seen::Flying && abe.field_18C_pObjToPossess)
    {
        c.pVictim = abe.field_18C_pObjToPossess;
    }
    else if (possessed && pControlled && pControlled != &abe)
    {
        c.pVictim = pControlled;
    }
    if (c.pVictim && c.pVictim->field_6_flags.Get(BaseGameObject::eDead_Bit3))
    {
        c.pVictim = nullptr;
    }
    if (c.pVictim)
    {
        c.victim = World(*c.pVictim);
        c.victimDir = Facing(*c.pVictim);
        if (seen == Fx::Timeline::Seen::Flying && c.pVictim->field_A8_xpos != abe.field_A8_xpos)
        {
            c.behind = (c.pVictim->field_A8_xpos < abe.field_A8_xpos) == (Facing(abe) > 0);
        }
    }
}

} // namespace

void CoopChantBeginDraw()
{
    sRestore.clear();
    sHidden.clear();
    const bool step = gnFrameCount_507670 != sLastFrame;
    const bool jumped = step && gnFrameCount_507670 != sLastFrame + 1; // neues Spiel, Spielstand geladen
    sLastFrame = gnFrameCount_507670;

    bool any = false;
    for (u32 slot = 0; slot < kMaxCoopPlayers; ++slot)
    {
        Chanter& c = sChanters[slot];
        c.draw = false;
        Abe* pAbe = Coop().mPlayers.HeroAt(slot);
        const s32 effect = pAbe ? CoopProfile(slot).chant : 0;
        if (jumped || !pAbe || effect == 0 || pAbe->field_6_flags.Get(BaseGameObject::eDead_Bit3))
        {
            c.line = {};
            c.pOrbs = nullptr;
            c.pVictim = nullptr;
            if (!pAbe || effect == 0)
            {
                continue;
            }
        }
        any = true;
        Follow(c, slot, *pAbe, step);

        if (c.line.Visible() && OnActivePath(*pAbe))
        {
            Fx::State s;
            const Fx::Vec at = World(*pAbe);
            s.t = c.line.t;
            s.osc = c.line.osc;
            s.fade = c.line.fade;
            s.abe.foot = ToScreen(at.x, at.y);
            s.abe.scale = ToFloat(pAbe->field_BC_sprite_scale);
            s.abe.dir = Facing(*pAbe);
            s.victim = ToScreen(c.victim.x, c.victim.y);
            s.victimDir = c.victimDir;
            s.behind = c.behind;
            // nur wenn Abe in diesem Bild steht
            if (s.abe.scale > 0.1f && s.abe.foot.x > -20 && s.abe.foot.x < 660 && s.abe.foot.y > 0 && s.abe.foot.y < 540)
            {
                if (!c.painter)
                {
                    c.painter = std::make_unique<Fx::Painter>();
                }
                c.look = c.painter->Draw(effect, s, effect == 5 ? GhostFor(s.t, s.osc) : nullptr);
                c.draw = true;
            }
        }

        Remember(*pAbe);
        Tint(*pAbe, effect);
        if (c.pVictim)
        {
            Remember(*c.pVictim);
            Tint(*c.pVictim, effect);
            if (c.draw)
            {
                c.pVictim->field_CA_xOffset += static_cast<s16>(c.look.jerkX * 23 / 40);
                c.pVictim->field_C8_yOffset += static_cast<s16>(c.look.jerkY / 2);
            }
        }
        if (c.pOrbs)
        {
            Hide(c.pOrbs);
        }
    }

    // Einzelfunken aus Abe::New_RandomizedChant_Particle: am Bild und am Ort (um einen Abe mit Effekt) zu erkennen
    for (s32 i = 0; any && i < gObjList_drawables_504618->Size(); i++)
    {
        BaseGameObject* pObj = gObjList_drawables_504618->ItemAt(i);
        if (!pObj)
        {
            break;
        }
        if (pObj->field_4_typeId != Types::eParticle_93)
        {
            continue;
        }
        Particle* pParticle = static_cast<Particle*>(pObj);
        if (pParticle->field_10_anim.field_18_frame_table_offset != kOrbFrameTable || pParticle->field_C0_r != 128)
        {
            continue;
        }
        s32 nearest = -1;
        FP best = FP_FromInteger(0);
        for (u32 slot = 0; slot < kMaxCoopPlayers; ++slot)
        {
            Abe* pAbe = Coop().mPlayers.HeroAt(slot);
            if (!pAbe)
            {
                continue;
            }
            const FP dx = FP_Abs(pParticle->field_A8_xpos - pAbe->field_A8_xpos), dy = pAbe->field_AC_ypos - pParticle->field_AC_ypos;
            if (dx <= FP_FromInteger(24) && dy >= FP_FromInteger(0) && dy <= FP_FromInteger(70) && (nearest < 0 || dx < best))
            {
                nearest = static_cast<s32>(slot);
                best = dx;
            }
        }
        if (nearest >= 0 && CoopProfile(static_cast<u32>(nearest)).chant != 0)
        {
            Hide(pParticle);
        }
    }
}

// Bilder der Faehigkeiten (CoopAbility.hpp)
static void DrawAbilities(PrimHeader** ppOt)
{
    static Fx::Stage sStage;
    static Sheet sBack, sFront;
    const std::vector<AbilityView> views = CoopAbilityViews();
    std::vector<AbilityRadarDot> dots;
    const bool radar = CoopAbilityRadar(dots);
    if (views.empty() && !radar)
    {
        return;
    }
    Fx::AbilityBegin(sStage, static_cast<float>(gnFrameCount_507670 % 100000) / 2);
    for (const AbilityView& v : views)
    {
        Fx::AbilityShape a;
        a.mark = static_cast<s32>(v.mark);
        a.p = ToScreen(static_cast<float>(v.x), static_cast<float>(v.y));
        a.q = v.mark == AbilityMark::Gift ? Fx::Vec{static_cast<float>(v.x2), 0} : ToScreen(static_cast<float>(v.x2), static_cast<float>(v.y2));
        a.age = static_cast<float>(v.age);
        a.left = static_cast<float>(v.left);
        a.dir = static_cast<float>(v.dir);
        a.s = v.half ? 0.5f : 1.0f;
        if ((a.p.x > -200 && a.p.x < 840 && a.p.y > -60 && a.p.y < 620) || (v.mark == AbilityMark::Bridge && a.q.x > 0 && a.p.x < 640 && a.p.y > 0 && a.p.y < 520))
        {
            Fx::DrawAbility(sStage, a);
        }
    }
    if (radar)
    {
        std::vector<Fx::RadarDot> map;
        for (const AbilityRadarDot& p : dots)
        {
            map.push_back({static_cast<float>(p.cellX), static_cast<float>(p.cellY), static_cast<float>(p.x) / 368.0f, static_cast<float>(p.y) / 240.0f, p.kind});
        }
        Fx::DrawRadar(sStage, map);
    }
    for (Sheet* sheet : {&sBack, &sFront})
    {
        const bool front = sheet == &sFront;
        sheet->lights = sStage.Lights(front);
        sheet->flash = front ? static_cast<s32>(sStage.look.flash * 150) : 0;
        sheet->Measure();
        if (sheet->x1 < sheet->x0)
        {
            continue;
        }
        sheet->prim.mData = sheet;
        sheet->prim.mDraw = &DrawSheet;
        sheet->prim.mPrimHeader.rgb_code.code_or_pad = PrimTypeCodes::eCoopLight;
        OrderingTable_Add_498A80(OtLayer(ppOt, front ? Layer::eLayer_Foreground_36 : Layer::eLayer_DoorFlameRollingBallPortalClip_Half_31), &sheet->prim.mPrimHeader);
        pScreenManager_4FF7C8->InvalidateRect_406E40(sheet->x0, sheet->y0, sheet->x1, sheet->y1, pScreenManager_4FF7C8->field_2E_idx);
    }
}

void CoopChantEndDraw(PrimHeader** ppOt)
{
    DrawAbilities(ppOt);

    for (BaseGameObject* pObj : sHidden)
    {
        pObj->field_6_flags.Set(BaseGameObject::eDrawable_Bit4);
    }
    for (size_t i = sRestore.size(); i-- > 0;) // rueckwaerts: ein Objekt kann doppelt gemerkt sein
    {
        const Restore& r = sRestore[i];
        r.pObj->field_C0_r = r.r;
        r.pObj->field_C2_g = r.g;
        r.pObj->field_C4_b = r.b;
        r.pObj->field_CA_xOffset = r.x;
        r.pObj->field_C8_yOffset = r.y;
    }

    for (u32 slot = 0; slot < kMaxCoopPlayers; ++slot)
    {
        Chanter& c = sChanters[slot];
        if (!c.draw)
        {
            continue;
        }
        const Abe* pAbe = Coop().mPlayers.HeroAt(slot);
        const bool half = pAbe && pAbe->field_BC_sprite_scale < FP_FromInteger(1);
        c.back.lights = c.painter->Back();
        c.back.dark = c.look.dark;
        c.front.lights = c.painter->Front();
        c.front.flash = static_cast<s32>(c.look.flash * 150);
        for (Sheet* sheet : {&c.back, &c.front})
        {
            sheet->Measure();
            if (sheet->x1 < sheet->x0)
            {
                continue;
            }
            Layer layer = half ? Layer::eLayer_DoorFlameRollingBallPortalClip_12 : Layer::eLayer_DoorFlameRollingBallPortalClip_Half_31; // eins hinter Abe
            if (sheet == &c.front)
            {
                layer = half ? Layer::eLayer_Foreground_Half_17 : Layer::eLayer_Foreground_36; // wie die Funken des Originals
            }
            sheet->prim.mData = sheet;
            sheet->prim.mDraw = &DrawSheet;
            sheet->prim.mPrimHeader.rgb_code.code_or_pad = PrimTypeCodes::eCoopLight;
            OrderingTable_Add_498A80(OtLayer(ppOt, layer), &sheet->prim.mPrimHeader);
            pScreenManager_4FF7C8->InvalidateRect_406E40(sheet->x0, sheet->y0, sheet->x1, sheet->y1, pScreenManager_4FF7C8->field_2E_idx);
        }
    }
}

void CoopChantPreview(u32* argb, s32 side, s32 effect, s32 ms, const Fx::Frame& abe, s32 left, s32 top, s32 right, s32 bottom, bool front)
{
    static std::unique_ptr<Fx::Painter> sPainters[2];
    static Fx::Look sLooks[2];
    std::unique_ptr<Fx::Painter>& painter = sPainters[side];
    if (!painter)
    {
        painter = std::make_unique<Fx::Painter>();
    }
    if (!front) // kommt zuerst: beide Haelften auf einmal rechnen
    {
        Fx::State s;
        s.t = std::min(Fx::kRelease, ms * 0.03f);
        s.osc = ms * 0.015f;
        s.abe = abe;
        s.victim = {abe.foot.x + abe.dir * 300, abe.foot.y};
        sLooks[side] = painter->Draw(effect, s, effect == 5 ? GhostFor(s.t, s.osc) : nullptr);
    }
    Sheet sheet;
    sheet.lights = front ? painter->Front() : painter->Back();
    sheet.dark = front ? 0 : sLooks[side].dark;
    sheet.Measure();
    static s32 rgb[Fx::kW * 3];
    const s32 keep = static_cast<s32>(256 * (1.0f - sheet.dark));
    for (s32 y = std::max(top, sheet.y0 * 2); y <= std::min(bottom, sheet.y1 * 2 + 1); ++y)
    {
        sheet.Row(y / 2, rgb);
        for (s32 x = std::max(left, sheet.x0); x <= std::min(right, sheet.x1); ++x)
        {
            u32& p = argb[y * Fx::kW + x];
            const auto channel = [&](u32 shift, s32 plus) { return static_cast<u32>(std::min(255, static_cast<s32>((p >> shift) & 255u) * keep / 256 + plus)) << shift; };
            p = 0xFF000000u | channel(16, rgb[x * 3]) | channel(8, rgb[x * 3 + 1]) | channel(0, rgb[x * 3 + 2]);
        }
    }
}

} // namespace AO
