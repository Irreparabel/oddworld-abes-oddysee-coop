#pragma once

#include "ChantStage.hpp"

// COOP: Chant-Effekte des Themes Piraten. Vorlage: sprite-tool/chant_themes.py und chant_themes_mehr.py.
namespace Netplay {
namespace Chant {

// Boden an der Stelle x. Vor LOS ist das Opfer unbekannt, danach neigt sich die Strecke weich zu ihm.
inline float PiratenBoden(const Stage& f, float x)
{
    return f.t < LOS ? 0.0f : f.Floor(x) * Ease(f.t, LOS, LOS + 8);
}

// Flaeche unter einer Wellenlinie bis low unter den Boden, in Stuecken (hoechstens 64 Ecken je Vieleck)
inline void PiratenWasser(const Stage& f, Light& l, const Shape& top, float low, float v)
{
    constexpr size_t kPart = 30;
    for (size_t i = 0; i + 1 < top.size(); i += kPart)
    {
        const size_t end = std::min(top.size() - 1, i + kPart);
        Shape q(top.begin() + static_cast<std::ptrdiff_t>(i), top.begin() + static_cast<std::ptrdiff_t>(end) + 1);
        for (size_t j = end + 1; j-- > i;)
        {
            q.push_back({top[j].x, PiratenBoden(f, top[j].x) + low});
        }
        Poly(l, q, v);
    }
}

// Totenkopf; Augen, Nase und Zaehne bleiben ausgespart
inline void PiratenSchaedel(Light& l, Vec p, float s, float v, float jaw = 0)
{
    const Tf P{p, s};
    Fill(l, P, Oval(0, -1, 8, 7.5f, 16), v);
    Fill(l, P, {{-4.5f, 5}, {4.5f, 5}, {4, 9 + 2 * jaw}, {-4, 9 + 2 * jaw}}, v);
    for (const float sx : {-1.0f, 1.0f})
    {
        Hole(l, P, Oval(sx * 3.2f, -0.5f, 2.2f, 2.2f, 12));
    }
    Hole(l, P, {{-1, 4}, {1, 4}, {0, 2}});
    l.Over(true);
    for (const float x : {-2.0f, 0.0f, 2.0f})
    {
        l.Line(P(x, 6), P(x, 9.5f + 2 * jaw), 0);
    }
    l.Over(false);
}

// -- 0: Geisterschiff faehrt zum Opfer und feuert eine Breitseite --
inline void PiratenSchiff(Stage& f)
{
    const float t = f.t, o = f.o;
    const bool vorn = t >= LOS;
    Light& S = f.Custom(100, {40, 120, 92}, {6, 46, 34}, 7, 1.4f, vorn);
    Light& H = f.Custom(101, {110, 235, 180}, {14, 90, 60}, 5, 1.7f, vorn);
    Light& W = f.Custom(102, {50, 170, 170}, {8, 60, 76}, 6, 1.6f, true);
    Light& G = f.Custom(103, {255, 224, 130}, {130, 76, 14}, 7, 2.1f, true);
    f.look.dark = 0.42f * Ease(t, START, LOS - 14) * (1 - Ease(t, DRIN + 20, DRIN + 46));

    const Vec a{24, f.Sky(-104, 104)};
    const Vec c = vorn ? Mix(a, {f.MX - 28, f.Sky(f.FV - 112, 104)}, f.k) : a;
    const float up = Ease(t, START + 6, START + 38);
    const float on = Ease(t, START + 4, START + 28) * (1 - Ease(t, DRIN + 14, DRIN + 28));
    const Tf P{{c.x + 60 * Ease(t, DRIN + 10, DRIN + 40), c.y + 62 * (1 - up) + 5 * std::sin(o * 0.13f)}, 1, 0.05f * std::sin(o * 0.11f) - 0.07f * std::sin(PI * f.k)};
    if (on > 0)
    {
        const float v = 255 * on * (0.88f + 0.12f * std::sin(o * 0.7f));
        // Rumpf mit Planken, Heckaufbau und Galion
        Fill(S, P, {{-60, -8}, {-58, -20}, {-38, -20}, {-36, -6}, {34, -6}, {52, -13}, {58, -12}, {46, 6}, {30, 21}, {-42, 21}, {-55, 6}}, v * 0.55f, v, &H);
        H.Line(P(-55, 2), P(48, 1), v * 0.7f);
        H.Line(P(-51, 10), P(41, 9), v * 0.5f);
        H.Line(P(56, -12), P(84, -28), v, 2); // Bugspriet
        for (s32 n = 0; n < 5; ++n)
        {
            G.Dot(P(-40.0f + n * 17, 5.5f), 2, v * (0.75f + 0.25f * std::sin(o * 0.5f + n))); // Kanonenluken
        }
        G.Dot(P(-52, -25), 3, v); // Hecklaterne
        const float wind = 5 * std::sin(o * 0.16f) + 7 * Ease(t, LOS, LOS + 12);
        const float b = 9 + wind;
        struct Mast
        {
            float x, h, w;
        };
        for (const Mast& m : {Mast{-30, 74, 21}, Mast{2, 92, 26}, Mast{32, 70, 19}})
        {
            H.Line(P(m.x, -6), P(m.x, -m.h), v, 2);
            for (const bool high : {false, true})
            {
                const float lo = high ? -m.h * 0.56f : -14, hi = -m.h * (high ? 0.9f : 0.52f), w = m.w * (high ? 0.72f : 1.0f), mid = (hi + lo) / 2;
                Fill(S, P, {{m.x - w * 0.75f, hi}, {m.x + w * 0.75f, hi}, {m.x + w * 0.8f + b, mid}, {m.x + w, lo}, {m.x + w * 0.4f, lo - 5}, {m.x, lo + 1}, {m.x - w * 0.5f, lo - 6}, {m.x - w, lo}, {m.x - w * 0.7f + b, mid}}, v * 0.5f, v * 0.8f, &H);
            }
            Shape flag;
            for (const float k : {0.0f, 0.33f, 0.66f, 1.0f})
            {
                flag.push_back(P(m.x - 14 * k, -m.h - 5 + 2.5f * std::sin(o * 0.5f - k * 5) * k));
            }
            Line(H, flag, v, 3);
        }
        PiratenSchaedel(H, P(8 + wind * 0.5f, -32), 0.85f, v); // auf dem Grosssegel
        H.Line(P(2, -92), P(84, -28), v * 0.4f);
        H.Line(P(2, -92), P(-58, -20), v * 0.4f);
        H.Line(P(32, -70), P(58, -12), v * 0.4f);
        H.Line(P(-30, -74), P(-58, -20), v * 0.4f);
    }
    // Meer: Wellen schwappen um Abe und laufen mit dem Schiff mit
    const float flood = Ease(t, START, START + 24) * (1 - Ease(t, DRIN + 14, DRIN + 40));
    if (flood > 0)
    {
        const float x1 = vorn ? 130 + (f.MX + 72 - 130) * Ease(t, LOS, DRIN - 2) : 130;
        for (s32 n = 0; n < 3; ++n)
        {
            Shape p;
            for (float x = -110; x < x1; x += 6)
            {
                const float edge = std::min(1.0f, std::min((x + 110) / 60, (x1 - x) / 60));
                p.push_back({x, PiratenBoden(f, x) + 1 - n * 5 - (9 + 4 * n) * flood * edge * (1 + 0.8f * std::sin(x * 0.055f - o * (0.2f + 0.04f * n) + n * 2))});
            }
            Line(n < 2 ? W : H, p, 200 * flood * (1 - 0.3f * n), n == 0 ? 2.0f : 1.0f);
            if (n == 0)
            {
                PiratenWasser(f, W, p, 4, 95 * flood);
            }
        }
    }
    // Breitseite
    for (s32 n = 0; n < 5 && vorn; ++n)
    {
        const float u = t - (DRIN - 10 + 3 * n);
        const Vec m = P(-40.0f + n * 17, 6), z{f.MX - 20 + 11 * n, f.MY - 22 + 9 * (n % 3)};
        if (u >= 0 && u < 5)
        {
            G.Dot(m, 9 - u * 1.4f, 255 * (1 - u / 5));
        }
        if (u >= 0 && u < 6)
        {
            G.Dot(Mix(m, z, std::min(1.0f, u / 5)), 3.2f);
        }
        if (u >= 5 && u < 14)
        {
            H.Ring(z, 3 + 3.2f * (u - 5), 230 * (1 - (u - 5) / 9), 2, 0, 2 * PI, 1, n);
        }
    }
    // Danach haengt der Fluch ueber dem Opfer: Totenkopf mit gekreuzten Knochen
    const float v = Ease(t, DRIN + 25, DRIN + 35) * (1 - Ease(t, ENDE - 14, ENDE - 3));
    if (v > 0)
    {
        const Vec p{f.MX - 4, f.Sky(f.MY - 72, 22) + 4 * std::sin(o * 0.22f)};
        for (const float s : {-1.0f, 1.0f})
        {
            const Vec l{p.x - 22, p.y + s * 13 + 3}, r{p.x + 22, p.y - s * 13 + 3};
            H.Line(l, r, 200 * v, 3);
            for (const Vec& e : {l, r})
            {
                H.Dot({e.x, e.y - 2.4f}, 2.6f, 220 * v);
                H.Dot({e.x, e.y + 2.4f}, 2.6f, 220 * v);
            }
        }
        PiratenSchaedel(H, p, 1.7f, 255 * v, 0.5f + 0.5f * std::sin(o * 0.55f));
    }
    // Gischt aus Abes Haenden
    const float g = Ease(t, START, START + 6) * (1 - Ease(t, LOS, LOS + 10));
    for (s32 n = 0; n < 12 && g > 0; ++n)
    {
        const float u = std::fmod(o + n * 3, 36.0f), w = Rnd(83, n).Range(-2.6f, -0.6f);
        W.Dot({f.hand.x + 1.9f * u * std::cos(w), f.hand.y + 2.4f * u * std::sin(w) + 0.05f * u * u}, 1.7f, 230 * g * (1 - u / 36));
    }
}

// Fangarm mit Saugnaepfen; curl rollt die Spitze ein
inline void PiratenArm(Light& F, Light& H, Vec foot, Vec tip, float bend, float w, float v, float curl)
{
    Shape p = Curve(foot, {foot.x + bend, foot.y - std::fabs(foot.y - tip.y) * 0.6f}, {tip.x - bend * 1.1f, tip.y + 18}, tip, 22);
    const Vec e = p[p.size() - 3];
    float d = std::atan2(tip.y - e.y, tip.x - e.x);
    Vec q = tip;
    for (s32 j = 0; j < 9; ++j)
    {
        d += curl * (0.3f + 0.06f * j);
        q = {q.x + 5 * std::cos(d), q.y + 5 * std::sin(d)};
        p.push_back(q);
    }
    const s32 n = static_cast<s32>(p.size()) - 1;
    for (s32 j = 0; j < n; ++j)
    {
        const Vec a = p[static_cast<size_t>(j)], b = p[static_cast<size_t>(j) + 1];
        const float thick = w * (1 - 0.82f * j / n);
        F.Line(a, b, v * 0.8f, std::max(2.0f, thick));
        if (j % 2 == 0)
        {
            const float s = std::atan2(b.y - a.y, b.x - a.x), r = thick * 0.34f;
            H.Dot({a.x - r * std::sin(s), a.y + r * std::cos(s)}, std::max(1.0f, r * 0.5f), v);
        }
    }
}

// -- 1: Kraken --
inline void PiratenKraken(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.4f);
    Light& F = f.L(Hue::Lila);
    Light& H = f.L(Hue::Pink, 5);
    Light& B = f.B(Hue::Dunkel, 8);
    Light& W = f.L(Hue::See);
    Light& Y = f.B(Hue::Gelb, 7);
    const float pool = f.on * (1 - Ease(t, DRIN + 24, DRIN + 44));
    const float ext = Ease(t, LOS, DRIN - 4), far = t >= LOS ? f.MX : 0;
    const float x0 = -90, x1 = 130 + (far + 60 - 130) * ext;
    Shape p = Oval((x0 + x1) / 2, 1, (x1 - x0) / 2, 8, 48);
    for (Vec& q : p)
    {
        q.y += PiratenBoden(f, q.x);
    }
    Poly(W, p, 170 * pool);
    for (s32 n = 0; n < 4; ++n)
    {
        const float x = 20 + 0.3f * far * ext * n;
        Ring(W, {x, PiratenBoden(f, x) + 1}, 30 + 9 * std::sin(o * 0.15f + n), 5, 235 * pool);
    }
    // Augen oeffnen sich im Dunkel hinter Abe und blinzeln
    const float e = Ease(t, START + 8, START + 26) * (1 - Ease(t, LOS + 14, LOS + 26));
    if (e > 0)
    {
        const float y = f.Sky(-150, 14), lid = e * (1 - 0.95f * std::pow(std::max(0.0f, -std::sin(o * 0.045f)), 120.0f)), look = 3 * std::sin(o * 0.1f), h = 3 * lid;
        B.Dot({16, y + 14}, 84, 60 * e);
        for (const float sx : {-1.0f, 1.0f})
        {
            const float x = 16 + sx * 46;
            Poly(Y, Oval(x, y, 19, 11 * lid), 245 * e);
            PolyOver(Y, {{x - 9 + look, y - h}, {x + 11 + look, y - h}, {x + 11 + look, y + h}, {x - 9 + look, y + h}}, 0);
        }
    }
    // Fangarme um Abe
    for (s32 i = 0; i < 6; ++i)
    {
        const float up = Ease(t, START + 3.0f * i, START + 3.0f * i + 14) * (1 - Ease(t, LOS + i, LOS + 13 + i));
        if (up > 0)
        {
            const bool odd = i % 2 != 0;
            const float x = -78.0f + 40 * i, h = (92 + 34 * (i % 3)) * up, sw = 20 * std::sin(o * 0.12f + i * 1.7f);
            PiratenArm(odd ? B : F, odd ? B : H, {x, 4}, {x + sw, -h}, -sw * 1.4f, 13, 225 * up, (odd ? -1 : 1) * (0.8f + 0.3f * std::sin(o * 0.2f + i)));
        }
    }
    if (t < LOS)
    {
        return;
    }
    // Welle von Armen, dann packen vier das Opfer und schuetteln es
    for (s32 i = 0; i < 6; ++i)
    {
        const float t0 = LOS + 4 + 3 * i, up = Ease(t, t0, t0 + 5) * (1 - Ease(t, t0 + 7, t0 + 14));
        if (up > 0)
        {
            const float x = f.MX * (0.22f + 0.137f * i), y = PiratenBoden(f, x);
            PiratenArm(F, H, {x, y + 4}, {x + 34 * up, y - 58 * up}, -10, 9, 235 * up, 1);
        }
    }
    const float g = Ease(t, DRIN - 10, DRIN + 1) * (1 - Ease(t, ENDE - 30, ENDE - 10));
    if (g > 0)
    {
        const float jx = 5 * std::sin(o * 0.6f);
        struct Arm
        {
            float x, y, curl;
        };
        for (const Arm& a : {Arm{-72, -22, 0.9f}, Arm{58, -42, -0.9f}, Arm{-46, 10, 1.1f}, Arm{76, 4, -1.1f}})
        {
            PiratenArm(F, H, {f.MX + a.x, f.FV + 4}, {f.MX + (a.x < 0 ? -20 : 16) + jx * g, f.MY + a.y * g + 30 * (1 - g)}, a.x * 0.5f, 13, 240 * g, a.curl * g);
        }
    }
    if (t >= DRIN && t < ENDE - 18)
    {
        const float r = 1 - Ease(t, ENDE - 30, ENDE - 18);
        f.look.jerkX = 5 * r * std::sin(o * 0.6f) * F.Where().dir;
        f.look.jerkY = -r * (5 * Ease(t, DRIN, DRIN + 8) + 3 * std::fabs(std::sin(o * 0.6f)));
    }
}

inline void PiratenFinne(const Stage& f, Light& L, Light& H, float x, float s, float v, float d = 1)
{
    const Tf P{{x, PiratenBoden(f, x) + 3}, s, 0, d};
    Fill(L, P, {{-14, 0}, {-6, -12}, {4, -22}, {9, -24}, {7, -12}, {10, 0}}, v * 0.75f, v, &H);
    Line(H, Map(P, {{12, 0}, {22, -4}, {30, 0}}), v, 2);
    Line(H, Map(P, {{-14, 0}, {-26, -3}, {-40, 0}}), v * 0.7f);
}

// -- 2: Haie kreisen um Abe, ein Riesenhai schnappt zu --
inline void PiratenHaifisch(Stage& f)
{
    const float t = f.t, o = f.o;
    Light& L = f.L(Hue::Blau);
    Light& H = f.L(Hue::Weiss, 5);
    Light& W = f.L(Hue::See);
    // Zuerst der Riesenhai: er wird am Boden abgeschnitten, das Wasser liegt darueber
    const float k = Ease(t, DRIN - 10, DRIN), dn = Ease(t, DRIN + 8, DRIN + 24);
    if (k > 0 && dn < 1)
    {
        const float op = 1 - 0.72f * Ease(t, DRIN - 3, DRIN + 2) + 0.2f * std::fabs(std::sin(o * 0.7f)) * Ease(t, DRIN, DRIN + 3);
        const Tf P{{f.MX - 3, f.FV + 110 - 142 * k + 170 * dn}, 1.12f, 0.07f * std::sin(o * 0.5f)};
        Fill(L, P, {{-44, 80}, {-46, 14}, {-38, -30}, {-22, -64}, {-6, -82}, {6, -82}, {22, -64}, {38, -30}, {46, 14}, {44, 80}}, 120, 255, &H);
        Light& R = f.L(Hue::Rot, 5);
        for (const float sx : {-1.0f, 1.0f}) // Seitenflossen, Augen, Nase
        {
            Fill(L, P, {{sx * 44, 26}, {sx * 74, 44}, {sx * 44, 56}}, 150, 255, &H);
            Hole(L, P, Oval(sx * 25, -38, 5, 5, 10));
            const Vec eye = P(sx * 25, -38);
            if (eye.y < f.FV + 3)
            {
                R.Dot(eye, 3.2f);
            }
            H.Line(P(sx * 5, -68), P(sx * 9, -64), 230, 2);
        }
        const auto m = [&](float a, float q) { return Vec{31 * q * std::cos(a), 6 + (29 * op + 5) * q * std::sin(a)}; };
        const Shape maul = Oval(0, 6, 31, 29 * op + 5, 28);
        Hole(L, P, maul);
        Closed(H, Map(P, maul), 255, 2);
        for (s32 n = 0; n < 14; ++n) // Zahnkranz zeigt nach innen
        {
            const float a = n * PI / 7;
            Fill(H, P, {m(a - 0.2f, 1), m(a + 0.2f, 1), m(a, 0.62f)}, 255);
        }
        for (Light* l : {&L, &H})
        {
            l->Over(true);
            Rect(*l, f.MX - 110, f.FV + 5, 220, 220, 0);
            l->Over(false);
        }
    }
    const float w = Ease(t, START, START + 20) * (1 - Ease(t, DRIN + 26, DRIN + 46));
    if (w > 0)
    {
        const float x1 = 140 + (t >= LOS ? (std::max(f.right, 140.0f) - 140) * Ease(t, LOS, DRIN - 8) : 0);
        Shape p;
        for (float x = -130; x < x1; x += 6)
        {
            p.push_back({x, PiratenBoden(f, x) - 4 - 4 * w - 4 * std::sin(x * 0.06f - o * 0.24f) * w});
        }
        PiratenWasser(f, W, p, 6, 120 * w);
        Line(H, p, 140 * w);
    }
    // Flossen kreisen um Abe, dann schiessen sie nacheinander los
    for (s32 i = 0; i < 3; ++i)
    {
        const float on = Ease(t, START + 6.0f * i, START + 6.0f * i + 12), a = o * 0.07f + i * 2.1f;
        const float t0 = LOS + 3 * i, go = Ease(t, t0, t0 + 5), u = (t - t0) / (18 - 2 * i);
        float x = 14 + 92 * std::cos(a);
        if (go <= 0)
        {
            PiratenFinne(f, L, H, x, (0.9f + 0.3f * std::sin(a)) * on, 225 * on, std::sin(a) < 0 ? 1.0f : -1.0f);
        }
        else if (u < 1)
        {
            const float from = std::min(60.0f, f.MX * 0.3f), to = std::max(f.MX - 40, f.MX * 0.6f);
            x += (from + (to - from) * u - x) * go;
            PiratenFinne(f, L, H, x, 1.35f, 245);
            const float y = PiratenBoden(f, x);
            Spray(H, {x - 12, y - 4}, std::fmod(o, 6.0f), 5, 300 + static_cast<s32>(o / 6), y, 2, 4, -PI * 0.9f, -PI * 0.5f, 7, 0.3f, 1.6f);
        }
    }
    if (t < LOS)
    {
        return;
    }
    Spray(H, {f.MX, f.FV - 4}, t - DRIN + 9, 46, 310, f.FV, 3, 10, -PI * 0.85f, -PI * 0.15f, 26, 0.42f, 2.2f);
    Spray(H, {f.MX, f.FV - 4}, t - DRIN - 20, 40, 311, f.FV, 3, 8, -PI * 0.9f, -PI * 0.1f, 24, 0.42f, 2);
    const float v = Ease(t, DRIN + 22, DRIN + 32) * f.out; // Wasserringe und Flossen bleiben noch
    for (s32 n = 0; n < 3 && v > 0; ++n)
    {
        const float u = std::fmod(o * 0.04f + n / 3.0f, 1.0f), a = o * 0.12f + n * 2.1f;
        Ring(W, {f.MX, f.FV}, 20 + 60 * u, 4 + 8 * u, 240 * v * (1 - u), 2);
        PiratenFinne(f, L, H, f.MX + 56 * std::cos(a), 0.7f + 0.15f * std::sin(a), 220 * v, std::sin(a) < 0 ? 1.0f : -1.0f);
    }
}

// -- 3: Lunte brennt zum Pulverfass --
inline void PiratenLunte(Stage& f)
{
    const float t = f.t, o = f.o;
    Light& O = f.L(Hue::Orange);
    Light& Y = f.L(Hue::Gelb);
    Light& W = f.L(Hue::Weiss, 5);
    Light& Br = f.L(Hue::Braun, 4);
    Light& K = f.L(Hue::Grau, 8);
    const float boom = DRIN - 2;
    f.look.dark = 0.5f * Ease(t, START, LOS - 20) * (1 - Ease(t, DRIN - 3, DRIN - 2));
    // Kanonenkugeln stapeln sich
    for (s32 i = 0; i < 6; ++i)
    {
        const float on = Ease(t, START + 3.5f * i, START + 3.5f * i + 8), v = on * (1 - Ease(t, LOS + 20, LOS + 30));
        const s32 row = i < 3 ? 0 : (i < 5 ? 1 : 2), col = i < 3 ? i : (i < 5 ? i - 3 : 0);
        const Vec p{66 + col * 19 + row * 9.5f, -8.0f - row * 16 - 60 * (1 - on) * (1 - on)};
        if (v > 0)
        {
            K.Dot(p, 9, 150 * v);
            Ring(W, p, 9, 9, 150 * v);
            W.Dot({p.x - 3, p.y - 3}, 1.6f, 220 * v);
        }
    }
    // Das Fass faellt beim Loslassen neben das Opfer
    const float fass = t >= LOS ? std::max(f.MX - 58, f.MX * 0.55f) : 0;
    const float fv = Ease(t, LOS, LOS + 7);
    if (fv > 0 && t < boom)
    {
        const Tf P{{fass, f.Floor(fass) - 19 - 50 * (1 - fv) * (1 - fv)}, 1.3f};
        Fill(Br, P, {{-11, -15}, {11, -15}, {14, 0}, {11, 15}, {-11, 15}, {-14, 0}}, 190 * fv, 235 * fv, &O);
        for (const float y : {-8.0f, 8.0f})
        {
            O.Line(P(-13, y), P(13, y), 210 * fv, 2);
        }
        W.Line(P(-4, -3), P(4, 5), 230 * fv, 2);
        W.Line(P(4, -3), P(-4, 5), 230 * fv, 2);
    }
    // Lunte: liegt erst nur vor Abe und glimmt, schiesst dann zum Fass und brennt ab
    if (t < boom)
    {
        const float ende = fass - 4, go = Ease(t, LOS, LOS + 8);
        const auto lunte = [&](float x) {
            const float u = t >= LOS && ende > 40 ? (x - 34) / (ende - 34) : 0;
            return Vec{x, PiratenBoden(f, x) - 4 - 7 * std::fabs(std::sin((x - 34) * 0.063f)) - 22 * Ease(u, 0.94f, 1) * go};
        };
        const float burn = std::min(1.0f, std::max(0.0f, (t - LOS) / (boom - LOS)));
        const float x0 = 34 + (ende - 34) * burn, x1 = 34 + 130 * Ease(t, START, START + 22) * (1 - go) + (ende - 34) * go;
        Shape p;
        for (s32 j = 0; j <= 90; ++j)
        {
            p.push_back(lunte(x0 + (x1 - x0) * j / 90));
        }
        if (x1 > x0 || ende < 34)
        {
            Line(Br, p, 235, 2);
        }
        const float glut = Ease(t, START + 4, START + 12);
        if (glut > 0)
        {
            const Vec q = lunte(x0);
            Rnd g(321, static_cast<s32>(o));
            Y.Dot(q, 4 + g.Range(0, 2), 255 * glut);
            W.Dot(q, 2, 255 * glut);
            for (s32 n = 0; n < 12; ++n)
            {
                const float a = g.Range(0, 6.28f), l = g.Range(5, 20);
                (n % 2 ? Y : O).Line(q, {q.x + l * std::cos(a), q.y + l * std::sin(a)}, 230 * glut);
            }
            for (s32 j = 0; j < 10; ++j) // Rauchfahne
            {
                const Vec r = lunte(34 + (ende - 34) * std::max(0.0f, burn - j * 0.02f));
                K.Dot({r.x + 2 * std::sin(o * 0.2f - j * 0.7f), r.y - 6 - 4 * j - std::fmod(o, 3.0f)}, 3 + j * 0.6f, 70 * glut * (1 - j / 10.0f));
            }
        }
        return;
    }
    // Explosion
    const float u = t - boom;
    if (u < 34)
    {
        Light& R = f.L(Hue::Rot, 9);
        const Vec c{f.MX - 26, f.FV - 34};
        for (s32 i = 0; i < 20; ++i)
        {
            Rnd q(322, i);
            const float a = q.Range(-PI, 0), d = q.Range(6, 58) * (1 - std::exp(-u / 4));
            const float r = q.Range(12, 27) * Ease(u, -2, 4) * (1 - Ease(u, 10, 30));
            (i % 3 == 0 ? O : (i % 3 == 1 ? R : Y)).Dot({c.x + d * std::cos(a), c.y + d * std::sin(a) - u * 0.8f}, r, 175 * (1 - Ease(u, 8, 32)));
        }
        if (u < 7)
        {
            W.Dot(c, 44 * (1 - u / 7));
            Ring(W, c, 16 + 14 * u, 10 + 9 * u, 255 * (1 - u / 8), 3);
        }
        Spray(Y, c, u, 40, 323, f.FV, 3, 11, -PI, 0, 30, 0.32f, 2);
        for (s32 i = 0; i < 7; ++i) // Fassdauben fliegen
        {
            Rnd q(324, i);
            const float a = q.Range(-2.8f, -0.4f), sp = q.Range(4, 8);
            const Tf P{{c.x + sp * std::cos(a) * u, c.y + sp * std::sin(a) * u + 0.3f * u * u}, 1, u * 0.5f + i};
            if (P.p.y < f.FV + 3)
            {
                Fill(Br, P, {{-9, -2}, {9, -2}, {9, 2}, {-9, 2}}, 235 * (1 - u / 34));
            }
        }
    }
    // Kleine Flammen und Russwoelkchen am Opfer
    const float v = Ease(t, DRIN + 14, DRIN + 24) * f.out;
    for (s32 i = 0; i < 7 && v > 0; ++i)
    {
        const float x = f.MX - 40 + 13 * i, h = 16 + 10 * std::sin(o * 0.5f + i * 2), s = std::sin(o * 0.4f + i);
        O.Poly({{x - 6, f.FV}, {x + 6, f.FV}, {x + 3 * s, f.FV - h}}, 210 * v);
        Y.Poly({{x - 3, f.FV}, {x + 3, f.FV}, {x + 2 * s, f.FV - h * 0.55f}}, 230 * v);
    }
    for (s32 i = 0; i < 5 && v > 0; ++i)
    {
        const float r = std::fmod(o * 0.8f + i * 9, 45.0f);
        K.Dot({f.MX - 6 + 8 * std::sin(r * 0.13f + i), f.MY - 34 - r * 1.6f}, 5 + r * 0.2f, 90 * v * (1 - r / 45));
    }
}

// -- 4: Schatzkarte, X auf dem Boden, Truhe mit Goldregen --
inline void PiratenSchatzkarte(Stage& f)
{
    const float t = f.t, o = f.o;
    const float op = Ease(t, START, START + 20), v = op * (1 - Ease(t, LOS + 8, LOS + 22));
    const Vec c{46, f.Sky(-168, 58) + 2.5f * std::sin(o * 0.08f)};
    if (v > 0) // Karte entrollt sich hinter Abe
    {
        const float w = 104 * op;
        Shape pap;
        for (s32 i = 0; i < 30; ++i)
        {
            const bool low = i >= 15;
            const float x = 2 * w * (i % 15) / 14 - w;
            pap.push_back({c.x + (low ? -x : x) + 3 * std::sin(i * 2.3f), c.y + (low ? 46 : -46) + 3 * std::cos(i * 1.7f)});
        }
        Light& R = f.B(Hue::Rot, 4);
        Poly(f.B(Hue::Braun, 5), pap, 160 * v);
        Closed(f.B(Hue::Gelb, 4), pap, 170 * v);
        for (const float s : {-1.0f, 1.0f})
        {
            Rect(f.B(Hue::Gold, 5), c.x + s * w - 5, c.y - 52, 10, 104, 225 * v);
        }
        Light& I = f.B(Hue::Orange, 4);
        const float ink = Ease(t, START + 8, START + 24) * v;
        const Tf P{c};
        const auto strich = [&](const Shape& s, float hell) { Line(I, Map(P, s), hell * ink); };
        strich({{-82, 10}, {-74, -14}, {-52, -26}, {-30, -18}, {-24, 4}, {-40, 22}, {-66, 26}, {-82, 10}}, 200);
        strich({{14, 24}, {20, -4}, {44, -20}, {74, -14}, {84, 8}, {70, 28}, {38, 34}, {14, 24}}, 200);
        for (const float x : {-60.0f, -48.0f}) // Palmen, Berge, Seeschlange, Kompass
        {
            strich({{x, 6}, {x + 2, -8}}, 220);
            strich({{x - 6, -7}, {x + 2, -9}, {x + 9, -6}}, 220);
        }
        for (const float x : {36.0f, 48.0f})
        {
            strich({{x - 7, 14}, {x, 2}, {x + 7, 14}}, 220);
        }
        for (const float x : {-10.0f, -2.0f})
        {
            Ring(I, P(x, 30 + 1.5f * std::sin(o * 0.15f + x)), 5, 6, 210 * ink, 1, PI, 2 * PI);
        }
        Ring(I, P(-4, -30), 9, 9, 200 * ink);
        strich({{-4, -42}, {-4, -18}}, 200);
        strich({{-16, -30}, {8, -30}}, 200);
        // Weg zum Schatz; ein Schimmer laeuft ihn entlang
        const Shape weg = Curve({-50, 14}, {-30, 40}, {20, -40}, {62, 6}, 13);
        const float k = Ease(t, START + 10, START + 26);
        for (s32 j = 0; j < 13; ++j)
        {
            if (j / 13.0f < k)
            {
                const Vec a = weg[static_cast<size_t>(j)];
                R.Line(P(a), P(Mix(a, weg[static_cast<size_t>(j) + 1], 0.6f)), v * (215 + 40 * std::sin(o * 0.25f - j * 0.6f)), 3);
            }
        }
        if (k > 0.95f)
        {
            const float r = 8 + 1.2f * std::sin(o * 0.25f);
            for (const float s : {-1.0f, 1.0f})
            {
                R.Line(P(62 - r, 6 - r * s), P(62 + r, 6 + r * s), 255 * v, 4);
            }
        }
    }
    if (t < LOS)
    {
        return;
    }
    // Die gestrichelte Linie springt aus der Karte und laeuft zum Opfer
    Light& R = f.L(Hue::Rot, 5);
    const auto way = [&](float u) {
        return Bezier({c.x + 62, c.y + 6}, {f.MX * 0.55f, f.Sky(-164, 10)}, {f.MX * 0.63f, f.FV + 40}, {f.MX, f.FV - 2}, u);
    };
    const float k = Ease(t, LOS, DRIN - 6), fade = 1 - Ease(t, DRIN + 6, DRIN + 20);
    for (s32 j = 0; j < 17; ++j)
    {
        if (j / 17.0f < k && fade > 0)
        {
            R.Line(way(j / 17.0f), way((j + 0.55f) / 17), 255 * fade, 4);
        }
    }
    const float x = Ease(t, DRIN - 8, DRIN - 2) * (1 - Ease(t, DRIN + 10, DRIN + 20));
    for (const float s : {-1.0f, 1.0f})
    {
        if (x > 0)
        {
            R.Line({f.MX - 34 * x, f.FV - 1 - 9 * s}, {f.MX + 34 * x, f.FV - 1 + 9 * s}, 255 * x, 6);
        }
    }
    // Truhe bricht aus dem Boden, Goldregen
    Light& G = f.L(Hue::Gold);
    Light& Y = f.L(Hue::Gelb);
    const float up = Ease(t, DRIN, DRIN + 9), tv = up * (1 - Ease(t, ENDE - 18, ENDE - 5));
    if (tv > 0)
    {
        Light& Br = f.L(Hue::Braun, 5);
        const Tf P{{f.MX - 2, f.FV - 13 + 34 * (1 - up)}, 1.5f};
        const float lid = 1.1f * Ease(t, DRIN + 5, DRIN + 12);
        Fill(Br, P, {{-26, -4}, {26, -4}, {24, 11}, {-24, 11}}, 200 * tv, 240 * tv, &G);
        Fill(Br, {P(-26, -5), 1.5f, -lid * 0.5f}, {{0, 0}, {52, 0}, {50, -9}, {42, -14}, {10, -14}, {2, -9}}, 180 * tv, 240 * tv, &G);
        for (const float q : {-14.0f, 14.0f})
        {
            G.Line(P(q, -4), P(q, 11), 240 * tv, 3);
        }
        Y.Dot(P(0, 0), 3.4f, 255 * tv);
        const Vec q = P(0, -6);
        for (s32 i = 0; i < 9; ++i)
        {
            const float a = -PI / 2 + (i - 4) * 0.2f + 0.05f * std::sin(o * 0.2f);
            Y.Line(q, {q.x + 120 * std::cos(a), q.y + 120 * std::sin(a)}, 60 * tv * lid, 5);
        }
    }
    for (s32 i = 0; i < 46; ++i)
    {
        Rnd q(331, i);
        const float u = t - DRIN - 6 - i * 0.55f;
        if (u >= 0 && u < 40)
        {
            const float a = q.Range(-2.3f, -0.85f), sp = q.Range(5, 9);
            const Vec p{f.MX + sp * std::cos(a) * u, f.FV - 22 + sp * std::sin(a) * u + 0.27f * u * u};
            if (p.y < f.FV + 2)
            {
                Poly(G, Oval(p.x, p.y, 1 + 4 * std::fabs(std::cos(u * 0.5f + i)), 5, 10), 240 * f.out);
                Y.Line({p.x, p.y - 3}, {p.x, p.y + 3}, 255 * f.out);
            }
        }
    }
}

// Wirbel aus kurzen Bogenstuecken; jedes steigt fuer sich auf und kreist dabei immer langsamer
inline void PiratenWirbel(Light& F, Light& B, Light& H, Vec foot, float o, float h, float w, float v)
{
    for (s32 i = 0; i < 110; ++i)
    {
        Rnd q(341, i);
        const float start = q.Range(0, 1), rate = q.Range(0.006f, 0.014f), turn = start + o * rate, u = turn - std::floor(turn);
        const float r = 7 + w * std::pow(u, 1.3f), a = q.Range(0, 6.28f) + (0.42f - 0.1f * u) * u / rate;
        const float cx = foot.x + 9 * std::sin(o * 0.13f + u * 4) * u, cy = foot.y - h * u;
        const auto at = [&](float b) { return Vec{cx + r * std::cos(b), cy + r * 0.16f * std::sin(b)}; };
        Light& l = std::sin(a) < 0 ? B : (i % 5 == 0 ? H : F);
        l.Path({at(a - 0.5f), at(a - 0.25f), at(a)}, v * (0.95f - 0.4f * u), u > 0.4f ? 2.0f : 1.0f);
    }
}

// -- 5: Strudel, Dreizack und Flutwelle --
inline void PiratenStrudel(Stage& f)
{
    const float t = f.t, o = f.o;
    Light& F = f.L(Hue::Tuerkis);
    Light& H = f.L(Hue::Weiss, 5);
    Light& B = f.B(Hue::See);
    const float v = f.on * (1 - Ease(t, LOS + 2, LOS + 12));
    if (v > 0)
    {
        PiratenWirbel(F, B, H, {14, 0}, o, 150 * f.on, 62, 225 * v);
    }
    for (s32 i = 0; i < 6; ++i) // Fische kreisen im Strudel
    {
        const float a = o * 0.1f + i * 1.05f, on = Ease(t, START + 5 + 3.0f * i, START + 13 + 3.0f * i) * (1 - Ease(t, LOS, LOS + 8));
        if (on > 0)
        {
            const float s = std::sin(a);
            const Tf P{{14 + 76 * std::cos(a), -66.0f - 14 * i + 12 * s}, 1.1f, 0.2f * std::sin(o * 0.3f + i), s < 0 ? 1.0f : -1.0f};
            Fill(s > 0 ? F : B, P, {{8, 0}, {3, -5}, {-4, -3}, {-10, -6}, {-8, 0}, {-10, 6}, {-4, 3}, {3, 5}}, 235 * on);
        }
    }
    // Dreizack aus Licht faehrt herab
    const float tv = Ease(t, START + 12, START + 34) * (1 - Ease(t, DRIN + 16, DRIN + 28));
    if (tv > 0)
    {
        Light& G = f.L(Hue::Gelb);
        const float k = Ease(t, LOS + 2, DRIN - 10);
        Vec p{40, f.Sky(-218, 62)};
        if (t >= LOS)
        {
            const float high = f.Sky(f.FV - 244, 62);
            p = Mix(p, {f.MX - 2, high}, k);
            p.y += std::max(0.0f, f.FV - 148 - high) * Ease(t, DRIN - 7, DRIN - 1);
        }
        p.y += 3 * std::sin(o * 0.1f) * (1 - k);
        const Tf P{p, 1.65f, PI - 0.9f * (1 - k)};
        G.Line(P(0, 34), P(0, -14), 250 * tv, 4);
        for (const float x : {-11.0f, 0.0f, 11.0f})
        {
            G.Line(P(x, x != 0 ? -12.0f : -14.0f), P(x, -30), 250 * tv, 3);
            Fill(G, P, {{x - 4, -28}, {x, -40}, {x + 4, -28}}, 255 * tv);
        }
        Line(G, Map(P, {{-11, -12}, {0, -9}, {11, -12}}), 250 * tv, 3);
        for (s32 n = 0; n < 2; ++n)
        {
            const float u = std::fmod(o * 0.06f + n * 0.5f, 1.0f);
            Ring(H, P(0, -14), 8 + 26 * u, 8 + 26 * u, 170 * tv * (1 - u));
        }
    }
    if (t < LOS)
    {
        return;
    }
    // Flutwelle laeuft zum Opfer und folgt dabei dem Boden
    const float wv = Ease(t, LOS, LOS + 6) * (1 - Ease(t, DRIN, DRIN + 10));
    if (wv > 0)
    {
        const float x = 40 + (f.MX - 50) * Ease(t, LOS + 2, DRIN);
        const auto P = [&](float px, float py) { return Vec{x + 1.15f * px, PiratenBoden(f, x + 1.15f * px) + 3 + 1.15f * py}; };
        Shape wave;
        for (const Vec& q : {Vec{-150, 0}, Vec{-90, -16}, Vec{-40, -40}, Vec{-10, -62}, Vec{18, -66}, Vec{34, -54}, Vec{36, -42}, Vec{24, -48}, Vec{10, -44}, Vec{8, -26}, Vec{22, -6}, Vec{30, 0}})
        {
            wave.push_back(P(q.x, q.y));
        }
        Poly(f.L(Hue::See, 8), wave, 170 * wv);
        H.Path(&wave[2], 8, 245 * wv, 2);
        for (s32 j = 0; j < 3; ++j)
        {
            F.Path({P(-110.0f + 16 * j, -4.0f - 2 * j), P(-44.0f + 9 * j, -30.0f + 5 * j), P(3.0f * j, -46.0f + 9 * j)}, 200 * wv);
        }
        for (s32 i = 0; i < 12; ++i)
        {
            Rnd q(342, i, static_cast<s32>(o / 2));
            const float gx = q.Range(12, 46), gy = q.Range(-72, -34);
            H.Dot(P(gx, gy), 2, 230 * wv);
        }
    }
    Spray(H, {f.MX, f.FV - 10}, t - DRIN + 1, 50, 343, f.FV, 3, 10, -PI, 0, 26, 0.4f, 2.2f);
    const float end = Ease(t, DRIN - 2, DRIN + 8) * f.out;
    if (end > 0)
    {
        PiratenWirbel(F, B, H, {f.MX, f.FV}, o, 118, 46, 215 * end);
    }
}

inline void DrawPiraten(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            PiratenSchiff(f);
            break;
        case 1:
            PiratenKraken(f);
            break;
        case 2:
            PiratenHaifisch(f);
            break;
        case 3:
            PiratenLunte(f);
            break;
        case 4:
            PiratenSchatzkarte(f);
            break;
        default:
            PiratenStrudel(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
