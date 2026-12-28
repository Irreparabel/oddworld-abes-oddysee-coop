#pragma once

#include "ChantHelfer.hpp"

// COOP: Chant-Effekte des Themes Zirkus. Vorlage: sprite-tool/chant_themes_6.py.
namespace Netplay {
namespace Chant {

inline Light& ZirkusBunt(Stage& f, s32 i, float blur)
{
    constexpr Hue kBunt[6] = {Hue::Rot, Hue::Gelb, Hue::Tuerkis, Hue::Pink, Hue::Gruen, Hue::Orange};
    return f.L(kBunt[i % 6], blur);
}

// Boden unter x; die Hoehe des Opfers fliesst erst ab LOS ein, ohne Sprung
inline float ZirkusBoden(const Stage& f, float x)
{
    return f.t < LOS ? 0 : f.Floor(x) * Ease(f.t, LOS, LOS + 10);
}

// ---- 0: Manege ----

inline void ZirkusManege(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.65f);
    Light &R = f.L(Hue::Rot, 7), &G = f.L(Hue::Gold, 5), &W = f.L(Hue::Weiss, 5), &BR = f.B(Hue::Rot, 6), &BG = f.B(Hue::Gold, 5), &Li = f.L(Hue::Lila, 5);
    const float auf = Ease(t, START + 14, START + 46), rest = 1 - Ease(t, ENDE - 24, ENDE - 6), v = f.on * rest;
    const float breit = f.right - f.left, oben = f.Sky(-278);
    for (const float sx : {1.0f, -1.0f}) // Vorhang geht auf
    {
        const float rand = sx > 0 ? f.left : f.right, w = breit * (0.516f - 0.41f * auf), eng = 1 - 0.12f * auf;
        for (s32 j = 0; j < 9; ++j)
        {
            const float x0 = w * j / 9, x1 = w * (j + 1) / 9;
            const auto p = [&](float x, float y) { return Vec{rand + sx * (x + 4 * std::sin(o * 0.12f + j + y * 0.02f)), y}; };
            BR.Poly({p(x0, oben), p(x1, oben), p(x1 * eng, 6), p(x0 * eng, 6)}, (j % 2 ? 95 : 165) * v);
        }
        BG.Line({rand + sx * w * 0.95f, -70}, {rand, -96}, 240 * v, 5);
    }
    BG.Line({f.left, oben}, {f.right, oben}, 245 * v, 3);
    for (s32 j = 0; j < 11; ++j) // Girlande oben
    {
        const float x = f.left + breit * j / 10, r = breit / 20;
        const Shape bogen = Oval(x, oben + 8, r, 22, 9, 0, PI);
        Shape tuch{{x - r, oben}, {x + r, oben}};
        tuch.insert(tuch.end(), bogen.begin(), bogen.end());
        Poly(BR, tuch, 200 * v);
        Line(BG, bogen, 245 * v, 3);
    }
    // Scheinwerfer schwenken und finden das Opfer
    const float fund = Ease(t, LOS, DRIN - 4);
    Light* const lampe[3] = {&W, &f.L(Hue::Gelb, 7), &f.L(Hue::Rosa, 7)};
    constexpr float kOrt[3] = {0.14f, 0.516f, 0.875f};
    for (s32 i = 0; i < 3; ++i)
    {
        const float suche = f.left + breit * (0.5f + 0.39f * std::sin(o * (0.055f + 0.013f * i) + 2 * i));
        const float z = suche + (f.MX - 2 - suche) * fund, y = f.FV * fund + 3, q = f.left + breit * kOrt[i], br = 44 + 12 * fund;
        const float s = Ease(t, START + 12 + 10 * i, START + 24 + 10 * i) * rest;
        lampe[i]->Poly({{q - 5, oben}, {q + 5, oben}, {z + br, y}, {z - br, y}}, (38 + 22 * fund) * s);
        Poly(*lampe[i], Oval(z, y, br, 8), 90 * s);
    }
    // Publikum aus Licht klatscht am unteren Bildrand
    const float unten = std::min(62.0f, W.Where().ToLocal({0, 476}).y);
    for (s32 i = 0; i < 15; ++i)
    {
        const float x = f.left + breit * (0.031f + 0.067f * i), h = 7 * std::fabs(std::sin(o * 0.3f + i * 1.3f)) * auf;
        const float k = Ease(t, START + 12 + i, START + 24 + i) * rest, c = 5 + 6 * std::fabs(std::sin(o * 0.55f + i));
        Li.Dot({x, unten - 12 - h * 0.5f}, 11, 130 * k);
        for (const float sx : {-1.0f, 1.0f})
        {
            Li.Line({x + 9 * sx, unten}, {x + c * sx * 0.6f, unten - 32 - h}, 200 * k, 4);
        }
    }
    const float u = t - DRIN; // Sterne und Konfetti beim Treffer
    for (s32 j = 0; j < 3; ++j)
    {
        const float k = u - 6 * j;
        if (k >= 0 && k < 22)
        {
            Stern(G, {f.MX - 2, f.MY - 6}, 34 + 4 * k, 230 * (1 - k / 22), 0.3f * j + u * 0.05f);
        }
    }
    for (s32 i = 0; i < 44; ++i)
    {
        Rnd q(701, i);
        const float k = u - i * 0.3f;
        if (k >= 0 && k < 54)
        {
            const float x = f.MX + q.Range(-110, 100) + 10 * std::sin(k * 0.2f + i), y = oben + 2 + (f.FV - oben) * k / 54;
            Rect(ZirkusBunt(f, i, 4), x, y, 2.0f + (static_cast<s32>(o / 3) + i) % 3, 4, 235 * rest);
        }
    }
    const float an = Ease(t, DRIN + 14, DRIN + 26) * f.out; // Zylinder
    if (an > 0)
    {
        const Tf P{{f.MX - 3, f.MY - 60 - 26 * (1 - Ease(t, DRIN + 14, DRIN + 24))}, 1.3f, 0.12f * std::sin(o * 0.2f)};
        Fill(R, P, {{-12, 0}, {-13, -26}, {13, -26}, {12, 0}}, 90 * an, 245 * an, &W);
        G.Line(P(-12, -4), P(12, -4), 250 * an, 6);
        W.Line(P(-21, 1), P(21, 1), 250 * an, 4);
    }
}

// ---- 1: Clownsauto ----

inline void ZirkusClown(Stage& f, Vec p, float s, s32 n, float v, float tempo)
{
    const float o = f.o;
    Light &H = ZirkusBunt(f, n + 2, 5), &W = f.L(Hue::Creme, 4);
    const Tf P = Figur(ZirkusBunt(f, n, 5), W, p, s, o + 3 * n, v, tempo);
    for (const float sx : {-1.0f, 1.0f})
    {
        H.Dot(P(1 + 6.5f * sx, -31), 3.6f * s, v);
    }
    f.L(Hue::Rot, 4).Dot(P(4, -29), 1.8f * s, v);
    Fill(H, P, {{-3, -34}, {5, -34}, {1, -42}}, v);
    W.Dot(P(1, -43), 1.5f * s, v);
    const float w = 4 * std::sin(o * 0.7f + n);
    W.Line(P(-3, -21), P(-9, -26 - w), v, 2);
    W.Line(P(4, -21), P(10, -26 + w), v, 2);
}

inline void ZirkusClownsauto(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.3f);
    Light &Bk = f.B(Hue::Grau, 10), &W = f.L(Hue::Weiss, 4);
    // Auto kurvt um Abe, faehrt dann zum Opfer
    const float k = Ease(t, LOS, DRIN - 8), a = o * 0.1f, tief = std::sin(a);
    const bool vorn = tief > 0 || k > 0;
    const float x = 14 + 104 * std::cos(a) * (1 - k) + (f.MX - 96) * k;
    const float boden = ZirkusBoden(f, x), y = 2 + (7 * tief - 4) * (1 - k) + boden + (k > 0 ? (f.FV - boden) * k : 0);
    const float flip = k > 0 || tief < 0 ? 1.0f : -1.0f;
    const float w = 245 * f.on * (1 - Ease(t, ENDE - 26, ENDE - 12));
    Light &LR = f.L(Hue::Rot, 6, vorn), &LG = f.L(Hue::Gelb, 5, vorn), &LW = f.L(Hue::Weiss, 4, vorn), &LT = f.L(Hue::Tuerkis, 5, vorn);
    const float hopp = 2 * std::fabs(std::sin(o * 0.8f)) + 5 * std::fabs(std::sin(o * 0.6f)) * Ease(t, DRIN - 12, DRIN - 8);
    const Tf P{{x, y - hopp}, 1.5f - 0.15f * (1 - tief) * (1 - k), 0.05f * std::sin(o * 0.6f), flip};
    if (w > 0)
    {
        Fill(LR, P, {{-23, -7}, {-23, -17}, {-12, -19}, {-8, -29}, {7, -29}, {11, -19}, {23, -16}, {24, -7}}, w * 0.62f, w, &LG);
        Fill(LT, P, {{-5, -20}, {-3, -26}, {5, -26}, {8, -20}}, w * 0.8f);
        for (const float qx : {-13.0f, 13.0f})
        {
            Ring(LW, P(qx, -6), 9, 9, w, 4);
            LG.Dot(P(qx, -6), 4, w);
        }
        LG.Dot(P(24, -13), 4, w);
        Ring(LW, P(-13, -22), 5, 5, w, 2);
        for (s32 i = 0; i < 5; ++i) // Auspuffwoelkchen
        {
            const float u = Mod(o * 0.06f + i / 5.0f, 1);
            Bk.Dot({x - flip * (36 + 46 * u), y - 10 - 26 * u}, 4 + 10 * u, 0.7f * w * (1 - u));
        }
        if (static_cast<s32>(o / 9) % 2 == 0 && t > START + 14 && t < LOS) // Hupe
        {
            for (s32 j = 0; j < 3; ++j)
            {
                LG.Line(P(28.0f + 3 * j, -22.0f - 6 * j), P(36.0f + 5 * j, -26.0f - 8 * j), 240, 2);
            }
        }
    }
    // Immer mehr Clowns steigen aus und klettern auf das Opfer
    const float weg = Ease(t, ENDE - 24, ENDE - 8);
    constexpr s32 kErster[4] = {0, 5, 9, 12};
    for (s32 n = 0; n < 13 && weg < 1; ++n)
    {
        const float u = (t - (DRIN - 12 + 2.6f * n)) / 13;
        if (u < 0)
        {
            continue;
        }
        const s32 reihe = n < 5 ? 0 : (n < 9 ? 1 : (n < 12 ? 2 : 3));
        const Vec ziel{f.MX - 2 + (n - kErster[reihe] - (4 - reihe) * 0.5f) * 25, f.FV + 4 - 31 * reihe};
        Vec p = Bezier({x + 6, y - 40}, {x + 20, y - 120}, {ziel.x - 20, ziel.y - 90}, ziel, Ease(u, 0, 1));
        Rnd q(711, n);
        p.x += q.Range(-130, 90) * weg;
        p.y -= 80 * std::sin(PI * weg);
        ZirkusClown(f, p, 1.05f, n, 165 * (1 - weg), u < 1 ? 0.5f : 0.22f);
    }
    for (s32 i = 0; i < 7; ++i) // Luftballons
    {
        const float u = t - DRIN - 5 * i;
        if (u > 0 && f.out > 0)
        {
            const Vec b{f.MX - 74 + 24 * i + 6 * std::sin(o * 0.1f + i), f.FV - 40 - 3.6f * u};
            Fill(ZirkusBunt(f, i, 6), {b}, Oval(0, 0, 10, 13), 160 * f.out, 245 * f.out);
            W.Dot({b.x - 3, b.y - 5}, 2, 230 * f.out);
            W.Line({b.x, b.y + 13}, {b.x + 3 * std::sin(o * 0.3f + i), b.y + 34}, 150 * f.out);
        }
    }
    f.look.jerkY = 6 * Ease(t, DRIN + 4, DRIN + 20) * (1 - Ease(t, ENDE - 24, ENDE - 14));
}

// ---- 2: Hau den Lukas ----

inline void ZirkusHauDenLukas(Stage& f)
{
    constexpr float HIEB = LOS - 14;
    const float t = f.t, o = f.o;
    f.Finster(0.4f);
    Light &R = f.L(Hue::Rot, 6), &G = f.L(Hue::Gelb, 5), &W = f.L(Hue::Weiss, 4), &O = f.L(Hue::Orange, 5), &BR = f.B(Hue::Rot, 5), &BG = f.B(Hue::Gold, 4), &BB = f.B(Hue::Braun, 3);
    const float v = f.on * (1 - Ease(t, DRIN + 16, DRIN + 36));
    const float c = 100, ganz = std::max(110.0f, -f.Sky(-236, 34)), mass = ganz / 236, hoch = ganz * Ease(t, START, START + 24);
    BR.Poly({{c - 13, 0}, {c + 13, 0}, {c + 13, -hoch}, {c - 13, -hoch}}, 120 * v);
    BG.Path({{c - 13, 0}, {c - 13, -hoch}, {c + 13, -hoch}, {c + 13, 0}}, 240 * v, 2);
    const float hub = std::min(1.0f, std::max(0.0f, (t - HIEB) / (LOS + 2 - HIEB))), puck = hub * (2 - hub);
    for (s32 j = 0; j < 11; ++j) // Lampen: Lauflicht, dann mit dem Puck hoch, dann Geblinke
    {
        const float y = -(22.0f + 19 * j) * mass;
        const s32 takt = static_cast<s32>(o / 3);
        const bool an = t < HIEB ? (takt + 11 - j) % 6 == 0 : (puck * 11 > j && t < LOS + 2) || (t >= LOS + 2 && (takt + j) % 2);
        if (-y < hoch)
        {
            for (const float sx : {-1.0f, 1.0f})
            {
                (an ? ZirkusBunt(f, j, 7) : BB).Dot({c + 21 * sx, y}, an ? 5.5f : 4.0f, (an ? 250 : 190) * v);
            }
        }
    }
    Rect(W, c - 10, (-16 - 200 * puck) * mass, 20, 8, 250 * v);
    const Vec glocke{c, -hoch - 12};
    const float sw = t > LOS ? 0.4f * std::sin((t - LOS) * 0.9f) * std::max(0.0f, 1 - (t - LOS) / 30) : 0;
    Fill(G, {glocke, 1.4f, sw}, {{-14, 6}, {-10, -2}, {-6, -12}, {6, -12}, {10, -2}, {14, 6}}, 200 * v, 250 * v, &W);
    Ringe(G, glocke, t - LOS - 2, 26, 250, 3, 1, 5);
    const float h = Ease(t, START + 14, START + 28) * (1 - Ease(t, LOS + 4, LOS + 16)); // Riesenhammer
    if (h > 0)
    {
        const float schlag = Ease(t, HIEB - 6, HIEB);
        const float a = -0.75f - 0.35f * Ease(t, START + 28, HIEB - 6) + 2.67f * schlag * schlag + 0.05f * std::sin(o * 0.2f) * (1 - Ease(t, HIEB - 12, HIEB - 6));
        const Tf P{{34, -34}, 1.35f, a};
        f.L(Hue::Ocker, 4).Line(P(0, 0), P(0, -46), 245 * h, 6);
        Fill(R, P, {{-22, -62}, {22, -62}, {22, -42}, {-22, -42}}, 160 * h, 250 * h, &G);
        for (const float x : {-16.0f, 16.0f})
        {
            G.Line(P(x, -62), P(x, -42), 250 * h, 4);
        }
    }
    Ringe(O, {c - 8, 0}, t - HIEB, 16, 250, 2, 0.2f, 7);
    Spray(G, {c - 8, -4}, t - HIEB, 14, 721, 0, 2, 6, -PI, 0, 16, 0.3f, 2);
    // Ein Stern springt aus der Glocke und schlaegt unter dem Opfer ein
    const float k = (t - LOS - 2) / (DRIN - LOS - 2);
    if (k >= 0 && k < 1)
    {
        const auto bahn = [&](float u) { return Bezier(glocke, {glocke.x + 110 * std::min(1.0f, f.MX / 365), f.Sky(-304, 14)}, {f.MX - 60, f.Sky(-284, 14)}, {f.MX - 4, f.FV - 4}, std::max(0.0f, u)); };
        for (s32 j = 0; j < 12; ++j)
        {
            ZirkusBunt(f, j, 6).Dot(bahn(k - 0.02f * j), 9 - 0.7f * j, 210.0f - 15 * j);
        }
        Stern(W, bahn(k), 22, 255, t * 0.3f);
        Stern(G, bahn(k), 16, 255, t * 0.3f + PI / 4);
    }
    const float u = t - DRIN, s = Ease(t, DRIN + 2, DRIN + 14) * f.out;
    Ringe(G, {f.MX, f.FV}, u, 22, 250, 3, 0.2f, 7);
    Spray(O, {f.MX, f.FV - 4}, u, 26, 722, f.FV, 3, 8, -PI, 0, 26, 0.3f, 2.2f);
    const float ab = Ease(t, ENDE - 26, ENDE - 14), heb = Ease(t, DRIN, DRIN + 9) * (1 - ab * ab), hebt = -96 * heb + 7 * heb * std::sin(o * 0.3f);
    if (s > 0)
    {
        for (s32 j = 0; j < 7; ++j) // Lichtsaeule schiebt es hoch
        {
            const float y = f.FV - 15 * j;
            if (y > f.MY + 44 + hebt)
            {
                ZirkusBunt(f, j + static_cast<s32>(o / 4), 6).Line({f.MX - 26, y}, {f.MX + 22, y}, 215 * s, 8);
            }
        }
        for (s32 j = 0; j < 6; ++j)
        {
            const float a = o * 0.13f + j * PI / 3;
            Stern(j % 2 ? G : W, Polar({f.MX - 2, f.MY - 42 + hebt}, 44, 10, a), 8, 245 * s, a);
        }
    }
    f.look.jerkY = hebt * W.Where().scale;
}

// ---- 3: Feuerreifen ----

inline void ZirkusLoewe(Stage& f, Vec p, float s, float a, float v)
{
    const float o = f.o;
    Light &O = f.L(Hue::Gold, 6), &G = f.L(Hue::Orange, 6), &W = f.L(Hue::Weiss, 4);
    const Tf P{p, s, a};
    Fill(O, P, {{-28, -6}, {-8, -10}, {12, -9}, {16, 4}, {-6, 7}, {-26, 6}}, v * 0.7f, v, &W);
    constexpr float kVorn[2][2] = {{12, 1}, {8, 3}}, kHinten[2][2] = {{-23, 1}, {-19, 3}};
    for (const auto& b : kVorn)
    {
        O.Path({P(b[0], 3), P(b[0] + 15, 8 + b[1]), P(b[0] + 26, 4 + b[1])}, v, 7);
    }
    for (const auto& b : kHinten)
    {
        O.Path({P(b[0], 3), P(b[0] - 14, 9 + b[1]), P(b[0] - 26, 6 + b[1])}, v, 7);
    }
    const float schwanz = -3 + 4 * std::sin(o * 0.5f);
    O.Path({P(-27, -4), P(-40, -9), P(-50, schwanz)}, v, 4);
    G.Dot(P(-52, schwanz), 5 * s, v);
    for (s32 j = 0; j < 13; ++j) // Maehne
    {
        const float b = j * 2 * PI / 13, r = 19 + 2 * std::sin(o * 0.8f + j);
        Fill(G, P, {Polar({22, -9}, 9, 9, b - 0.3f), Polar({22, -9}, r, r, b), Polar({22, -9}, 9, 9, b + 0.3f)}, v * 0.85f);
    }
    Fill(O, P, {{14, -16}, {28, -17}, {32, -10}, {38, -6}, {36, 0}, {24, 1}, {15, -3}}, v, v, &W);
    Hole(O, P, Oval(28, -11, 1.8f, 1.8f, 8));
    Hole(O, P, {{28, -3}, {37, -3}, {34, 1}});
    Fill(W, P, {{14, -24}, {16, -31}, {20, -26}, {23, -33}, {26, -26}, {30, -31}, {31, -23}}, v);
}

inline void ZirkusFeuerreifen(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.55f);
    Light &O = f.L(Hue::Orange, 7), &G = f.L(Hue::Gelb, 5), &R = f.L(Hue::Rot, 7), &BO = f.B(Hue::Orange, 8), &BG = f.B(Hue::Gelb, 5), &BR = f.B(Hue::Rot, 5), &BS = f.B(Hue::Grau, 4);
    const float v = f.on * (1 - Ease(t, DRIN + 10, DRIN + 30));
    // Die Reifen ruecken beim Absprung gleichmaessig zwischen Abe und Opfer
    constexpr float kReifen[3][2] = {{96, -92}, {190, -138}, {288, -104}};
    const float rueck = Ease(t, LOS, LOS + 7), eng = std::min(1.0f, std::max(0.4f, (f.right - 24) / 288));
    Vec pts[5] = {{10, -30}, {}, {}, {}, {f.MX - 34, f.MY - 2}};
    for (s32 n = 0; n < 3; ++n)
    {
        const float x = kReifen[n][0] * eng + (kReifen[n][0] * f.MX / 365 - kReifen[n][0] * eng) * rueck;
        const float boden = t < LOS ? 0 : f.Floor(x) * rueck, y = f.Sky(kReifen[n][1] + boden, 72);
        pts[n + 1] = {x, y};
        const float k = Ease(t, START + 8 * n, START + 6 + 8 * n) * v, an = Ease(t, START + 10 + 9 * n, START + 26 + 9 * n);
        BS.Line({x, y + 46}, {x, boden + 3}, 220 * k, 4);
        Ring(BR, {x, y}, 19, 46, 245 * k, 5, PI / 2, PI * 1.5f); // hintere Haelfte hinter dem Loewen
        Ring(R, {x, y}, 19, 46, 245 * k, 5, -PI / 2, PI / 2);
        for (s32 j = 0; j < 16 && v * an > 0; ++j)
        {
            const float a = j * PI / 8;
            const bool vorn = std::cos(a) > 0;
            Flamme(vorn ? O : BO, vorn ? G : BG, Polar({x, y + 4}, 19, 46, a), (18.0f + 6 * ((j * 5) % 3)) * an, 6, o, 215 * v, static_cast<float>(j + n));
        }
    }
    const float k = (t - LOS) / (DRIN - LOS), weg = 1 - Ease(t, DRIN + 6, DRIN + 18); // Loewe springt durch alle drei
    if (k >= 0 && weg > 0)
    {
        const auto bahn = [&](float u) {
            u = std::min(0.9999f, std::max(0.0f, u)) * 4;
            const s32 j = static_cast<s32>(u);
            const float h = u - j;
            const Vec a = pts[std::max(0, j - 1)], b = pts[j], c = pts[j + 1], d = pts[std::min(4, j + 2)];
            const auto achse = [h](float a1, float b1, float c1, float d1) { return 0.5f * (2 * b1 + (c1 - a1) * h + (2 * a1 - 5 * b1 + 4 * c1 - d1) * h * h + (3 * b1 - a1 - 3 * c1 + d1) * h * h * h); };
            return Vec{achse(a.x, b.x, c.x, d.x), achse(a.y, b.y, c.y, d.y)};
        };
        const Vec p = bahn(k), q = bahn(k + 0.03f);
        for (s32 j = 0; j < 10; ++j)
        {
            const Vec z = bahn(k - 0.025f * j);
            O.Dot({z.x - 20, z.y}, 11.0f - j, 90 * weg);
        }
        ZirkusLoewe(f, p, 1.35f, k < 0.97f ? std::atan2(q.y - p.y, q.x - p.x) * 0.8f : 0.25f, 245 * weg * Ease(t, LOS, LOS + 4));
        for (s32 n = 0; n < 3; ++n)
        {
            Spray(G, pts[n + 1], t - LOS - (n + 1) * (DRIN - LOS) / 4, 14, 731 + n, std::max(0.0f, f.FV), 2, 6, -PI, PI, 16, 0.15f, 1.8f);
        }
    }
    const float u = t - DRIN;
    Ringe(O, {f.MX, f.MY}, u, 18, 240, 2, 1, 5);
    Spray(O, {f.MX, f.MY}, u, 26, 735, f.FV, 2, 7, -PI, PI, 24, 0.15f, 2.2f);
    for (s32 n = 0; n < 3; ++n) // Bruellen
    {
        const float w = u - 8 - 7 * n;
        if (w >= 0 && w < 18 && u < 34)
        {
            Ring(G, {f.MX - 34, f.MY - 12}, 10 + 6 * w, 10 + 6 * w, 235 * (1 - w / 18), 4, -0.6f, 0.6f);
        }
    }
    const float g = Ease(t, DRIN + 16, DRIN + 28) * f.out; // Feuerreifen um das Opfer
    for (s32 j = 0; j < 14 && g > 0; ++j)
    {
        Flamme(O, G, Polar({f.MX - 2, f.MY + 6}, 46, 50, j * PI / 7 + o * 0.05f), 22 * g, 7, o, 215 * g, static_cast<float>(j));
    }
    const float h = std::max(0.0f, 1 - std::fabs(t - DRIN - 5) / 9);
    f.look.jerkX = 18 * h * O.Where().dir;
    f.look.jerkY = 5 * h;
}

// ---- 4: Popcornlawine ----

inline void ZirkusKorn(Stage& f, Vec p, float s, float a, float v)
{
    Light& W = f.L(Hue::Creme, 5);
    const Tf P{p, s, a};
    W.Dot(P(-3.5f, -1), 4 * s, v * 0.8f);
    W.Dot(P(3, -3), 4.4f * s, v * 0.8f);
    W.Dot(P(1, 3.5f), 4 * s, v * 0.8f);
    f.L(Hue::Gold, 6).Dot(P(0, 0), 2.2f * s, v);
}

inline void ZirkusPopcornlawine(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.3f);
    Light &G = f.L(Hue::Gold, 6), &BR = f.B(Hue::Rot, 5), &BW = f.B(Hue::Creme, 5), &BG = f.B(Hue::Gold, 5);
    const float v = f.on * (1 - Ease(t, DRIN + 14, DRIN + 34));
    const float zit = t < LOS + 16 ? Ease(t, LOS - 34, LOS) * std::sin(o * 2.4f) : 0; // Popcornmaschine hinter Abe
    const float k = Ease(t, START, START + 18);
    const Tf P{{78 + 1.6f * zit, 3 + 40 * (1 - k)}, 1.6f};
    for (s32 j = 0; j < 6; ++j)
    {
        const float x = -24.0f + 8 * j;
        Fill(j % 2 ? BW : BR, P, {{x, 0}, {x + 8, 0}, {x + 8, -26}, {x, -26}}, 185 * v * k);
    }
    BG.Path({P(-24, -26), P(-24, -78), P(24, -78), P(24, -26), P(-24, -26)}, 245 * v * k, 3);
    Fill(BR, P, {{-28, -78}, {28, -78}, {18, -92}, {-18, -92}}, 220 * v * k);
    const s32 voll = static_cast<s32>(34 * Ease(t, START + 6, LOS));
    for (s32 i = 0; i < voll; ++i)
    {
        Rnd q(741, i);
        const float x = q.Range(-20, 20), y = -29 - 38 * (i / 34.0f) - (i % 5 == 0 ? 12 * std::fabs(std::sin(o * 0.5f + i)) : 0);
        BW.Dot(P(x, y), 7.36f * q.Range(0.7f, 1.1f), 185 * v);
    }
    // Koerner huepfen um Abe: vorab in Dauerschleife, damit das Warten lebt
    const auto huepf = [&](Rnd& q, float u, float staerke, s32 i) {
        const Vec von{78 + q.Range(-24, 24), -128};
        const float x = von.x + q.Range(-4.4f, 3) * u;
        float y = von.y - q.Range(3, 6.5f) * u + 0.2f * u * u;
        if (y > 0)
        {
            y = -9 * std::fabs(std::sin(u * 0.3f)) * (1 - u / 44);
        }
        ZirkusKorn(f, {x, y}, 1.15f, u * 0.25f + i, 235 * staerke * (1 - Ease(u, 34, 44)));
        if (u < 5)
        {
            Stern(G, von, 16 * (1 - u / 5), 240 * staerke);
        }
    };
    const float vorab = Ease(t, START + 8, START + 18) * (1 - Ease(t, LOS - 16, LOS));
    for (s32 i = 0; i < 4 && vorab > 0; ++i)
    {
        const float z = o + 11 * i;
        Rnd q(744, i, static_cast<s32>(std::floor(z / 44)));
        huepf(q, Mod(z, 44), vorab, i);
    }
    // Erst poppt eins, dann zwei, dann die ganze Halle
    for (s32 i = 1; i < 120; ++i)
    {
        Rnd q(742, i);
        const float t0 = START + 18 + 82 * std::pow(i / 120.0f, 0.42f);
        if (i <= 26)
        {
            const float u = t - t0;
            if (u >= 0 && u < 44)
            {
                huepf(q, u, 1, i);
            }
            continue;
        }
        const float u = t - std::max(t0, LOS + (i - 27) * 0.15f); // Lawine zum Opfer
        if (u < 0)
        {
            continue;
        }
        const Vec von{78 + q.Range(-24, 24), -128};
        const float hoehe = (i % 47) / 6.0f;
        const Vec z{f.MX - 2 + q.Range(-1, 1) * (66 - 7.5f * hoehe), f.FV + 1 - 11.5f * hoehe};
        const float w = u / (26 + q.Range(-3, 5));
        if (w < 1)
        {
            const Vec b{von.x + 60 * std::min(1.0f, f.MX / 365), f.Sky(-334 + q.Range(0, 90), 14)}, c{z.x - 70 * std::min(1.0f, f.MX / 365), f.Sky(-324 + q.Range(0, 80), 14)};
            ZirkusKorn(f, Bezier(von, b, c, z, w), 1.2f, u * 0.3f + i, 235);
        }
        else
        {
            const float weg = Ease(t, ENDE - 22 + q.Range(0, 5), ENDE - 4), x = z.x + q.Range(-50, 50) * weg;
            if (weg < 1)
            {
                ZirkusKorn(f, {x, z.y - 60 * std::sin(PI * weg) * q.Range(0.3f, 1) + 1.5f * std::sin(o * 0.6f + i)}, 1.5f, static_cast<float>(i), 150 * (1 - weg));
            }
        }
        if (u < 5)
        {
            Stern(G, von, 16 * (1 - u / 5), 240);
        }
    }
    for (s32 i = 0; i < 5; ++i) // Nachzuegler knallen auf dem Haufen
    {
        const float u = t - DRIN - 6 - 9 * i;
        if (u >= 0 && u < 8)
        {
            Rnd q(743, i);
            const float x = f.MX + q.Range(-34, 34);
            Stern(G, {x, f.MY + q.Range(-34, 10)}, 30 * (1 - u / 8), 250 * f.out, u * 0.2f);
        }
    }
    if (t >= DRIN - 2 && t < DRIN + 26)
    {
        f.look.jerkX = 3 * std::sin(o * 1.3f);
        f.look.jerkY = 4;
    }
}

inline void DrawZirkus(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            ZirkusManege(f);
            break;
        case 1:
            ZirkusClownsauto(f);
            break;
        case 2:
            ZirkusHauDenLukas(f);
            break;
        case 3:
            ZirkusFeuerreifen(f);
            break;
        default:
            ZirkusPopcornlawine(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
