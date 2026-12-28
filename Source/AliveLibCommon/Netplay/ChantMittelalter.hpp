#pragma once

#include "ChantHelfer.hpp"

// COOP: Chant-Effekte des Themes Mittelalter. Vorlage: sprite-tool/chant_themes_5.py.
namespace Netplay {
namespace Chant {

// Boden bei x. Vor LOS ist das Opfer unbekannt, danach laeuft er weich auf dessen Hoehe zu.
inline float MittelalterBoden(const Stage& f, float x)
{
    return f.t < LOS ? 0.0f : f.Floor(x) * Ease(f.t, LOS, LOS + 8);
}

// ---- 0: Lanzenritt ----

inline void MittelalterRitter(Stage& f, float x, float da)
{
    const float t = f.t;
    Light &E = f.L(Hue::Eis, 6), &W = f.L(Hue::Weiss, 4), &R = f.L(Hue::Rot, 6), &Bk = f.B(Hue::Blau, 6);
    const float v = da * (1 - Ease(t, DRIN + 10, DRIN + 20));
    if (v <= 0)
    {
        return;
    }
    const float boden = MittelalterBoden(f, x);
    if (t >= LOS) // Geisterschweif
    {
        for (s32 j = 0; j < 4; ++j)
        {
            Bk.Poly({{x - 40 - 34 * j, boden - 84 + 12 * j}, {x - 10, boden - 92 + 12 * j}, {x - 10, boden - 82 + 12 * j}}, 170 * v);
        }
    }
    const float steigt = -0.32f * Ease(t, LOS - 24, LOS - 12) * (1 - Ease(t, LOS - 8, LOS));
    const float gang = f.o * 0.5f + 0.8f * std::max(0.0f, t - LOS); // im Galopp schneller
    const Tier pferd = Vier(E, W, {x, boden + 2}, 2.1f, gang, 225 * v, 21, 8, 17, 0.55f, steigt);
    const Tf& P = pferd.P;
    const float y = pferd.y;
    Fill(E, P, {{12, y - 4}, {20, y - 20}, {25, y - 24}, {37, y - 15}, {35, y - 11}, {27, y - 13}, {20, y + 2}}, 150 * v, 245 * v, &W);
    for (s32 j = 0; j < 4; ++j) // Maehne
    {
        E.Line(P(13.0f + 2 * j, y - 7 - 4 * j), P(4.0f + 2 * j, y - 9 - 4 * j + 2 * std::sin(gang * 1.2f + j)), 230 * v, 3);
    }
    E.Path({P(-20, y - 3), P(-31, y + 2 + 3 * std::sin(gang)), P(-34, y + 13)}, 230 * v, 4);
    Fill(E, P, {{-7, y - 8}, {6, y - 8}, {5, y - 25}, {-5, y - 25}}, 170 * v, 250 * v, &W); // Reiter
    Fill(E, P, {{-5, y - 26}, {5, y - 26}, {8, y - 32}, {3, y - 38}, {-5, y - 37}}, 210 * v, 250 * v, &W);
    Hole(E, P, {{0, y - 32}, {8, y - 32}, {7, y - 30}, {0, y - 30}});
    R.Path({P(-2, y - 38), P(-10, y - 42 + 2 * std::sin(gang)), P(-17, y - 36)}, 240 * v, 5);
    if (t < DRIN + 3) // Lanze senkt sich
    {
        const float q = Ease(t, LOS - 16, LOS - 2);
        const Vec faust = P(-4, y - 14), spitze = P(12 + 46 * q, y - 46 + 30 * q);
        W.Line(faust, spitze, 255 * v, 4);
        R.Line(Mix(faust, spitze, 0.3f), Mix(faust, spitze, 0.5f), 220 * v, 5);
    }
}

inline void MittelalterLanzenritt(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.5f);
    Light &E = f.L(Hue::Eis, 6), &W = f.L(Hue::Weiss, 4), &Bk = f.B(Hue::Blau, 6), &R = f.L(Hue::Rot, 6), &G = f.B(Hue::Gold, 4), &Br = f.B(Hue::Rot, 6);
    const float v = f.on * (1 - Ease(t, DRIN + 20, DRIN + 42));
    const float oben = f.Sky(-276);
    for (s32 i = 0; i < 6; ++i) // Turnierbanner
    {
        const float x = f.left + (f.right - f.left) * (60 + 104 * i) / 640, l = 76 * Ease(t, START + 3 * i, START + 14 + 3 * i);
        const float w1 = 3 * std::sin(o * 0.1f + i + l * 0.03f), w2 = 3 * std::sin(o * 0.1f + i + l * 0.05f);
        (i % 2 ? Bk : Br).Poly({{x - 17, oben}, {x + 17, oben}, {x + 17 + w1, oben + l * 0.6f}, {x + 17 + w2, oben + l}, {x + w2, oben + l * 0.8f}, {x - 17 + w2, oben + l}, {x - 17 + w1, oben + l * 0.6f}}, 170 * v);
        Ring(G, {x + w1, oben + l * 0.42f}, 7, 9, 230 * v, 2);
    }
    const float da = Ease(t, START + 4, START + 28);
    float x = -150 + 170 * da;
    if (t > LOS)
    {
        x += std::max(320.0f, 1.92f * f.MX) * std::pow(Ease(t, LOS, DRIN + 18), 1.25f);
    }
    MittelalterRitter(f, x, da);
    const float u = t - DRIN;
    if (u >= 0)
    {
        const Vec m{f.MX - 10, f.MY - 14};
        Ringe(E, {f.MX, f.FV - 2}, u, 24);
        Stern(W, m, 80 * (1 - u / 18), 255 * (1 - u / 18), 0.3f);
        Spray(W, m, u, 26, 501, f.FV, 3, 8, -2.4f, 0.3f, 26, 0.25f, 2.2f);
    }
    const float n = Ease(t, DRIN + 16, DRIN + 26) * f.out; // Wappen
    if (n > 0)
    {
        const Tf P{{f.MX - 2, f.MY - 62}, 1.5f};
        Fill(E, P, {{-11, -12}, {11, -12}, {11, 1}, {0, 13}, {-11, 1}}, 120 * n, 255 * n, &W);
        R.Line(P(0, -11), P(0, 11), 250 * n, 5);
        R.Line(P(-10, -3), P(10, -3), 250 * n, 5);
    }
    const float h = Ease(t, DRIN, DRIN + 4) * (1 - Ease(t, DRIN + 10, DRIN + 26));
    f.look.jerkX = 26 * h * E.Where().dir;
    f.look.jerkY = -10 * h;
}

// ---- 1: Springteufel ----

inline void MittelalterKasper(Stage& f, Vec p, float s, float a, float v, float lach)
{
    const float o = f.o;
    Light &Li = f.L(Hue::Lila, 5), &G = f.L(Hue::Gelb, 5), &R = f.L(Hue::Rot, 5), &C = f.L(Hue::Creme, 5), &W = f.L(Hue::Weiss, 4);
    const Tf P{p, s, a};
    Fill(C, P, Oval(0, 0, 12, 13), v * 0.36f, v);
    for (const float sx : {-1.0f, 1.0f}) // Schellenkappe
    {
        const Vec z{sx * 27, -17 + 4 * std::sin(o * 0.5f + (sx > 0 ? 1 : 0))};
        Fill(sx < 0 ? Li : G, P, {{0, -9}, {sx * 12, -5}, {sx * 21, -12}, z, {sx * 17, -25}, {sx * 6, -20}, {0, -17}}, v * 0.8f, v);
        R.Dot(P(z), 3.5f * s, v);
    }
    for (const float sx : {-1.0f, 1.0f})
    {
        Hole(C, P, Oval(sx * 4.6f, -4, 2.2f, 3.4f, 10));
        W.Dot(P(sx * 4.6f + 1.2f * std::sin(o * 0.3f), -4), 1.1f * s, v);
        R.Dot(P(sx * 8.5f, 3), 1.6f * s, v * 0.8f);
    }
    R.Dot(P(0, 1), 2.6f * s, v);
    const Shape mund{{-8, 4}, {0, 6}, {8, 4}, {5, 8 + 3 * lach}, {-5, 8 + 3 * lach}};
    Hole(C, P, mund);
    Closed(R, Map(P, mund), v, 2);
}

inline void MittelalterSpringteufel(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.35f);
    Light &G = f.L(Hue::Gelb, 5), &Li = f.L(Hue::Lila, 5), &R = f.L(Hue::Rot, 5), &W = f.L(Hue::Weiss, 4), &T = f.L(Hue::Tuerkis, 5);
    const float v = f.on * (1 - Ease(t, DRIN + 24, DRIN + 44));
    const Vec c{92, 2};
    if (v > 0)
    {
        const float zit = t < LOS ? 2.5f * Ease(t, LOS - 22, LOS) * std::sin(o * 2.3f) : 0;
        const Tf P{{c.x + zit, c.y}, 1.5f};
        const float offen = 1.9f * Ease(t, LOS, LOS + 4);
        Fill(Li, P, {{-15, -28}, {15, -28}, {15, 0}, {-15, 0}}, 165 * v, 255 * v, &G);
        Stern(G, P(0, -14), 15, 250 * v, o * 0.03f);
        Li.Line(P(-16, -29), P(-16 + 32 * std::cos(offen), -29 - 32 * std::sin(offen)), 255 * v, 5);
        if (t < LOS + 4) // Kurbel dreht immer schneller
        {
            const float d = std::max(0.0f, t - START - 20), h = -14 - 8 * std::cos(o * 0.12f + 0.005f * d * d);
            W.Path({P(15, -14), P(21, -14), P(22, h), P(27, h)}, 255 * v, 3);
        }
    }
    for (s32 i = 0; i < 8; ++i) // Noten huepfen heraus, immer mehr
    {
        const float an = Ease(t, START + 6 + 6 * i, START + 12 + 6 * i) * (1 - Ease(t, LOS + 4, LOS + 22));
        const float u = Mod(o / 26 + i * 0.382f, 1);
        const Vec p{c.x + 40 + 14 * std::sin(u * 6 + i) + 26 * (i % 3 - 1), f.Sky(c.y - 50 - 120 * u, 18)};
        const float n = 255 * an * (1 - u) * Ease(u, 0, 0.08f);
        if (n > 4)
        {
            Light& l = i % 3 == 0 ? G : (i % 3 == 1 ? T : R);
            l.Dot(p, 4, n);
            l.Path({{p.x + 3, p.y}, {p.x + 3, p.y - 15}, {p.x + 10, p.y - 10}}, n, 2);
        }
    }
    if (t >= LOS) // Feder schnellt im Bogen zum Opfer und zieht sich am Ende zurueck
    {
        const float z = 1 - Ease(t, ENDE - 22, ENDE - 6);
        const float k = t > ENDE - 22 ? z : Ease(t, LOS, DRIN);
        const Vec ende{f.MX - 26, f.MY - 66 + 7 * std::sin(o * 0.35f)};
        const float hoch = f.Sky(std::min(-304.0f, ende.y - 120), 14);
        const auto bahn = [&](float u) { return Bezier({c.x, c.y - 40}, {c.x + 20, hoch}, {ende.x - std::min(120.0f, 0.33f * f.MX), hoch}, ende, u); };
        Shape feder;
        for (s32 j = 0; j < 120; ++j)
        {
            const Vec p = bahn(k * j / 119);
            feder.push_back({p.x + 8 * std::cos(j * 0.8f), p.y + 5 * std::sin(j * 0.8f)});
        }
        Line(W, feder, 190 * z, 2);
        MittelalterKasper(f, bahn(k), 1.1f + 1.2f * k, 0.25f * std::sin(o * 0.4f) + (t < DRIN ? 0.6f * std::sin(PI * k) : 0), 245 * z, 0.5f + 0.5f * std::sin(o * 0.9f));
    }
    Light* const bunt[4] = {&G, &T, &R, &Li};
    for (s32 i = 0; i < 46; ++i) // Konfetti
    {
        Rnd q(511, i);
        const bool kiste = i < 14;
        const float u = t - (kiste ? LOS : DRIN - 1);
        if (u >= 0 && u < 50)
        {
            const Vec s = kiste ? Vec{c.x, c.y - 40} : Vec{f.MX - 10, f.MY - 40};
            const float x = s.x + q.Range(-3.2f, 3.2f) * u, y = s.y - q.Range(3, 8) * u + 0.16f * u * u;
            if (y < (kiste ? MittelalterBoden(f, x) : f.FV) + 4)
            {
                Rect(*bunt[i % 4], x, y, 4, 2.0f + 3 * ((static_cast<s32>(o / 3) + i) % 2), 240 * (1 - u / 50));
            }
        }
    }
    const float h = std::max(0.0f, 1 - std::fabs(t - DRIN - 3) / 6);
    f.look.jerkX = 5 * h * G.Where().dir;
    f.look.jerkY = 11 * h;
}

// ---- 2: Drachenfeuer ----

inline void MittelalterDrachenfeuer(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.6f);
    Light &O = f.L(Hue::Orange, 7), &G = f.L(Hue::Gelb, 5), &R = f.L(Hue::Rot, 8), &Bk = f.B(Hue::Rot, 8), &Bo = f.B(Hue::Orange, 5), &F = f.L(Hue::Feuer);
    const float v = f.on * (1 - Ease(t, DRIN + 18, DRIN + 40));
    // Koerper windet sich spiralig um Abe hoch, hinten dunkler
    const float w = Ease(t, START - 6, LOS - 14);
    const float hoch = std::max(90.0f, std::min(214.0f, -f.top - 44));
    constexpr s32 n = 46;
    Vec pt[n + 1];
    for (s32 j = 0; j <= n; ++j)
    {
        const float u = w * j / n;
        pt[j] = {26 + (84 - 26 * u) * std::cos(9.2f * u + 2.6f + 0.1f * std::sin(o * 0.1f)), -4 - hoch * u + 5 * std::sin(o * 0.13f + 7 * u)};
    }
    for (s32 j = 0; j < n && v > 0; ++j)
    {
        const bool vorn = std::sin(9.2f * w * j / n + 2.6f) > -0.1f;
        const float d = 4 + 17 * std::sin(PI * std::min(1.0f, 0.1f + 0.75f * j / n));
        (vorn ? R : Bk).Line(pt[j], pt[j + 1], (vorn ? 150 : 120) * v, d);
        if (vorn)
        {
            O.Line(pt[j], pt[j + 1], 120 * v, d * 0.45f);
        }
        if (j % 3 == 1) // Rueckenzacken
        {
            const Vec m = pt[j];
            const float q = std::atan2(pt[j + 1].y - m.y, pt[j + 1].x - m.x), c = std::cos(q), s = std::sin(q), h = d * 0.5f + 9;
            (vorn ? O : Bo).Poly({{m.x - 5 * c, m.y - 5 * s}, {m.x + 5 * c, m.y + 5 * s}, {m.x + h * s, m.y - h * c}}, 230 * v);
        }
    }
    // Kopf neigt sich zum Opfer
    const float feuer = Ease(t, LOS, LOS + 6) * (1 - Ease(t, DRIN + 14, DRIN + 24));
    const Vec p{pt[n].x + 8, pt[n].y};
    float zum = 0;
    if (t > LOS)
    {
        zum = std::min(1.25f, std::max(-0.4f, std::atan2(f.MY - p.y, std::max(20.0f, f.MX - p.x)) - 0.03f));
    }
    const Tf P{p, 1.7f, zum * feuer + 0.05f * std::sin(o * 0.15f)};
    if (v > 0)
    {
        Fill(R, P, {{-14, -8}, {-2, -12}, {8, -9}, {26, -5}, {29, 0}, {8, 3}, {-12, 8}}, 190 * v, 255 * v, &O);
        Fill(R, P, {{-8, 6}, {6, 4}, {24, 5 + 11 * feuer}, {20, 9 + 12 * feuer}, {2, 11 + 3 * feuer}}, 190 * v, 255 * v, &O);
        for (const float y : {-10.0f, -5.0f})
        {
            G.Path({P(-6, y), P(-20, y - 9), P(-31, y - 7)}, 245 * v, 4);
        }
        Stern(G, P(5, -5), 6, 255 * v);
        Hole(R, P, Oval(5, -5, 2, 2, 8));
        for (const float x : {12.0f, 18.0f, 24.0f})
        {
            G.Line(P(x, 2), P(x + 1, 6), 240 * v, 2);
        }
    }
    if (feuer > 0) // Feuerstrahl
    {
        const Vec m = P(26, 6);
        const float l = Ease(t, LOS, DRIN - 4);
        for (s32 i = 0; i < 70; ++i)
        {
            Rnd q(521, i);
            const float u = Mod(o * 0.05f + q.Range(0, 1), 1) * l, b = 5 + 34 * u;
            const Vec z = Mix(m, {f.MX - 4, f.MY + 4}, u);
            const float dx = Normal(q, 0.4f) * b, dy = Normal(q, 0.5f) * b;
            (i % 3 == 0 ? O : (i % 3 == 1 ? G : R)).Dot({z.x + dx, z.y + dy - 12 * std::sin(PI * u)}, (4 + 13 * u) * q.Range(0.6f, 1.1f), 120 * feuer);
        }
    }
    const float b = Ease(t, DRIN - 6, DRIN + 6) * f.out;
    for (s32 j = 0; j < 11 && b > 0; ++j)
    {
        Flamme(j % 2 ? O : F, G, {f.MX - 52 + 10 * j, f.FV + 3}, (46.0f + 30 * ((j * 5) % 3)) * b, 10, o, 190 * b, static_cast<float>(j));
    }
    for (s32 i = 0; i < 26; ++i) // Glut
    {
        Rnd q(522, i);
        const float u = Mod(o + q.Range(0, 40), 40) / 40, an = (i < 12 ? f.on : b) * f.out;
        if (an > 0)
        {
            G.Dot({(i < 12 ? 0 : f.MX) + q.Range(-90, 100) + 10 * std::sin(o * 0.1f + i), (i < 12 ? 0 : f.FV) - 230 * u}, 1.6f, 230 * an * (1 - u));
        }
    }
}

// ---- 3: Runenkreis ----

// Eckige Zeichen aus drei bis vier Strichen; der Kreis, auf dem sie stehen, ist um flach gestaucht
inline void MittelalterRune(Light& l, Vec c, float flach, float x, float y, float a, float s, s32 n, float v)
{
    Rnd q(531, n);
    const float ca = std::cos(a), sa = std::sin(a);
    const auto Q = [&](float u, float w) { return Vec{c.x + x + s * (u * ca - w * sa), c.y + (y + s * (u * sa + w * ca)) * flach}; };
    l.Line(Q(0, -1), Q(0, 1), v, 2);
    for (s32 j = 0; j < 2 + n % 2; ++j)
    {
        const float h = q.Range(-1, 0.4f);
        const float u = q.Range(-1, 1) < 0 ? -0.7f : 0.7f, w = q.Range(-1, 1) < 0 ? -0.5f : 0.5f;
        l.Line(Q(0, h), Q(u, h + w), v, 2);
    }
}

inline void MittelalterKreis(Light& l, Light& linie, Vec c, float r, float flach, float dreh, float v, float bau = 1, s32 n0 = 0)
{
    if (v < 4 || bau <= 0)
    {
        return;
    }
    Ring(linie, c, r, r * flach, v, 3, dreh, dreh + 2 * PI * bau);
    Ring(linie, c, r * 0.76f, r * 0.76f * flach, v, 2, dreh, dreh + 2 * PI * bau);
    for (s32 j = 0; j < 12; ++j)
    {
        const float a = dreh * 1.6f + j * PI / 6, da = Ease(12 * bau, static_cast<float>(j), j + 1.0f);
        if (da > 0)
        {
            MittelalterRune(l, c, flach, r * 0.88f * std::cos(a), r * 0.88f * std::sin(a), a + PI / 2, r * 0.075f, j + n0, v * da);
        }
    }
    if (bau > 0.8f) // Sechsstern
    {
        for (const float off : {0.0f, PI / 3})
        {
            Shape drei;
            for (s32 j = 0; j < 3; ++j)
            {
                drei.push_back(Polar(c, r * 0.76f, r * 0.76f * flach, -dreh + off + j * 2 * PI / 3));
            }
            Closed(linie, drei, v * std::min(1.0f, (bau - 0.8f) * 5) * 0.8f, 2);
        }
    }
}

inline void MittelalterRunenkreis(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.55f);
    Light &B = f.L(Hue::Blau, 7), &E = f.L(Hue::Eis, 5), &V = f.L(Hue::Lila, 7), &Bk = f.B(Hue::Lila, 9), &Bb = f.B(Hue::Blau, 5);
    const float ab = 1 - Ease(t, LOS + 2, LOS + 14);
    const Vec gross{26, f.Sky(-116, 110)};
    MittelalterKreis(Bk, Bb, gross, 104, 1, o * 0.02f, 225 * ab, Ease(t, START + 1, START + 30));
    MittelalterKreis(V, B, {16, 2}, 96, 0.2f, -o * 0.035f, 220 * ab, Ease(t, START + 8, START + 40), 7);
    for (s32 i = 0; i < 20 && ab > 0; ++i) // Funken schreiben mit
    {
        Rnd q(532, i);
        const float u = Mod(o + q.Range(0, 30), 30) / 30;
        Stern(E, {20 + q.Range(-90, 90), -200 * u}, 5 * (1 - u), 240 * f.on * ab);
    }
    const float k = Ease(t, LOS, DRIN); // Kreis kippt im Flug zur Seite
    if (k > 0 && t < DRIN + 4)
    {
        const float hoch = f.Sky(std::min(-230.0f, f.MY - 180), 50);
        const Vec c = Bezier(gross, {0.38f * f.MX, hoch}, {0.73f * f.MX, hoch}, {f.MX - 2, f.MY - 90}, k);
        MittelalterKreis(V, B, c, 104 - 44 * k, 1 - 0.78f * k, o * 0.16f, 235 * Ease(t, LOS, LOS + 6) * (1 - Ease(t, DRIN, DRIN + 4)));
    }
    const float g = Ease(t, DRIN, DRIN + 8) * f.out; // Zwei Kreise klemmen das Opfer ein, dazwischen Lichtsaeule
    if (g > 0)
    {
        const float y = f.MY - 38 - 52 * (1 - Ease(t, DRIN + 2, DRIN + 14));
        MittelalterKreis(V, B, {f.MX - 2, f.FV + 1}, 60, 0.24f, o * 0.07f, 245 * g);
        MittelalterKreis(V, B, {f.MX - 2, y}, 60, 0.24f, -o * 0.07f, 245 * g, 1, 20);
        B.Poly({{f.MX - 60, y}, {f.MX + 56, y}, {f.MX + 56, f.FV}, {f.MX - 60, f.FV}}, 42 * g);
        for (s32 i = 0; i < 9; ++i)
        {
            const float a = o * 0.1f + i * 2 * PI / 9;
            MittelalterRune(std::sin(a) > 0 ? E : Bk, {f.MX - 2, f.MY}, 1, 56 * std::cos(a), -4 + 12 * std::sin(a), 0, 9, i + 40, 245 * g);
        }
    }
    const float u = t - DRIN;
    if (u >= 0 && u < 16)
    {
        Stern(E, {f.MX, f.MY}, 90 * (1 - u / 16), 255 * (1 - u / 16));
    }
}

// ---- 4: Rabenschwarm ----

inline void MittelalterRabenschwarm(Stage& f)
{
    const float t = f.t, o = f.o;
    f.Finster(0.6f);
    Light &V = f.L(Hue::Lila, 4), &G = f.L(Hue::Gruen, 5), &Bk = f.B(Hue::Tief, 5), &D = f.B(Hue::Moos, 14);
    const float zu = Ease(t, LOS, DRIN + 6);
    for (s32 i = 0; i < 26; ++i) // Pestdunst
    {
        Rnd q(541, i);
        Vec p{q.Range(-110, 130), 0};
        const float neben = q.Range(-80, 80);
        if (zu > 0)
        {
            p = Mix(p, {f.MX + neben, f.FV}, zu);
        }
        const float hoch = q.Range(0, 40);
        D.Dot({p.x + 14 * std::sin(o * 0.04f + i), p.y - hoch - 8 * std::sin(o * 0.06f + i * 2)}, q.Range(14, 30), 62 * f.on * f.out);
    }
    const float m = Ease(t, START + 6, START + 32) * (1 - Ease(t, LOS + 8, LOS + 22)); // Riesige Schnabelmaske im Dunst hinter Abe
    if (m > 0)
    {
        Light &H = f.B(Hue::Grau, 6), &Au = f.B(Hue::Gruen, 8);
        const Tf P{{48, f.Sky(-142, 108) + 4 * std::sin(o * 0.08f)}, 2.6f};
        Fill(H, P, {{-22, 6}, {-20, -14}, {-8, -23}, {8, -20}, {16, -10}, {34, 2}, {44, 16}, {28, 10}, {12, 9}, {2, 18}, {-14, 17}}, 120 * m, 235 * m);
        Hole(H, P, Oval(4, -6, 6.5f, 6.5f, 16));
        Au.Dot(P(4, -6), 12 + 2 * std::sin(o * 0.2f), 235 * m);
        H.Line(P(-26, -16), P(20, -23), 235 * m, 5);
        H.Path({P(-14, -21), P(-9, -38), P(9, -39), P(11, -23)}, 235 * m, 4);
    }
    for (s32 i = 0; i < 17; ++i) // Raben spiralen aus dem Mantel, ziehen los und umkreisen das Opfer
    {
        const float da = Ease(t, START + 2 * i, START + 14 + 2 * i);
        const float weg = Ease(t, ENDE - 32 + 0.9f * i, ENDE - 17 + 0.9f * i), v = da * (1 - weg);
        if (v <= 0)
        {
            continue;
        }
        const float a = o * 0.1f + i * 2.4f, b = o * 0.13f + i * 2 * PI / 17, r = (34.0f + 6 * i) * da;
        Vec p{24 + r * std::cos(a), f.Sky(-60 - 118 * da * Mod(i * 0.618f, 1) + r * 0.22f * std::sin(a), 16)};
        const float k = Ease(t, LOS + 1.1f * i, LOS + 21 + 1.1f * i);
        if (k > 0)
        {
            const Vec z{f.MX - 2 + (58.0f + 9 * (i % 3)) * std::cos(b), f.MY - 16 - 26 * (i % 3) + 15 * std::sin(b)};
            const float hoch = f.Sky(std::min(-254.0f, f.MY - 200) + 9 * i, 16);
            p = Bezier(p, {p.x + std::min(90.0f, 0.25f * f.MX), f.Sky(p.y - 70, 16)}, {z.x - std::min(120.0f, 0.33f * f.MX), hoch}, z, k);
            p.x += 60 * weg * std::cos(b);
            p.y -= 180 * weg;
        }
        const bool flug = k > 0 && k < 1;
        const bool hin = flug || std::sin(k > 0 ? b : a) < 0, vorn = flug || std::sin(k > 0 ? b : a) > 0;
        Vogel(vorn ? V : Bk, p, vorn ? 1.15f : 0.95f, o + 3 * i, 235 * v, 0, hin ? 1.0f : -1.0f);
        if (vorn)
        {
            G.Dot({p.x + (hin ? 9 : -9), p.y - 2}, 1.4f, 255 * v);
        }
    }
    for (s32 i = 0; i < 12; ++i) // Federn fallen
    {
        Rnd q(542, i);
        const float u = t - DRIN - 2 * i;
        if (u >= 0 && u < 50)
        {
            const float x = f.MX + q.Range(-60, 60) + 9 * std::sin(u * 0.2f + i), y = f.MY - 70 + 2 * u, n = 2 * std::cos(u * 0.2f);
            V.Line({x - 5, y - n}, {x + 5, y + n}, 230 * (1 - u / 50) * f.out, 3);
        }
    }
}

inline void DrawMittelalter(s32 n, Stage& f)
{
    switch (n)
    {
        case 0:
            MittelalterLanzenritt(f);
            break;
        case 1:
            MittelalterSpringteufel(f);
            break;
        case 2:
            MittelalterDrachenfeuer(f);
            break;
        case 3:
            MittelalterRunenkreis(f);
            break;
        default:
            MittelalterRabenschwarm(f);
            break;
    }
}

} // namespace Chant
} // namespace Netplay
