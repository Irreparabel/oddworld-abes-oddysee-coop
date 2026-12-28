#pragma once

#include "ChantHelfer.hpp"

// COOP: Chant-Effekte des Themes Dschungel. Vorlage: sprite-tool/chant_themes_5.py.
namespace Netplay {
namespace Chant {

// ---- 0: Tigersprung ----

inline void DschungelTiger(Stage& f, Vec p, float a, float w, bool vorn)
{
    Light &O = f.L(Hue::Orange, 6), &G = f.L(Hue::Gelb, 5), &W = f.L(Hue::Weiss, 4);
    const Tf P{p, 1.75f, a};
    Fill(O, P, {{-30, -8}, {-10, -13}, {14, -12}, {24, -6}, {20, 6}, {-6, 7}, {-26, 6}}, w * 0.7f, w, &G);
    for (const Vec b : {Vec{18, 3}, Vec{13, 5}})
    {
        O.Path({P(b), P(b.x + 17, b.y + 7), P(b.x + 29, b.y + 4)}, w, 9);
    }
    for (const Vec b : {Vec{-24, 2}, Vec{-20, 4}})
    {
        O.Path({P(b), P(b.x - 15, b.y + 9), P(b.x - 28, b.y + 7)}, w, 9);
    }
    O.Path({P(-29, -6), P(-42, -12), P(-52, -7 + 5 * std::sin(f.o * 0.5f)), P(-60, -14)}, w, 6);
    Fill(O, P, {{18, -14}, {22, -23}, {27, -17}, {34, -22}, {36, -14}, {43, -8}, {40, 0}, {28, 2}, {20, -3}}, w * 0.8f, w, &G);
    if (vorn)
    {
        for (const float x : {-22.0f, -13.0f, -4.0f, 5.0f, 13.0f}) // Streifen
        {
            Hole(O, P, {{x, -13}, {x + 4, -12}, {x + 2, 0}, {x, -3}});
        }
        G.Dot(P(34, -11), 2.8f, w);
        Fill(W, P, {{38, -4}, {42, -4}, {40, 3}}, w);
    }
}

inline void DschungelTigersprung(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.6f);
    Light &O = f.L(Hue::Orange, 6), &G = f.L(Hue::Gelb, 5), &W = f.L(Hue::Weiss, 4), &Bk = f.B(Hue::Moos, 5), &BH = f.B(Hue::Gruen, 3), &K = f.L(Hue::Rot, 5);
    const float v = f.on * (1 - Ease(t, LOS + 10, LOS + 30));
    for (s32 i = 0; i < 24 && v > 0; ++i) // Dickicht
    {
        Rnd q(601, i);
        const float k = Ease(t, START + 0.6f * i, START + 16 + 0.6f * i), s = q.Range(1.1f, 2.6f);
        Blatt(Bk, BH, {-130 + 13.5f * i, 8.0f - 35 * (i % 3)}, s * k, -PI / 2 + q.Range(-0.8f, 0.8f) + 0.06f * std::sin(o * 0.1f + i), 120 * v);
    }
    const float e = Ease(t, START + 14, START + 27) * (1 - Ease(t, LOS - 4, LOS + 2));
    if (e > 0) // Augen
    {
        const float blinzel = 1 - 0.95f * std::max(0.0f, 1 - std::fabs(Mod(o, 60) - 48) / 3);
        for (const float sx : {-1.0f, 1.0f})
        {
            const Tf P{{62 + 27 * sx, -122}, 1.6f};
            Fill(G, P, {{-9, 2 * sx}, {-2, -6 * blinzel}, {7, -2 * sx}, {1, 5 * blinzel}}, 255 * e);
            Hole(G, P, Oval(0, 0, 1.6f, 5 * blinzel, 8));
            for (s32 j = 0; j < 3; ++j)
            {
                W.Line({62 + 14 * sx, -96.0f + 5 * j}, {62 + 52 * sx, -102.0f + 9 * j}, 150 * e);
            }
        }
    }
    const float k = Ease(t, LOS, DRIN), da = 1 - Ease(t, DRIN + 3, DRIN + 12); // Sprung
    if (k > 0 && da > 0)
    {
        const Vec von{std::min(60.0f, f.MX - 70), -70}, nach{f.MX - 34, f.MY - 6};
        const float weit = nach.x - von.x, hoch = f.Sky(std::min(-274.0f, f.FV - 264));
        constexpr float kHell[3] = {1, 0.55f, 0.35f};
        for (s32 n = 2; n >= 0; --n)
        {
            const Vec p = Bezier(von, {von.x + 0.4f * weit, hoch}, {von.x + 0.65f * weit, hoch}, nach, std::max(0.0f, k - 0.05f * n));
            DschungelTiger(f, p, -0.55f + 1.25f * k, 245 * da * kHell[n], n == 0);
        }
    }
    for (s32 n = 0; n < 2; ++n) // zweimal drei Krallenspuren
    {
        const float u = t - DRIN - 9 * n;
        if (u >= 0 && u < 40)
        {
            const float z = Ease(u, 0, 4), w = 1 - Ease(u, 14, 40), sx = n ? -1.0f : 1.0f;
            for (s32 j = 0; j < 3; ++j)
            {
                const Vec a{f.MX + sx * (-46 + 24 * j), f.MY - 58};
                const Vec b = Mix(a, {f.MX + sx * (-14 + 24 * j), f.MY + 42}, z), m = Mix(a, b, 0.5f);
                K.Poly({a, {m.x + 6, m.y - 2}, b, {m.x - 6, m.y + 2}}, 235 * w);
                G.Line(a, b, 255 * w, 2);
            }
        }
    }
    Spray(O, {f.MX, f.MY}, t - DRIN, 22, 602, f.FV, 2, 7, -PI, PI, 22, 0.2f, 2);
    for (s32 i = 0; i < 14; ++i)
    {
        Rnd q(603, i);
        const float u = t - DRIN - i;
        if (u >= 0 && u < 46)
        {
            Blatt(f.L(Hue::Gruen, 4), f.L(Hue::Schleim, 3), {f.MX + q.Range(-70, 60) + 8 * std::sin(u * 0.2f + i), f.MY - 80 + 2.5f * u}, 0.5f, u * 0.1f + i, 200 * (1 - u / 46));
        }
    }
    const float h = std::max(0.0f, 1 - std::fabs(t - DRIN - 2) / 5) + std::max(0.0f, 1 - std::fabs(t - DRIN - 11) / 5);
    f.look.jerkX = 8 * h * (t < DRIN + 7 ? 1 : -1);
    f.look.jerkY = 6 * h;
}

// ---- 1: Trommelwirbel ----

inline void DschungelTrommelwirbel(Stage& f)
{
    constexpr float kSchlag[3] = {DRIN, DRIN + 11, DRIN + 22};
    const float t = f.t, o = f.o;
    f.Finster(0.5f);
    Light &O = f.L(Hue::Orange, 6), &G = f.L(Hue::Gelb, 5), &R = f.L(Hue::Ocker, 6), &W = f.L(Hue::Creme, 4), &Bk = f.B(Hue::Ocker, 6);
    const float v = f.on * (1 - Ease(t, LOS + 12, LOS + 28));
    if (v > 0)
    {
        // Schlaege nach der laufenden Uhr, nach dem Aufladen immer schneller
        const float mehr = std::min(48.0f, std::max(0.0f, t - START - 26));
        const float tempo = 0.09f + 0.0034f * mehr, phase = o * 0.09f + 0.0017f * mehr * mehr + 0.163f * std::max(0.0f, t - START - 74);
        const float teil = Mod(phase, 1);
        const s32 schlag = static_cast<s32>(std::floor(phase));
        const float puls = std::max(0.0f, 1 - teil / tempo / 7);
        constexpr float kX[3] = {-86, 82, 138};
        for (s32 i = 0; i < 3; ++i) // Trommeln
        {
            const Tf P{{kX[i], 3}, 1.45f + 0.12f * puls};
            const float h = 34.0f + 8 * (i % 2);
            Fill(R, P, {{-15, -h}, {15, -h}, {10, 0}, {-10, 0}}, 150 * v, 240 * v, &O);
            Fill(W, P, Oval(0, -h, 15, 4), (170 + 80 * puls) * v);
            Shape schnur;
            for (s32 j = 0; j < 7; ++j)
            {
                schnur.push_back(P(-15.0f + 5 * j, j % 2 ? -5 : -h + 3));
            }
            Line(O, schnur, 240 * v, 2);
        }
        for (s32 n = 0; n < 6; ++n)
        {
            const float u = (teil + n) / tempo;
            for (s32 i = 0; i < 3 && u < 18; ++i)
            {
                if ((schlag - n + i) % 2 == 0)
                {
                    const Tf P{{kX[i], 3}, 1.45f + 0.12f * puls};
                    Ring(G, P(0, -34.0f - 8 * (i % 2) - 3 * u), 14 + 3 * u, 4 + u, 240 * v * (1 - u / 18), 2);
                }
            }
            Ringe(Bk, {20, 3}, u, 20, 230 * v, 1, 0.13f, 8); // Schallwellen im Boden
            for (const float sx : {-1.0f, 1.0f})
            {
                if (u < 12)
                {
                    G.Line({18 + sx * 30, -80}, {18 + sx * (36 + 3 * u), -88 - 2 * u}, 230 * (1 - u / 12) * v, 3);
                }
            }
        }
    }
    if (t >= LOS && t < DRIN + 10) // Beben wandert zum Opfer
    {
        const float x0 = std::min(110.0f, f.MX * 0.3f);
        const s32 n = std::max(2, std::min(16, static_cast<s32>((f.MX - x0) / 32)));
        for (s32 j = 0; j <= n; ++j)
        {
            const float u = t - LOS - 23.0f * j / n;
            if (u >= 0 && u < 19)
            {
                const float x = x0 + (f.MX - x0) * j / n, h = 34 * std::sin(PI * u / 19), y = f.Floor(x);
                O.Poly({{x - 14, y + 5}, {x - 6, y + 3 - h}, {x, y - 2 - h * 0.5f}, {x + 7, y + 3 - h * 1.1f}, {x + 15, y + 5}}, 210);
            }
        }
    }
    const float da = Ease(t, LOS + 8, LOS + 20) * (1 - Ease(t, DRIN + 30, DRIN + 42)); // Riesenfaust
    if (da > 0)
    {
        float y = f.MY - 158;
        for (const float b : kSchlag)
        {
            if (t >= b - 5 && t < b + 6)
            {
                const float zu = Ease(t, b - 5, b);
                y += 112 * (t < b ? zu * zu : 1 - Ease(t, b + 1, b + 6));
            }
        }
        const Tf P{{f.MX - 4, y - 60 * (1 - da)}, 2.1f};
        Fill(R, P, {{-13, -110}, {13, -110}, {15, -20}, {-15, -20}}, 130 * da, 230 * da, &O);
        for (s32 j = 0; j < 8; ++j) // Fell
        {
            for (const float sx : {-1.0f, 1.0f})
            {
                O.Line(P(sx * 14, -100.0f + 10 * j), P(sx * 19, -93.0f + 10 * j), 220 * da, 2);
            }
        }
        Fill(R, P, {{-20, -22}, {20, -22}, {25, -8}, {24, 12}, {-24, 12}, {-25, -8}}, 200 * da, 255 * da, &O);
        for (const float x : {-12.0f, 0.0f, 12.0f})
        {
            O.Line(P(x, 12), P(x, -4), 255 * da, 2);
        }
        Fill(R, P, {{-24, -8}, {4, -10}, {8, -3}, {3, 3}, {-22, 2}}, 230 * da, 255 * da, &G);
    }
    for (s32 n = 0; n < 3; ++n)
    {
        const float u = t - kSchlag[n];
        Ringe(G, {f.MX, f.FV}, u, 18, 250, 2, 0.16f, 8);
        Spray(O, {f.MX, f.FV - 4}, u, 16, 612 + n, f.FV, 2, 7, -PI, 0, 18, 0.3f, 2.6f);
        if (u >= 0 && u < 9)
        {
            Stern(W, {f.MX - 4, f.MY - 34}, 54 * (1 - u / 9), 255 * (1 - u / 9), 0.5f * n);
        }
        if (u >= 0 && u < 8)
        {
            f.look.jerkY = 15 * (1 - u / 8);
        }
    }
}

// ---- 2: Zuschnappen ----

inline void DschungelZuschnappen(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.5f);
    Light &G = f.L(Hue::Gruen, 6), &H = f.L(Hue::Schleim, 4), &R = f.L(Hue::Pink, 7), &W = f.L(Hue::Creme, 4), &Bk = f.B(Hue::Moos, 6), &BG = f.B(Hue::Gruen, 3), &BR = f.B(Hue::Pink, 7);
    const float ab = 1 - Ease(t, ENDE - 22, ENDE - 5);
    for (s32 i = 0; i < 7; ++i) // Ranken um Abe
    {
        const float k = Ease(t, START + 2.5f * i, START + 24 + 2.5f * i) * (1 - Ease(t, LOS + 10, LOS + 26));
        if (k <= 0)
        {
            continue;
        }
        const bool vorn = i % 2 != 0;
        Light &L = vorn ? G : Bk, &A = vorn ? H : BG;
        Shape pts;
        for (s32 j = 0; j < 16; ++j)
        {
            const float u = j / 15.0f;
            pts.push_back({-104 + 40 * i + 13 * std::sin(u * 5 + i + o * 0.06f) * u, 4 - (90.0f + 34 * (i % 3)) * k * u});
        }
        Line(L, pts, 220 * k, 5);
        for (const s32 j : {4, 8, 12})
        {
            Blatt(L, A, pts[j], 0.5f * k, j % 8 ? -0.4f : PI + 0.4f, 220 * k);
        }
        const float auf = 0.35f + 0.3f * std::fabs(std::sin(o * 0.12f + i)); // kleine Fallen
        for (const float sx : {-1.0f, 1.0f})
        {
            Fill(vorn ? R : BR, {pts.back(), 0.85f * k, sx * auf}, {{0, 0}, {sx * 4, -12}, {sx * 13, -21}, {sx * 17, -10}, {sx * 12, 0}}, 190 * k);
        }
    }
    const float z = Ease(t, LOS, DRIN - 4); // Ranken kriechen ueber den Boden
    if (z > 0 && ab > 0)
    {
        const float x0 = std::min(40.0f, f.MX * 0.3f);
        for (s32 n = 0; n < 3; ++n)
        {
            const float lang = (f.MX - x0) * std::min(1.0f, z * (1 + 0.1f * n));
            Shape pts;
            for (s32 j = 0; j < 40; ++j)
            {
                const float x = x0 + lang * j / 39;
                pts.push_back({x, f.Floor(x) + 1 - 10 * n - 6 * std::sin(x * 0.05f + 2 * n - o * 0.12f)});
            }
            Line(n == 1 ? H : G, pts, 230 * ab, 5.0f - n);
            for (s32 j = 4; j < 40; j += 7)
            {
                Blatt(G, H, pts[j], 0.42f * std::min(1.0f, 3 * z), -1.0f + 2 * (j % 2), 215 * ab);
            }
        }
    }
    const float g = Ease(t, LOS + 16, DRIN - 2) * ab; // Riesige Falle klappt um das Opfer zu
    if (g > 0)
    {
        const float zu = Ease(t, DRIN - 1, DRIN + 5), kau = 0.07f * std::sin(o * 0.7f) * Ease(t, DRIN + 8, DRIN + 14);
        const Vec c{f.MX - 2, f.FV + 3};
        Bk.Path({{c.x + 60, f.FV + 6}, {c.x + 40, f.FV - 10}, c}, 230 * g, 12);
        for (const float sx : {-1.0f, 1.0f})
        {
            const Tf P{c, 1.55f * g, sx * (1.15f - 1.2f * zu + kau)};
            Shape blatt{{0, 0}}, innen{{0, -10}};
            for (s32 j = 0; j < 14; ++j)
            {
                const float u = j / 13.0f;
                const Vec b{sx * (4 + 30 * std::sin(PI * u)), -8 - 74 * u};
                blatt.push_back(b);
                innen.push_back({b.x * 0.72f, b.y * 0.93f - 3});
            }
            blatt.push_back({0, -80});
            innen.push_back({0, -72});
            Fill(G, P, blatt, 75 * g, 235 * g, &H);
            Fill(R, P, innen, (110 - 40 * zu) * g);
            for (s32 j = 0; j < 9; ++j) // Zaehne greifen ineinander
            {
                const float y = -14.0f - 8 * j;
                W.Line(P(0, y), P(-sx * 11, y - 3), 245 * g, 2);
            }
        }
    }
    Spray(H, {f.MX, f.MY - 20}, t - DRIN - 3, 24, 621, f.FV, 2, 6, -PI, 0, 22, 0.25f, 2.4f);
    for (s32 i = 0; i < 16; ++i) // Pollen
    {
        Rnd q(622, i);
        const float x = q.Range(f.left + 30, f.right - 30), y = q.Range(-224, 0);
        W.Dot({x + 12 * std::sin(o * 0.06f + i), y + 9 * std::cos(o * 0.08f + i)}, 1.5f, 180 * f.on * ab * (0.5f + 0.5f * std::sin(o * 0.2f + 2 * i)));
    }
    if (t >= DRIN + 4 && t < ENDE - 22)
    {
        f.look.jerkX = 3 * std::sin(o * 0.7f);
        f.look.jerkY = -5;
    }
}

// ---- 3: Farbenrausch ----

inline Hue DschungelFarbe(s32 i)
{
    constexpr Hue kFarbe[8] = {Hue::Rot, Hue::Orange, Hue::Gelb, Hue::Gruen, Hue::Tuerkis, Hue::Blau, Hue::Lila, Hue::Pink};
    return kFarbe[i & 7];
}

inline void DschungelFarbenrausch(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.45f);
    const auto takt = [&](float n) { return static_cast<s32>(o / n); };
    const Vec c{18, -60};
    const float v = f.on * (1 - Ease(t, DRIN + 14, DRIN + 32));
    for (s32 j = 0; j < 15 && v > 0; ++j) // Farbringe durch die ganze Halle
    {
        const float u = Mod(o * 0.013f + j / 15.0f, 1), da = Ease((t - START) / 60 - u, 0, 0.08f);
        if (da > 0)
        {
            Rnd q(630, j);
            Shape ring;
            for (s32 i = 0; i <= 48; ++i)
            {
                const float a = 2 * PI * i / 48, rx = 18 + 560 * u, ry = 14 + 330 * u, rau = Normal(q, 3);
                ring.push_back({c.x + (rx + rau) * std::cos(a), c.y - 40 + (ry + rau * ry / rx) * std::sin(a)});
            }
            Line(f.B(DschungelFarbe(j + takt(12)), 7), ring, 200 * v * da * std::pow(1 - u, 0.7f), 3 + 6 * u);
        }
    }
    const float w = f.on * (1 - Ease(t, LOS + 6, LOS + 22));
    for (s32 i = 0; i < 34 && w > 0; ++i) // Schuppen drehen sich um Abe
    {
        const float a = i * 2.4f + o * 0.03f, r = 26 + 3 * i * Ease(t, START, START + 50);
        const Hue farbe = DschungelFarbe(i + takt(6));
        Fill(std::sin(a) > 0 ? f.L(farbe, 5) : f.B(farbe, 7), {Polar({c.x, c.y - 30}, r, r * 0.75f, a), 1.3f, a}, {{-5, 0}, {0, -4}, {5, 0}, {0, 4}}, 225 * w);
    }
    const float e = Ease(t, START + 12, START + 27) * (1 - Ease(t, LOS + 12, LOS + 24));
    for (s32 n = 0; n < 2 && e > 0; ++n) // Augen drehen sich unabhaengig, dann schauen beide zum Opfer
    {
        const Vec m{n ? 96.0f : -28.0f, f.Sky(-186, 34)};
        for (s32 k = 0; k < 3; ++k)
        {
            const float r = (30.0f - 6 * k) * e;
            Ring(f.L(DschungelFarbe(k + 3 + takt(10)), 5), m, r, r, 235 * e, 3);
        }
        const float b = o * (n ? 0.09f : -0.13f);
        const Vec blick = Mix({std::cos(b), std::sin(b)}, {0.9f, 0.43f}, Ease(t, LOS - 14, LOS - 8));
        f.L(Hue::Weiss, 4).Dot({m.x + 9 * blick.x, m.y + 9 * blick.y}, 7, 255 * e);
    }
    const float h = Ease(t, DRIN, DRIN + 8) * (1 - Ease(t, DRIN + 24, DRIN + 34));
    f.look.jerkX = -18 * h + 4 * h * std::sin(o * 0.9f);
    const float k = Ease(t, LOS + 12, DRIN - 2), zur = Ease(t, DRIN + 24, DRIN + 34);
    if (k > 0 && zur < 1) // Zunge schnellt vor, klebt und zieht
    {
        Light &R = f.L(Hue::Pink, 6), &Ro = f.L(Hue::Rosa, 4);
        const Vec m{36, -74}, z = Mix(m, {f.MX - 22 + f.look.jerkX, f.MY - 8}, k * (1 - zur));
        const float bauch = 26 * std::sin(PI * k) * (1 - Ease(t, DRIN, DRIN + 6)) + 3 * std::sin(o * 1.1f);
        Shape pts;
        for (s32 j = 0; j < 30; ++j)
        {
            const float u = j / 29.0f;
            const Vec p = Mix(m, z, u);
            pts.push_back({p.x, p.y - bauch * std::sin(PI * u) + 2 * std::sin(18 * u + o)});
        }
        Line(R, pts, 245, 8);
        Line(Ro, pts, 220, 3);
        R.Dot(z, 15, 250);
        Ro.Dot({z.x - 3, z.y - 4}, 5, 220);
    }
    const float g = Ease(t, DRIN - 2, DRIN + 10) * f.out;
    for (s32 j = 0; j < 6 && g > 0; ++j) // Opfer leuchtet in allen Farben
    {
        const float u = Mod(o * 0.03f + j / 6.0f, 1);
        Ring(f.L(DschungelFarbe(j + takt(9)), 6), {f.MX - 2, f.MY - 2}, 26 + 40 * u, 32 + 40 * u, 225 * g * (1 - u), 4);
    }
    Spray(f.L(Hue::Gelb, 5), {f.MX - 10, f.MY - 8}, t - DRIN + 2, 16, 631, f.FV, 2, 6, -PI, PI, 20, 0.15f, 2);
    Spray(f.L(Hue::Tuerkis, 5), {f.MX - 10, f.MY - 8}, t - DRIN + 2, 16, 632, f.FV, 2, 6, -PI, PI, 20, 0.15f, 2);
}

// ---- 4: Tempelfluch ----

// Steinblock mit Glyphe, p = Mitte unten
inline void DschungelBlock(Stage& f, Vec p, float w, float h, float v, s32 n)
{
    Light &S = f.L(Hue::Stein, 4), &G = f.L(Hue::Tuerkis, 6);
    const Tf P{p};
    Fill(S, P, {{-w, 0}, {-w, -h}, {w, -h}, {w, 0}}, v * 0.5f, v);
    const float m = -h / 2, k = std::min(w, h / 2) * 0.55f;
    switch (n % 4)
    {
        case 0:
            Ring(G, P(0, m), k, k, v, 2);
            G.Dot(P(0, m), k * 0.35f, v);
            break;
        case 1:
            G.Path({P(-k, m + k), P(-k, m - k), P(k, m - k), P(k, m + k * 0.3f), P(0, m + k * 0.3f)}, v, 2);
            break;
        case 2:
            G.Path({P(-k, m - k), P(k, m), P(-k, m + k)}, v, 2);
            G.Dot(P(-k * 0.3f, m), 2, v);
            break;
        default:
            for (const float d : {-0.7f, 0.0f, 0.7f})
            {
                G.Line(P(-k, m + k * d), P(k, m + k * d), v, 2);
            }
            break;
    }
}

inline void DschungelTempelfluch(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.55f);
    Light &J = f.L(Hue::Tuerkis, 6), &BS = f.B(Hue::Stein, 4), &BJ = f.B(Hue::Tuerkis, 9);
    const float v = f.on * (1 - Ease(t, LOS + 14, LOS + 34)), cx = 34;
    for (s32 j = 0; j < 6 && v > 0; ++j) // Stufenpyramide
    {
        const float k = Ease(t, START + 3.5f * j, START + 12 + 3.5f * j), w = 128.0f - 19 * j, y = 6.0f - 29 * j;
        if (k > 0)
        {
            const Shape stufe{{cx - w, y}, {cx - w, y - 29 * k}, {cx + w, y - 29 * k}, {cx + w, y}};
            Poly(BS, stufe, 62 * v);
            Line(BS, stufe, 215 * v, 2);
            for (float x = cx - w + 24 + 9 * (j % 2); x < cx + w; x += 34)
            {
                BS.Line({x, y}, {x, y - 29 * k}, 110 * v);
            }
        }
    }
    const float e = v * Ease(t, START + 18, START + 30); // Waechtergesicht
    if (e > 0)
    {
        const Tf P{{cx, -118}, 1.8f};
        for (const float sx : {-1.0f, 1.0f})
        {
            Fill(BJ, P, {{sx * 7, -7}, {sx * 25, -10}, {sx * 23, 1}, {sx * 9, 3}}, (190 + 60 * std::sin(o * 0.3f)) * e);
            BJ.Path({P(sx * 30, -14), P(sx * 30, 10), P(sx * 22, 16)}, 220 * e, 2);
        }
        Closed(BJ, Map(P, {{-20, 14}, {20, 14}, {20, 25}, {-20, 25}}), 235 * e, 2);
        for (s32 x = -13; x < 20; x += 7)
        {
            BJ.Line(P(static_cast<float>(x), 14), P(static_cast<float>(x), 25), 235 * e, 2);
        }
    }
    if (t >= LOS && t < DRIN + 14) // Bloecke fahren der Reihe nach hoch
    {
        const float x0 = std::min(100.0f, f.MX * 0.3f), x1 = std::max(x0 + 32, f.MX - 20);
        const s32 n = std::max(1, static_cast<s32>((x1 - x0) / 32));
        for (s32 j = 0; j <= n; ++j)
        {
            const float u = t - LOS - 22.0f * j / n;
            if (u > 0 && u < 18)
            {
                const float x = x0 + (x1 - x0) * j / n;
                DschungelBlock(f, {x, f.Floor(x) + 5}, 13, (34.0f + 20 * (j % 3)) * std::pow(std::max(0.0f, std::sin(PI * u / 18)), 0.6f), 230, j);
            }
        }
    }
    const float spr = Ease(t, ENDE - 22, ENDE - 6);
    for (s32 j = 0; j < 12 && spr < 1; ++j) // Mauer um das Opfer: Bloecke fallen an ihren Platz
    {
        const s32 r = j / 3, c = j % 3 - 1;
        const float t0 = DRIN - 4 + 2 * j, e0 = Ease(t, t0, t0 + 5), k = e0 * e0;
        if (k > 0 && !(c == 0 && (r == 1 || r == 2))) // Guckloch
        {
            Rnd q(641, j);
            const float x = f.MX - 2 + c * (r % 2 ? 38.0f : 43.0f), y = f.FV + 5 - 29 * r;
            DschungelBlock(f, {x + 90 * spr * (c + q.Range(-0.4f, 0.4f)), y - 170 * (1 - k) + 60 * spr * spr * (1 - r * 0.3f)}, 18, 28, 235 * k * (1 - spr), j);
        }
    }
    const float a = Ease(t, DRIN + 24, DRIN + 32) * f.out;
    for (const float sx : {-1.0f, 1.0f})
    {
        Fill(J, {{f.MX - 2 + 9 * sx, f.MY - 2}, 1.1f}, {{-6, 2 * sx}, {0, -4}, {6, -2 * sx}, {0, 4}}, (190 + 60 * std::sin(o * 0.5f)) * a);
    }
    for (s32 i = 0; i < 18; ++i)
    {
        Rnd q(642, i);
        const float u = Mod(o + q.Range(0, 36), 36) / 36;
        J.Dot({q.Range(f.left + 30, f.right - 20), -200 * u}, 1.6f, 190 * f.on * f.out * (1 - u));
    }
    if (t >= DRIN && t < DRIN + 22)
    {
        f.look.jerkX = 2.5f * std::sin(o * 1.9f);
    }
}

inline void DrawDschungel(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            DschungelTigersprung(f);
            break;
        case 1:
            DschungelTrommelwirbel(f);
            break;
        case 2:
            DschungelZuschnappen(f);
            break;
        case 3:
            DschungelFarbenrausch(f);
            break;
        default:
            DschungelTempelfluch(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
