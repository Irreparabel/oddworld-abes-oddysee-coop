#pragma once

#include "ChantLight.hpp"
#include "ChantHalloween.hpp"
#include "ChantWinter.hpp"
#include "ChantPiraten.hpp"
#include "ChantCyber.hpp"
#include "ChantAegypten.hpp"
#include "ChantWeltraum.hpp"
#include "ChantMittelalter.hpp"
#include "ChantWestern.hpp"
#include "ChantDschungel.hpp"
#include "ChantSuess.hpp"
#include "ChantZirkus.hpp"
#include "ChantJapan.hpp"
#include "ChantGriechenland.hpp"
#include "ChantGarten.hpp"
#include "ChantUrzeit.hpp"

// COOP: alle Chant-Effekte hinter AbeProfile::chant und ihr Zeitverlauf. Header-only und engine-frei.
namespace Netplay {
namespace Chant {

constexpr s32 kFirstThemed = 6; // davor: 0 = Original, 1..5 = VOEGEL bis SHRYKULL
constexpr s32 kPerTheme = 6;
constexpr s32 kThemes = 5; // Halloween, Winter, Piraten, Cyber, Aegypten
constexpr s32 kFirstNew = kFirstThemed + kThemes * kPerTheme;
constexpr s32 kPerNew = 5;
constexpr s32 kNewThemes = 10; // ab Weltraum
constexpr s32 kEffects = kFirstNew + kNewThemes * kPerNew;

// Flackerfarbe von Abe und Opfer (128 = unveraendert)
inline Color Flicker(s32 effect)
{
    constexpr Color k[kEffects] = {
        {128, 255, 255}, {192, 173, 102}, {58, 141, 218}, {218, 134, 64}, {192, 77, 205}, {115, 218, 90},
        {230, 128, 45}, {243, 51, 58}, {77, 230, 64}, {102, 141, 230}, {141, 166, 205}, {64, 141, 243},
        {77, 160, 243}, {141, 166, 218}, {218, 166, 90}, {77, 218, 179}, {141, 179, 230}, {77, 154, 243},
        {77, 218, 141}, {179, 77, 192}, {90, 154, 218}, {243, 141, 51}, {230, 186, 64}, {64, 179, 218},
        {218, 64, 192}, {141, 218, 154}, {218, 154, 64}, {243, 51, 45}, {230, 218, 51}, {230, 77, 192},
        {230, 173, 64}, {218, 166, 64}, {166, 192, 115}, {90, 230, 154}, {243, 166, 51}, {243, 179, 64},
        {166, 179, 218}, {77, 230, 141}, {154, 128, 243}, {102, 243, 64}, {243, 141, 64},
        {141, 166, 243}, {218, 115, 218}, {255, 115, 38}, {128, 154, 255}, {102, 205, 90},
        {243, 166, 77}, {205, 179, 141}, {115, 230, 77}, {205, 154, 102}, {90, 166, 255},
        {243, 154, 51}, {230, 141, 90}, {128, 230, 90}, {205, 90, 218}, {90, 205, 154},
        {230, 154, 102}, {230, 102, 154}, {205, 179, 192}, {230, 115, 179}, {230, 115, 192},
        {230, 205, 128}, {230, 166, 102}, {243, 192, 64}, {255, 141, 51}, {230, 205, 115},
        {141, 128, 218}, {255, 64, 38}, {90, 166, 255}, {64, 179, 243}, {243, 166, 77},
        {115, 192, 115}, {230, 128, 77}, {230, 166, 64}, {179, 192, 255}, {255, 179, 64},
        {218, 115, 192}, {218, 154, 102}, {243, 179, 51}, {166, 128, 230}, {243, 115, 51},
        {230, 128, 64}, {205, 166, 102}, {218, 154, 90}, {115, 218, 192}, {128, 179, 243},
    };
    return k[effect >= 0 && effect < kEffects ? effect : 0];
}

class Painter final
{
public:
    // Ebenen des letzten Draw
    std::vector<Light*> Back()
    {
        return mThemed ? mStage.Lights(false) : std::vector<Light*>{&mBack[0], &mBack[1], &mBack[2]};
    }

    std::vector<Light*> Front()
    {
        return mThemed ? mStage.Lights(true) : std::vector<Light*>{&mFront[0], &mFront[1], &mFront[2]};
    }

    // effect wie AbeProfile::chant. ghost nur fuer den Shrykull, darf fehlen.
    Look Draw(s32 effect, const State& s, const Ghost* ghost = nullptr)
    {
        mThemed = effect >= kFirstThemed && effect < kEffects;
        if (mThemed)
        {
            mStage.Begin(s);
            if (s.t < kEnd && s.fade > 0)
            {
                const bool neu = effect >= kFirstNew;
                const s32 n = neu ? (effect - kFirstNew) % kPerNew : (effect - kFirstThemed) % kPerTheme;
                switch (neu ? kThemes + (effect - kFirstNew) / kPerNew : (effect - kFirstThemed) / kPerTheme)
                {
                    case 0:
                        DrawHalloween(n, mStage);
                        break;
                    case 1:
                        DrawWinter(n, mStage);
                        break;
                    case 2:
                        DrawPiraten(n, mStage);
                        break;
                    case 3:
                        DrawCyber(n, mStage);
                        break;
                    case 4:
                        DrawAegypten(n, mStage);
                        break;
                    case 5:
                        DrawWeltraum(n, mStage);
                        break;
                    case 6:
                        DrawMittelalter(n, mStage);
                        break;
                    case 7:
                        DrawWestern(n, mStage);
                        break;
                    case 8:
                        DrawDschungel(n, mStage);
                        break;
                    case 9:
                        DrawSuess(n, mStage);
                        break;
                    case 10:
                        DrawZirkus(n, mStage);
                        break;
                    case 11:
                        DrawJapan(n, mStage);
                        break;
                    case 12:
                        DrawGriechenland(n, mStage);
                        break;
                    case 13:
                        DrawGarten(n, mStage);
                        break;
                    default:
                        DrawUrzeit(n, mStage);
                        break;
                }
            }
            return mStage.look;
        }
        mS = s;
        mO = s.osc;
        const Vec v = s.abe.ToLocal(s.victim);
        mV = v;
        const float vd = s.victimDir * s.abe.dir; // Blick des Opfers, relativ zu Abes Richtung
        mVd = vd;
        mHead = {v.x + 22 * vd, v.y - 62};
        mMid = {v.x + 2 * vd, v.y - 44};
        mQ = v.x >= 0 ? 1.0f : -1.0f;
        mTop = (14.0f - s.abe.foot.y) / s.abe.scale;
        for (Light* l : {&mBack[0], &mBack[1], &mBack[2], &mFront[0], &mFront[1], &mFront[2]})
        {
            l->Begin(s.abe, s.fade, {}, {}, 0, 0);
        }
        mLook = {};
        if (s.t < kEnd && s.fade > 0)
        {
            switch (effect)
            {
                case 0:
                    Sparks();
                    break;
                case 1:
                    Birds();
                    break;
                case 2:
                    Hands();
                    break;
                case 3:
                    Echo();
                    break;
                case 4:
                    Puppet();
                    break;
                case 5:
                    Shrykull(ghost);
                    break;
                default:
                    break;
            }
        }
        return mLook;
    }

private:
    static constexpr Vec kHand = {24, -54};
    static constexpr Vec kMouth = {18, -66};

    void Set(Light& l, Color core, Color glow, s32 reach, float gain)
    {
        l.Begin(mS.abe, mS.fade, core, glow, reach, gain);
    }

    // -- 0: Original, nur fuer die Vorschau im Erstellungsbildschirm (im Spiel zeichnet es die Engine) --
    void Sparks()
    {
        Set(mBack[0], {60, 170, 170}, {10, 70, 80}, 1, 2.2f);
        Set(mFront[0], {170, 255, 255}, {20, 110, 120}, 1, 2.4f);
        for (s32 i = 0; i < 14; ++i)
        {
            Rnd g(7, i);
            const float a = g.Range(0, 6.28f) + mO * g.Range(0.3f, 0.42f);
            const Vec p{4 + g.Range(62, 76) * std::cos(a), -70 + g.Range(-22, 22) + 18 * std::sin(a)};
            Light& l = std::sin(a) > -0.2f ? mFront[0] : mBack[0];
            l.Dot(p, 1.6f + 1.4f * std::sin(mO * 1.1f + i), 235 * Ease(mS.t, i * 4.0f, i * 4.0f + 4));
        }
    }

    // -- 1: Geistervoegel --
    bool BirdAt(s32 i, float back, Vec& p, float& depth) const
    {
        const float t = mS.t - back;
        const float o = mO - back * 0.5f;
        Rnd g(11, i);
        const float born = 4.0f * i;
        const float r = g.Range(48, 82), h = g.Range(-125, -30), speed = g.Range(0.16f, 0.24f), a0 = g.Range(0, 6.28f), top = g.Range(-265, -165);
        const float go = kRelease + i;
        const float k = (t - go) / 19.0f;
        if (t < born || k > 1)
        {
            return false;
        }
        const float a = a0 + speed * o;
        const float out = Ease(t, born, born + 14);
        p = {10 + r * out * std::cos(a), h * out + kHand.y * (1 - out) + 12 * out * std::sin(a) + 4 * std::sin(o * 0.3f + i)};
        depth = std::sin(a);
        if (k > 0)
        {
            const float peak = std::max(top, mTop);
            p = Bezier(p, {p.x + 40 * mQ, peak}, {mHead.x - 90 * mQ, peak}, mHead, k * k * (3 - 2 * k));
            depth = 1;
        }
        return true;
    }

    void Birds()
    {
        const float t = mS.t;
        Light &trail = mBack[0], &behind = mBack[1], &ahead = mFront[0];
        Set(trail, {110, 74, 20}, {60, 34, 4}, 1, 1.6f);
        Set(behind, {150, 120, 60}, {70, 40, 8}, 1, 1.6f);
        Set(ahead, {255, 236, 190}, {150, 92, 20}, 1, 1.9f);
        for (s32 i = 0; i < 14; ++i)
        {
            Vec p, q;
            float z = 0, zq = 0;
            if (!BirdAt(i, 0, p, z))
            {
                continue;
            }
            if (!BirdAt(i, 2, q, zq))
            {
                q = {p.x - 1, p.y};
            }
            Light& l = z > -0.2f ? ahead : behind;
            const float d = std::atan2(p.y - q.y, p.x - q.x), c = std::cos(d), s = std::sin(d);
            const float up = c >= 0 ? 1.0f : -1.0f, size = 1 + 0.16f * z;
            const auto P = [&](float x, float y) { return Vec{p.x + size * (x * c - y * up * s), p.y + size * (x * s + y * up * c)}; };
            const float flap = std::sin(mO * 1.9f + i * 1.7f);
            l.Poly({P(7, 0), P(3, -2), P(-4, -1), P(-9, -3), P(-8, 0), P(-9, 2), P(-3, 2), P(3, 2)});
            for (const float side : {-1.0f, 1.0f})
            {
                const float y = -11 * flap * (side > 0 ? 1.0f : 0.8f) - 1;
                l.Poly({P(3, -1), P(1 + side, y * 0.7f), P(-4 + 2 * side, y * 1.15f), P(-3, y * 0.45f), P(-4, 0)}, side > 0 ? 255.0f : 166.0f);
            }
            Vec last = p;
            for (s32 k = 1; k < 9; ++k)
            {
                Vec n;
                float zn = 0;
                if (!BirdAt(i, static_cast<float>(k), n, zn))
                {
                    break;
                }
                trail.Line(last, n, 150 * (1 - k / 9.0f));
                last = n;
            }
        }
        // Federn: beim Einschlag platzen sie auf und schaukeln zu Boden
        for (s32 i = 0; i < 22; ++i)
        {
            Rnd g(12, i);
            const float u = t - (kRelease + 19 + i * 0.75f);
            if (u < 0 || u >= 52)
            {
                continue;
            }
            const float a = g.Range(-kPi, 0), speed = g.Range(20, 62), k = 1 - std::exp(-u / 5);
            const float x = mHead.x + speed * std::cos(a) * k + 7 * std::sin(u * 0.2f + i);
            const float y = std::min(mV.y - 1, mHead.y + speed * std::sin(a) * k + u * 1.7f);
            const float r = 0.7f * std::cos(u * 0.2f + i), c = 6 * std::cos(r), s = 6 * std::sin(r);
            ahead.Poly({{x - c, y - s}, {x + s * 0.3f, y - 2 * std::cos(r)}, {x + c, y + s}, {x - s * 0.3f, y + 2 * std::cos(r)}}, 235 * (1 - Ease(u, 34, 52)));
        }
        const float k = Ease(t, kRelease + 17, kHit) * (1 - Ease(t, kHit, kHit + 16));
        if (k > 0)
        {
            ahead.Dot(mHead, 9 * k, 200 * k);
        }
        // Lichtfluegel hinter dem Opfer, solange es flackert
        const float w = Ease(t, kHit, kHit + 8) * (1 - Ease(t, kEnd - 26, kEnd - 8));
        for (const float side : {-1.0f, 1.0f})
        {
            for (s32 n = 0; w > 0 && n < 6; ++n)
            {
                const float a = -0.25f - n * 0.22f + 0.12f * std::sin(mO * 0.5f), l = (62 - n * 6) * w;
                const Vec o{mMid.x + side * 4, mMid.y - 10};
                behind.Path({o, {o.x + side * l * 0.5f * std::cos(a), o.y + l * 0.75f * std::sin(a) - 6}, {o.x + side * l * std::cos(a), o.y + l * std::sin(a) + 6}}, 230 * w, 3);
            }
        }
    }

    // -- 2: Geisterhaende --
    // Ballen, drei Finger, Daumen. a = Richtung der Finger, close = Griff.
    static void Hand(Light& l, Vec p, float a, float s, float v, float close, float side)
    {
        const float ca = std::cos(a), sa = std::sin(a);
        const auto P = [&](float x, float y) { return Vec{p.x + s * (x * ca - y * side * sa), p.y + s * (x * sa + y * side * ca)}; };
        l.Poly({P(-3, -2.5f), P(1, -4), P(5, -3.8f), P(6, 0), P(5, 3.8f), P(1, 4), P(-3, 2.5f)}, v);
        for (s32 n = -1; n <= 1; ++n)
        {
            const float spread = 0.32f * n, len = n == 0 ? 9.5f : 8.0f, bend = spread + close * 1.55f;
            const Vec m{5 + len * 0.5f * std::cos(spread), 3.0f * n + len * 0.5f * std::sin(spread)};
            const Vec e{m.x + len * 0.55f * std::cos(bend), m.y + len * 0.55f * std::sin(bend)};
            l.Path({P(4, 3.0f * n), P(m.x, m.y), P(e.x, e.y)}, v, s * 2.3f);
        }
        l.Path({P(0, 3), P(3, 7.5f), P(6 + close, 9 - 2 * close)}, v, s * 2.2f);
    }

    // Arm vom Boden bis zur Hand, unten durchsichtig. Liefert die Richtung am Handgelenk.
    static float Arm(Light& l, Vec foot, Vec p, float s, float v, float bend)
    {
        const Vec c{(foot.x + p.x) / 2 + bend, (foot.y + p.y) / 2};
        Vec last = foot, before = foot;
        for (s32 k = 1; k <= 10; ++k)
        {
            const Vec n = Bezier(foot, c, c, p, k / 10.0f);
            l.Line(last, n, v * (0.07f + 0.05f * k), s * (2 + 0.22f * k));
            before = k == 9 ? last : before;
            last = n;
        }
        return std::atan2(p.y - before.y, p.x - before.x);
    }

    void Hands()
    {
        const float t = mS.t;
        Light &fog = mBack[0], &behind = mBack[1], &ahead = mFront[0];
        Set(fog, {0, 0, 0}, {16, 80, 120}, 3, 1.8f);
        Set(behind, {24, 84, 120}, {6, 34, 66}, 1, 1.6f);
        Set(ahead, {70, 190, 220}, {12, 74, 120}, 1, 1.7f);
        fog.Line({-80, 0}, {105, 0}, 170 * Ease(t, 0, 30) * (1 - Ease(t, kRelease, kRelease + 14)), 14);
        for (s32 i = 0; i < 11; ++i) // sammeln: rund um Abe
        {
            const float up = Ease(t, 5.0f * i, 5.0f * i + 18) * (1 - Ease(t, kRelease - 2 + i % 4, kRelease + 9 + i % 4));
            if (up <= 0)
            {
                continue;
            }
            Rnd g(21, i);
            const float side = i % 2 ? -1.0f : 1.0f;
            const float x = 8 + side * (16 + 7.2f * i), sway = 10 * std::sin(mO * 0.3f + i * 1.3f) * up;
            const Vec p{x + sway, 3 - g.Range(40, 92) * up};
            Light& l = i % 3 == 0 ? behind : ahead;
            float a = Arm(l, {x, 3}, p, 1.05f, 235, -sway * 0.6f);
            a = -kPi / 2 + (a + kPi / 2) * Ease(up, 0.3f, 0.8f);
            if (up > 0.2f)
            {
                Hand(l, p, a + 0.25f * std::sin(mO * 0.4f + i), 1.15f, 235, 0.25f + 0.25f * std::sin(mO * 0.5f + i), side);
            }
        }
        for (s32 i = 0; i < 12; ++i) // los: eine Welle laeuft am Boden zum Opfer
        {
            const float t0 = kRelease + 3 + i * 1.35f, k = i / 11.0f;
            const float up = Ease(t, t0, t0 + 3) * (1 - Ease(t, t0 + 4, t0 + 9));
            if (up > 0)
            {
                const float x = 40 * mQ + (mV.x - 60 * mQ) * k, floor = 3 + mV.y * k;
                const Vec p{x + 12 * mQ * Ease(t, t0, t0 + 9), floor - (30 + 9 * (i % 3)) * up};
                const float a = Arm(ahead, {x - 6 * mQ, floor}, p, 1, 230, -4 * mQ);
                Hand(ahead, p, a + 0.5f * mQ, 1.05f, 240, 0.35f * Ease(t, t0 + 2, t0 + 8), mQ);
            }
        }
        const float fade = 1 - Ease(t, kHit + 12, kHit + 32); // Zugriff: zwei grosse Haende
        const float rise = Ease(t, kRelease + 16, kRelease + 24), shut = Ease(t, kRelease + 23, kHit);
        for (const float side : {-1.0f, 1.0f})
        {
            if (rise * fade > 0)
            {
                Light& l = side < 0 ? ahead : behind;
                const Vec p{mMid.x + side * (60 - 18 * shut), mV.y + 6 - (72 - 8 * shut) * rise};
                Arm(l, {mMid.x + side * 66, mV.y + 6}, p, 2.6f, 235 * fade, side * 14);
                Hand(l, p, -kPi / 2 - side * (0.65f * shut - 0.12f), 2.8f, 225 * fade, 0.5f * shut, -side);
            }
        }
        const float v = Ease(t, kHit + 14, kHit + 24) * (1 - Ease(t, kEnd - 14, kEnd - 4)); // Handabdruck glueht nach
        if (v > 0)
        {
            Set(mFront[1], {150, 235, 255}, {30, 130, 190}, 1, 2.2f);
            Hand(mFront[1], {mMid.x, mMid.y - 2}, -kPi / 2 - 0.15f, 1.35f, v * (190 + 65 * std::sin(mO * 0.8f)), 0, 1);
        }
    }

    // -- 3: Urklang, die Spiralen der Felszeichnungen --
    static void Dancer(Light& l, Vec p, float a, float v, float o)
    {
        const float ca = std::cos(a), sa = std::sin(a);
        const auto P = [&](float x, float y) { return Vec{p.x + x * ca - y * sa, p.y + x * sa + y * ca}; };
        const float s = 3 * std::sin(o * 0.7f);
        l.Dot(P(0, -10), 2.4f, v);
        l.Path({P(1, -12), P(4, -15), P(7, -13)}, v);
        l.Line(P(0, -8), P(0, 0), v, 2);
        l.Path({P(-6, -9 - s), P(0, -6), P(6, -9 + s)}, v);
        l.Path({P(-4 - s * 0.4f, 7), P(0, 0), P(4 + s * 0.4f, 7)}, v);
    }

    void Echo()
    {
        const float t = mS.t;
        Light &back = mBack[0], &front = mFront[0];
        Set(back, {200, 104, 26}, {92, 34, 4}, 1, 1.7f);
        Set(front, {255, 190, 90}, {150, 60, 8}, 1, 1.8f);
        const Vec c{8, -66};
        const float on = 1 - Ease(t, kRelease + 2, kRelease + 12);
        const float beat = std::max(0.0f, 1 - std::fmod(mO, 10.0f) / 6);
        for (s32 n = 0; on > 0 && n < 6; ++n)
        {
            const float v = Ease(t, 9.0f * n, 9.0f * n + 10) * on;
            if (v > 0)
            {
                const float r = 26 + 15 * n + 4 * beat * (1 - n / 8.0f);
                const float a = (n % 2 ? -1.0f : 1.0f) * mO * (0.05f - 0.004f * n) + n * 1.9f;
                back.Ring(c, r, 255 * v * (0.55f + 0.45f * std::max(0.0f, std::sin(mO * 0.63f - n * 0.9f))), n % 2 ? 3.0f : 2.0f, a, a + 5.1f * v, 0.9f, n + 40);
                for (s32 m = 0; m < 3 + n; ++m)
                {
                    const float b = a + 5.35f + m * 0.11f;
                    back.Dot({c.x + r * std::cos(b), c.y + r * std::sin(b)}, 1.3f, 220 * v);
                }
            }
        }
        const float dancers = Ease(t, 40, 54) * on;
        for (s32 m = 0; dancers > 0 && m < 8; ++m)
        {
            const float a = m * kPi / 4 + mO * 0.045f;
            const Vec p{c.x + 122 * std::cos(a), c.y + 122 * std::sin(a)};
            if (p.y < -4)
            {
                Dancer(back, p, a + kPi / 2, 255 * dancers, mO + m * 3);
            }
        }
        const float amp = on * Ease(t, 0, kRelease) * 15; // Staub tanzt als stehende Welle
        for (s32 n = 0; on > 0 && n < 64; ++n)
        {
            front.Dot({-113 + n * 3.9f, -2 - amp * std::fabs(std::sin(n * 0.29f)) * std::fabs(std::sin(mO * 0.85f)) * (1 - std::fabs(n - 32.0f) / 40)}, 0.6f, 180 * on * Ease(t, 0, 10));
        }
        const float d = std::atan2(mHead.y - kMouth.y, mHead.x - kMouth.x);
        for (s32 n = 0; n < 9; ++n) // Schallboegen zum Opfer
        {
            const float k = (t - (kRelease + 2 + n * 2)) / 15;
            if (k >= 0 && k <= 1)
            {
                const Vec p = Mix(kMouth, mHead, k);
                const float r = 14 + 58 * std::pow(std::max(0.0f, std::sin(kPi * std::min(1.0f, k * 1.05f))), 0.8f);
                front.Ring({p.x - r * 0.75f * std::cos(d), p.y - r * 0.75f * std::sin(d)}, r, 255 * (1 - 0.3f * k), n % 3 == 0 ? 3.0f : 2.0f, d - 0.85f, d + 0.85f, 0.6f, n);
            }
        }
        for (s32 n = 0; n < 5; ++n) // Kreise ziehen sich in seinen Kopf
        {
            const float k = (t - (kRelease + 18 + 3 * n)) / 9;
            if (k >= 0 && k <= 1)
            {
                front.Ring(mHead, 48 * (1 - k) + 3, 240, 2, mO * 0.3f, mO * 0.3f + 5.3f, 0.6f, n);
            }
        }
        for (s32 n = 0; n < 4; ++n) // danach hallt er selbst nach
        {
            const float k = (t - (kHit + 2 + 11 * n)) / 20;
            if (k >= 0 && k <= 1)
            {
                back.Ring(mHead, 8 + 68 * k, 255 * std::pow(1 - k, 0.8f), 2, n + mO * 0.06f, n + mO * 0.06f + 5.3f, 0.8f, n + 9);
            }
        }
    }

    // -- 4: Marionette --
    void Puppet()
    {
        const float t = mS.t;
        Light &wood = mFront[0], &thread = mFront[1];
        Set(wood, {235, 150, 255}, {110, 20, 130}, 1, 1.8f);
        Set(thread, {190, 110, 220}, {80, 14, 100}, 1, 1.2f);
        const float out = 1 - Ease(t, kEnd - 24, kEnd - 8);
        const bool caught = t > kHit;
        const float calm = 1 - Ease(t, kEnd - 30, kEnd - 14);
        if (caught && t < kEnd - 22)
        {
            mLook.jerkX = 3 * std::sin(mO * 0.9f);
            mLook.jerkY = -std::max(0.0f, 9 * std::sin(mO * 1.8f));
        }
        // Das Spielkreuz haengt erst ueber Abe und schwebt dann ueber das Opfer
        const Vec from{26, std::max(-180 - 5 * std::sin(mO * 0.25f), mTop + 16)}, to{mV.x, std::max(mV.y - 198, mTop + 16)};
        const float peak = std::max(std::min(from.y, to.y) - 70, mTop);
        Vec c = Bezier(from, {from.x + 90 * mQ, peak}, {to.x - 120 * mQ, peak}, to, Ease(t, kRelease + 1, kRelease + 20));
        const float swing = caught ? 0.9f : 0.25f;
        const float tilt = 0.22f * std::sin(mO * swing) * calm;
        if (caught)
        {
            c = {c.x + 10 * std::sin(mO * 0.9f) * calm, c.y + 5 * std::sin(mO * 1.8f) * calm};
        }
        const auto P = [&](float x, float y) { return Vec{c.x + x * std::cos(tilt) - y * std::sin(tilt), c.y + x * std::sin(tilt) + y * std::cos(tilt)}; };
        const Vec ends[5] = {P(-44, 3), P(-27, -5), P(0, 0), P(27, 5), P(44, -3)};

        for (s32 n = 0; out > 0 && n < 5; ++n) // Faeden steigen aus Abes Fingern
        {
            const float k = Ease(t, 5.0f * n, 5.0f * n + 21);
            if (k <= 0)
            {
                continue;
            }
            const Vec f{kHand.x + 3 * n - 6, kHand.y - std::fabs(n - 2.0f) + 2 * std::sin(mO * 0.6f + n)};
            const Vec q = ends[n];
            const float sag = 26 * Ease(t, kRelease, kRelease + 18) + 6 * std::sin(mO * 0.3f + n);
            const Vec c1{f.x + 14 * std::sin(mO * 0.2f + n * 2) * (1 - k * 0.5f), f.y - 50}, c2{f.x + (q.x - f.x) * 0.7f, q.y + sag};
            Vec last = f;
            for (s32 m = 1; m <= 24; ++m)
            {
                const Vec p = Bezier(f, c1, c2, q, k * m / 24);
                thread.Line(last, p, 185 * out);
                last = p;
            }
            const float pearl = std::fmod(mO * 0.06f + n * 0.2f, 1.0f);
            if (pearl < k)
            {
                wood.Dot(Bezier(f, c1, c2, q, pearl), 1.6f, 255 * out);
            }
        }
        const float weave = Ease(t, 24, 54) * out;
        if (weave > 0)
        {
            const auto beam = [&](Vec a, Vec b, float w) {
                const Vec m = Mix(a, b, 0.5f);
                wood.Line(Mix(m, a, weave), Mix(m, b, weave), 235 * weave, w);
            };
            beam(P(-46, 3), P(46, -3), 5);
            beam(P(-28, -6), P(28, 6), 4);
            beam(P(0, -13), P(0, 13), 5);
            const float drop = Ease(t, kRelease + 14, kHit), taut = Ease(t, kHit - 4, kHit);
            constexpr Vec kLimbs[5] = {{-20, -68}, {-28, -44}, {-6, -36}, {10, -58}, {21, -26}}; // Kopf, Haende, Huefte ... bei Blick nach links
            for (s32 n = 0; n < 5; ++n)
            {
                const Vec e = ends[n];
                wood.Dot(e, 3 * weave, 255 * weave);
                const Vec& limb = kLimbs[mVd < 0 ? n : 4 - n]; // Faeden nicht ueberkreuzen
                const Vec hook{mV.x - mVd * limb.x + mLook.jerkX * mS.abe.dir / mS.abe.scale, mV.y + limb.y + mLook.jerkY / mS.abe.scale};
                const Vec loose{e.x + 9 * std::sin(mO * 0.32f + n * 1.4f), e.y + 34 + 5 * (n % 2)};
                const Vec q = Mix(loose, hook, drop);
                const float bow = 16 * (1 - taut) * std::sin(mO * 0.45f + n);
                Vec last = e;
                for (s32 m = 1; m <= 14; ++m)
                {
                    const Vec p = Bezier(e, {e.x + bow, e.y + (q.y - e.y) * 0.3f}, {q.x - bow, e.y + (q.y - e.y) * 0.7f}, q, m / 14.0f);
                    thread.Line(last, p, 215 * weave);
                    last = p;
                }
                wood.Dot(q, 1.6f + 1.6f * drop, 255 * weave);
                const float snap = Ease(t, kHit - 2, kHit) * (1 - Ease(t, kHit, kHit + 10)); // Einrasten
                for (s32 m = 0; snap > 0 && m < 4; ++m)
                {
                    const float a = m * kPi / 2 + 0.4f;
                    wood.Line({hook.x + 5 * std::cos(a), hook.y + 5 * std::sin(a)}, {hook.x + 13 * std::cos(a), hook.y + 13 * std::sin(a)}, 255 * snap);
                }
            }
        }
    }

    // -- 5: Shrykulls Zorn --
    static void Bolt(Light& l, Vec p, Vec q, Rnd& g, float v, float w, float jag, bool fork)
    {
        constexpr s32 kPoints = 33;
        Vec pt[kPoints];
        pt[0] = p;
        pt[kPoints - 1] = q;
        const float len = std::hypot(q.x - p.x, q.y - p.y);
        float off = len * jag;
        for (s32 step = kPoints - 1; step > 1; step /= 2)
        {
            for (s32 i = 0; i + step < kPoints; i += step)
            {
                const Vec a = pt[i], b = pt[i + step];
                const float n = std::max(1.0f, std::hypot(b.x - a.x, b.y - a.y)), o = g.Range(-off, off);
                pt[i + step / 2] = {(a.x + b.x) / 2 - (b.y - a.y) / n * o, (a.y + b.y) / 2 + (b.x - a.x) / n * o};
            }
            off *= 0.52f;
        }
        l.Path(pt, kPoints, v, w);
        for (const s32 m : {7, 13, 21})
        {
            if (fork)
            {
                const float d = std::atan2(q.y - p.y, q.x - p.x) + g.Range(-1, 1);
                Bolt(l, pt[m], {pt[m].x + len * 0.2f * std::cos(d), pt[m].y + len * 0.2f * std::sin(d)}, g, v * 0.6f, 1, 0.2f, false);
            }
        }
    }

    void Shrykull(const Ghost* ghost)
    {
        const float t = mS.t;
        Light &haze = mBack[0], &back = mBack[1], &front = mFront[0];
        Set(haze, {80, 220, 98}, {0, 0, 0}, 0, 0);
        Set(back, {130, 255, 140}, {20, 110, 36}, 1, 1.8f);
        Set(front, {225, 255, 215}, {50, 170, 60}, 1, 2.0f);
        mLook.dark = 0.6f * Ease(t, 0, kRelease - 14) * (1 - Ease(t, kHit + 14, kHit + 40)) * mS.fade;
        mLook.flash = (t == kRelease + 14 ? 0.3f : (t == kHit ? 0.35f : (t == kHit + 1 ? 0.18f : 0.0f))) * mS.fade;

        // Der Geist: flimmernde Zeilen, unten ausgeblendet
        const float rise = Ease(t, 14, kRelease - 6) * (1 - Ease(t, kHit - 4, kHit + 14));
        if (ghost && rise > 0)
        {
            const Frame& f = haze.Where();
            const float zoom = 1.75f * f.scale;
            const Vec foot = f.ToScreen({-6, -22 - 14 * rise});
            const s32 w = static_cast<s32>(ghost->w * zoom), h = static_cast<s32>(ghost->h * zoom);
            const s32 left = static_cast<s32>(f.dir > 0 ? foot.x + ghost->x * zoom : foot.x - ghost->x * zoom - w);
            const s32 top = static_cast<s32>(foot.y / 2 + ghost->y * zoom);
            const float bright = 1.38f * rise * (0.86f + 0.14f * std::sin(mO * 2.3f));
            for (s32 y = 0; y < h; ++y)
            {
                const s32 row = top + y;
                const float cut = std::min(1.0f, std::max(0.0f, (f.foot.y - 6 * f.scale - 2 * row) / (70 * f.scale))) * (row % 2 ? 1.0f : 0.72f) * bright;
                const u8* src = &ghost->light[static_cast<size_t>(std::min(ghost->h - 1, static_cast<s32>(y / zoom))) * ghost->w];
                for (s32 x = 0; cut > 0 && x < w; ++x)
                {
                    const u8 v = src[std::min(ghost->w - 1, static_cast<s32>((f.dir > 0 ? x : w - 1 - x) / zoom))];
                    if (v)
                    {
                        haze.Plot(left + x, row, v * cut);
                    }
                }
            }
        }

        const s32 s = static_cast<s32>(mO * 0.7f);
        const float on = Ease(t, 0, 14) * (1 - Ease(t, kRelease + 12, kRelease + 18));
        const float charge = Ease(t, 0, kRelease);
        Rnd g(51, s);
        if (on > 0)
        {
            front.Dot(kHand, (2 + 6 * charge) * on * (0.85f + 0.15f * std::sin(mO * 2)), 235 * on);
            for (s32 n = 0; n < 1 + static_cast<s32>(4 * charge); ++n)
            {
                const float a = g.Range(0, 6.28f), l = g.Range(14, 34) * (0.5f + 0.5f * charge);
                Bolt(front, kHand, {kHand.x + l * std::cos(a), kHand.y + l * std::sin(a)}, g, 230 * on, 1, 0.22f, false);
            }
            for (s32 n = 0; t > 18 && n < 3; ++n) // Kriechstroeme am Boden
            {
                const float x = g.Range(-98, 102), dx = g.Range(-45, 45), dy = g.Range(0, 9);
                if (g.Range(0, 1) < 0.6f)
                {
                    Bolt(back, {x, 0}, {x + dx, -dy}, g, 210 * on, 1, 0.2f, false);
                }
            }
            if (g.Range(0, 1) < 0.55f * Ease(t, 30, kRelease))
            {
                Bolt(back, {g.Range(-20, 40), std::max(-179.0f, mTop)}, kHand, g, 220 * on, 1, 0.16f, true);
            }
        }
        if (t >= kRelease + 14 && t < kHit + 6) // Entladung in das Opfer
        {
            const s32 k = static_cast<s32>(t - kRelease - 14) / 2;
            Rnd b(55, k);
            const Vec p{4, std::max(-178.0f, mTop)};
            const float strong = k % 3 != 2 ? 255.0f : 120.0f;
            Bolt(front, p, mHead, b, strong, k % 3 == 0 ? 7.0f : 4.0f, 0.1f, true);
            Bolt(back, kHand, mMid, b, strong * 0.8f, 3, 0.13f, true);
            front.Dot(p, 5, strong);
            front.Dot(mHead, 7.0f + 4 * (k % 2), strong);
        }
        const float v = Ease(t, kHit, kHit + 3) * (1 - Ease(t, kEnd - 26, kEnd - 6)); // Nachbrennen
        Rnd b(57, s);
        for (s32 n = 0; v > 0 && n < 3; ++n)
        {
            const Vec a{mMid.x + b.Range(-32, 32), mMid.y + b.Range(-30, 36)};
            const Vec e{a.x + b.Range(-34, 34), a.y + b.Range(-26, 26)};
            if (b.Range(0, 1) < 0.75f)
            {
                Bolt(front, a, e, b, 220 * v, 1, 0.25f, false);
            }
        }
    }

    Light mBack[3];
    Light mFront[3];
    Stage mStage;
    bool mThemed = false;
    State mS;
    Look mLook;
    float mO = 0, mVd = -1, mQ = 1, mTop = -380;
    Vec mV, mHead, mMid;
};

// Verlauf eines Chants aus dem, was die Simulation gerade zeigt. Ein Aufruf je Spieltakt.
struct Timeline
{
    enum class Phase : u8
    {
        Off,
        Gather,
        Flight,
        After
    };
    enum class Seen : u8
    {
        Nothing,  // Abe chantet nicht, oder steuert gerade das Opfer
        Chanting, // ohne Opfer in der Naehe
        Charging, // die Funken des Originals kreisen
        Flying    // unterwegs zum Opfer
    };

    Phase phase = Phase::Off;
    float t = 0, osc = 0, fade = 0;

    bool Visible() const
    {
        return phase != Phase::Off;
    }

    // possessed: das Opfer ist in diesem Takt schon uebernommen
    void Step(Seen seen, bool possessed)
    {
        osc += 0.5f;
        const bool chanting = seen == Seen::Chanting || seen == Seen::Charging;
        if (seen == Seen::Flying && phase != Phase::Flight)
        {
            phase = Phase::Flight;
            t = kRelease;
            fade = 1;
            return;
        }
        switch (phase)
        {
            case Phase::Off:
                if (chanting)
                {
                    phase = Phase::Gather;
                    t = osc = 0;
                    fade = 1;
                }
                break;

            case Phase::Gather:
                if (!chanting)
                {
                    FadeOut();
                    break;
                }
                fade = std::min(1.0f, fade + 0.1f);
                if (seen == Seen::Charging)
                {
                    t = std::min(kRelease, t + 1);
                }
                else
                {
                    t = t < kAmbient ? t + 1 : std::max(kAmbient, t - 2); // Opfer weg: wieder abebben
                }
                break;

            case Phase::Flight:
                if (possessed)
                {
                    phase = Phase::After;
                    t = kHit;
                }
                else if (seen == Seen::Flying)
                {
                    t = std::min(kHit - 1, t + 1);
                }
                else
                {
                    FadeOut();
                }
                break;

            case Phase::After:
                t += 1;
                if (chanting || t >= kEnd)
                {
                    phase = Phase::Off;
                }
                break;
        }
    }

private:
    void FadeOut()
    {
        fade -= 1 / 14.0f;
        if (fade <= 0)
        {
            phase = Phase::Off;
        }
    }
};

} // namespace Chant
} // namespace Netplay
