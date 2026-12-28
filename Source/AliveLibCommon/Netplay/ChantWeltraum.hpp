#pragma once

#include "ChantHelfer.hpp"

// COOP: Chant-Effekte des Themes Weltraum. Vorlage: sprite-tool/chant_themes_4.py.
namespace Netplay {
namespace Chant {

// ---- 0: Mondlandung ----

inline void WeltraumFaehre(Stage& f, Vec p, float s, float a, float schub, float v)
{
    Light &W = f.L(Hue::Weiss, 5), &G = f.L(Hue::Gold, 5), &O = f.L(Hue::Feuer, 8);
    const Tf P{p, s, a};
    Fill(G, P, {{-11, -4}, {11, -4}, {13, 4}, {-13, 4}}, v * 0.6f, v, &W);
    Fill(W, P, {{-7, -15}, {4, -17}, {9, -12}, {8, -5}, {-8, -5}}, v * 0.55f, v);
    Hole(W, P, {{1, -13}, {6, -12}, {5, -8}, {1, -8}});
    for (const float sx : {-1.0f, 1.0f})
    {
        W.Line(P(sx * 11, 2), P(sx * 19, 14), v, 2);
        W.Line(P(sx * 4, 4), P(sx * 16, 9), v * 0.8f);
        W.Line(P(sx * 15, 14), P(sx * 23, 14), v, 2);
    }
    W.Line(P(-4, -16), P(-7, -24), v);
    W.Dot(P(-7, -24), 2, v);
    if (schub > 0)
    {
        Flamme(O, W, P(0, 6), -(20 + 5 * std::sin(f.o * 1.3f)) * s * schub, 5 * s, f.o, v);
    }
}

inline void WeltraumMondlandung(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.55f);
    Light &W = f.L(Hue::Weiss, 5), &O = f.L(Hue::Feuer, 8), &Bk = f.B(Hue::Grau, 9), &St = f.B(Hue::Weiss, 3);
    const float fade = 1 - Ease(t, DRIN + 26, DRIN + 48);
    const float himmel = f.Sky(-272, 2);
    for (s32 i = 0; i < 70; ++i)
    {
        Rnd q(401, i);
        const Vec p{q.Range(f.left, f.right), himmel + q.Range(0, 208)};
        St.Dot(p, q.Range(0.6f, 1.4f), 230 * f.on * fade * (0.5f + 0.5f * std::sin(o * 0.15f + i * 2)));
    }
    // Mond geht hinter Abe auf, mit Kratern
    const float up = Ease(t, START, START + 46), r = 74;
    const Vec m{66, f.Sky(-40 - 128 * up, 50)};
    Bk.Dot(m, r, 205 * up * fade);
    constexpr float kKrater[7][3] = {{-34, -20, 15}, {18, -38, 10}, {26, 12, 19}, {-18, 26, 12}, {-48, 16, 7}, {48, -16, 6}, {2, -8, 6}};
    for (const auto& c : kKrater)
    {
        PolyOver(Bk, Oval(m.x + c[0], m.y + c[1], c[2], c[2]), 118 * up * fade);
        Ring(Bk, {m.x + c[0] + 1.5f, m.y + c[1] + 1.5f}, c[2], c[2], 240 * up * fade, 1, -0.4f, 2);
    }
    // Faehre kreist um den Mond, fliegt los und landet auf dem Opfer
    const float v = Ease(t, START + 16, START + 28);
    if (t < LOS)
    {
        const float a = o * 0.075f + 0.6f;
        const Vec p = Polar(m, 104, 26, a);
        Ring(std::sin(a) > 0 ? W : Bk, m, 104, 26, 60 * v);
        if (std::sin(a) > -0.25f || std::fabs(std::cos(a)) > 0.72f)
        {
            WeltraumFaehre(f, p, 1, 0.3f * std::cos(a), 0, 250 * v);
        }
    }
    else
    {
        const float a = (o - (t - LOS)) * 0.075f + 0.6f; // dort, wo sie beim Abflug war
        const float k = Ease(t, LOS, DRIN);
        const float hoch = f.Sky(-276, 30);
        const Vec p = Bezier(Polar(m, 104, 26, a), {180, hoch}, {f.MX - 10, std::min(hoch, f.MY - 90)}, {f.MX - 2, f.MY - 48}, k);
        WeltraumFaehre(f, p, 1 + 0.75f * k, 0.35f * std::sin(PI * k), 1 - Ease(t, DRIN, DRIN + 5), 250 * f.out);
        if (t < DRIN)
        {
            Spray(O, {p.x, p.y + 16}, Mod(t, 7), 7, static_cast<s32>(t / 7), 1e6f, 1, 3, 0.8f, 2.3f, 8, 0.1f, 2);
        }
    }
    for (s32 i = 0; i < 16; ++i) // Mondstaub bei der Landung
    {
        Rnd q(402, i);
        const float u = t - DRIN + 3, sx = i % 2 ? -1.0f : 1.0f;
        if (u >= 0 && u < 34)
        {
            Bk.Dot({f.MX + sx * (14 + u * q.Range(1, 3)), f.FV - u * q.Range(0, 0.8f)}, 4 + u * 0.22f, 190 * (1 - u / 34));
        }
    }
    const float n = Ease(t, DRIN + 10, DRIN + 18) * f.out; // Fahne
    if (n > 0)
    {
        const float x = f.MX - 58, y = f.FV;
        W.Line({x, y}, {x, y - 62 * n}, 250 * n, 2);
        Shape tuch;
        for (s32 j = 0; j < 20; ++j)
        {
            const s32 c = j < 10 ? j : 19 - j;
            tuch.push_back({x + 4 * c, y - 62 * n + 2.4f * std::sin(o * 0.3f + c * 0.8f) + (j < 10 ? 0 : 23)});
        }
        Poly(O, tuch, 180 * n);
        Closed(W, tuch, 255 * n);
        Ring(W, {x + 18, y - 50 * n}, 6, 7, 255 * n, 2);
    }
    f.look.jerkY = 5 * Ease(t, DRIN, DRIN + 3) * (1 - Ease(t, DRIN + 3, DRIN + 12));
}

// ---- 1: Entfuehrung ----

inline void WeltraumUfo(Stage& f, Vec p, float s, float v)
{
    const float o = f.o;
    Light &S = f.L(Hue::Grau, 5), &G = f.L(Hue::Gruen, 7), &H = f.L(Hue::Weiss, 5), &Y = f.L(Hue::Gelb, 5);
    const Tf P{p, s, 0.05f * std::sin(o * 0.15f)};
    Fill(G, P, Oval(0, -5, 15, 14, 14, PI, 2 * PI), v * 0.4f, v, &H);
    Fill(H, P, {{-4, -6}, {4, -6}, {5, -11}, {3, -15}, {-3, -15}, {-5, -11}}, v * 0.75f); // Pilot
    for (const float sx : {-1.0f, 1.0f})
    {
        Hole(H, P, Oval(sx * 2.3f, -10.5f, 1.6f, 2.2f, 8));
    }
    Fill(S, P, Oval(0, 0, 40, 8), v * 0.8f, v, &H);
    Fill(S, P, Oval(0, 5, 17, 5), v * 0.8f);
    for (s32 j = 0; j < 8; ++j)
    {
        const float a = j * PI / 4 + o * 0.12f;
        if (std::sin(a) > -0.2f)
        {
            ((j + static_cast<s32>(o / 5)) % 2 ? G : Y).Dot(P(33 * std::cos(a), 1 + 4 * std::sin(a)), 2.6f * s, v);
        }
    }
}

inline void WeltraumEntfuehrung(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.6f);
    Light &G = f.L(Hue::Gruen, 7), &W = f.L(Hue::Weiss, 5), &Bk = f.B(Hue::Gruen, 12);
    // Gedankenringe steigen von Abe auf und rufen das Schiff
    if (t < LOS + 12)
    {
        const float an = Ease(t, START, START + 10) * (1 - Ease(t, LOS, LOS + 12));
        for (s32 i = 0; i < 5; ++i)
        {
            const float u = Mod(o / 40 + i * 0.2f, 1);
            Ring(G, {18, f.Sky(-84 - 110 * u, 10)}, 12 + 56 * u, 5 + 15 * u, 240 * (1 - u) * an * Ease(u, 0, 0.1f), 2);
        }
    }
    for (s32 i = 0; i < 12; ++i) // Kornkreise am Boden
    {
        const float u = Ease(t, START + 2 * i, START + 22 + 2 * i) * (1 - Ease(t, LOS + 10, LOS + 26)), a = o * 0.03f * (i % 2 ? -1 : 1);
        if (i % 3 < 2)
        {
            Ring(Bk, {10, 3}, 14.0f + 9 * i, 2 + 1.1f * i, 170 * u, 2, a, a + 4.8f);
        }
    }
    const float ein = Ease(t, START + 20, START + 52), weg = Ease(t, ENDE - 28, ENDE - 8), k = Ease(t, LOS, DRIN - 8);
    Vec p = Mix(Mix({-190, f.Sky(-304, 34)}, {34, f.Sky(-206, 40)}, ein), {f.MX - 2, f.Sky(f.FV - 214, 40)}, k);
    p.x += 260 * weg * weg;
    p.y += 7 * std::sin(o * 0.11f) - 170 * weg - 30 * std::sin(PI * k);
    for (s32 j = 1; j < 4 && k > 0 && k < 1; ++j) // Nachbilder im Flug
    {
        f.L(Hue::Moos).Dot({p.x - 24 * j, p.y + 5 * j}, 22.0f - 4 * j, 90);
    }
    if (ein > 0)
    {
        WeltraumUfo(f, p, 1.5f, 245 * ein * (1 - weg));
    }
    const float b = Ease(t, DRIN - 9, DRIN - 1) * (1 - Ease(t, ENDE - 34, ENDE - 26)); // Strahl
    if (b > 0)
    {
        const float y0 = p.y + 14, y1 = f.FV + 3;
        Bk.Poly({{p.x - 22, y0}, {p.x + 22, y0}, {p.x + 60, y1}, {p.x - 60, y1}}, 120 * b);
        for (s32 j = 0; j < 7; ++j)
        {
            const float u = 1 - Mod(o * 0.035f + j / 7.0f, 1);
            Ring(G, {p.x, y0 + (y1 - y0) * u}, 22 + 38 * u, 4 + 5 * u, 220 * b * std::sin(PI * u), 2);
        }
        for (const float sx : {-1.0f, 1.0f})
        {
            W.Line({p.x + sx * 22, y0}, {p.x + sx * 60, y1}, 120 * b);
        }
        for (s32 i = 0; i < 18; ++i) // Kruemel schweben mit hoch
        {
            Rnd q(411, i);
            const float u = Mod(o * 0.02f * q.Range(0.7f, 1.4f) + q.Range(0, 1), 1);
            W.Dot({p.x + q.Range(-1, 1) * (56 - 34 * u), y1 - (y1 - y0) * u}, q.Range(1, 2.4f), 230 * b * std::sin(PI * u));
        }
    }
    const float e = Ease(t, ENDE - 34, ENDE - 27), h = Ease(t, DRIN, DRIN + 22) * (1 - e * e);
    f.look.jerkX = 5 * h * std::sin(o * 0.22f);
    f.look.jerkY = -62 * h - 4 * h * std::sin(o * 0.3f);
}

// ---- 2: Sternbild ----

inline void WeltraumSternbild(Stage& f)
{
    // Schuetze aus Sternen: Punkte und Linien
    static constexpr Vec kPunkt[14] = {{-4, -58}, {-6, -42}, {-26, -36}, {-14, -12}, {6, -14}, {18, -44}, {44, -46}, {46, -76}, {58, -46}, {46, -16}, {-22, 14}, {-30, 36}, {12, 10}, {22, 36}};
    static constexpr s32 kLinie[14][2] = {{0, 1}, {1, 2}, {1, 5}, {2, 3}, {3, 4}, {4, 1}, {5, 6}, {7, 8}, {8, 9}, {3, 10}, {10, 11}, {4, 12}, {12, 13}, {2, 5}};
    const float t = f.t, o = f.o;
    f.Finster(0.7f);
    Light &V = f.B(Hue::Lila, 14), &W = f.L(Hue::Weiss, 4), &E = f.L(Hue::Eis, 6), &Bk = f.B(Hue::Weiss, 3), &Pk = f.B(Hue::Pink, 14), &Li = f.L(Hue::Lila);
    const float v = f.on * (1 - Ease(t, DRIN + 22, DRIN + 46));
    const float mitte = f.Sky(-140, 108);
    for (s32 i = 0; i < 120 && v > 0; ++i) // Spiralnebel dreht sich hinter Abe
    {
        Rnd q(421, i);
        const float d = q.Range(8, 150) * f.on;
        const float a = d * 0.034f + PI * (i % 2) + o * 0.025f + Normal(q, 0.22f);
        (i % 3 ? V : Pk).Dot({40 + d * std::cos(a), mitte + 0.62f * d * std::sin(a)}, 2.4f + 3 * q.Range(0, 1), 125 * v);
        if (i % 3 == 0)
        {
            Bk.Dot({40 + d * std::cos(a + 0.1f), mitte + 0.62f * d * std::sin(a + 0.1f)}, 1, 240 * v);
        }
    }
    const Tf P{{26, f.Sky(-150, 122)}, 1.5f};
    const float zug = Ease(t, LOS - 22, LOS - 2) * (1 - Ease(t, LOS, LOS + 2));
    Vec pt[14];
    for (s32 j = 0; j < 14; ++j)
    {
        pt[j] = P(kPunkt[j].x - (j == 2 ? 24 * zug : 0), kPunkt[j].y);
    }
    for (s32 n = 0; n < 14; ++n) // Linie fuer Linie
    {
        const float k = Ease(t, START + 10 + 2.6f * n, START + 18 + 2.6f * n);
        if (k > 0)
        {
            const Vec a = pt[kLinie[n][0]];
            E.Line(a, Mix(a, pt[kLinie[n][1]], k), 170 * v, 2);
        }
    }
    for (s32 j = 0; j < 14; ++j)
    {
        const float k = Ease(t, START + 2 + 1.6f * j, START + 10 + 1.6f * j);
        Stern(W, pt[j], (5 + 2 * std::sin(o * 0.3f + j)) * k + 7 * k * (1 - Ease(t, START + 10 + 1.6f * j, START + 20 + 1.6f * j)), 255 * v * k);
    }
    const Vec faust{pt[2].x, pt[2].y - 6};
    for (const s32 e : {7, 9}) // Sehne
    {
        E.Line(pt[e], zug > 0 ? faust : P(44, -46), 150 * v * Ease(t, LOS - 26, LOS - 18));
    }
    if (t > LOS - 24 && t < LOS) // Pfeil liegt auf
    {
        const float a = Ease(t, LOS - 24, LOS - 16);
        const Vec spitze{faust.x + 104 * a, faust.y - 4 * a};
        W.Line(faust, spitze, 255 * a, 3);
        Stern(W, spitze, 12 * a, 255 * a, o * 0.2f);
    }
    const float k = (t - LOS) / (DRIN - LOS); // und wird zum Kometen
    if (k >= 0 && k <= 1)
    {
        const auto bahn = [&](float u) { return Bezier(P(52, -48), {180, f.Sky(-224, 10)}, {f.MX - 130, f.Sky(f.FV - 204, 10)}, {f.MX - 4, f.MY - 6}, u); };
        for (s32 j = 0; j < 26; ++j)
        {
            const float u = k - j * 0.014f;
            if (u > 0)
            {
                (j % 2 ? E : Li).Dot(bahn(u), 9 * (1 - j / 26.0f), 210 * (1 - j / 26.0f));
            }
        }
        Stern(W, bahn(k), 20, 255, o * 0.3f);
    }
    for (s32 i = 0; i < 12; ++i) // Sternschnuppen hinterher
    {
        Rnd q(422, i);
        const float u = (t - LOS - 4 - 2 * i) / 16;
        if (u >= 0 && u < 1)
        {
            const Vec p{f.MX * (0.08f + 0.093f * i) + 150 * u, f.Sky(-270, 2) + q.Range(0, 40) + 170 * u};
            W.Line(p, {p.x - 26, p.y - 29}, 220 * (1 - u), 2);
        }
    }
    const Vec m{f.MX, f.MY};
    const float u = t - DRIN; // Supernova, danach kreist ein Planetensystem
    if (u >= 0 && u < 26)
    {
        const float r = 1 - u / 26;
        s32 j = 0;
        for (Light* l : {&W, &E, &Li})
        {
            Ring(*l, m, 6 + (5 - j) * u, 4 + (4 - j) * u, 255 * r, 4.0f - j);
            ++j;
        }
        Stern(W, m, 90 * r, 255 * r);
        Stern(W, m, 50 * r, 255 * r, PI / 4);
    }
    Spray(E, m, u, 30, 423, f.FV, 2, 8, -PI, PI, 24, 0.02f, 2);
    const float an = Ease(t, DRIN + 12, DRIN + 24) * f.out;
    if (an > 0)
    {
        const Hue farbe[3] = {Hue::Gold, Hue::Eis, Hue::Pink};
        constexpr float groesse[3] = {4, 3, 5};
        for (s32 j = 0; j < 3; ++j)
        {
            const float rx = 30.0f + 13 * j;
            const Vec c{f.MX - 2, f.MY - 6};
            Ring(W, c, rx, rx * 0.3f, 80 * an);
            f.L(farbe[j]).Dot(Polar(c, rx, rx * 0.3f, o * (0.17f - 0.035f * j) + 2 * j), groesse[j], 255 * an);
        }
    }
}

// ---- 3: Schleimflut ----

inline void WeltraumAuge(Stage& f, Vec p, float r, float auf, Vec blick, float v)
{
    Light &W = f.L(Hue::Weiss, 2), &D = f.L(Hue::Lila, 2);
    auf = std::max(0.05f, auf);
    Poly(W, Oval(p.x, p.y, r * 1.05f, r * auf, 24), v);
    const Vec q{p.x + blick.x * r * 0.38f, p.y + blick.y * r * 0.3f * auf};
    PolyOver(W, Oval(q.x, q.y, r * 0.56f, r * 0.56f * auf), 0);
    Poly(D, Oval(q.x, q.y, r * 0.52f, r * 0.52f * auf), v);
    PolyOver(D, Oval(q.x, q.y, r * 0.24f, r * 0.24f * auf), 0);
    W.Dot({q.x - r * 0.2f, q.y - r * 0.25f * auf}, r * 0.12f, v);
}

inline void WeltraumSchleimflut(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.35f);
    Light &S = f.L(Hue::Schleim, 6), &H = f.L(Hue::Gelb, 4), &Bk = f.B(Hue::Schleim, 8), &D = f.B(Hue::Moos, 8);
    const float ab = 1 - Ease(t, LOS + 6, LOS + 24);
    const float decke = f.Sky(-278);
    for (s32 i = 0; i < 17 && ab > 0; ++i) // Schleim laeuft von oben herab
    {
        Rnd q(431, i);
        const float lang = 24 + 74 * q.Range(0, 1);
        const float x = -128.0f + 19 * i, l = lang * Ease(t, START + q.Range(0, 26), START + 56) + 5 * std::sin(o * 0.1f + i);
        const float v = 200 * f.on * ab;
        Bk.Poly({{x - 9, decke}, {x + 9, decke}, {x + 4, decke + 6 + l * 0.6f}, {x + 4.5f, decke + 6 + l}, {x - 4.5f, decke + 6 + l}, {x - 4, decke + 6 + l * 0.6f}}, v);
        Bk.Dot({x, decke + 6 + l}, 6, v);
        const float u = Mod(o + 7 * i, 40), y = decke + 12 + l + 0.32f * u * u;
        if (y < 0)
        {
            Bk.Dot({x, y}, 3, v);
        }
    }
    // Pfuetze, Blasen, ein grosses Auge taucht hinter Abe auf
    const float k = Ease(t, LOS, DRIN);
    const float ziel = f.MX + 85;
    const float x0 = -100 * f.on + (t > LOS ? (ziel + 50) * Ease(t, LOS + 8, DRIN + 8) : 0), x1 = 120 * f.on + (t > LOS ? (ziel - 120) * k : 0);
    const float w = f.out * (1 - Ease(t, DRIN + 2, DRIN + 14));
    const auto boden = [&](float x) { return t > LOS ? f.Floor(x) : 0.0f; };
    if (x1 > x0 && w > 0)
    {
        Shape rand, flaeche;
        flaeche.push_back({x0 - 8, boden(x0) + 7});
        for (s32 j = 0; j < 40; ++j)
        {
            const float x = x0 + (x1 - x0) * j / 39, e = (x - x1 + 44) / 40;
            rand.push_back({x, boden(x) - 7 - 4 * std::sin(x * 0.06f + o * 0.2f) - 62 * std::sin(PI * k) * std::exp(-e * e)});
            flaeche.push_back(rand.back());
        }
        flaeche.push_back({x1 + 10, boden(x1) + 7});
        flaeche.push_back({(x0 + x1) / 2, boden((x0 + x1) / 2) + 7});
        Poly(S, flaeche, 130 * w * std::min(1.0f, f.on * 3));
        Line(H, rand, 190 * w * f.on, 2);
        for (s32 i = 0; i < 12; ++i)
        {
            Rnd q(432, i);
            const float u = Mod(o + q.Range(0, 30), 30) / 30, x = x0 + (x1 - x0) * q.Range(0.05f, 0.95f);
            Ring(S, {x, boden(x) - 6 - 22 * u}, 2 + 6 * u, 2 + 6 * u, 230 * f.on * w * (1 - u), 2);
        }
    }
    const float blinzel = 1 - 0.95f * std::max(0.0f, 1 - std::fabs(Mod(o, 70) - 54) / 3);
    const float e = Ease(t, START + 26, START + 44) * (1 - Ease(t, LOS - 2, LOS + 8));
    if (e > 0)
    {
        const Vec p{74, std::max(-128.0f, f.top + 54) + 34 * (1 - e)};
        Shape rund;
        for (s32 j = 0; j < 40; ++j)
        {
            const float a = 2 * PI * j / 40;
            rund.push_back({p.x + (52 + 4 * std::sin(5 * a + o * 0.2f)) * std::cos(a), p.y + (46 + 4 * std::sin(4 * a - o * 0.17f)) * std::sin(a)});
        }
        Poly(D, rund, 230 * e);
        Bk.Poly({{p.x - 30, p.y + 34}, {p.x + 30, p.y + 34}, {p.x + 46, 4}, {p.x - 46, 4}}, 120 * e);
        WeltraumAuge(f, p, 30, blinzel, {t < LOS - 14 ? std::cos(o * 0.11f) : 1.0f, 0.6f * std::sin(o * 0.13f)}, 235 * e);
    }
    // Glibber umschliesst das Opfer und schaut heraus
    const float g = Ease(t, DRIN - 4, DRIN + 10) * (1 - Ease(t, ENDE - 16, ENDE - 5));
    if (g > 0)
    {
        const Vec c{f.MX - 2, f.FV + 5};
        Shape rund;
        for (s32 j = 0; j < 34; ++j)
        {
            const float a = PI * j / 33;
            rund.push_back({c.x + (56 + 4 * std::sin(3 * a + o * 0.3f)) * std::cos(a), c.y - (122 + 6 * std::sin(o * 0.35f)) * g * std::pow(std::max(0.0f, std::sin(a)), 0.8f)});
        }
        Poly(S, rund, 105 * g);
        Closed(H, rund, 225 * g, 2);
        WeltraumAuge(f, {c.x + 3 * std::sin(o * 0.2f), c.y - 88 * g}, 25, (0.2f + 0.8f * Ease(t, DRIN + 8, DRIN + 16)) * blinzel, {std::sin(o * 0.16f), 0.5f}, 245 * g);
        for (s32 i = 0; i < 7; ++i)
        {
            Rnd q(433, i);
            const float u = Mod(o + q.Range(0, 36), 36) / 36;
            Ring(H, {c.x + q.Range(-36, 36), c.y - 86 * u}, 3, 3, 200 * g * std::sin(PI * u));
        }
    }
    Spray(S, {f.MX, f.FV - 24}, t - ENDE + 16, 26, 434, f.FV, 2, 7, -PI, 0, 16, 0.35f, 3);
    const float j = Ease(t, DRIN, DRIN + 12) * (1 - Ease(t, ENDE - 18, ENDE - 10));
    f.look.jerkX = 4 * j * std::sin(o * 0.25f);
    f.look.jerkY = -13 * j;
}

// ---- 4: Countdown ----

inline void WeltraumRakete(Stage& f, Vec p, float s, float a, float schub, float v)
{
    const float o = f.o;
    Light &W = f.L(Hue::Weiss, 5), &R = f.L(Hue::Rot, 8), &O = f.L(Hue::Feuer, 10), &E = f.L(Hue::Eis, 4), &Y = f.L(Hue::Gelb, 6);
    const Tf P{p, s, a};
    for (const float sx : {-1.0f, 1.0f})
    {
        Fill(R, P, {{sx * 8, 8}, {sx * 18, 24}, {sx * 17, 30}, {sx * 7, 22}}, v * 0.85f, v);
    }
    Fill(W, P, {{-9, -14}, {9, -14}, {10, 8}, {7, 24}, {-7, 24}, {-10, 8}}, v * 0.5f, v);
    Fill(R, P, {{-9, -14}, {-6, -26}, {0, -36}, {6, -26}, {9, -14}}, v * 0.85f, v);
    R.Line(P(-9, 12), P(9, 12), v, 2);
    Fill(E, P, Oval(0, -3, 5, 5, 12), v, v, &W);
    if (schub > 0)
    {
        Light* const l[3] = {&O, &Y, &W};
        constexpr float hoch[3] = {46, 30, 16}, breit[3] = {9, 6, 3};
        for (s32 j = 0; j < 3; ++j)
        {
            const float h = hoch[j] * schub * (1 + 0.2f * std::sin(o * 1.7f + j)), w = breit[j];
            Fill(*l[j], P, {{-w, 25}, {w, 25}, {w * 0.5f, 25 + h * 0.6f}, {2 * std::sin(o * 2.1f), 25 + h}, {-w * 0.5f, 25 + h * 0.6f}}, v * 0.85f);
        }
    }
}

inline void WeltraumCountdown(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.3f);
    Light &R = f.L(Hue::Rot, 8), &W = f.L(Hue::Weiss, 5), &Bk = f.B(Hue::Grau, 10), &G = f.L(Hue::Gelb, 6), &O = f.L(Hue::Feuer, 10), &S = f.B(Hue::Orange, 4);
    const Vec r0{88, -32};
    const float turm = f.on * (1 - Ease(t, LOS + 6, LOS + 22));
    if (turm > 0) // Startturm
    {
        const float x = r0.x + 34;
        for (const float sx : {-7.0f, 7.0f})
        {
            S.Line({x + sx, 0}, {x + sx, -116 * turm}, 230 * turm, 2);
        }
        for (s32 j = 0; j < 6; ++j)
        {
            const float y = -19 * j * turm;
            S.Line({x - 7, y}, {x + 7, y - 19}, 180 * turm);
            S.Line({x + 7, y}, {x - 7, y - 19}, 180 * turm);
        }
        const float arm = 16 * (1 - Ease(t, LOS - 10, LOS - 2));
        for (const float y : {52.0f, 88.0f})
        {
            S.Line({x - 7, -y}, {x - 7 - arm, -y}, 230 * turm, 3);
        }
        R.Dot({x, -120 * turm}, 3.5f, 255 * turm * (static_cast<s32>(o / 5) % 2));
    }
    for (s32 j = 0; j < 3; ++j) // 3, 2, 1
    {
        const float u = t - (START + 22 + 15 * j);
        if (u >= 0 && u < 15)
        {
            const Vec c{4, f.Sky(-186, 48)};
            const Tf P{c, 2 + 0.9f * (1 - Ease(u, 0, 5))};
            const float v = 255 * (1 - Ease(u, 10, 15)), w = 3.4f * P.s;
            const s32 n = 3 - j;
            if (n > 1)
            {
                for (const float y : {-18.0f, 0.0f, 18.0f})
                {
                    G.Line(P(-9, y), P(9, y), v, w);
                }
            }
            G.Line(P(9, -18), P(9, 0), v, w);
            G.Line(P(n == 2 ? -9.0f : 9.0f, 0), P(n == 2 ? -9.0f : 9.0f, 18), v, w);
            Ring(R, c, 44, 44, 230 * (1 - u / 18), 3, -PI / 2, -PI / 2 + 2 * PI * (1 - u / 15));
        }
    }
    // Start nach oben hinaus, dann Sturz auf das Opfer
    const float zuend = Ease(t, LOS - 12, LOS);
    if (t < LOS + 18)
    {
        const float u = std::max(0.0f, t - LOS);
        WeltraumRakete(f, {r0.x + Mod(o, 2) * zuend, r0.y - 0.95f * u * u}, 1.15f, 0, zuend, 250 * f.on);
    }
    for (s32 i = 0; i < 34; ++i) // Qualm am Boden und Rauchsaeule
    {
        Rnd q(441, i);
        const float u = t - (LOS - 12 + 0.8f * i), sx = q.Range(0, 1) < 0.5f ? -1.0f : 1.0f;
        if (u >= 0 && u < 46)
        {
            const float weit = u * q.Range(0.6f, 2.6f), hoch = i % 2 ? u * q.Range(0.1f, 0.5f) : 5 * i * Ease(u, 0, 8);
            Bk.Dot({r0.x + sx * weit, -4 - hoch}, 7 + u * 0.4f, 165 * (1 - u / 46));
        }
    }
    const float k = (t - LOS - 16) / (DRIN - LOS - 16);
    const Vec m{f.MX, f.MY};
    if (k >= 0 && k < 1)
    {
        WeltraumRakete(f, Mix({f.MX - 74, std::min(f.top - 40, f.MY - 200)}, {f.MX - 4, f.MY - 6}, k * k), 1.3f, PI - 0.36f, 1, 250);
        for (s32 j = 0; j < 4; ++j) // Fadenkreuz
        {
            const float a = o * 0.1f + j * PI / 2;
            Ring(R, m, 40 - 14 * k, 40 - 14 * k, 240, 2, a, a + 1);
        }
    }
    const float u = t - DRIN; // Feuerball und Rauchpilz
    if (u >= 0)
    {
        Light& Rauch = f.L(Hue::Grau, 9);
        const float hell = 1 - Ease(u, 4, 26);
        O.Dot(m, 24 + 30 * Ease(u, 0, 8), 235 * hell);
        G.Dot(m, 16 + 20 * Ease(u, 0, 6), 235 * hell);
        W.Dot(m, 14, 255 * hell);
        for (const float j : {0.0f, 5.0f})
        {
            if (u > j)
            {
                Ring(O, {f.MX, f.FV - 3}, 6 * (u - j), 1.2f * (u - j), 230 * (1 - Ease(u - j, 4, 24)), 3);
            }
        }
        const float v = Ease(u, 6, 20) * f.out, h = 92 * Ease(u, 2, 34);
        for (s32 i = 0; i < 46 && v > 0; ++i)
        {
            Rnd q(442, i);
            const float a = i * 2 * PI / 20 + (o - (DRIN - LOS)) * 0.05f, stiel = q.Range(-10, 10);
            const Vec p = i < 26 ? Vec{f.MX + (24.0f + 22 * (i % 2)) * std::cos(a), f.MY - 16 - h + (12.0f + 7 * (i % 2)) * std::sin(a)} : Vec{f.MX + stiel, f.MY + 34 - (h + 34) * (i - 26) / 20};
            (i % 5 == 0 ? O : Rauch).Dot(p, 15 + 2 * std::sin(o * 0.2f + i), (120 + 90 * q.Range(0, 1)) * v);
        }
        if (u < 24)
        {
            f.look.jerkX = 6 * std::sin(o * 1.9f) * (1 - u / 24);
        }
    }
    Spray(G, m, u, 34, 443, f.FV, 3, 9, -PI, 0, 30, 0.3f, 2.2f);
}

inline void DrawWeltraum(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            WeltraumMondlandung(f);
            break;
        case 1:
            WeltraumEntfuehrung(f);
            break;
        case 2:
            WeltraumSternbild(f);
            break;
        case 3:
            WeltraumSchleimflut(f);
            break;
        default:
            WeltraumCountdown(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
