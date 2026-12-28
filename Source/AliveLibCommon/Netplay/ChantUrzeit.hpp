#pragma once

#include "ChantHelfer.hpp"

// COOP: Chant-Effekte des Themes Urzeit. Vorlage: sprite-tool/chant_themes_6.py.
namespace Netplay {
namespace Chant {

// ---- 0: Hoehlenmalerei ----

inline void UrzeitMaennchen(Light& l, Vec p, float s, float o, float v, float wurf, float flip)
{
    const Tf P{p, s, 0, flip};
    const float w = 8 * std::sin(o * 0.5f);
    l.Path({P(0, -14), P(w, -6), P(w * 1.3f - 2, 0)}, v, 2.4f * s);
    l.Path({P(0, -14), P(-w, -6), P(-w * 1.3f - 2, 0)}, v, 2.4f * s);
    l.Line(P(0, -13), P(2, -29), v, 3.6f * s);
    l.Dot(P(3, -34), 3.6f * s, v);
    for (const float d : {-1.0f, 0.0f, 1.0f})
    {
        l.Line(P(1, -36), P(-3 + 2 * d, -42 - std::fabs(d)), v);
    }
    l.Line(P(2, -26), P(-7, -20), v, 2 * s);
    l.Line(P(2, -26), P(11, -32 + 8 * wurf), v, 2 * s);
    if (wurf < 0.5f)
    {
        l.Line(P(-9, -37), P(29, -29), v, 1.6f * s);
    }
}

inline void UrzeitHoehlenmalerei(Stage& f)
{
    static constexpr Vec kWisent[23] = {{-52, 0}, {-50, -26}, {-38, -36}, {-12, -38}, {6, -54}, {24, -56}, {38, -44}, {50, -40}, {60, -24}, {54, -12}, {42, -14}, {34, -2},
                                        {30, 20}, {24, 20}, {22, 0}, {-18, 2}, {-26, 20}, {-32, 20}, {-34, 2}, {-46, 4}, {-48, 22}, {-53, 22}, {-52, 0}};
    const float t = f.t, o = f.o;
    f.Finster(0.45f);
    Light &O = f.L(Hue::Ocker, 4), &R = f.L(Hue::Rot, 4), &C = f.L(Hue::Creme, 4), &BO = f.B(Hue::Ocker, 4), &BC = f.B(Hue::Creme, 4), &BR = f.B(Hue::Rot, 4);
    const float v = f.on * (1 - Ease(t, DRIN + 24, DRIN + 46));
    const float wand = f.Sky(-244, 30);
    for (s32 i = 0; i < 8 && v > 0; ++i) // Handabdruecke stempeln sich an die Wand, im Fackelschein
    {
        Rnd q(851, i);
        const float t0 = START + 3 * i, k = Ease(t, t0, t0 + 4) * v * (0.88f + 0.12f * std::sin(o * 0.23f + 1.3f * i));
        const float dx = q.Range(-8, 8), dy = q.Range(-6, 6);
        const Tf P{{-112 + 38 * i + dx, wand + 40 * (i % 3) + dy}, 1.15f + 0.4f * (1 - Ease(t, t0, t0 + 6)), q.Range(-0.5f, 0.5f)};
        if (k <= 0)
        {
            continue;
        }
        Light& l = i % 3 == 0 ? BO : (i % 3 == 1 ? BR : BC);
        Fill(l, P, Oval(0, 0, 7, 8), 150 * k);
        for (s32 j = 0; j < 5; ++j)
        {
            const float a = -PI / 2 + (j - 2) * 0.36f - (j == 0 ? 0.5f : 0), lang = j ? 17.0f : 13.0f;
            l.Line(P(5 * std::cos(a), 5 * std::sin(a)), P(lang * std::cos(a), lang * std::sin(a)), 160 * k, 4);
        }
    }
    // Wisent wird Strich fuer Strich gemalt
    const Tf W{{66, f.Sky(-126, 106)}, 1.25f};
    const float n = Ease(t, START + 8, START + 52) * 22, fertig = Ease(t, START + 50, START + 60);
    if (v > 0)
    {
        Shape p;
        const s32 j = static_cast<s32>(n);
        for (s32 i = 0; i <= j; ++i)
        {
            p.push_back(W(kWisent[i]));
        }
        if (j < 22)
        {
            p.push_back(W(Mix(kWisent[j], kWisent[j + 1], n - j)));
            R.Dot(p.back(), 3.5f + 1.5f * std::sin(o * 0.4f), 230 * v); // Farbe am Finger
        }
        if (fertig > 0)
        {
            Poly(BO, p, 80 * v * fertig);
        }
        Line(BO, p, 245 * v, 4);
        if (fertig > 0)
        {
            BC.Path({W(46, -42), W(52, -56), W(47, -65)}, 245 * v * fertig, 4);
            BC.Path({W(54, -36), W(60, -50), W(55, -59)}, 245 * v * fertig, 4);
            BC.Dot(W(50, -28), 3, 255 * v * fertig);
        }
    }
    const float nah = std::min(1.0f, f.MX / 150); // steht das Opfer dicht vor Abe, ruecken die Jaeger zusammen
    for (s32 i = 0; i < 7; ++i) // Strichmaennchen loesen sich von der Wand und jagen los
    {
        const float t0 = LOS - 20 + 2 * i, da = Ease(t, t0, t0 + 8);
        if (da <= 0)
        {
            continue;
        }
        const bool links = i % 2 == 0 || i < 3;
        const float sx = links ? 1.0f : -1.0f;
        Vec p{-92.0f + 36 * i, -60.0f - 22 * (i % 2)};
        float k = 0, x1 = 0;
        if (t > LOS)
        {
            x1 = links ? f.MX - nah * (96 - 11 * i) : f.MX + 46 + 9 * i;
            k = Ease(t, LOS + i, DRIN + 2 * (i % 3));
            const float runter = Ease(k, 0, 0.35f);
            p.x += (x1 - p.x) * k;
            p.y += (5 + f.FV * k - p.y) * runter;
        }
        const bool fest = k >= 1;
        const float wurf = Ease(t, DRIN + 3 * i, DRIN + 5 + 3 * i);
        const float renn = links || x1 > -92 + 36 * i ? 1.0f : -1.0f;
        UrzeitMaennchen(i % 3 == 0 ? O : (i % 3 == 1 ? R : C), {p.x, p.y - (fest ? 6 * std::fabs(std::sin(o * 0.3f + i)) : 0)}, 1.35f, fest ? o * 0.5f : o + 3 * i, 240 * da * f.out, wurf, fest ? sx : renn);
        const float u = (t - DRIN - 3 * i - 3) / 6; // Speer fliegt
        if (u >= 0)
        {
            const Vec z{f.MX - 2 - 8 * sx, f.MY - 26 + 9 * i};
            const Vec s = Mix({x1 + 14 * sx, f.FV - 44}, z, std::min(1.0f, u));
            C.Line({s.x - 32 * sx, s.y - 7}, s, 240 * f.out, 2);
            Spray(R, z, t - DRIN - 3 * i - 9, 5, 852 + i, f.FV, 1, 4, -PI, PI, 10, 0.2f, 1.6f);
        }
    }
    const float g = Ease(t, DRIN + 24, DRIN + 38) * f.out; // Das Opfer als Hoehlenbild umrandet
    if (g > 0)
    {
        const Vec c{f.MX - 2, f.MY - 2};
        Shape r;
        for (s32 j = 0; j < 40; ++j)
        {
            const float a = -PI / 2 + 2 * PI * g * j / 39;
            r.push_back(Polar(c, 47 + 3 * std::sin(5 * a + 1), 52 + 3 * std::sin(4 * a), a));
        }
        Line(O, r, 240 * g, 4);
        for (s32 j = 0; j < 12; ++j)
        {
            const float a = j * PI / 6;
            R.Line(Polar(c, 56, 61, a), Polar(c, 66, 71, a), 230 * g, 3);
        }
    }
    if (t >= DRIN && t < DRIN + 26)
    {
        f.look.jerkX = 3 * std::sin(o * 1.7f);
    }
}

// ---- 1: Urzeitjaeger ----

// gang = Uhr der Beine, steht beim Biss still
inline void UrzeitSkelett(Stage& f, Vec p, float s, float gang, float v, float maul, float a, float neig)
{
    Light& W = f.L(Hue::Knochen, 5);
    const Tf P{{p.x, p.y - 4 * std::fabs(std::sin(gang * 0.22f))}, s, a};
    for (s32 j = 0; j < 2; ++j) // Beine
    {
        const float ph = j * PI, d = j ? 1.0f : 0.65f;
        const float w = std::sin(gang * 0.22f + ph), h = 9 * std::max(0.0f, std::cos(gang * 0.22f + ph));
        const Vec ferse = P(-4 + 15 * w, -15 - h);
        W.Path({P(-4, -50), P(6 + 9 * w, -31), ferse}, v * d, 5 * s);
        W.Path({ferse, P(1 + 17 * w, -2 - h), P(12 + 17 * w, -1 - h)}, v * d, 4 * s);
    }
    const Vec rueck[8] = {{-78, -44 + 5 * std::sin(f.o * 0.15f)}, {-58, -49}, {-38, -54}, {-18, -56}, {0, -57}, {18, -64}, {32, -74}, {42, -82}};
    for (s32 j = 0; j < 7; ++j)
    {
        W.Line(P(rueck[j]), P(rueck[j + 1]), v, 4 * s);
        for (const float k : {0.0f, 0.5f})
        {
            const Vec q = Mix(rueck[j], rueck[j + 1], k);
            W.Line(P(q), P(q.x - 3, q.y - 7), v, 2 * s);
        }
    }
    for (s32 j = 0; j < 6; ++j) // Rippen
    {
        const float x = 2.0f + 5 * j;
        W.Path({P(x, -58.0f - j), P(x + 5, -48.0f - j), P(x + 1, -38 - j * 1.4f)}, v * 0.9f, 2 * s);
    }
    W.Path({P(26, -52), P(34, -46), P(40, -49)}, v, 2 * s);
    const Tf K{P(42, -84), s, a + neig};
    const Shape schaedel{{-9, -3}, {-7, -17}, {5, -21}, {22, -17}, {36, -10}, {37, -3}, {20, -1}, {2, 2}};
    PolyOver(W, Map(K, schaedel), v * 0.6f);
    Closed(W, Map(K, schaedel), v);
    Hole(W, K, Oval(3, -11, 4.2f, 4.6f, 12));
    Hole(W, K, Oval(16, -11, 4, 3, 10));
    Hole(W, K, Oval(31, -8, 2, 1.6f, 8));
    f.L(Hue::Rot, 6).Dot(K(3, -11), 2.6f * s, v);
    Fill(W, K, {{-6, 2}, {4, 4 + 7 * maul}, {22, 4 + 16 * maul}, {34, 2 + 21 * maul}, {32, 6 + 22 * maul}, {18, 10 + 17 * maul}, {-2, 9 + 5 * maul}}, v * 0.6f, v);
    for (s32 j = 0; j < 6; ++j)
    {
        const float x = 8.0f + 5 * j, u = maul * x / 34;
        Fill(W, K, {{x - 2, -2}, {x + 2, -2.5f}, {x, 5}}, v);
        Fill(W, K, {{x - 2, 3 + 21 * u}, {x + 2, 3 + 21 * u}, {x, -4 + 20 * u}}, v);
    }
}

inline void UrzeitJaeger(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.6f);
    Light &B = f.B(Hue::Blau, 6), &E = f.B(Hue::Eis, 4), &O = f.L(Hue::Orange, 6), &W = f.L(Hue::Knochen, 5);
    const float v = f.on * (1 - Ease(t, LOS + 10, LOS + 30));
    const float gang = o - std::max(0.0f, t - (DRIN - 6)); // beim Biss bleibt er stehen
    // Pfuetzen zittern bei jedem Schritt, im Takt der Beine
    constexpr float kSchritt = PI / 0.22f;
    const float takt = Mod(o, kSchritt), wucht = v * (0.55f + 0.45f * Ease(t, START + 20, LOS));
    for (s32 i = 0; i < 3 && v > 0; ++i)
    {
        const Vec c{i == 0 ? -76.0f : (i == 1 ? 84.0f : 170.0f), 3};
        const float rx = 38.0f - 6 * i;
        Poly(B, Oval(c.x, c.y, rx * f.on, 6), 120 * v);
        for (s32 j = 0; j < 6; ++j)
        {
            const float k = takt + kSchritt * (j / 3) - 4 * (j % 3);
            if (k >= 0 && k < 14)
            {
                Ring(E, c, rx * k / 14, 5.5f * k / 14, 250 * wucht * (1 - k / 14), 2);
            }
        }
        if (takt < 9)
        {
            for (const float d : {-9.0f, 0.0f, 8.0f})
            {
                E.Dot({c.x + d, -9 * std::sin(PI * takt / 9) * (2 - std::fabs(d) / 9)}, 2, 240 * wucht);
            }
        }
    }
    for (s32 i = 0; i < 12 && v > 0; ++i) // Farnwald
    {
        const float k = Ease(t, START + 2 * i, START + 20 + 2 * i) * v;
        for (s32 j = 0; j < 5 && k > 0; ++j)
        {
            Blatt(f.B(Hue::Moos, 5), f.B(Hue::Gruen, 3), {-134.0f + 25 * i, 5}, (1 + 0.35f * (i % 3)) * k, -PI / 2 + (j - 2) * 0.5f + 0.04f * std::sin(o * 0.1f + i), 135 * k);
        }
    }
    // Skelett stapft heran und beisst zu
    const float da = Ease(t, START + 26, START + 50), weg = 1 - Ease(t, DRIN + 26, DRIN + 40);
    if (da > 0 && weg > 0)
    {
        Vec p{-246 + 160 * da, 5};
        if (t > LOS)
        {
            p = Mix(p, {f.MX - 160, f.FV + 5}, Ease(t, LOS, DRIN - 6));
        }
        const float biss = t - DRIN + 6;
        const float offen = 0.25f + 0.3f * std::fabs(std::sin(gang * 0.12f)) + 0.5f * Ease(t, LOS + 8, DRIN - 8);
        const float schnapp = Ease(biss, 0, 6);
        const float maul = biss < 0 ? offen : offen + (0.22f - offen) * schnapp;
        const float neig = biss < 0 ? -0.25f * Ease(t, LOS + 10, DRIN - 8) : -0.25f + 0.75f * schnapp + (biss > 6 ? 0.09f * std::sin(o * 0.9f) : 0);
        const float schrei = Ease(t, START + 50, START + 56) * (1 - Ease(t, LOS, LOS + 6));
        for (s32 j = 0; j < 4 && schrei > 0; ++j) // Urschrei
        {
            const float u = Mod(o * 0.06f + j / 4.0f, 1);
            Ring(O, {p.x + 118, p.y - 181}, 16 + 70 * u, 16 + 70 * u, 190 * (1 - u) * schrei, 3, -0.75f, 0.55f);
        }
        UrzeitSkelett(f, p, 1.75f, gang, 235 * da * weg, maul, 0.36f * Ease(biss, -3, 5) * (1 - 0.5f * Ease(biss, 30, 44)), neig);
    }
    const float u = t - DRIN;
    if (u >= 0 && u < 12)
    {
        Stern(W, {f.MX - 8, f.MY - 16}, 66 * (1 - u / 12), 255 * (1 - u / 12), 0.4f);
    }
    Spray(O, {f.MX - 6, f.MY - 10}, u, 26, 861, f.FV, 2, 7, -PI, 0, 24, 0.28f, 2.2f);
    const float g = Ease(t, DRIN + 30, DRIN + 42) * f.out; // Zahnabdruck
    for (s32 j = 0; j < 16 && g > 0; ++j)
    {
        const float sy = j < 8 ? -1.0f : 1.0f, x = static_cast<float>(j % 8);
        const Tf P{{f.MX - 42 + 11.5f * x, f.MY - 4 + sy * (50 - 5.6f * std::pow(std::fabs(x - 3.5f), 1.3f))}};
        Fill(W, P, {{-5, 0}, {5, 0}, {0, -13 * sy}}, 225 * g);
    }
    if (t >= DRIN && t < DRIN + 26)
    {
        f.look.jerkX = 7 * std::sin(o * 0.9f);
        f.look.jerkY = -7;
    }
}

// ---- 2: Stampede ----

inline void UrzeitTriceratops(Light& l, Light& h, Light& horn, Light* auge, Vec p, float s, float o, float v)
{
    const Tier d = Vier(l, h, p, s, o, 190 * v, 23, 11, 12, 0.6f, 0, 5);
    const Tf& P = d.P;
    const float y = d.y;
    Fill(l, P, {{-20, y - 2}, {-34, y + 2}, {-44, y + 9}, {-22, y + 6}}, 190 * v);
    for (s32 j = 0; j < 7; ++j) // Nackenschild
    {
        const float a = -2.7f + 0.42f * j;
        Fill(l, P, {{18, y - 4}, Polar({18, y - 5}, 19, 19, a), Polar({18, y - 5}, 19, 19, a + 0.42f)}, 95 * v, 240 * v, &h);
    }
    const Shape kopf{{17, y - 13}, {31, y - 7}, {39, y + 3}, {33, y + 9}, {18, y + 7}};
    PolyOver(l, Map(P, kopf), 130 * v);
    Closed(h, Map(P, kopf), 250 * v);
    horn.Line(P(24, y - 11), P(39, y - 25), 250 * v, 2.7f * s);
    horn.Line(P(28, y - 9), P(45, y - 19), 250 * v, 2.7f * s);
    horn.Line(P(36, y - 2), P(43, y - 9), 250 * v, 2.7f * s);
    if (auge)
    {
        auge->Dot(P(29, y - 3), 1.8f * s, 255 * v);
    }
}

inline void UrzeitStampede(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.45f);
    Light &O = f.L(Hue::Orange, 6), &W = f.L(Hue::Creme, 4), &BO = f.B(Hue::Ocker, 6), &BC = f.B(Hue::Creme, 4), &D = f.L(Hue::Braun, 12), &BD = f.B(Hue::Braun, 12);
    const float v = f.on * (1 - Ease(t, LOS, LOS + 20)), beben = Ease(t, START - 20, LOS - 20);
    for (s32 j = 0; j < 18 && v > 0; ++j) // Steinchen huepfen, immer hoeher
    {
        Rnd q(871, j);
        const float h = 34 * beben * std::fabs(std::sin(o * (0.33f + 0.05f * (j % 4)) + j)) * q.Range(0.4f, 1);
        O.Dot({-116.0f + 15 * j, 2 - h}, q.Range(1.8f, 4), 225 * v);
    }
    for (s32 j = 0; j < 5; ++j) // Risse im Boden
    {
        const float k = Ease(t, START + 4 + 8 * j, START + 20 + 8 * j) * v;
        Rnd q(872, j);
        Shape p;
        for (s32 i = 0; i < 7 && i <= static_cast<s32>(7 * k); ++i)
        {
            p.push_back({-96.0f + 54 * j + 9 * i, 3 + q.Range(-4, 4)});
        }
        Line(BO, p, 245 * k, 2);
    }
    // Links quillt Staub herein, dann bricht die Herde hervor. Ab LOS laeuft sie so schnell, dass sie bei DRIN - 4 beim Opfer ist
    const float start = std::max(f.left - 40, -260.0f);
    const float vorher = Ease(t, LOS - 30, LOS - 4) * (1 - Ease(t, LOS + 4, LOS + 22));
    for (s32 i = 0; i < 12 && vorher > 0; ++i)
    {
        Rnd q(875, i);
        const float x = start + 20 + (30 + 8 * i) * vorher, y = q.Range(0, 60);
        (i % 3 == 0 ? D : BD).Dot({x + 5 * std::sin(o * 0.13f + 2 * i), -y * vorher}, q.Range(12, 26), 74 * vorher);
    }
    constexpr float kAb = LOS - 14;
    if (t >= kAb)
    {
        float front = start + 13 * (std::min(t, LOS) - kAb);
        if (t > LOS)
        {
            const float tempo = std::max(4.0f, (f.MX - front) / (DRIN - 4 - LOS));
            front += tempo * (std::min(t, DRIN - 4) - LOS) + std::max(15.5f, tempo) * std::max(0.0f, t - DRIN + 4);
        }
        const auto boden = [&](float x) { return t > LOS ? f.Floor(x) * Ease(t, LOS, LOS + 10) : 0.0f; };
        const float duenn = 1 - Ease(t, DRIN + 20, DRIN + 44);
        for (s32 i = 0; i < 46 && duenn > 0; ++i)
        {
            Rnd q(873, i);
            const float x = front - 10 - 11 * i + 26 * std::sin(static_cast<float>(i)), alt = std::max(0.0f, t - kAb - i * 0.7f);
            const float hoch = q.Range(0, 74) * std::min(1.0f, alt / 12);
            if (x > start && x < f.right + 40)
            {
                (i % 3 == 0 ? D : BD).Dot({x, boden(x) - hoch}, q.Range(14, 30), 74 * duenn * Ease(x, start, start + 40));
            }
        }
        for (s32 i = 0; i < 6; ++i)
        {
            const bool vorn = i % 2 == 0;
            const float x = front - 98 * i;
            if (x > start && x < f.right + 90)
            {
                Light& l = vorn ? f.L(i / 2 % 2 ? Hue::Gold : Hue::Orange, 6) : BO;
                UrzeitTriceratops(l, vorn ? W : BC, vorn ? W : BC, vorn ? &f.L(Hue::Gelb, 4) : nullptr, {x, boden(x) + (vorn ? 6 : -6)}, vorn ? 1.75f : 1.35f, o * 1.25f + 4 * i, Ease(x, start, start + 60));
            }
        }
    }
    for (s32 i = 0; i < 24; ++i) // Getroffen
    {
        Rnd q(874, i);
        const float u = t - DRIN + 6 - i * 0.7f;
        if (u >= 0 && u < 26)
        {
            const float x0 = 5 * q.Range(-1, 1), y0 = q.Range(2, 5), x1 = 5 * q.Range(-1, 1), y1 = q.Range(2, 5), g = f.FV + 0.2f * u * u;
            O.Line({f.MX + x0 * u, g - 4 - y0 * u}, {f.MX + x1 * u, g - y1 * u}, 90 * (1 - u / 26), 2);
        }
    }
    const float h = Ease(t, DRIN - 4, DRIN + 2) * (1 - Ease(t, DRIN + 16, DRIN + 24));
    const float n = Ease(t, DRIN + 18, DRIN + 26) * (1 - Ease(t, ENDE - 22, ENDE - 8));
    f.look.jerkX = 9 * h * std::sin(o * 1.5f);
    f.look.jerkY = -26 * h * std::fabs(std::sin(o * 0.5f)) + 20 * n;
    const float g = Ease(t, DRIN + 20, DRIN + 32) * f.out; // Sternchen und Fussabdruecke
    if (g > 0)
    {
        for (s32 j = 0; j < 5; ++j)
        {
            const float a = o * 0.13f + j * 2 * PI / 5;
            Stern(std::sin(a) > 0 ? f.L(Hue::Gelb, 5) : f.B(Hue::Gelb, 5), Polar({f.MX - 2, f.MY - 34 + f.look.jerkY}, 38, 9, a), 9, 245 * g, a);
        }
        Light& T = f.L(Hue::Ocker, 5);
        for (s32 j = 0; j < 6; ++j)
        {
            const float x = f.MX - 180 + 46 * j, y = f.Floor(x) + 3 * (j % 2);
            Poly(T, Oval(x, y + 5, 10, 3), 215 * g);
            for (const float d : {6.0f, 10.0f, 13.0f})
            {
                T.Dot({x + d, y + 1 + (d - 9) * 0.9f}, 2, 215 * g);
            }
        }
    }
}

// ---- 3: Sonnenplatten ----

inline void UrzeitPlatte(Light& l, Light& h, Vec p, float s, float a, float v, float licht)
{
    if (s < 0.05f || v <= 0)
    {
        return;
    }
    const Tf P{p, s, a};
    Fill(l, P, {{-9, 0}, {-15, -17}, {-8, -33}, {0, -45}, {8, -33}, {15, -17}, {9, 0}}, v * (0.35f + 0.4f * licht), v, &h);
    for (const float x : {-6.0f, 0.0f, 6.0f})
    {
        h.Line(P(x * 0.8f, -3), P(x * 0.75f, x == 0 ? -37.0f : -28.0f), v * (0.4f + 0.6f * licht));
    }
}

inline void UrzeitSonnenplatten(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.5f);
    Light &T = f.L(Hue::Tuerkis, 6), &G = f.L(Hue::Gelb, 5), &W = f.L(Hue::Weiss, 5), &BT = f.B(Hue::Tuerkis, 6), &BG = f.B(Hue::Gelb, 6), &BE = f.B(Hue::Eis, 4);
    const float v = 1 - Ease(t, DRIN + 14, DRIN + 34);
    Vec oben[9];
    for (s32 i = 0; i < 9; ++i) // Kamm aus Platten waechst als Bogen hinter Abe aus dem Boden
    {
        const float a = -PI + 0.28f + i * (PI - 0.56f) / 8;
        const float k = Ease(t, START + 2.6f * i, START + 11 + 2.6f * i), lad = Ease(t, START + 34 + 3.4f * i, START + 42 + 3.4f * i);
        const float gr = 1.25f + 0.75f * std::sin(PI * (i + 0.5f) / 9);
        const Vec p = Polar({24, -10}, 107.5f * k, 96 * k, a);
        const float glimm = 0.3f * (1 - lad) * (0.5f + 0.5f * std::sin(o * 0.2f - i * 0.7f)); // lebt auch vor dem Aufladen
        UrzeitPlatte(BT, lad > 0.5f ? BG : BE, p, gr * k, a + PI / 2, 235 * v * k, lad + glimm);
        oben[i] = Polar(p, 45 * gr, 45 * gr, a);
        const float sonne = std::max(lad, 0.45f * k) * v * (1 - Ease(t, LOS, LOS + 6));
        if (lad > 0)
        {
            BG.Dot(oben[i], (4 + 4 * std::fabs(std::sin(o * 0.3f + i))) * lad, 245 * v);
        }
        for (s32 j = 0; j < 3 && sonne > 0; ++j) // Sonnenstrahlen fallen ein
        {
            const float u = Mod(o * 0.05f + j / 3.0f + i * 0.13f, 1);
            BG.Line(Polar(oben[i], 50 * (1 - u), 50 * (1 - u), a), Polar(oben[i], 59 - 50 * u, 59 - 50 * u, a), 190 * u * sonne, 2);
        }
    }
    // Energie buendelt sich in Abes Haenden
    const float s = Ease(t, LOS - 18, LOS) * (1 - Ease(t, DRIN + 8, DRIN + 20));
    const Vec hand{f.hand.x + 23, f.hand.y - 2};
    if (s > 0)
    {
        for (s32 i = 0; i < 9; ++i)
        {
            Rnd q(881, i, static_cast<s32>(o / 2));
            Shape p;
            for (s32 j = 0; j < 9; ++j)
            {
                const float rau = j > 0 && j < 8 ? 4.0f : 0.0f;
                const Vec m = Mix(oben[i], hand, j / 8.0f);
                const float dx = Normal(q, rau), dy = Normal(q, rau);
                p.push_back({m.x + dx, m.y + dy});
            }
            Line(T, p, 170 * s);
        }
        G.Dot(hand, (12 + 3 * std::sin(o * 0.9f)) * s, 230 * s);
        W.Dot(hand, 7 * s, 255 * s);
        Ring(T, hand, 20 * s, 20 * s, 220 * s, 2);
    }
    const float b = Ease(t, LOS + 4, LOS + 8) * (1 - Ease(t, DRIN + 8, DRIN + 18)); // Strahl
    if (b > 0)
    {
        const float l = Ease(t, LOS + 4, DRIN - 6), d = 1 + 0.2f * std::sin(o * 1.7f);
        const Vec ziel{f.MX - 6, f.MY - 4}, e = Mix(hand, ziel, l);
        T.Line(hand, e, 200 * b, 22 * d * b);
        G.Line(hand, e, 230 * b, 11 * d * b);
        W.Line(hand, e, 255 * b, 5);
        for (s32 j = 0; j < 9; ++j)
        {
            Ring(T, Mix(hand, ziel, Mod(o * 0.09f + j / 9.0f, 1) * l), 5, 17, 220 * b, 2);
        }
        Stern(W, e, 34 + 8 * std::sin(o * 1.3f), 255 * b, o * 0.2f);
        Spray(G, e, Mod(o, 8), 9, 882 + static_cast<s32>(o / 8), 1e6f, 2, 6, 1.7f, 4.6f, 8, 0.1f, 1.8f, 240 * b);
    }
    for (s32 i = 0; i < 11; ++i) // Kleine Platten schliessen sich um das Opfer und leuchten
    {
        const float a = -PI + 0.1f + i * (PI - 0.2f) / 10, k = Ease(t, DRIN + 4 + 1.3f * i, DRIN + 12 + 1.3f * i) * f.out;
        UrzeitPlatte(T, G, Polar({f.MX - 2, f.FV - 6}, 50, 84, a), 0.62f * k, a + PI / 2, 235 * k, 0.5f + 0.5f * std::sin(o * 0.3f - i * 0.6f));
    }
    Ringe(f.L(Hue::Orange, 7), {f.MX, f.MY}, t - DRIN - 2, 20, 230, 2, 1, 5);
    if (t >= DRIN - 8 && t < DRIN + 14)
    {
        f.look.jerkX = 3 * std::sin(o * 2.2f);
    }
}

// ---- 4: Eiszeitherde ----

inline void UrzeitMammut(Light& l, Light& h, Light& zahn, Vec p, float s, float o, float v, s32 n)
{
    const Tier d = Vier(l, h, p, s, o * 0.5f + 4 * n, v, 24, 14, 18, 0.5f, 0, 7);
    const Tf& P = d.P;
    const float y = d.y, w = 5 * std::sin(o * 0.2f + n);
    Fill(l, P, {{4, y - 9}, {12, y - 25}, {24, y - 27}, {33, y - 16}, {32, y - 2}, {18, y + 5}}, v * 0.75f, v, &h);
    Fill(l, P, {{13, y - 27}, {19, y - 31}, {26, y - 28}}, v * 0.9f, v);
    l.Path({P(32, y - 9), P(39, y + 2), P(38 + w, y + 15), P(43 + 1.6f * w, y + 23)}, v, 5 * s);
    zahn.Path({P(30, y - 3), P(41, y + 8), P(52, y + 5), P(55, y - 6)}, v, 3 * s);
    const Shape ohr = Map(P, {{10, y - 17}, {19, y - 17}, {17, y + 1}, {8, y - 3}});
    PolyOver(l, ohr, v * 0.6f);
    Closed(h, ohr, v);
    for (s32 j = 0; j < 9; ++j) // Zottelfell
    {
        const float x = -22.0f + 5 * j;
        h.Line(P(x, y + 8), P(x - 2 + 2 * std::sin(o * 0.25f + j), y + 18), v * 0.8f, 2);
    }
    Hole(l, P, Oval(27, y - 15, 1.8f, 1.8f, 8));
}

inline void UrzeitEiszeitherde(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.4f);
    Light &W = f.L(Hue::Weiss, 4), &E = f.L(Hue::Eis, 6), &BE = f.B(Hue::Eis, 5);
    const float sturm = f.on * f.out;
    const float x0 = f.left - 30, breit = f.right - f.left + 60, y0 = f.Sky(-300), hoch = 30 - y0;
    const float boe = Ease(t, START + 20, LOS) * std::max(0.0f, t - START - 20); // Wind nimmt zu
    for (s32 i = 0; i < 120 && sturm > 0; ++i) // Schneesturm
    {
        Rnd q(891, i);
        const float sp = q.Range(5, 12), weit = sp * 0.6f * (o + boe);
        const float x = x0 + Mod(q.Range(0, breit) + weit, breit);
        const float y = y0 + Mod(q.Range(0, hoch) + 1.6f * o + 0.16f * weit + 8 * std::sin(o * 0.1f + i), hoch);
        (i % 3 == 0 ? W : BE).Line({x, y}, {x - sp * 0.9f, y - 2}, 205 * sturm, i % 4 ? 2.0f : 3.0f);
    }
    for (s32 n = 0; n < 2; ++n) // Schneewehen, beim Opfer erst nach dem Loslassen
    {
        const float k = (n ? Ease(t, LOS, LOS + 20) : Ease(t, START, LOS)) * f.out;
        if (k <= 0)
        {
            continue;
        }
        const float a = n ? f.MX - 90 : -130.0f, w = n ? 180.0f : 300.0f, boden = n ? f.FV : 0.0f;
        Shape p;
        for (s32 j = 0; j < 24; ++j)
        {
            const float u = j / 23.0f;
            p.push_back({a + w * u, boden + 6 - (9 + 5 * std::sin(9 * u + 4 * n)) * k * std::sqrt(std::max(0.0f, std::sin(PI * u)))});
        }
        Poly(E, p, 120 * k);
        Line(W, p, 190 * k);
    }
    // Herde zieht vorbei: hinten kleiner als Schatten, vorn deutlich
    const float start = std::max(f.left - 110, -260.0f), schraeg = Ease(t, LOS, LOS + 16);
    const float v = 220 * (1 - Ease(t, ENDE - 30, ENDE - 14));
    for (s32 i = 5; i >= 0 && v > 0; --i)
    {
        const bool hinten = i % 2 == 1;
        const float x = start - 118 * i + 9.3f * std::max(0.0f, t - START - 14);
        if (x <= start || x > f.right + 130)
        {
            continue;
        }
        const float boden = schraeg > 0 ? f.Floor(x) * schraeg : 0.0f;
        Light& l = hinten ? f.Custom(100, {90, 170, 255}, {14, 60, 150}, 8, 1.5f, false) : f.B(Hue::Blau, 6);
        Light& h = hinten ? BE : f.Custom(101, {150, 230, 255}, {30, 90, 170}, 4, 1.5f, false);
        UrzeitMammut(l, h, W, {x, boden + (hinten ? -9 : 7)}, hinten ? 1.55f : 1.9f, o, v * (hinten ? 0.8f : 1.0f) * Ease(x, start, start + 60), i);
    }
    // Eisblock um das Opfer
    const float k = Ease(t, DRIN - 4, DRIN + 10), weg = Ease(t, ENDE - 16, ENDE - 5);
    if (k > 0 && weg <= 0)
    {
        const Tf P{{f.MX - 2, f.FV + 3}};
        Fill(E, P, {{-46, 4 * k}, {-52, -46 * k}, {-40, -92 * k}, {-12, -106 * k}, {28, -100 * k}, {46, -62 * k}, {49, -18 * k}, {42, 4 * k}}, 62, 240, &W);
        constexpr float kKante[5][4] = {{-52, -46, -14, -38}, {-14, -38, -12, -106}, {-14, -38, 18, -30}, {18, -30, 46, -62}, {18, -30, 12, 4}};
        for (const auto& c : kKante)
        {
            W.Line(P(c[0], c[1] * k), P(c[2], c[3] * k), 150);
        }
        const float g = Mod(o * 0.03f, 1);
        W.Line(P(-44 + 60 * g, -20), P(-26 + 60 * g, -76), 170 * std::sin(PI * g) * Ease(t, DRIN + 10, DRIN + 14), 5);
        for (s32 i = 0; i < 6; ++i)
        {
            Stern(W, P(-40.0f + 16 * i, -20 - 60 * Mod(i * 0.618f, 1)), 8 * k * std::max(0.0f, std::sin(o * 0.2f + 2 * i)), 245);
        }
    }
    for (s32 i = 0; i < 16 && weg > 0 && weg < 1; ++i) // zerspringt
    {
        Rnd q(892, i);
        const float a = q.Range(-PI, 0);
        const Vec z{f.MX - 2 + (34 + 130 * weg) * std::cos(a), f.FV - 46 + (40 + 70 * weg) * std::sin(a) + 120 * weg * weg};
        Fill(E, {z, 1.2f, 5 * weg + i}, {{-8, 5}, {1, -10}, {9, 4}}, 160 * (1 - weg), 250 * (1 - weg), &W);
    }
}

inline void DrawUrzeit(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            UrzeitHoehlenmalerei(f);
            break;
        case 1:
            UrzeitJaeger(f);
            break;
        case 2:
            UrzeitStampede(f);
            break;
        case 3:
            UrzeitSonnenplatten(f);
            break;
        default:
            UrzeitEiszeitherde(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
